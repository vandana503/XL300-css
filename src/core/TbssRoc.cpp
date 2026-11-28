#include "TbssRoc.hpp"

#include <algorithm>
#include <cmath>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace css {

namespace {
constexpr uint64_t kTbssStaleMs = 3500; // xl300/tbss/state is published at 1 Hz (contract deadline 3 s)
constexpr int kStop = 6, kDeballast = 1;

double round1(double v) { return std::round(v * 10.0) / 10.0; }
} // namespace

const char *tbssCommandName(int k)
{
    static const char *n[] = {"BALLAST", "DEBALLAST", "VBT_WATER_IN", "VBT_WATER_OUT", "VBT_NOSE_UP", "VBT_NOSE_DOWN", "STOP_BALLAST", "RESET_TBSS"};
    return k >= 0 && k < 8 ? n[k] : "?";
}

int tbssKindOfCommand(const std::string &c)
{
    for (int k = 0; k < 8; ++k)
        if (c == tbssCommandName(k))
            return k;
    if (c == "STOP_TBSS")
        return kStop; // "STOP" alone is not taken: it could mean the vehicle
    if (c == "RESET_BALLAST")
        return 7;
    return -1;
}

const char *tbssStateName(int s)
{
    static const char *n[] = {"POWER_ON_RESET", "HOMING", "IDLE", "FAULT", "MBT_BALLAST", "MBT_DEBALLAST", "VBT_WATER_IN", "VBT_WATER_OUT",
                              "VBT_NOSE_UP", "VBT_NOSE_DOWN", "VBT_STOPPING", "SES_OVERRIDE"};
    return s >= 0 && s < 12 ? n[s] : "UNKNOWN";
}

const char *tbssSubStateName(int s)
{
    static const char *n[] = {"NONE", "STAGE", "HELD", "VENTS_OPEN", "VALVES_MOVING", "PUMPING"};
    return s >= 0 && s < 6 ? n[s] : "NONE";
}

const char *pumpStateName(int s)
{
    static const char *n[] = {"STOPPED", "RUNNING_IN", "RUNNING_OUT", "FAULT", "UNKNOWN"};
    return s >= 0 && s < 5 ? n[s] : "UNKNOWN";
}

const char *valvePositionName(int p)
{
    static const char *n[] = {"CLOSED", "OPEN", "TRANSIT", "FAULT", "UNKNOWN", "WATER_IN", "WATER_OUT"};
    return p >= 0 && p < 7 ? n[p] : "UNKNOWN";
}

const char *severityName(int s)
{
    static const char *n[] = {"INFO", "ADVISORY", "DEGRADED", "CRITICAL"};
    return s >= 0 && s < 4 ? n[s] : "INFO";
}

bool TbssRoc::running(const TbssStateIn &t) { return t.state >= 4 && t.state <= 10; } // MBT_BALLAST .. VBT_STOPPING

// progress of the running operation, 0 .. 100, or -1 when it is not known: the stage of MBT_BALLAST, the run time against its limit for VBT
int TbssRoc::progress(const TbssStateIn &t)
{
    if (!t.present || !running(t))
        return -1;
    if (t.state == 4 && t.stageCount > 0)
        return std::min(100, std::max(0, 100 * (t.stage > 0 ? t.stage - 1 : 0) / t.stageCount));
    if (t.runTimeLimitS > 0.0)
        return static_cast<int>(std::min(99.0, std::max(0.0, 100.0 * t.runTimeS / t.runTimeLimitS)));
    return -1;
}

std::string TbssRoc::result(const Open &o, uint32_t, const std::string &word, const std::string &detail, const TbssStateIn &t) const
{
    json j = {{"t", "CMD_RESULT"}, {"msg", o.rocMessage}, {"cmd", tbssCommandName(o.kind)}, {"result", word}};
    if (!detail.empty())
        j["detail"] = detail;
    if (t.present)
    {
        j["tbss_state"] = tbssStateName(t.state);
        j["result_param2"] = t.state + 1; // COMMAND_ACK.result_param2: TbssStateKind + 1, 0 = unknown (proposal to the ROC, OP-CSS-26)
    }
    const int p = progress(t);
    if (word == "IN_PROGRESS" && p >= 0)
        j["progress"] = p;
    return j.dump();
}

