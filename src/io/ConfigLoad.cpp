#include "ConfigLoad.hpp"

#include "xl300/Shutdown.hpp"

#include <fstream>
#include <nlohmann/json.hpp>
#include <sstream>
#include <stdexcept>

using json = nlohmann::json;

namespace css {
namespace {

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

AppConfig fromJson(const json &j)
{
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
            c.channelThresholds[chanOf(it.key())] = thresholdsOf(it.value(), c.thresholds);
    if (j.contains("policy"))
        for (auto it = j["policy"].begin(); it != j["policy"].end(); ++it)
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
            c.mtu[static_cast<size_t>(chanOf(it.key()))] = it.value().get<size_t>();
    if (j.contains("bitrate"))
        for (auto it = j["bitrate"].begin(); it != j["bitrate"].end(); ++it)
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
                DriverConfig::Sim s;
                s.up = it.value().value("up", s.up);
                s.quality = it.value().value("quality", s.quality);
                s.latencyMs = it.value().value("latency_ms", s.latencyMs);
                s.lossPct = it.value().value("loss_pct", s.lossPct);
                dc.channels[chanOf(it.key())] = s;
            }
        if (dc.backend != "sim" && dc.backend != "none")
            throw std::runtime_error("drivers.backend must be sim or none");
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

AppConfig parseConfig(const std::string &text)
{
    std::istringstream in(text);
    return fromJson(json::parse(in, nullptr, true, true));
}

AppConfig loadConfig(const std::string &path)
{
    std::ifstream file(path);
    if (!file)
        throw std::runtime_error("cannot open configuration " + path);
    return fromJson(json::parse(file, nullptr, true, true));
}

} // namespace css
