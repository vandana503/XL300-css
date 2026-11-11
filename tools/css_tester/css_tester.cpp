// css_tester - bench tool (not deployable): everything around the CSS that the CSS reads, so that css can be exercised standalone and driven
// by hand. It plays the TMS (mission context with COMM_EXPECTED, comms requests, LoC timing schedule), the Platform Controller (recovery
// status with the safe loiter, pop-up command), the SES (override and state, with an automatic model that decides on LOC_T3_TRIGGER),
// the navigation (position), and - through the simulation control file of css - the channels and the ROC. It reads every topic css writes.
// Commands: JSON lines on stdin (README "Protocol"); state: JSON lines on stdout at 5 Hz. Logs go to stderr.
// Usage: css_tester      (domain from XL300_DOMAIN_ID, profiles from XL300_QOS_FILE, simulation file from CSS_SIM_FILE, default /tmp/css_sim.json)
#include "io/Mapping.hpp"
#include "xl300/Clock.hpp"
#include "xl300/Role.hpp"
#include "xl300/Shutdown.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <fstream>
#include <iostream>
#include <map>
#include <mutex>
#include <nlohmann/json.hpp>
#include <set>
#include <thread>

using json = nlohmann::json;
namespace t = xl300::v3::topics;
namespace x = xl300;
template <class P> using Writer = xl300::common::GatedWriter<P>;
namespace fdds = eprosima::fastdds::dds;

namespace {

template <class T, class F> void drain(fdds::DataReader *reader, F fn)
{
    fdds::SampleInfo info;
    for (;;)
    {
        T s;
        if (reader->take_next_sample(&s, &info) != fdds::RETCODE_OK)
            break;
        if (info.valid_data)
            fn(s);
    }
}

const char *name(const std::vector<const char *> &names, int v) { return v >= 0 && v < static_cast<int>(names.size()) ? names[v] : "?"; }
const std::vector<const char *> kStage = {"NOMINAL", "LOC-T1", "LOC-T2", "LOC-T3"};
const std::vector<const char *> kCause = {"NONE", "TIMER_T_LOC_1", "TIMER_T_LOC_2", "FALLBACK_EXHAUSTED", "SAFE_LOITER_COMPLETED"};
const std::vector<const char *> kMode = {"CM_1_HARBOUR", "CM_2_SURFACE_TRANSIT", "CM_3_SUBMERGED", "CM_4_COVERT_PATROL", "CM_5_POPUP", "CM_6_EMERGENCY"};
const std::vector<const char *> kChannel = {"SATCOM", "WIFI", "CELLULAR_4G", "RF_MESH", "ETHERNET", "ACOUSTIC_1", "ACOUSTIC_2", "EMERGENCY_BEACON"};
const std::vector<const char *> kAvail = {"AVAILABLE", "DEGRADED", "UNAVAILABLE", "UNKNOWN"};
const std::vector<const char *> kDelivery = {"QUEUED", "AWAITING_ACK", "DELIVERED", "RETRY", "FAILED", "EXPIRED"};
const std::vector<const char *> kPrio = {"P0", "P1", "P2", "P3"};
const std::vector<const char *> kSeverity = {"INFO", "ADVISORY", "DEGRADED", "CRITICAL"};
const std::vector<const char *> kUse = {"POSITIONING", "MESSAGING", "IDLE"};

x::tms::DiscretionLevel discretionOf(const std::string &s)
{
    return s == "COVERT" ? x::tms::DiscretionLevel::DISCRETION_LEVEL_COVERT : s == "REDUCED" ? x::tms::DiscretionLevel::DISCRETION_LEVEL_REDUCED
                                                                                         : x::tms::DiscretionLevel::DISCRETION_LEVEL_OPEN;
}

} // namespace