TbssRoc::Parsed TbssRoc::fromRoc(uint32_t messageId, bool mavlink, Chan channel, bool authenticated, const Bytes &payload, uint64_t nowMs, uint64_t nowUs)
{
    Parsed p;
    if (payload.empty() || payload.front() != '{')
        return p;
    const json j = json::parse(payload.begin(), payload.end(), nullptr, false);
    if (!j.is_object() || !j.contains("cmd") || !j["cmd"].is_string())
        return p;
    const int kind = tbssKindOfCommand(j["cmd"].get<std::string>());
    if (kind < 0)
        return p;
    p.tbss = true;
    Open o;
    o.rocMessage = messageId;
    o.kind = kind;
    o.priority = kind == kStop ? Prio::P0 : Prio::P1; // STOP like ABORT / SHUTDOWN / DROP_WEIGHT under CR-CSS-01 (CR-DDS-42)
    o.openedMs = o.lastAckMs = nowMs;
    int section = 0;
    if (j.contains("section"))
        section = j["section"].is_number_integer() ? j["section"].get<int>() : -1;
    std::string why;
    if (!cfg_.tbss.enabled)
        why = "UNSUPPORTED";
    else if (kind == kDeballast && (section < 0 || section > 4))
        why = "REFUSED";
    if (!why.empty())
    {
        TbssStateIn none;
        queued_.push_back({o.priority, result(o, messageId, why, why == "UNSUPPORTED" ? "the ROC TBSS commands are disabled in css (tbss.enabled)" : "INVALID: MBT group (section) 0..4", none)});
        return p;
    }
    p.forward = true;
    TbssRequestOut &r = p.request;
    r.commandId = mavlink ? messageId : nextUnifiedId_++;
    r.kind = kind;
    r.section = kind == kDeballast ? section : 0;
    r.channel = channel;
    r.authenticated = authenticated;
    r.priority = o.priority;
    r.expiryUs = cfg_.tbss.requestExpiryS > 0.0 ? nowUs + static_cast<uint64_t>(cfg_.tbss.requestExpiryS * 1e6) : 0;
    open_[r.commandId] = o;
    return p;
}

