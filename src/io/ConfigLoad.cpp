#include "ConfigLoad.hpp"

#include "core/MavlinkGateway.hpp"
#include "xl300/Shutdown.hpp"

#include <algorithm>
#include <arpa/inet.h>
#include <fstream>
#include <netinet/in.h>
#include <nlohmann/json.hpp>
#include <set>
#include <sstream>
#include <stdexcept>

using json = nlohmann::json;

namespace css {
namespace {

bool isComment(const std::string &key) { return !key.empty() && key[0] == '_'; } // "_comment" keys describe the file and are ignored

Mode modeFromName(const std::string &n)
{
    if (n == "harbour") return Mode::Harbour;
    if (n == "surface_transit") return Mode::SurfaceTransit;
    if (n == "submerged") return Mode::Submerged;
    if (n == "covert") return Mode::Covert;
    if (n == "popup") return Mode::Popup;
    if (n == "recovery") return Mode::Recovery;
    throw std::runtime_error("policy: unknown mode " + n);
}

Chan chanOf(const std::string &n)
{
    Chan c;
    if (!chanFromName(n, c) || c == Chan::EmergencyBeacon)
        throw std::runtime_error("unknown channel " + n);
    return c;
}

std::vector<Chan> chanList(const json &a)
{
    std::vector<Chan> v;
    for (const json &e : a)
        v.push_back(chanOf(e.get<std::string>()));
    return v;
}

ChannelThresholds thresholdsOf(const json &j, ChannelThresholds t)
{
    t.degradedQuality = j.value("degraded_quality", t.degradedQuality);
    t.unavailableQuality = j.value("unavailable_quality", t.unavailableQuality);
    t.maxLatencyMs = j.value("max_latency_ms", t.maxLatencyMs);
    t.degradedLossPct = j.value("degraded_loss_pct", t.degradedLossPct);
    t.unavailableLossPct = j.value("unavailable_loss_pct", t.unavailableLossPct);
    if (t.unavailableQuality < 0 || t.unavailableQuality > t.degradedQuality || t.degradedQuality > 1)
        throw std::runtime_error("thresholds: 0 <= unavailable_quality <= degraded_quality <= 1 required");
    if (t.maxLatencyMs <= 0 || t.degradedLossPct < 0 || t.unavailableLossPct < t.degradedLossPct || t.unavailableLossPct > 100)
        throw std::runtime_error("thresholds: latency > 0 and 0 <= degraded_loss_pct <= unavailable_loss_pct <= 100 required");
    return t;
}

void splitEndpoint(const std::string &text, std::string &ip, uint16_t &port)
{
    const size_t colon = text.rfind(':');
    if (colon == std::string::npos)
        throw std::runtime_error("endpoint must be ip:port: " + text);
    ip = text.substr(0, colon);
    const int p = std::stoi(text.substr(colon + 1));
    if (p < 1 || p > 65535)
        throw std::runtime_error("port out of range in " + text);
    port = static_cast<uint16_t>(p);
}

// RF_LOS and MESH of the contract before 3.10.0 are one medium, RF_MESH. A channel name used as a key or as a whole string value is renamed;
// two entries that become one (both RF_LOS and MESH given) are refused, a list drops the repeated name. "_comment" texts are not touched.
void renameChannel(json &j, const std::string &where)
{
    auto isOld = [](const std::string &s) { return s == "RF_LOS" || s == "MESH"; };
    if (j.is_object())
    {
        json out = json::object();
        for (auto it = j.begin(); it != j.end(); ++it)
        {
            std::string key = it.key();
            if (isOld(key))
            {
                key = "RF_MESH";
                if (j.contains("RF_MESH") || out.contains("RF_MESH"))
                    throw std::runtime_error(where + ": RF_LOS, MESH and RF_MESH are one channel (RF_MESH): give one entry");
            }
            json v = it.value();
            renameChannel(v, where + "." + key);
            out[key] = v;
        }
        j = out;
    }
    else if (j.is_array())
    {
        json out = json::array();
        for (json v : j)
        {
            if (v.is_string() && isOld(v.get<std::string>()))
                v = "RF_MESH";
            else
                renameChannel(v, where);
            if (v.is_string() && v.get<std::string>() == "RF_MESH" && std::find(out.begin(), out.end(), v) != out.end())
                continue;
            out.push_back(v);
        }
        j = out;
    }
    else if (j.is_string() && isOld(j.get<std::string>()))
        j = "RF_MESH";
}

// The layout with "media" (every medium: enabled, protocol, backend), "sim" and "mavlink" (enabled, links) is translated into the older layout
// (drivers.*, mavlink.channels) that fromJson reads. A disabled medium (enabled false, or a MAVLink medium while mavlink.enabled is false) gets
// the backend none and no link protocol; "disabled" lists them (fromJson takes them out of the policy and the emergency sets).
json mediaToLegacy(json j, std::set<std::string> &disabled)
{
    const json media = j["media"];
    json sim = j.value("sim", json::object());
    json mav = j.value("mavlink", json::object());
    const bool simOn = sim.value("enabled", true), mavOn = mav.value("enabled", false);
    json drivers = json::object();
    drivers["backend"] = simOn ? "sim" : "none";
    if (sim.contains("control_file"))
        drivers["control_file"] = sim["control_file"];
    if (sim.contains("roc_answers"))
        drivers["roc_answers"] = sim["roc_answers"];
    if (sim.contains("roc_ack"))
        drivers["roc_ack"] = sim["roc_ack"];
    json channels = json::object(), mavChannels = json::array();
    const json settings = sim.value("media_settings", json::object());
    for (auto it = media.begin(); it != media.end(); ++it)
    {
        if (isComment(it.key()))
            continue;
        const std::string &name = it.key();
        chanOf(name);
        const json &m = it.value();
        const std::string protocol = m.value("protocol", std::string("unified")), backend = m.value("backend", std::string());
        if (protocol != "unified" && protocol != "mavlink")
            throw std::runtime_error("media." + name + ".protocol must be unified or mavlink");
        if (!backend.empty() && backend != "sim" && backend != "mavlink" && backend != "usbl" && backend != "none")
            throw std::runtime_error("media." + name + ".backend must be sim, mavlink, usbl or none");
        bool on = m.value("enabled", true);
        if (on && protocol == "mavlink" && !mavOn)
            on = false; // mavlink.enabled false turns every MAVLink medium off
        json ch = json::object();
        if (settings.contains(name))
            ch = settings[name];
        if (!on)
        {
            disabled.insert(name);
            ch["backend"] = "none";
        }
        else
        {
            if (backend == "sim" && !simOn)
                throw std::runtime_error("media." + name + ".backend is sim but sim.enabled is false");
            if (backend == "mavlink" && !mavOn)
                throw std::runtime_error("media." + name + ".backend is mavlink but mavlink.enabled is false");
            if (!backend.empty())
                ch["backend"] = backend;
            if (protocol == "mavlink")
                mavChannels.push_back(name);
        }
        channels[name] = ch;
    }
    for (auto it = settings.begin(); it != settings.end(); ++it)
        if (!isComment(it.key()))
        {
            chanOf(it.key());
            if (!channels.contains(it.key()))
                channels[it.key()] = it.value();
        }
    drivers["channels"] = channels;
    json dm = json::object();
    dm["enabled"] = mavOn;
    if (mav.contains("links"))
        dm["links"] = mav["links"];
    drivers["mavlink"] = dm;
    mav.erase("links");
    mav.erase("enabled");
    mav["channels"] = mavChannels;
    j.erase("media");
    j.erase("sim");
    j["drivers"] = drivers;
    j["mavlink"] = mav;
    return j;
}

AppConfig fromJson(const json &j)
{
    std::set<std::string> disabledMedia;
    if (j.contains("media"))
    {
        AppConfig a = fromJson(mediaToLegacy(j, disabledMedia));
        auto isOff = [&](Chan c) { return disabledMedia.count(toName(c)) != 0; };
        auto without = [&](std::vector<Chan> &v) { v.erase(std::remove_if(v.begin(), v.end(), isOff), v.end()); };
        for (const std::string &n : disabledMedia)
            a.drivers.disabled.insert(chanOf(n));
        for (auto &p : a.core.policy)
            without(p.second);
        without(a.core.emergencySurfaced);
        without(a.core.emergencySubmerged);
        if (a.core.emergencySurfaced.empty() || a.core.emergencySubmerged.empty())
            throw std::runtime_error("emergency_set: every channel of surfaced or of submerged is disabled in media");
        return a;
    }
    AppConfig a;
    CssConfig &c = a.core;
    c.node = xl300::common::envOr("XL300_NODE", j.value("node", c.node));
    c.nodeAgent = xl300::common::envOr("XL300_NODE_AGENT", j.value("node_agent", c.nodeAgent));
    c.roleSource = xl300::common::envOr("XL300_ROLE_SOURCE", j.value("role_source", c.roleSource));
    c.configVersion = j.value("config_version", c.configVersion);
    c.logLevel = j.value("log_level", c.logLevel);
    c.latchFile = xl300::common::envOr("CSS_LATCH_FILE", j.value("latch_file", c.latchFile));
    c.controlPeriodMs = j.value("control_period_ms", c.controlPeriodMs);
    c.contextStaleMs = j.value("context_stale_ms", c.contextStaleMs);
    c.channelStaleMs = j.value("channel_stale_ms", c.channelStaleMs);
    c.sesStaleMs = j.value("ses_stale_ms", c.sesStaleMs);
    c.startupGraceMs = j.value("startup_grace_ms", c.startupGraceMs);
    c.reassemblyTimeoutMs = j.value("reassembly_timeout_ms", c.reassemblyTimeoutMs);
    c.queueCapacityBytes = j.value("queue_capacity_bytes", c.queueCapacityBytes);
    c.p3AnySegment = j.value("p3_any_segment", c.p3AnySegment);
    if (j.contains("replace_types"))
    {
        c.replaceTypes.clear();
        for (const json &t : j["replace_types"])
        {
            if (!t.is_string() || t.get<std::string>().empty() || t.get<std::string>().size() > 24)
                throw std::runtime_error("replace_types: a list of report types (text, 1 .. 24 characters)");
            c.replaceTypes.push_back(t.get<std::string>());
        }
    }
    c.initialMode = modeFromName(j.value("initial_mode", std::string("submerged")));
    c.ethernetBypass = j.value("ethernet_bypass", c.ethernetBypass);
    c.nodeId = static_cast<uint8_t>(j.value("node_id", static_cast<int>(c.nodeId)));
    c.rocId = static_cast<uint8_t>(j.value("roc_id", static_cast<int>(c.rocId)));
    c.acousticAddress = static_cast<uint16_t>(j.value("acoustic_address", static_cast<int>(c.acousticAddress)));
    if (j.contains("timers"))
    {
        const json &t = j["timers"];
        c.tHbS = t.value("t_hb_s", c.tHbS);
        c.tAckS = t.value("t_ack_s", c.tAckS);
        c.tFbS = t.value("t_fb_s", c.tFbS);
        c.tLoc1S = t.value("t_loc_1_s", c.tLoc1S);
        c.tLoc2S = t.value("t_loc_2_s", c.tLoc2S);
        c.tSafeLoiterS = t.value("t_safe_loiter_s", c.tSafeLoiterS);
        c.nRetry = t.value("n_retry", c.nRetry);
        c.tEmergRepeatS = t.value("t_emergency_repeat_s", c.tEmergRepeatS);
        c.tActivationS = t.value("t_activation_s", c.tActivationS);
        c.tSesResponseS = t.value("t_ses_response_s", c.tSesResponseS);
        c.tStableS = t.value("t_stable_s", c.tStableS);
        c.nRecovery = t.value("n_recovery", c.nRecovery);
        c.reestablishIntervalS = t.value("reestablish_interval_s", c.reestablishIntervalS);
    }
    if (j.contains("thresholds"))
        c.thresholds = thresholdsOf(j["thresholds"], c.thresholds);
    if (j.contains("channel_thresholds"))
        for (auto it = j["channel_thresholds"].begin(); it != j["channel_thresholds"].end(); ++it)
            if (!isComment(it.key()))
                c.channelThresholds[chanOf(it.key())] = thresholdsOf(it.value(), c.thresholds);
    if (j.contains("policy"))
        for (auto it = j["policy"].begin(); it != j["policy"].end(); ++it)
            if (!isComment(it.key()))
                c.policy[modeFromName(it.key())] = chanList(it.value());
    if (j.contains("emergency_set"))
    {
        const json &e = j["emergency_set"];
        if (e.contains("surfaced"))
            c.emergencySurfaced = chanList(e["surfaced"]);
        if (e.contains("submerged"))
            c.emergencySubmerged = chanList(e["submerged"]);
    }
    if (j.contains("mtu"))
        for (auto it = j["mtu"].begin(); it != j["mtu"].end(); ++it)
            if (!isComment(it.key()))
                c.mtu[static_cast<size_t>(chanOf(it.key()))] = it.value().get<size_t>();
    if (j.contains("emergency_hold_s"))
        for (auto it = j["emergency_hold_s"].begin(); it != j["emergency_hold_s"].end(); ++it)
            if (!isComment(it.key()))
            {
                const double hold = it.value().get<double>();
                if (hold < 0.0 || hold > 3600.0)
                    throw std::runtime_error("emergency_hold_s." + it.key() + " must be 0 .. 3600 s");
                c.emergencyHoldS[static_cast<size_t>(chanOf(it.key()))] = hold;
            }
    if (j.contains("bitrate"))
        for (auto it = j["bitrate"].begin(); it != j["bitrate"].end(); ++it)
            if (!isComment(it.key()))
                c.bitrate[static_cast<size_t>(chanOf(it.key()))] = it.value().get<double>();
    if (j.contains("acoustic_slots"))
    {
        c.acousticSlots.clear();
        for (const json &s : j["acoustic_slots"])
        {
            const std::string use = s.value("use", std::string());
            if (use != "POSITIONING" && use != "MESSAGING" && use != "IDLE")
                throw std::runtime_error("acoustic_slots: use must be POSITIONING, MESSAGING or IDLE");
            c.acousticSlots.push_back({use, s.value("duration_ms", 0u)});
        }
    }
    if (j.contains("tbss")) // ROC TBSS commands to the PCS and TBSS telemetry for the ROC (CR-DDS-42)
    {
        const json &t = j["tbss"];
        c.tbss.enabled = t.value("enabled", c.tbss.enabled);
        c.tbss.refreshS = t.value("refresh_s", c.tbss.refreshS);
        c.tbss.idleRefreshS = t.value("idle_refresh_s", c.tbss.idleRefreshS);
        c.tbss.requestExpiryS = t.value("request_expiry_s", c.tbss.requestExpiryS);
        if (c.tbss.refreshS < 0 || c.tbss.idleRefreshS < 0 || c.tbss.requestExpiryS < 0 || c.tbss.requestExpiryS > 600)
            throw std::runtime_error("tbss: refresh_s and idle_refresh_s >= 0 (0 = only on change), request_expiry_s 0 .. 600 (0 = no expiry)");
    }
    if (j.contains("mavlink"))
    {
        const json &m = j["mavlink"];
        MavlinkConfig &mc = c.mav;
        mc.systemId = static_cast<uint8_t>(m.value("system_id", static_cast<int>(mc.systemId)));
        mc.componentId = static_cast<uint8_t>(m.value("component_id", static_cast<int>(mc.componentId)));
        mc.rocSystemId = static_cast<uint8_t>(m.value("roc_system_id", static_cast<int>(mc.rocSystemId)));
        mc.vehicleType = static_cast<uint8_t>(m.value("vehicle_type", static_cast<int>(mc.vehicleType)));
        mc.heartbeatPeriodS = m.value("heartbeat_period_s", mc.heartbeatPeriodS);
        mc.linkTimeoutS = m.value("link_timeout_s", mc.linkTimeoutS);
        mc.commandTimeoutS = m.value("command_timeout_s", mc.commandTimeoutS);
        mc.authentication = m.value("authentication", mc.authentication);
        mc.signingKeyHex = xl300::common::envOr("CSS_MAVLINK_KEY", m.value("signing_key_hex", mc.signingKeyHex)); // the key stays out of the file
        mc.rocHeartbeatIsExchange = m.value("roc_heartbeat_is_exchange", mc.rocHeartbeatIsExchange);
        mc.unknownAsNan = m.value("unknown_as_nan", mc.unknownAsNan);
        mc.missionDir = xl300::common::envOr("CSS_MISSION_DIR", m.value("mission_dir", mc.missionDir));
        mc.maxMissionBytes = m.value("max_mission_bytes", mc.maxMissionBytes);
        mc.uplinkUnitBytes = m.value("uplink_unit_bytes", mc.uplinkUnitBytes);
        mc.safetyCommandClass = m.value("safety_command_class", mc.safetyCommandClass);
        if (mc.safetyCommandClass != "P0" && mc.safetyCommandClass != "P1")
            throw std::runtime_error("mavlink.safety_command_class must be P0 or P1");
        const int tbssCmd = m.value("tbss_command_id", static_cast<int>(mc.tbssCommandId));
        for (int used : {176, 300, 301, 511, 512, 50182, 50190, 50193}) // DO_SET_MODE, MISSION_START / ABORT, SET_MESSAGE_INTERVAL, REQUEST_MESSAGE, REQUEST_ACTION, SHUTDOWN, DROP_WEIGHT
            if (tbssCmd == used)
                throw std::runtime_error("mavlink.tbss_command_id " + std::to_string(tbssCmd) + " is a MAV_CMD the gateway already handles");
        if (tbssCmd < 1 || tbssCmd > 65535)
            throw std::runtime_error("mavlink.tbss_command_id must be 1 .. 65535 (MAV_CMD)");
        mc.tbssCommandId = static_cast<uint16_t>(tbssCmd);
        if (m.contains("channels"))
            for (const json &n : m["channels"])
                c.link[static_cast<size_t>(chanOf(n.get<std::string>()))] = Link::Mavlink;
        if (mc.heartbeatPeriodS <= 0 || mc.linkTimeoutS <= mc.heartbeatPeriodS || mc.commandTimeoutS <= 0)
            throw std::runtime_error("mavlink: heartbeat_period_s > 0, link_timeout_s > heartbeat_period_s and command_timeout_s > 0 required");
        if (mc.uplinkUnitBytes < 256 || mc.uplinkUnitBytes > 4096)
            throw std::runtime_error("mavlink.uplink_unit_bytes must be 256 .. 4096 (UplinkMessage.payload)");
    }
    if (j.contains("drivers"))
    {
        const json &d = j["drivers"];
        DriverConfig &dc = a.drivers;
        dc.backend = d.value("backend", dc.backend);
        dc.controlFile = d.value("control_file", dc.controlFile);
        dc.rocAnswers = d.value("roc_answers", dc.rocAnswers);
        dc.rocAck = d.value("roc_ack", dc.rocAck);
        dc.acousticLoopback = d.value("acoustic_loopback", dc.acousticLoopback);
        if (d.contains("channels"))
            for (auto it = d["channels"].begin(); it != d["channels"].end(); ++it)
            {
                if (isComment(it.key()))
                    continue;
                const Chan c = chanOf(it.key());
                DriverConfig::Sim s;
                s.up = it.value().value("up", s.up);
                s.quality = it.value().value("quality", s.quality);
                s.latencyMs = it.value().value("latency_ms", s.latencyMs);
                s.lossPct = it.value().value("loss_pct", s.lossPct);
                dc.channels[c] = s;
                DriverConfig::ChannelSetting &cs = dc.settings[c];
                cs.backend = it.value().value("backend", std::string());
                if (it.value().contains("roc_answers"))
                    cs.rocAnswers = it.value()["roc_answers"].get<bool>();
                if (it.value().contains("roc_ack"))
                    cs.rocAck = it.value()["roc_ack"].get<bool>();
            }
        if (d.contains("mavlink"))
        {
            const json &mv = d["mavlink"];
            dc.mavlinkEnabled = mv.value("enabled", dc.mavlinkEnabled);
            if (mv.contains("links"))
                for (auto it = mv["links"].begin(); it != mv["links"].end(); ++it)
                {
                    if (isComment(it.key()))
                        continue;
                    DriverConfig::UdpLink l;
                    if (it.value().contains("platform"))
                        splitEndpoint(it.value()["platform"].get<std::string>(), l.platformIp, l.platformPort);
                    if (it.value().contains("roc"))
                        splitEndpoint(it.value()["roc"].get<std::string>(), l.rocIp, l.rocPort);
                    l.learnPeer = it.value().value("learn_peer", l.learnPeer);
                    l.enabled = it.value().value("enabled", l.enabled);
                    in_addr probe{};
                    if (l.platformIp != "0.0.0.0" && ::inet_pton(AF_INET, l.platformIp.c_str(), &probe) != 1)
                        throw std::runtime_error("drivers.mavlink.links." + it.key() + ".platform is not an IPv4 address: " + l.platformIp);
                    if (l.rocIp != "auto" && ::inet_pton(AF_INET, l.rocIp.c_str(), &probe) != 1)
                        throw std::runtime_error("drivers.mavlink.links." + it.key() + ".roc is not an IPv4 address (or auto): " + l.rocIp);
                    if (l.rocIp == "auto" && !l.learnPeer)
                        throw std::runtime_error("drivers.mavlink.links." + it.key() + ": roc auto needs learn_peer");
                    dc.mavlinkLinks[chanOf(it.key())] = l;
                }
        }
        if (dc.backend != "sim" && dc.backend != "none")
            throw std::runtime_error("drivers.backend must be sim or none");
    }

    bool anyMavlink = false;
    for (Link l : c.link)
        anyMavlink = anyMavlink || l == Link::Mavlink;
    if (anyMavlink)
    {
        const MavlinkGateway probe(c.mav); // authentication mode and signing key are checked here, at load (SR-19)
        if (!probe.valid())
            throw std::runtime_error(probe.error() + " (the key comes from CSS_MAVLINK_KEY or mavlink.signing_key_hex)");
    }
    for (int i = 0; i < kChanCount; ++i)
    {
        const Chan ch = static_cast<Chan>(i);
        if (ch == Chan::EmergencyBeacon)
            continue;
        const auto it = a.drivers.settings.find(ch);
        const std::string own = it == a.drivers.settings.end() ? std::string() : it->second.backend;
        const bool ipLink = c.link[static_cast<size_t>(i)] == Link::Mavlink;
        if (!own.empty())
        {
            // none and sim fit every channel; usbl only an acoustic one; mavlink only a channel with the link protocol mavlink
            const bool ok = own == "sim" || own == "none" || (own == "usbl" && isAcoustic(ch)) || (own == "mavlink" && ipLink);
            if (!ok)
                throw std::runtime_error(std::string("drivers.channels.") + toName(ch) + ".backend '" + own +
                                         "' is not valid for this channel: sim and none fit every channel, usbl only an acoustic channel, mavlink only a channel with the protocol mavlink");
        }
        if (channelBackend(c, a.drivers, ch) == "mavlink" && !a.drivers.mavlinkLinks.count(ch))
            throw std::runtime_error(std::string("drivers.mavlink.links has no entry for the MAVLink channel ") + toName(ch));
    }
    if (c.controlPeriodMs < 20 || c.controlPeriodMs > 500)
        throw std::runtime_error("control_period_ms must be 20 .. 500");
    if (c.contextStaleMs < 2000 || c.channelStaleMs < 2000)
        throw std::runtime_error("context_stale_ms and channel_stale_ms must be at least 2000 (sources publish at 1 Hz)");
    if (c.sesStaleMs < 500)
        throw std::runtime_error("ses_stale_ms must be at least 500 (the SES publishes at 10 Hz)");
    if (c.startupGraceMs < 0 || c.startupGraceMs > 60000)
        throw std::runtime_error("startup_grace_ms must be 0 .. 60000");
    if (c.tHbS <= 0 || c.tAckS <= 0 || c.tFbS <= 0 || c.tLoc1S <= 0 || c.tSafeLoiterS <= 0 || c.tEmergRepeatS <= 0 || c.tActivationS <= 0 ||
        c.tSesResponseS <= 0 || c.tStableS < 0 || c.reestablishIntervalS <= 0)
        throw std::runtime_error("timers: every timer must be > 0 (SI seconds)");
    if (c.tLoc2S <= c.tLoc1S)
        throw std::runtime_error("timers: t_loc_2_s must be greater than t_loc_1_s");
    if (c.nRetry < 0 || c.nRetry > 10 || c.nRecovery < 1 || c.nRecovery > 20)
        throw std::runtime_error("timers: n_retry 0 .. 10 and n_recovery 1 .. 20");
    if (c.queueCapacityBytes < 4096)
        throw std::runtime_error("queue_capacity_bytes must be at least 4096");
    if (c.emergencySurfaced.empty() || c.emergencySubmerged.empty())
        throw std::runtime_error("emergency_set: surfaced and submerged must not be empty");
    bool messaging = false;
    for (const auto &s : c.acousticSlots)
        messaging = messaging || (s.use == "MESSAGING" && s.durationMs > 0);
    if (!messaging)
        throw std::runtime_error("acoustic_slots: at least one MESSAGING slot with a duration is required");
    for (int i = 0; i < kChanCount; ++i)
    {
        if (c.mtu[static_cast<size_t>(i)] < 64)
            throw std::runtime_error(std::string("mtu of ") + toName(static_cast<Chan>(i)) + " must be at least 64");
        if (isAcoustic(static_cast<Chan>(i)) && c.mtu[static_cast<size_t>(i)] > 1024)
            throw std::runtime_error("mtu of an acoustic channel must not exceed 1024 (AcousticTxFrame payload)");
    }
    return a;
}

} // namespace

std::string channelBackend(const CssConfig &cfg, const DriverConfig &drv, Chan c)
{
    if (c == Chan::EmergencyBeacon)
        return "none";
    const auto it = drv.settings.find(c);
    if (it != drv.settings.end() && !it->second.backend.empty())
        return it->second.backend;
    if (cfg.link[static_cast<size_t>(c)] == Link::Mavlink)
        return drv.mavlinkEnabled ? "mavlink" : drv.backend;
    if (isAcoustic(c))
        return drv.backend == "sim" && drv.acousticLoopback ? "sim" : "usbl";
    return drv.backend;
}

bool channelEnabled(const DriverConfig &drv, Chan c) { return drv.disabled.count(c) == 0; }

bool channelRocAnswers(const DriverConfig &drv, Chan c)
{
    const auto it = drv.settings.find(c);
    return it != drv.settings.end() && it->second.rocAnswers ? *it->second.rocAnswers : drv.rocAnswers;
}

bool channelRocAck(const DriverConfig &drv, Chan c)
{
    const auto it = drv.settings.find(c);
    return it != drv.settings.end() && it->second.rocAck ? *it->second.rocAck : drv.rocAck;
}

bool anyMavlinkLink(const CssConfig &cfg, const DriverConfig &drv)
{
    for (int i = 0; i < kChanCount; ++i)
        if (channelBackend(cfg, drv, static_cast<Chan>(i)) == "mavlink")
            return true;
    return false;
}

AppConfig parseConfig(const std::string &text)
{
    std::istringstream in(text);
    json j = json::parse(in, nullptr, true, true);
    renameChannel(j, "configuration");
    return fromJson(j);
}

AppConfig loadConfig(const std::string &path)
{
    std::ifstream file(path);
    if (!file)
        throw std::runtime_error("cannot open configuration " + path);
    json j = json::parse(file, nullptr, true, true);
    renameChannel(j, "configuration");
    return fromJson(j);
}

} // namespace css