int main(int, char **)
{
    xl300::common::DdsContext dds("css_tester");
    Writer<x::tms::MissionContextPubSubType> missionW(dds, t::kTmsMissionContext, "tms_a", nullptr);
    Writer<x::tms::CommsRequestPubSubType> requestW(dds, t::kTmsCommsRequest, "tms_a", nullptr);
    Writer<x::tms::CommsSchedulePubSubType> scheduleW(dds, t::kTmsCommsSchedule, "tms_a", nullptr);
    Writer<x::pcs::RecoveryStatusPubSubType> recoveryW(dds, t::kPcsRecoveryStatus, "pcs_a", nullptr);
    Writer<x::pcs::CommsPostureCommandPubSubType> postureW(dds, t::kPcsCommsCommand, "pcs_a", nullptr);
    Writer<x::ses::SesOverridePubSubType> overrideW(dds, t::kSesOverride, "ses_a", nullptr);
    Writer<x::ses::SesStatePubSubType> sesStateW(dds, t::kSesState, "ses_a", nullptr);
    Writer<x::nss::NavStatePubSubType> navW(dds, t::kNssState, "nss_a", nullptr);

    auto *rSup = dds.reader<x::comms::CommSupervisionStatePubSubType>(t::kCommsSupervisionState);
    auto *rPermit = dds.reader<x::comms::TrafficPermitPubSubType>(t::kCommsTrafficPermit);
    auto *rChannel = dds.reader<x::comms::ChannelStatePubSubType>(t::kCommsChannelState);
    auto *rActive = dds.reader<x::comms::ActiveChannelSelectionPubSubType>(t::kCommsActiveChannels);
    auto *rDelivery = dds.reader<x::comms::MessageDeliveryPubSubType>(t::kCommsMessageDelivery);
    auto *rUplink = dds.reader<x::comms::UplinkMessagePubSubType>(t::kCommsUplink);
    auto *rPipeline = dds.reader<x::comms::PipelineStatusPubSubType>(t::kCommsPipelineStatus);
    auto *rTrigger = dds.reader<x::comms::LocTriggerRequestPubSubType>(t::kCommsLocTrigger);
    auto *rAcousticTx = dds.reader<x::comms::AcousticTxFramePubSubType>(t::kCommsAcousticTx);
    auto *rSchedule = dds.reader<x::comms::AcousticSchedulePubSubType>(t::kCommsAcousticSchedule);
    auto *rPower = dds.reader<x::comms::ChannelPowerRequestPubSubType>(t::kCommsPowerRequest);
    auto *rEvent = dds.reader<x::EventPubSubType>(t::kCommsEvent);
    auto *rConfirm = dds.reader<x::SesConfirmationPubSubType>(t::kCommsSesConfirmation);
    auto *rHealth = dds.reader<x::HeartbeatPubSubType>(t::kCommsHealth);
    auto *rMissionIn = dds.reader<x::tms::MissionContextPubSubType>(t::kTmsMissionContext); // what css reads, from whoever publishes it (this tester, the TMS, a simulator)

    std::mutex qm;
    std::deque<json> queue;
    std::thread reader([&] {
        std::string line;
        while (std::getline(std::cin, line))
        {
            if (line.empty())
                continue;
            try
            {
                std::lock_guard<std::mutex> g(qm);
                queue.push_back(json::parse(line));
            }
            catch (const std::exception &e)
            {
                std::fprintf(stderr, "bad command line: %s\n", e.what());
            }
        }
    });
    reader.detach();

    // ---- world of the tester (what css reads)
    const char *segEnv = std::getenv("CSS_TESTER_SEGMENT"); // the mission segment the tester publishes at start (default 13, OM_13 standby: harbour policy, Wi-Fi usable)
    int segment = segEnv ? std::atoi(segEnv) : 13;
    bool commExpected = true, expectedValid = true, feedMission = true;
    std::string discretion = "OPEN";
    std::string safeLoiter = "NOT_STARTED";
    bool surfaced = false, recoveryComplete = false, feedRecovery = true, pcsAuto = true;
    double loiterDelayS = 5.0, stageT2Since = -1;
    bool sesFeed = true, sesAuto = true, sesLatched = false;
    int sesState = 0; // 0 NOT_ASSERTED, 1 ASSERTED, 2 RELEASING
    uint32_t sesId = 0, nextSesId = 1;
    std::vector<std::string> sesCauses;
    bool sesLocT3 = false;
    double sesDelayS = 2.0, triggerSince = -1;
    bool navValid = true;
    double lat = 13.2, lon = 80.3;
    bool locTriggerActive = false;
    // TMS model: answers the commands of the ROC (CMD_RESULT in a comms_request) and feeds the reports the MAVLink gateway translates
    bool tmsAuto = true, statusFeed = false, healthFeed = false;
    std::set<std::string> refuse;
    std::string controlMode = "STANDBY"; // the ROC control mode of the TMS model: STANDBY, MANUAL or AUTONOMOUS (SET_MODE accepted)
    uint32_t nextReport = 5000;
    auto report = [&](const json &j, int prio, bool ack = false) {
        x::tms::CommsRequest r;
        r.message_id(nextReport++);
        r.priority(static_cast<x::MessagePriority>(prio));
        r.destination("ROC");
        r.acknowledged(ack);
        const std::string s = j.dump();
        r.payload(std::vector<uint8_t>(s.begin(), s.end()));
        requestW.publish(r, xl300::common::utcNowUs());
    };
    // simulation file of css (channels and ROC)
    const char *simEnv = std::getenv("CSS_SIM_FILE");
    const std::string simFile = simEnv ? simEnv : "/tmp/css_sim.json";
    json sim = {{"roc_answers", true}, {"roc_ack", true}, {"channels", json::object()}, {"uplink", {{"seq", 0}}}};
    auto writeSim = [&] {
        const std::string tmp = simFile + ".tmp";
        {
            std::ofstream f(tmp, std::ios::trunc);
            f << sim.dump() << "\n";
        }
        std::rename(tmp.c_str(), simFile.c_str());
    };
    // collected for the page
    json missionIn = json::object();
    json sup = json::object(), permit = json::object(), channels = json::object(), active = json::object(), pipeline = json::object(), trigger = json::object(),
         schedules = json::object(), confirm = json::object(), health = json::object();
    json deliveries = json::array(), uplinks = json::array(), events = json::array(), powers = json::array(), acousticTx = json::array(), cmds = json::array();
    uint64_t lastRx = 0, nextFast = 0, nextSlow = 0, nextOut = 0;
    double tSec = 0.0;
    uint32_t cmdId = 0;

    auto logCmd = [&](const std::string &what) {
        cmds.push_back({{"t", xl300::common::utcNowUs() / 1000000.0}, {"what", what}});
        while (cmds.size() > 40)
            cmds.erase(cmds.begin());
    };
    auto keep = [](json &a, json v, size_t n) {
        a.push_back(std::move(v));
        while (a.size() > n)
            a.erase(a.begin());
    };

    auto handle = [&](const json &c) {
        const std::string cmd = c.value("cmd", "");
        if (cmd == "mission")
        {
            segment = c.value("segment", segment);
            commExpected = c.value("comm_expected", commExpected);
            expectedValid = c.value("valid", expectedValid);
            discretion = c.value("discretion", discretion);
            feedMission = c.value("feed", feedMission);
            logCmd("mission segment " + std::to_string(segment) + (commExpected ? "" : " no comm expected") + " " + discretion);
        }
        else if (cmd == "pcs")
        {
            safeLoiter = c.value("safe_loiter", safeLoiter);
            surfaced = c.value("surfaced", surfaced);
            recoveryComplete = c.value("recovery_complete", recoveryComplete);
            feedRecovery = c.value("feed", feedRecovery);
            pcsAuto = c.value("auto", pcsAuto);
            loiterDelayS = c.value("loiter_s", loiterDelayS);
            logCmd("pcs " + safeLoiter + (surfaced ? " surfaced" : ""));
        }
        else if (cmd == "ses")
        {
            sesFeed = c.value("feed", sesFeed);
            sesAuto = c.value("auto", sesAuto);
            sesDelayS = c.value("delay_s", sesDelayS);
            if (c.contains("state"))
            {
                const std::string s = c.value("state", "NOT_ASSERTED");
                if (s == "ASSERTED")
                {
                    if (!sesLatched)
                        sesId = nextSesId++;
                    sesLatched = true;
                    sesState = 1;
                    const std::string cause = c.value("cause", "SES-NAV-INVALID");
                    if (std::find(sesCauses.begin(), sesCauses.end(), cause) == sesCauses.end())
                        sesCauses.push_back(cause);
                }
                else
                {
                    sesLatched = false;
                    sesState = 0;
                    sesCauses.clear();
                }
            }
            logCmd("ses " + c.dump());
        }
        else if (cmd == "nav")
        {
            lat = c.value("lat", lat);
            lon = c.value("lon", lon);
            navValid = c.value("valid", navValid);
            logCmd("nav");
        }
        else if (cmd == "schedule")
        {
            x::tms::CommsSchedule s;
            s.t_hb_s(c.value("t_hb_s", 300.0));
            s.t_ack_s(c.value("t_ack_s", 30.0));
            s.t_fb_s(c.value("t_fb_s", 120.0));
            s.t_loc_1_s(c.value("t_loc_1_s", 1800.0));
            s.t_loc_2_s(c.value("t_loc_2_s", 7200.0));
            s.t_safe_loiter_s(c.value("t_safe_loiter_s", 1800.0));
            s.t_emergency_repeat_s(c.value("t_emergency_repeat_s", 30.0));
            s.n_retry(static_cast<uint8_t>(c.value("n_retry", 3)));
            s.config_version(c.value("version", std::string("bench")));
            s.valid(c.value("valid", true));
            scheduleW.publish(s, xl300::common::utcNowUs());
            logCmd("schedule " + c.value("version", std::string("bench")));
        }
        else if (cmd == "send")
        {
            x::tms::CommsRequest r;
            r.message_id(c.value("id", 1u));
            r.priority(static_cast<x::MessagePriority>(c.value("priority", 1)));
            r.destination("ROC");
            r.acknowledged(c.value("ack", false));
            r.window_start_us(c.value("window_start_us", static_cast<uint64_t>(0)));
            r.window_end_us(c.value("window_end_us", static_cast<uint64_t>(0)));
            std::vector<uint8_t> p(c.value("size", 40u));
            for (size_t i = 0; i < p.size(); ++i)
                p[i] = static_cast<uint8_t>(i);
            r.payload(p);
            requestW.publish(r, xl300::common::utcNowUs());
            logCmd("send " + std::to_string(c.value("id", 1u)) + " P" + std::to_string(c.value("priority", 1)));
        }
        else if (cmd == "tms")
        {
            tmsAuto = c.value("auto", tmsAuto);
            statusFeed = c.value("status_feed", statusFeed);
            healthFeed = c.value("health_feed", healthFeed);
            if (c.contains("refuse"))
            {
                refuse.clear();
                for (const auto &r : c["refuse"])
                    refuse.insert(r.get<std::string>());
            }
            if (c.contains("report"))
                report(c["report"], c.value("priority", 1), c.value("ack", false));
            logCmd("tms " + c.dump());
        }
        else if (cmd == "popup")
        {
            x::pcs::CommsPostureCommand p;
            p.command().command_id(++cmdId);
            p.command().issuer(x::Party::PARTY_PLATFORM_CONTROLLER);
            p.posture(c.value("close", false) ? x::pcs::CommsPosture::COMMS_POSTURE_SUBMERGED_ACOUSTIC : x::pcs::CommsPosture::COMMS_POSTURE_POP_UP);
            p.window_duration_s(c.value("duration_s", 30.0));
            postureW.publish(p, xl300::common::utcNowUs());
            logCmd("popup");
        }
        else if (cmd == "sim")
        {
            if (c.contains("roc_answers")) sim["roc_answers"] = c["roc_answers"];
            if (c.contains("roc_ack")) sim["roc_ack"] = c["roc_ack"];
            if (c.contains("channel"))
            {
                json &ch = sim["channels"][c.value("channel", std::string("SATCOM"))];
                for (const char *k : {"up", "quality", "latency_ms", "loss_pct"})
                    if (c.contains(k)) ch[k] = c[k];
            }
            if (c.contains("uplink"))
            {
                json u = c["uplink"];
                u["seq"] = sim["uplink"].value("seq", 0) + 1;
                sim["uplink"] = u;
            }
            writeSim();
            logCmd("sim " + c.dump());
        }
        else
            std::fprintf(stderr, "unknown command: %s\n", cmd.c_str());
    };

    writeSim();
    while (!xl300::common::shutdownRequested())
    {
        const uint64_t nowMs = xl300::common::steadyNowMs();
        {
            std::deque<json> local;
            {
                std::lock_guard<std::mutex> g(qm);
                local.swap(queue);
            }
            for (const json &c : local)
                handle(c);
        }
        tSec = xl300::common::utcNowUs() / 1000000.0;

        // ---- the css outputs
        drain<x::comms::CommSupervisionState>(rSup, [&](const auto &s) {
            lastRx = nowMs;
            sup = {{"stage", name(kStage, static_cast<int>(s.stage()))}, {"cause", name(kCause, static_cast<int>(s.cause()))}, {"mode", name(kMode, static_cast<int>(s.comm_mode()))},
                   {"since_contact_s", s.time_since_last_contact_s()}, {"stage_elapsed_s", s.stage_elapsed_s()}, {"comm_expected", s.comm_expected()},
                   {"t3_sent", s.loc_t3_trigger_sent()}, {"t3_ack", s.loc_t3_acknowledged()}, {"reestablished", s.reestablished()}};
        });
        drain<x::comms::TrafficPermit>(rPermit, [&](const auto &s) {
            lastRx = nowMs;
            permit = {{"tx", json(std::vector<bool>(s.tx_permitted().begin(), s.tx_permitted().end()))},
                      {"rx", json(std::vector<bool>(s.rx_permitted().begin(), s.rx_permitted().end()))}, {"writer", s.writer().to_string()}};
        });
        drain<x::comms::ChannelState>(rChannel, [&](const auto &s) {
            channels[name(kChannel, static_cast<int>(s.channel()))] = {{"availability", name(kAvail, static_cast<int>(s.availability()))}, {"powered", s.powered()},
                                                                       {"registered", s.registered()}, {"quality", s.signal_quality()}, {"mast", s.mast_dependent()}};
        });
        drain<x::tms::MissionContext>(rMissionIn, [&](const auto &s) { missionIn = {{"segment", static_cast<int>(s.segment())}, {"seen", static_cast<double>(xl300::common::utcNowUs()) / 1e6}}; });
        drain<x::comms::ActiveChannelSelection>(rActive, [&](const auto &s) {
            json ch = json::array();
            for (const auto &c : s.channels())
                ch.push_back(name(kChannel, static_cast<int>(c)));
            active = {{"channels", ch}, {"mtu", s.packet_size_limit()}, {"by_ses", s.selected_by_ses()}};
        });
        drain<x::comms::MessageDelivery>(rDelivery, [&](const auto &s) {
            keep(deliveries, {{"id", s.message_id()}, {"priority", name(kPrio, static_cast<int>(s.priority()))}, {"state", name(kDelivery, static_cast<int>(s.state()))},
                              {"channel", name(kChannel, static_cast<int>(s.channel()))}, {"retry", s.retry_count()}}, 30);
        });
        drain<x::comms::UplinkMessage>(rUplink, [&](const auto &s) {
            const std::string text(s.payload().begin(), s.payload().end());
            const json cmdj = json::parse(text, nullptr, false);
            const std::string cmdName = cmdj.is_object() ? cmdj.value("cmd", std::string()) : std::string();
            keep(uplinks, {{"id", s.message_id()}, {"priority", name(kPrio, static_cast<int>(s.priority()))}, {"channel", name(kChannel, static_cast<int>(s.channel()))},
                           {"bytes", s.payload().size()}, {"authenticated", s.authenticated()}, {"cmd", cmdName}, {"text", text.substr(0, 160)}}, 30);
            if (tmsAuto && !cmdName.empty())
            {
                // like the TMS: an unauthenticated command is refused and not acted on; SEMI_AUTO is not available at platform level
                std::string result = refuse.count(cmdName) ? "REFUSED" : "ACCEPTED", detail;
                const std::string modeName = cmdj.is_object() ? cmdj.value("mode", std::string()) : std::string();
                if (!s.authenticated())
                {
                    result = "REFUSED";
                    detail = "not authenticated";
                }
                else if (cmdName == "SET_MODE" && modeName == "SEMI_AUTO")
                {
                    result = "REFUSED";
                    detail = "SEMI_AUTO is not available at platform level";
                }
                else if (cmdName == "SET_MODE" && result == "ACCEPTED")
                    controlMode = modeName == "AUTO" ? "AUTONOMOUS" : modeName == "MANUAL" ? "MANUAL" : modeName == "STANDBY" ? "STANDBY" : controlMode;
                report({{"t", "CMD_RESULT"}, {"cmd", cmdName}, {"result", result}, {"detail", detail}, {"msg", s.message_id()}}, 1);
            }
        });
        drain<x::comms::PipelineStatus>(rPipeline, [&](const auto &s) {
            pipeline = {{"depth", json(std::vector<uint32_t>(s.queue_depth().begin(), s.queue_depth().end()))},
                        {"bytes", json(std::vector<uint32_t>(s.queued_bytes().begin(), s.queued_bytes().end()))}};
        });
        drain<x::comms::LocTriggerRequest>(rTrigger, [&](const auto &s) {
            locTriggerActive = s.active();
            trigger = {{"id", s.trigger_id()}, {"active", s.active()}, {"since_contact_s", s.time_since_last_contact_s()}};
        });
        drain<x::comms::AcousticTxFrame>(rAcousticTx, [&](const auto &s) {
            keep(acousticTx, {{"unit", s.unit_id()}, {"bytes", s.payload().size()}, {"t", tSec}}, 10);
        });
        drain<x::comms::AcousticSchedule>(rSchedule, [&](const auto &s) {
            json sl = json::array();
            for (const auto &e : s.slots())
                sl.push_back({{"use", name(kUse, static_cast<int>(e.use()))}, {"ms", e.duration_ms()}});
            schedules[std::to_string(s.unit_id())] = {{"slots", sl}, {"emission", s.emission_permitted()}};
        });
        drain<x::comms::ChannelPowerRequest>(rPower, [&](const auto &s) {
            keep(powers, {{"channel", name(kChannel, static_cast<int>(s.channel()))}, {"on", s.power_on()}, {"reason", s.reason().to_string()}, {"t", tSec}}, 10);
        });
        drain<x::Event>(rEvent, [&](const auto &s) {
            keep(events, {{"t", tSec}, {"severity", name(kSeverity, static_cast<int>(s.severity()))}, {"code", s.code().to_string()}, {"active", s.active()},
                          {"text", s.text().to_string()}}, 60);
        });
        drain<x::SesConfirmation>(rConfirm, [&](const auto &s) {
            confirm = {{"assertion_id", s.assertion_id()}, {"achieved", s.posture_achieved()}, {"posture", s.achieved_posture().to_string()}, {"deviation", s.deviation().to_string()}};
        });
        drain<x::Heartbeat>(rHealth, [&](const auto &s) {
            lastRx = nowMs;
            health = {{"node", s.node().to_string()}, {"state", static_cast<int>(s.state())}, {"role", static_cast<int>(s.role())}, {"summary", s.summary().to_string()},
                      {"faults", s.active_faults()}};
        });
        const bool cssAlive = lastRx != 0 && nowMs - lastRx < 3000;

        // ---- models: the PC loiter and the SES decision on LOC_T3_TRIGGER
        const std::string stage = sup.value("stage", "");
        if (pcsAuto)
        {
            if (stage == "LOC-T2" || stage == "LOC-T3")
            {
                if (stageT2Since < 0)
                    stageT2Since = tSec;
                safeLoiter = tSec - stageT2Since >= loiterDelayS ? "COMPLETED" : "ACTIVE";
            }
            else if (stage == "NOMINAL")
            {
                stageT2Since = -1;
                if (safeLoiter != "NOT_STARTED")
                    safeLoiter = "NOT_STARTED";
            }
        }
        if (sesAuto)
        {
            if (locTriggerActive)
            {
                if (triggerSince < 0)
                    triggerSince = tSec;
                if (tSec - triggerSince >= sesDelayS && !sesLatched)
                {
                    sesLatched = true;
                    sesState = 1;
                    sesId = nextSesId++;
                    sesCauses = {"SES-LOC-T3"};
                }
                sesLocT3 = true;
            }
            else
            {
                triggerSince = -1;
                sesLocT3 = false;
            }
        }
        else
            sesLocT3 = false;

        // ---- inputs at 10 Hz, 1 Hz
        if (nowMs >= nextFast)
        {
            nextFast = nowMs + 100;
            if (sesFeed)
            {
                x::ses::SesOverride o;
                o.assertion_id(sesState ? sesId : 0);
                o.state(sesState == 1 ? x::ses::OverrideState::OVERRIDE_STATE_ASSERTED : sesState == 2 ? x::ses::OverrideState::OVERRIDE_STATE_RELEASING
                                                                                                         : x::ses::OverrideState::OVERRIDE_STATE_NOT_ASSERTED);
                std::vector<eprosima::fastcdr::fixed_string<24>> causes;
                for (const std::string &cs : sesCauses)
                    causes.emplace_back(cs);
                o.causes(causes);
                if (sesState)
                    o.directives().comms(x::ses::CommsPostureSes::COMMS_POSTURE_SES_ALL_CHANNELS_P0);
                overrideW.publish(o, xl300::common::utcNowUs());
                x::ses::SesState s;
                s.override_asserted(sesState != 0);
                std::vector<eprosima::fastcdr::fixed_string<24>> trig;
                if (sesLocT3)
                    trig.emplace_back("SES-LOC-T3");
                s.active_triggers(trig);
                sesStateW.publish(s, xl300::common::utcNowUs());
            }
        }
        if (nowMs >= nextSlow)
        {
            nextSlow = nowMs + 1000;
            if (statusFeed)
                report({{"t", "STATUS"}, {"control_mode", controlMode}, {"time_us", static_cast<long long>(xl300::common::utcNowUs())}, {"mission", "BENCH"}, {"phase", "TRANSIT"}, {"wp", 2}, {"lat", lat}, {"lon", lon}, {"depth", 12.5}, {"soc", 80.0}, {"nav", "NORMAL"}}, 2);
            if (healthFeed)
            {
                report({{"t", "HEALTH"}, {"ins", 1}, {"ctd", 1}, {"svp", 1}, {"fls", 0}}, 2);
                report({{"t", "PROPULSION"}, {"thruster1", 1}, {"thruster2", 1}, {"fin1", 1}, {"propeller", 1}}, 2);
            }
            if (feedMission)
            {
                x::tms::MissionContext m;
                m.mission_id("BENCH");
                m.phase(x::tms::MissionPhase::MISSION_PHASE_TRANSIT);
                m.segment(static_cast<x::MissionSegment>(segment));
                m.comm_expected(commExpected);
                m.comm_expected_validity(expectedValid ? x::Validity::VALIDITY_VALID : x::Validity::VALIDITY_INVALID);
                m.discretion(discretionOf(discretion));
                missionW.publish(m, xl300::common::utcNowUs());
            }
            if (feedRecovery)
            {
                x::pcs::RecoveryStatus r;
                r.safe_loiter(safeLoiter);
                r.surfaced(surfaced);
                r.recovery_complete(recoveryComplete);
                recoveryW.publish(r, xl300::common::utcNowUs());
            }
            x::nss::NavState n;
            n.position().lat(lat);
            n.position().lon(lon);
            n.position_validity(navValid ? x::Validity::VALIDITY_VALID : x::Validity::VALIDITY_NOT_AVAILABLE);
            n.integrity(x::NavIntegrity::NAV_INTEGRITY_NORMAL);
            navW.publish(n, xl300::common::utcNowUs());
        }

        if (nowMs >= nextOut)
        {
            nextOut = nowMs + 200;
            json watch = {{"segment", segment}, {"comm_expected", commExpected}, {"expected_valid", expectedValid}, {"discretion", discretion}, {"feed_mission", feedMission},
                          {"safe_loiter", safeLoiter}, {"surfaced", surfaced}, {"recovery_complete", recoveryComplete}, {"pcs_auto", pcsAuto}, {"loiter_s", loiterDelayS},
                          {"ses_state", sesState}, {"ses_id", sesId}, {"ses_causes", sesCauses}, {"ses_auto", sesAuto}, {"ses_feed", sesFeed}, {"ses_delay_s", sesDelayS},
                          {"nav_valid", navValid}, {"lat", lat}, {"lon", lon}, {"sim", sim},
                          {"tms_auto", tmsAuto}, {"status_feed", statusFeed}, {"health_feed", healthFeed}, {"refuse", json(std::vector<std::string>(refuse.begin(), refuse.end()))}};
            const json o = {{"type", "state"}, {"t", tSec}, {"css_alive", cssAlive}, {"supervision", sup}, {"permit", permit}, {"channels", channels}, {"active", active},
                            {"pipeline", pipeline}, {"trigger", trigger}, {"schedules", schedules}, {"confirm", confirm}, {"health", health}, {"deliveries", deliveries},
                            {"uplinks", uplinks}, {"events", events}, {"powers", powers}, {"acoustic_tx", acousticTx}, {"inputs", watch}, {"mission_in", missionIn}, {"commands", cmds}};
            std::cout << o.dump() << "\n" << std::flush;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return 0;
}