void TbssRoc::step(const Inputs &in, bool rich, std::vector<Unit> &units, std::vector<std::string> &records)
{
    for (Unit &u : queued_)
        units.push_back(std::move(u));
    queued_.clear();
    TbssStateIn t = in.tbss;
    t.present = t.present && in.nowMs >= t.rxTick && in.nowMs - t.rxTick <= kTbssStaleMs;
    const uint64_t timeoutMs = static_cast<uint64_t>(cfg_.mav.commandTimeoutS * 1000.0);

    // ---- answers of the PCS
    for (const TbssAnswerIn &a : in.tbssAnswers)
    {
        auto it = open_.find(a.commandId);
        if (it == open_.end())
            continue; // not a request of this css (other replica, before a restart) or already answered
        Open &o = it->second;
        std::string word;
        switch (a.state)
        {
        case 0:
        case 1:
        case 3: word = "IN_PROGRESS"; break;
        case 4: word = "COMPLETED"; break;
        case 2: word = "REFUSED"; break;
        case 6: word = "TIMED_OUT"; break;
        default: word = "FAILED"; break;
        }
        static const char *names[] = {"RECEIVED", "ACCEPTED", "REJECTED", "EXECUTING", "COMPLETED", "FAILED", "TIMED_OUT", "CANCELLED", "SUPERSEDED", "OVERRIDDEN_BY_SES"};
        const std::string pcs = a.state >= 0 && a.state < 10 ? names[a.state] : "?";
        std::string detail = a.reason;
        if (word == "FAILED" && a.state > 5)
            detail = pcs + (detail.empty() ? "" : ": " + detail);
        units.push_back({o.priority, result(o, a.commandId, word, detail, t)});
        records.push_back("TBSS request " + std::to_string(a.commandId) + " (" + tbssCommandName(o.kind) + "): PCS " + pcs + (a.reason.empty() ? "" : " (" + a.reason + ")") +
                          " -> ROC " + word);
        if (word == "IN_PROGRESS")
        {
            o.accepted = true;
            o.lastAckMs = in.nowMs;
            o.lastSig = std::to_string(t.state) + "|" + std::to_string(t.subState) + "|" + std::to_string(t.stage);
        }
        else
            open_.erase(it);
    }

    // ---- open ROC commands: IN_PROGRESS while the TBSS runs the operation (keeps the ROC command open), forgotten after the time-out otherwise
    const std::string sig = std::to_string(t.state) + "|" + std::to_string(t.subState) + "|" + std::to_string(t.stage);
    for (auto it = open_.begin(); it != open_.end();)
    {
        Open &o = it->second;
        const uint64_t since = in.nowMs >= o.lastAckMs ? in.nowMs - o.lastAckMs : 0;
        if (o.accepted && t.present && running(t) && (sig != o.lastSig || since >= timeoutMs / 2))
        {
            units.push_back({o.priority, result(o, it->first, "IN_PROGRESS", "", t)});
            o.lastAckMs = in.nowMs;
            o.lastSig = sig;
            ++it;
        }
        else if (since > timeoutMs) // the gateway has answered FAILED by now (no PCS answer, or the TBSS stopped without a final result)
        {
            records.push_back("TBSS request " + std::to_string(it->first) + " (" + tbssCommandName(o.kind) + "): no final answer of the PCS within " +
                              std::to_string(timeoutMs / 1000) + " s");
            it = open_.erase(it);
        }
        else
            ++it;
    }

    if (!cfg_.tbss.enabled)
        return;
    // ---- telemetry
    for (const TbssEventIn &e : in.tbssEvents)
    {
        if (!rich && e.severity < 2)
            continue;
        json j = {{"t", "TBSS_EVENT"}, {"time_us", in.nowUs}, {"id", e.eventId}, {"severity", severityName(e.severity)}, {"category", e.category}, {"code", e.code},
                  {"text", e.text}, {"active", e.active}};
        units.push_back({e.severity >= 2 ? Prio::P1 : Prio::P2, j.dump()});
    }
    if (!t.present)
    {
        if (haveState_)
            records.push_back("TBSS state stale: no xl300/tbss/state for the ROC telemetry");
        haveState_ = false;
        stateSig_.clear();
        slowSig_.clear();
        return;
    }
    haveState_ = true;
    const std::string full = sig + "|" + std::to_string(t.stageCount) + "|" + t.reason + "|" + std::to_string(t.ballastComplete) + "|" + std::to_string(t.sesDominant) + "|" +
                             std::to_string(t.outputsHeld);
    const std::string slow = std::to_string(t.state) + "|" + std::to_string(t.ballastComplete) + "|" + std::to_string(t.sesDominant);
    const double refresh = running(t) ? cfg_.tbss.refreshS : cfg_.tbss.idleRefreshS;
    const bool due = refresh > 0.0 && in.nowMs - lastStateMs_ >= static_cast<uint64_t>(refresh * 1000.0);
    const bool send = rich ? (full != stateSig_ || due) : slow != slowSig_;
    if (send)
    {
        json j = {{"t", "TBSS_STATE"}, {"time_us", in.nowUs}, {"state", tbssStateName(t.state)}, {"sub_state", tbssSubStateName(t.subState)}, {"stage", t.stage},
                  {"stage_count", t.stageCount}, {"reason", t.reason}, {"run_time_s", round1(t.runTimeS)}, {"run_time_limit_s", round1(t.runTimeLimitS)},
                  {"ballast_complete", t.ballastComplete}, {"ses_dominant", t.sesDominant}, {"outputs_held", t.outputsHeld}, {"command_id", t.commandId}};
        const int p = progress(t);
        if (p >= 0)
            j["progress_pct"] = p;
        units.push_back({Prio::P1, j.dump()});
        stateSig_ = full;
        slowSig_ = slow;
        lastStateMs_ = in.nowMs;
    }
    if (!rich)
        return; // pumps, valves and tanks only on Wi-Fi / RF mesh
    // pumps and valves on change and with the state refresh; tanks (levels move all the time) with the refresh and on an isolation change
    std::string ps, vs, ts;
    json pumps = json::array(), valves = json::array(), tanks = json::array();
    for (const auto &[id, p] : in.tbssPumps)
    {
        ps += std::to_string(id) + ":" + std::to_string(p.state) + std::to_string(p.powerRequested) + std::to_string(p.powered) + ";";
        pumps.push_back({{"id", id}, {"state", pumpStateName(p.state)}, {"flow", round1(p.flow)}, {"current", round1(p.current)}, {"power_requested", p.powerRequested},
                         {"powered", p.powered}, {"valid", p.valid}});
    }
    for (const auto &[id, v] : in.tbssValves)
    {
        vs += std::to_string(id) + ":" + std::to_string(v.position) + std::to_string(v.commanded) + std::to_string(v.commandedOpen) + ";";
        valves.push_back({{"id", id}, {"kind", v.kind}, {"position", valvePositionName(v.position)}, {"commanded", valvePositionName(v.commanded)},
                          {"commanded_open", v.commandedOpen}, {"valid", v.valid}});
    }
    for (const auto &[id, k] : in.tbssTanks)
    {
        ts += std::to_string(id) + ":" + std::to_string(k.isolation) + ";";
        static const char *iso[] = {"NORMAL", "ISOLATED", "ISOLATION_FAILED"};
        tanks.push_back({{"id", id}, {"kind", k.kind == 1 ? "VBT" : "MBT"}, {"level", round1(k.level)}, {"isolation", k.isolation >= 0 && k.isolation < 3 ? iso[k.isolation] : "NORMAL"},
                         {"valid", k.valid}});
    }
    if (!pumps.empty() && (ps != pumpSig_ || send))
    {
        units.push_back({Prio::P2, json{{"t", "TBSS_PUMPS"}, {"time_us", in.nowUs}, {"pumps", pumps}}.dump()});
        pumpSig_ = ps;
    }
    if (!valves.empty() && (vs != valveSig_ || send))
    {
        units.push_back({Prio::P2, json{{"t", "TBSS_VALVES"}, {"time_us", in.nowUs}, {"valves", valves}}.dump()});
        valveSig_ = vs;
    }
    if (!tanks.empty() && (ts != tankSig_ || send))
    {
        units.push_back({Prio::P2, json{{"t", "TBSS_TANKS"}, {"time_us", in.nowUs}, {"tanks", tanks}}.dump()});
        tankSig_ = ts;
    }
}

} // namespace css
