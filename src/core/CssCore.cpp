#include "CssCore.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <nlohmann/json.hpp>
#include <stdexcept>

namespace css {

namespace {

bool contains(const std::vector<Chan> &v, Chan c) { return std::find(v.begin(), v.end(), c) != v.end(); }
bool hasCause(const std::vector<std::string> &v, const char *code) { return std::find(v.begin(), v.end(), code) != v.end(); }
void put64(Bytes &b, uint64_t v)
{
    for (int i = 7; i >= 0; --i)
        b.push_back(static_cast<uint8_t>(v >> (8 * i)));
}
uint64_t bitsOf(double d)
{
    uint64_t u;
    std::memcpy(&u, &d, sizeof u);
    return u;
}
std::string fmt(const char *f, double a, double b = 0)
{
    char t[96];
    std::snprintf(t, sizeof t, f, a, b);
    return t;
}

} // namespace

CssCore::CssCore(CssConfig cfg, Cipher *cipher)
    : cfg_(std::move(cfg)), cipher_(cipher ? *cipher : static_cast<Cipher &>(ownCipher_)), pipe_(cfg_, cipher_)
{
    avail_.fill(Avail::Unknown);
    mode_ = cfg_.initialMode;
    bool any = false;
    for (Link l : cfg_.link)
        any = any || l == Link::Mavlink;
    if (any)
    {
        gw_ = std::make_unique<MavlinkGateway>(cfg_.mav);
        if (!gw_->valid())
            throw std::runtime_error(gw_->error());
    }
}

void CssCore::restoreLatch(const LatchRecord &r)
{
    latch_ = r;
    latched_ = r.asserted;
    seq_ = Seq::Idle; // the sequence restarts on the first step
}

void CssCore::event(Outputs &o, int sev, const char *cat, const std::string &code, const std::string &text, bool active)
{
    o.events.push_back({sev, cat, code, text, active});
    o.records.push_back(std::string(sev >= 2 ? "CRIT " : sev == 1 ? "WARN " : "INFO ") + code + (active ? "" : " (cleared)") + ": " + text);
}

// ---------------------------------------------------------------- channel assessment (SRS-COM-FUN-014, IF-004, IF-005)
void CssCore::assessChannels(const Inputs &in, Outputs &o)
{
    for (int i = 0; i < kChanCount; ++i)
    {
        const Chan c = static_cast<Chan>(i);
        const ChannelIn &m = in.channels[i];
        const auto th = cfg_.channelThresholds.count(c) ? cfg_.channelThresholds.at(c) : cfg_.thresholds;
        Avail a;
        const bool stale = !m.present || in.nowMs < m.rxTick || in.nowMs - m.rxTick > static_cast<uint64_t>(cfg_.channelStaleMs);
        if (stale)
            a = Avail::Unknown; // never treated as AVAILABLE
        else if (!m.powered || !m.registered)
            a = Avail::Unavailable; // an unpowered channel is UNAVAILABLE (SRS-COM-IF-005)
        else if (m.quality < th.unavailableQuality || m.lossPct > th.unavailableLossPct)
            a = Avail::Unavailable;
        else if (m.quality < th.degradedQuality || m.latencyMs > th.maxLatencyMs || m.lossPct > th.degradedLossPct)
            a = Avail::Degraded;
        else
            a = Avail::Available;
        avail_[i] = a;
        ChannelOut &co = o.channels[i];
        co.channel = c;
        co.availability = a;
        co.powered = m.present && m.powered;
        co.registered = m.present && m.registered;
        co.mastDependent = isMastDependent(c);
        co.quality = m.quality;
        co.rssi = m.rssi;
        co.snr = m.snr;
        co.throughput = m.throughput;
        co.latencyMs = m.latencyMs;
        co.lossPct = m.lossPct;
    }
}

// COMM_EXPECTED fail-safe: invalid or stale context is TRUE (SRS-COM-FDIR-001)
bool CssCore::expectedEffective(const Inputs &in, bool &fault) const
{
    const MissionIn &m = in.mission;
    const bool fresh = m.present && in.nowMs >= m.rxTick && in.nowMs - m.rxTick <= static_cast<uint64_t>(cfg_.contextStaleMs);
    fault = !fresh && in.nowMs - startMs_ > static_cast<uint64_t>(cfg_.startupGraceMs);
    if (!fresh || !m.expectedValid)
        return true;
    return m.commExpected;
}

void CssCore::applySchedule(const Inputs &in, Outputs &o)
{
    const ScheduleIn &s = in.schedule;
    if (!s.present || s.configVersion == scheduleVersion_)
        return;
    scheduleVersion_ = s.configVersion;
    const bool ok = s.valid && s.tHbS > 0 && s.tAckS > 0 && s.tFbS > 0 && s.tLoc1S > 0 && s.tLoc2S > s.tLoc1S && s.tSafeLoiterS > 0 &&
                    s.tEmergRepeatS > 0 && s.nRetry >= 0 && s.nRetry <= 10;
    if (!ok)
    {
        timingValid_ = false;
        event(o, 1, "config", "TIMING_CONFIG_INVALID", "comms_schedule " + s.configVersion + " refused: schema or range check failed");
        return;
    }
    cfg_.tHbS = s.tHbS;
    cfg_.tAckS = s.tAckS;
    cfg_.tFbS = s.tFbS;
    cfg_.tLoc1S = s.tLoc1S;
    cfg_.tLoc2S = s.tLoc2S;
    cfg_.tSafeLoiterS = s.tSafeLoiterS;
    cfg_.tEmergRepeatS = s.tEmergRepeatS;
    cfg_.nRetry = s.nRetry;
    timingValid_ = true;
    event(o, 0, "config", "TIMING_CONFIG_APPLIED", "comms_schedule " + s.configVersion + " applied");
}

// ---------------------------------------------------------------- SES adapter (SRS-COM-SAF-006..016, SAF-018)
void CssCore::processSes(const Inputs &in, Outputs &o)
{
    const SesIn &s = in.ses;
    const uint64_t now = in.nowMs;
    const bool grace = now - startMs_ < static_cast<uint64_t>(cfg_.startupGraceMs);
    const bool fresh = s.overridePresent && now >= s.overrideRxTick && now - s.overrideRxTick <= static_cast<uint64_t>(cfg_.sesStaleMs);
    const bool fault = !fresh && !grace;
    if (fault != sesLinkFault_)
    {
        sesLinkFault_ = fault;
        event(o, latched_ ? 2 : 1, "safety", "SES_LINK_FAULT",
              fault ? std::string("SES override interface lost") + (latched_ ? "; override stays latched, emergency transmission continues" : "")
                    : "SES override interface restored",
              fault);
    }
    t3Acked_ = (s.statePresent && now >= s.stateRxTick && now - s.stateRxTick <= static_cast<uint64_t>(cfg_.sesStaleMs) && s.locT3Active) ||
               (latched_ && hasCause(latch_.causes, "SES-LOC-T3"));

    if (!s.overridePresent || s.overrideRxTick == seenSesRx_)
        return; // act once per received sample
    seenSesRx_ = s.overrideRxTick;

    if (!s.authentic)
    {
        if ((s.overrideState == 1 || latched_) && (!lastRejectMs_ || now - lastRejectMs_ >= 10000))
        {
            lastRejectMs_ = now ? now : 1;
            event(o, 2, "safety", "SES_AUTH_REJECT", "override sample not authenticated (not from an ses node on the safety partition): rejected");
        }
        return; // SAF-007, SAF-015: only the authenticated SES can assert or release
    }
    if (s.overrideState == 1) // ASSERTED
    {
        if (!latched_)
        {
            latched_ = true;
            latch_ = {true, s.assertionId, s.causes, s.assertedTimeUs ? s.assertedTimeUs : in.nowUs};
            o.latchChanged = true;
            seq_ = Seq::Idle; // the sequence starts below
            event(o, 2, "safety", "SES_OVERRIDE_ASSERTED", "SES override " + std::to_string(s.assertionId) + " latched, Emergency mode");
            for (const std::string &c : s.causes)
                o.records.push_back("override cause " + c);
        }
        else
        {
            // a further cause is recorded without restarting the emergency sequence (SAF-014)
            for (const std::string &c : s.causes)
                if (!hasCause(latch_.causes, c.c_str()))
                {
                    latch_.causes.push_back(c);
                    o.latchChanged = true;
                    o.records.push_back("override cause added: " + c);
                }
        }
    }
    else if (s.overrideState == 0 && latched_) // authenticated release
    {
        const double dur = in.nowMs >= assertMs_ ? static_cast<double>(in.nowMs - assertMs_) / 1000.0 : 0.0;
        std::string causes;
        for (const std::string &c : latch_.causes)
            causes += (causes.empty() ? "" : ",") + c;
        event(o, 0, "safety", "SES_OVERRIDE_RELEASED", fmt("override released after %.0f s, causes: ", dur) + causes);
        const uint32_t id = latch_.assertionId;
        latched_ = false;
        latch_ = LatchRecord{};
        o.latchChanged = true;
        seq_ = Seq::Idle;
        em_ = {};
        active_ = -1;
        holdRecovery_ = true; // CM Recovery by default (SAF-016)
        o.confirm = {true, id, true, false, "RELEASED", 0, ""};
        lastPosture_ = "RELEASED";
        lastConfirmMs_ = now;
    }
}

// pop-up window from the PCS execution path (SRS-COM-FUN-020)
void CssCore::handlePostures(const Inputs &in, Outputs &o)
{
    for (const PostureCmd &p : in.postures)
    {
        if ((p.posture == 1 || p.posture == 2) && p.windowDurationS > 0)
        {
            popupOpen_ = true;
            popupEndMs_ = in.nowMs + ms(p.windowDurationS);
            event(o, 0, "comms", "POPUP_WINDOW_OPEN", fmt("communication window opened for %.0f s", p.windowDurationS));
            nextHbMs_ = in.nowMs; // a new window: contact attempt at once
            clockMs_ = 0;         // supervision clock restarts at the opening of the window (SRS-COM-FDIR-002)
        }
        else if (popupOpen_ && (p.posture == 5 || p.posture == 0))
        {
            popupOpen_ = false;
            event(o, 0, "comms", "POPUP_WINDOW_CLOSED", "communication window closed by command");
        }
    }
    if (popupOpen_ && in.nowMs >= popupEndMs_)
    {
        popupOpen_ = false;
        event(o, 0, "comms", "POPUP_WINDOW_CLOSED", "communication window ended, back to the submerged policy");
    }
}

Mode CssCore::computeMode(const Inputs &in) const
{
    if (latched_)
        return Mode::Emergency;
    if (holdRecovery_)
        return Mode::Recovery;
    if (popupOpen_ || in.mission.segment == 9)
        return Mode::Popup;
    if (in.mission.discretion == Discretion::Covert)
        return Mode::Covert;
    switch (in.mission.segment)
    {
    case 1:
    case 13: return Mode::Harbour;
    case 2: return Mode::SurfaceTransit;
    case 10: return Mode::Recovery;
    case 0: return surfaced_ ? Mode::SurfaceTransit : (in.mission.present ? Mode::Submerged : mode_);
    default: return Mode::Submerged;
    }
}

std::vector<Chan> CssCore::effectivePolicy(Mode m) const
{
    if (m == Mode::Emergency)
        return surfaced_ ? cfg_.emergencySurfaced : cfg_.emergencySubmerged;
    auto it = cfg_.policy.find(m);
    std::vector<Chan> p = it == cfg_.policy.end() ? std::vector<Chan>{} : it->second;
    if (p.empty() && stage_ == Stage::T3) // P0 in LOC-T3 is never inhibited by covert silence (SRS-COM-SAF-005)
        return surfaced_ ? cfg_.emergencySurfaced : cfg_.emergencySubmerged;
    return p;
}

bool CssCore::physicallyInhibited(Chan c) const
{
    return isMastDependent(c) && (mode_ == Mode::Submerged || mode_ == Mode::Covert) && !surfaced_ && !popupOpen_;
}

// ---------------------------------------------------------------- receive
void CssCore::receive(const Inputs &in, Outputs &o, int &exchanges)
{
    for (const RxPacket &p : in.rx)
    {
        if (isMav(p.channel))
        {
            const MavlinkGateway::Rx m = gw_->receive(p.channel, p.bytes);
            if (cfg_.mav.rocHeartbeatIsExchange)
                exchanges += m.rocHeartbeats;
            for (const Bytes &f : m.replies)
                sendRaw(p.channel, f, o); // acknowledgements of ROC commands are link control traffic, not user data
            for (const MavlinkGateway::UplinkAdu &u : m.uplink)
            {
                if (!lastPermit_.rx[static_cast<size_t>(u.priority)])
                {
                    o.records.push_back("ROC command discarded: class P" + std::to_string(static_cast<int>(u.priority)) + " not permitted in " + toName(stage_));
                    continue;
                }
                const Bytes text(u.text.begin(), u.text.end());
                if (!routeTbss(u.messageId, true, p.channel, u.authenticated, text, in, o)) // a TBSS command goes to the PCS, not to the TMS
                    o.uplink.push_back({u.messageId, u.priority, p.channel, u.authenticated, text});
            }
            for (const std::string &rec : m.records)
                o.records.push_back("MAVLINK " + rec);
            if (m.badSignatures)
                event(o, 1, "security", "RX_AUTH_FAIL", std::to_string(m.badSignatures) + " MAVLink frame(s) on " + toName(p.channel) + " rejected: signature missing or invalid");
            continue;
        }
        const Pipeline::Rx r = pipe_.receive(p.channel, p.bytes, in.nowMs);
        using K = Pipeline::Rx::Kind;
        switch (r.kind)
        {
        case K::Discarded:
            o.records.push_back("RX discarded on " + std::string(toName(p.channel)) + ": " + r.why);
            if (r.securityFault)
                event(o, 1, "security", "RX_AUTH_FAIL", std::string("packet on ") + toName(p.channel) + " failed decryption / authentication, discarded");
            break;
        case K::Ack:
        {
            auto it = tracks_.find(r.messageId);
            if (it != tracks_.end() && it->second.ack && it->second.state != Delivery::Queued)
            {
                o.deliveries.push_back({r.messageId, it->second.priority, Delivery::Delivered, p.channel, it->second.retry});
                pipe_.dropMessage(r.messageId);
                tracks_.erase(it);
                ++exchanges;
            }
            break;
        }
        case K::HeartbeatResponse:
            if (hbPending_ && r.messageId == hbPacketId_)
            {
                hbPending_ = false;
                ++exchanges;
            }
            break;
        case K::Data:
        {
            const int pr = static_cast<int>(r.priority);
            if (!lastPermit_.rx[pr])
            {
                o.records.push_back("RX discarded: class P" + std::to_string(pr) + " not permitted in " + toName(stage_));
                break;
            }
            const bool authenticated = isWireless(p.channel) || !cfg_.ethernetBypass;
            if (!routeTbss(r.messageId, false, p.channel, authenticated, r.payload, in, o)) // a ROC TBSS command (JSON) goes to the PCS, not to the TMS
                o.uplink.push_back({r.messageId, r.priority, p.channel, authenticated, r.payload});
            if (r.ackRequired)
            {
                Bytes raw;
                bool fault = false;
                if (pipe_.control(PType::Ack, Prio::P0, 0, r.messageId, {}, p.channel, raw, fault))
                    sendRaw(p.channel, raw, o);
                else if (fault)
                    cipherFault_ = true;
            }
            break;
        }
        default: break;
        }
    }
}

// ---------------------------------------------------------------- LoC supervision (COM-F5)
void CssCore::updateSupervision(const Inputs &in, Outputs &o, uint64_t dt, bool run, int exchanges, bool failed)
{
    const uint64_t now = in.nowMs;
    if (run)
    {
        if (!prevRun_)
        {
            clockMs_ = 0; // the opening of a communication window restarts the clock
            nextHbMs_ = now;
        }
        clockMs_ += static_cast<double>(dt);
    }
    prevRun_ = run;
    if (failed)
        streak_ = 0;
    for (int i = 0; i < exchanges; ++i)
    {
        clockMs_ = 0;
        if (streak_ == 0)
            streakStartMs_ = now;
        ++streak_;
    }
    reestablishedFlag_ = false;

    const double t1 = cfg_.tLoc1S * 1000.0, t2 = cfg_.tLoc2S * 1000.0;
    // recovery: N_RECOVERY consecutive exchanges and the stability period (SRS-COM-FDIR-007)
    if (stage_ != Stage::Nominal && streak_ >= cfg_.nRecovery && now - streakStartMs_ >= ms(cfg_.tStableS))
    {
        const double outage = static_cast<double>(now - outageStartMs_) / 1000.0;
        event(o, 0, "degraded", toName(highest_), "cleared: communication recovered", false);
        event(o, 0, "comms", "COMM_RECOVERED", fmt("communication recovered after %.0f s, highest stage ", outage) + toName(highest_));
        if (latched_)
            event(o, 1, "safety", "COMM_RESTORED", "communication restored while the SES override is asserted: permits stay P0 until release");
        stage_ = Stage::Nominal;
        cause_ = Cause::None;
        highest_ = Stage::Nominal;
        clockMs_ = 0;
        streak_ = 0;
        reestablishedFlag_ = true;
        stageEnterMs_ = now;
        stageChangedThisStep_ = true;
        return;
    }
    Stage ns = stage_;
    Cause nc = cause_;
    if (stage_ == Stage::Nominal || stage_ == Stage::T1)
    {
        if (clockMs_ >= t2)
            ns = Stage::T2, nc = Cause::TimerT2;
        else if (fallbackExhausted_)
            ns = Stage::T2, nc = Cause::FallbackExhausted;
        else if (stage_ == Stage::Nominal && clockMs_ >= t1)
            ns = Stage::T1, nc = Cause::TimerT1;
    }
    else if (stage_ == Stage::T2 && in.recovery.present && in.recovery.safeLoiter == SafeLoiter::Completed)
        ns = Stage::T3, nc = Cause::SafeLoiterCompleted; // the PC status is the sole basis (SRS-COM-IF-009)
    if (ns != stage_)
    {
        if (stage_ == Stage::Nominal)
            outageStartMs_ = now;
        stage_ = ns;
        cause_ = nc;
        if (ns > highest_)
            highest_ = ns;
        stageEnterMs_ = now;
        stageChangedThisStep_ = true;
        const std::string where = active_ >= 0 ? toName(static_cast<Chan>(active_)) : "no channel";
        event(o, ns == Stage::T3 ? 2 : 1, "degraded", toName(ns),
              std::string(toName(ns)) + " declared, cause " + toName(nc) + ", " + fmt("%.0f s since contact, ", clockMs_ / 1000.0) + where);
    }
}

void CssCore::computePermit(Outputs &o)
{
    PermitOut p;
    p.tx = {true, true, true, true};
    p.rx = {true, true, true, true};
    if (stage_ == Stage::T1)
        p.tx = {true, true, false, false};
    if (stage_ == Stage::T2 || stage_ == Stage::T3)
    {
        p.tx = {true, false, false, false};
        p.rx = {true, true, false, false}; // P0 / P1 reception in every stage
    }
    if (latched_)
    {
        p.tx = {true, false, false, false};
        p.rx = {true, true, false, false};
        p.writer = "ses_adapter";
    }
    else if (stage_ == Stage::Nominal || stage_ == Stage::T1)
    {
        const bool p3 = mode_ == Mode::Harbour || mode_ == Mode::Recovery || cfg_.p3AnySegment; // SRS-COM-FUN-006
        if (!p3)
            p.tx[3] = false;
    }
    o.permit = p;
    o.permitChanged = !lastPermitValid_ || p.tx != lastPermit_.tx || p.rx != lastPermit_.rx || p.writer != lastPermit_.writer;
    lastPermit_ = p;
    lastPermitValid_ = true;
}

// ---------------------------------------------------------------- channel manager (COM-F4)
void CssCore::requestPower(Chan c, bool on, const char *reason, uint64_t nowMs, Outputs &o, uint64_t minGapMs)
{
    const int i = static_cast<int>(c);
    if (lastPowerReqMs_[i] != 0 && nowMs - lastPowerReqMs_[i] < minGapMs)
        return;
    lastPowerReqMs_[i] = nowMs ? nowMs : 1;
    o.powerRequests.push_back({c, on, reason});
}

void CssCore::manageChannels(const Inputs &in, Outputs &o, bool run)
{
    const uint64_t now = in.nowMs;
    if (latched_)
    {
        emergencySequence(in, o);
        return;
    }
    const std::vector<Chan> pol = effectivePolicy(mode_);
    std::vector<Chan> cand;
    bool anyPolicy = false, allUnavailable = true;
    for (Chan c : pol)
    {
        if (physicallyInhibited(c))
            continue; // never requested (SRS-COM-FDIR-005)
        anyPolicy = true;
        if (avail_[static_cast<int>(c)] != Avail::Unavailable)
            allUnavailable = false;
        if (now >= failedUntilMs_[static_cast<int>(c)])
            cand.push_back(c);
    }
    if (run && anyPolicy && allUnavailable)
    {
        if (!allDown_)
        {
            allDown_ = true;
            allDownSinceMs_ = now;
        }
        fallbackExhausted_ = now - allDownSinceMs_ >= ms(cfg_.tFbS);
    }
    else
    {
        allDown_ = false;
        fallbackExhausted_ = false;
    }
    int best = -1;
    for (Chan c : cand)
        if (avail_[static_cast<int>(c)] == Avail::Available)
        {
            best = static_cast<int>(c);
            break;
        }
    if (best < 0)
        for (Chan c : cand)
            if (avail_[static_cast<int>(c)] == Avail::Degraded)
            {
                best = static_cast<int>(c);
                break;
            }
    // power the first candidate that is not usable yet; an unpowered channel is UNAVAILABLE until it is on
    if (run && best < 0)
        for (Chan c : cand)
            if (!usable(avail_[static_cast<int>(c)]) && !(in.channels[static_cast<int>(c)].present && in.channels[static_cast<int>(c)].powered))
            {
                requestPower(c, true, "channel policy", now, o);
                break;
            }
    for (int i = 0; i < kChanCount; ++i) // channels of the fixed mast left outside the policy are powered down (power saving; no mast action exists)
    {
        const Chan c = static_cast<Chan>(i);
        if (isMastDependent(c) && in.channels[i].present && in.channels[i].powered && !contains(pol, c) && i != active_)
            requestPower(c, false, "outside channel policy", now, o, 30000);
    }
    auto switchTo = [&](int n) {
        if (n == active_)
            return;
        const int old = active_;
        active_ = n;
        degradedSinceMs_ = 0;
        o.activeChanged = true;
        event(o, 0, "comms", "CHANNEL_SWITCH",
              std::string(old >= 0 ? toName(static_cast<Chan>(old)) : "none") + " -> " + (n >= 0 ? toName(static_cast<Chan>(n)) : "none"));
    };
    if (active_ >= 0)
    {
        const bool inCand = contains(cand, static_cast<Chan>(active_));
        if (!inCand || !usable(avail_[active_]))
            switchTo(best); // the new channel is confirmed usable before the old one is released (make-before-break)
        else if (avail_[active_] == Avail::Degraded)
        {
            if (!degradedSinceMs_)
                degradedSinceMs_ = now;
            if (now - degradedSinceMs_ >= ms(cfg_.tFbS) && best >= 0 && best != active_ && avail_[best] == Avail::Available)
                switchTo(best);
        }
        else
            degradedSinceMs_ = 0;
    }
    else if (best >= 0)
        switchTo(best);

    // degraded-condition codes of the PC SAD (Tables 16-22)
    auto cond = [&](const char *code, bool on, const char *text) {
        const bool was = raised_.count(code) != 0;
        if (on == was)
            return;
        if (on)
            raised_.insert(code);
        else
            raised_.erase(code);
        event(o, 1, "degraded", code, text, on);
    };
    const bool a1 = contains(pol, Chan::Acoustic1) && avail_[static_cast<int>(Chan::Acoustic1)] == Avail::Unavailable;
    const bool a2 = contains(pol, Chan::Acoustic2) && avail_[static_cast<int>(Chan::Acoustic2)] == Avail::Unavailable;
    cond("ACOUSTIC-ALL", a1 && a2, "no underwater communication");
    cond("ACOUSTIC-FAIL-1", a1 != a2, "single acoustic channel failed");
    cond("SATCOM-FAIL", contains(pol, Chan::Satcom) && !physicallyInhibited(Chan::Satcom) && avail_[static_cast<int>(Chan::Satcom)] == Avail::Unavailable,
         "SATCOM unavailable");
}

// SRS-COM-SAF-009/010: check and activate the emergency set in order, a channel not confirmed within T_ACTIVATION is failed
void CssCore::emergencySequence(const Inputs &in, Outputs &o)
{
    const uint64_t now = in.nowMs;
    const std::vector<Chan> list = effectivePolicy(Mode::Emergency);
    if (seq_ == Seq::Idle || list != emList_)
    {
        emList_ = list;
        seq_ = Seq::Activating;
        seqIndex_ = 0;
        seqSinceMs_ = now;
        if (assertMs_ == 0 || !latchedStarted_)
        {
            assertMs_ = now;
            latchedStarted_ = true;
            lastPosture_.clear();
        }
        for (int i = 0; i < kChanCount; ++i)
            if (!contains(list, static_cast<Chan>(i)))
                em_[i] = {};
    }
    for (Chan c : list)
    {
        EmergencyChannel &e = em_[static_cast<int>(c)];
        // a channel is activated only when it has been usable for the hold time, and lost only when it has been unusable for it:
        // a link that flickers around a threshold keeps its state instead of switching every cycle
        const bool up = usable(avail_[static_cast<int>(c)]);
        if (!e.known || up != e.stateUsable)
        {
            e.known = true;
            e.stateUsable = up;
            e.stateSinceMs = now;
        }
        const uint64_t hold = ms(cfg_.emergencyHoldS[static_cast<size_t>(c)]);
        if (!e.active && up && now - e.stateSinceMs >= hold) // every physically usable channel of the set transmits once confirmed
        {
            e.active = true;
            e.failed = false;
            e.nextTxMs = now;
            o.records.push_back(std::string("emergency channel active: ") + toName(c));
        }
        else if (e.active && !up && now - e.stateSinceMs >= hold)
        {
            e.active = false;
            o.records.push_back(std::string("emergency channel lost: ") + toName(c));
        }
    }
    if (seq_ == Seq::Activating)
    {
        if (seqIndex_ >= list.size())
        {
            seq_ = Seq::Done;
            ++attempts_;
            seqRetryMs_ = now + ms(cfg_.tEmergRepeatS);
        }
        else
        {
            const Chan c = list[seqIndex_];
            if (em_[static_cast<int>(c)].active)
            {
                ++seqIndex_;
                seqSinceMs_ = now;
            }
            else
            {
                requestPower(c, true, "SES override", now, o);
                if (now - seqSinceMs_ >= ms(cfg_.tActivationS))
                {
                    em_[static_cast<int>(c)].failed = true;
                    o.records.push_back(std::string("emergency channel failed to activate: ") + toName(c));
                    ++seqIndex_;
                    seqSinceMs_ = now;
                }
            }
        }
    }
    else if (seq_ == Seq::Done && now >= seqRetryMs_)
    {
        seq_ = Seq::Activating; // try the failed channels again
        seqIndex_ = 0;
        seqSinceMs_ = now;
    }
    o.active.channels.clear();
    for (Chan c : list)
        if (em_[static_cast<int>(c)].active)
            o.active.channels.push_back(c);
    o.active.selectedBySes = true;
    active_ = o.active.channels.empty() ? -1 : static_cast<int>(o.active.channels.front());
}

Bytes CssCore::emergencyPayload() const
{
    Bytes b;
    b.push_back('E');
    for (int i = 3; i >= 0; --i)
        b.push_back(static_cast<uint8_t>(latch_.assertionId >> (8 * i)));
    const bool pos = lastNav_.present && lastNav_.positionValid; // never zero when absent (SRS-COM-SAF-017)
    b.push_back(pos ? 1 : 0); // 0 = NOT_AVAILABLE
    if (pos)
    {
        put64(b, bitsOf(lastNav_.lat));
        put64(b, bitsOf(lastNav_.lon));
        put64(b, lastNav_.sampleTimeUs);
    }
    std::string causes;
    for (const std::string &c : latch_.causes)
        causes += (causes.empty() ? "" : ",") + c;
    b.insert(b.end(), causes.begin(), causes.end());
    return b;
}

// ---------------------------------------------------------------- acoustic schedule (DEC-29, SRS-COM-FUN-023)
int CssCore::slotAt(uint64_t nowUs) const
{
    uint64_t total = 0;
    for (const auto &s : cfg_.acousticSlots)
        total += s.durationMs;
    if (!total || nowUs < cycleStartUs_)
        return -1;
    uint64_t pos = ((nowUs - cycleStartUs_) / 1000) % total;
    for (size_t i = 0; i < cfg_.acousticSlots.size(); ++i)
    {
        if (pos < cfg_.acousticSlots[i].durationMs)
            return static_cast<int>(i);
        pos -= cfg_.acousticSlots[i].durationMs;
    }
    return -1;
}

bool CssCore::mayTransmit(Chan c, const Inputs &in) const
{
    if (!isAcoustic(c))
        return true;
    const int s = slotAt(in.nowUs);
    return s >= 0 && cfg_.acousticSlots[static_cast<size_t>(s)].use == "MESSAGING"; // never in a USBL positioning slot
}

void CssCore::acousticSchedule(const Inputs &in, Outputs &o)
{
    (void)in;
    const bool permitted = !(mode_ == Mode::Covert && !latched_ && stage_ != Stage::T3); // emission control
    for (uint8_t u = 1; u <= 2; ++u)
    {
        ScheduleOut s;
        s.unit = u;
        s.cycleStartUs = cycleStartUs_;
        for (const auto &sl : cfg_.acousticSlots)
            s.slots.push_back({sl.use, sl.durationMs});
        s.emissionPermitted = permitted;
        o.schedules.push_back(s);
    }
    o.scheduleChanged = firstSchedule_ || permitted != lastEmissionPermitted_;
    firstSchedule_ = false;
    lastEmissionPermitted_ = permitted;
}

// ---------------------------------------------------------------- requests, heartbeat, transmission
void CssCore::sendRaw(Chan c, const Bytes &raw, Outputs &o)
{
    TxOut t;
    t.channel = c;
    t.bytes = raw;
    t.unit = c == Chan::Acoustic1 ? 1 : c == Chan::Acoustic2 ? 2 : 0;
    o.tx.push_back(std::move(t));
}

void CssCore::ingestRequests(const Inputs &in, Outputs &o)
{
    for (const std::string &who : in.rejectedIssuers)
    {
        ++rejectedIssuers_;
        event(o, 1, "security", "TX_ISSUER_REJECT", "outgoing data from " + who + " rejected: only the TMS may submit (SRS-COM-FUN-001)");
    }
    for (const TxRequest &r : in.requests)
        submitRequest(r, in, o);
    // units of css itself: the PCS answers to the ROC TBSS commands and the TBSS telemetry (CR-DDS-42); richer on a MAVLink channel (Wi-Fi, RF mesh)
    std::vector<TbssRoc::Unit> units;
    tbss_.step(in, active_ >= 0 && isMav(static_cast<Chan>(active_)), units, o.records);
    for (TbssRoc::Unit &u : units)
    {
        TxRequest r;
        r.messageId = nextLocalId_++;
        if (nextLocalId_ < 0xC0000001u)
            nextLocalId_ = 0xC0000001u;
        r.priority = static_cast<int>(u.priority);
        r.payload.assign(u.json.begin(), u.json.end());
        submitRequest(r, in, o);
    }
}

void CssCore::submitRequest(const TxRequest &r, const Inputs &in, Outputs &o)
{
    {
        if (r.priority < 0 || r.priority > 3)
        {
            pipe_.submit(r.messageId, r.priority, r.ackRequired, r.payload, o.records); // counts and logs the rejection (SRS-COM-FUN-002)
            event(o, 1, "comms", "TX_BAD_PRIORITY", "message " + std::to_string(r.messageId) + " rejected: priority class outside P0..P3");
            return;
        }
        if (r.windowEndUs && in.nowUs > r.windowEndUs) // allowed window already over
        {
            if (r.ackRequired)
                o.deliveries.push_back({r.messageId, static_cast<Prio>(r.priority), Delivery::Expired, Chan::Satcom, 0});
            return;
        }
        // a periodic report replaces an older one of its type that is still waiting (not acknowledged ones, not events)
        std::string key;
        if (!r.ackRequired && !r.payload.empty() && r.payload.front() == '{')
        {
            const nlohmann::json j = nlohmann::json::parse(r.payload.begin(), r.payload.end(), nullptr, false);
            if (j.is_object() && j.contains("t") && j["t"].is_string())
            {
                const std::string t = j["t"].get<std::string>();
                if (std::find(cfg_.replaceTypes.begin(), cfg_.replaceTypes.end(), t) != cfg_.replaceTypes.end())
                    key = t;
            }
        }
        if (!key.empty())
            for (uint32_t old : pipe_.dropByKey(key, static_cast<Prio>(r.priority)))
            {
                tracks_.erase(old);
                if (++replacedReports_ % 60 == 1)
                    o.records.push_back("REPLACED: " + key + " message " + std::to_string(old) + " replaced by the newer " + std::to_string(r.messageId) + " before it was sent (" +
                                        std::to_string(replacedReports_) + " so far)");
            }
        const bool tracked = r.ackRequired || r.windowStartUs || r.windowEndUs;
        const bool held = r.windowStartUs && in.nowUs < r.windowStartUs;
        if (tracked)
        {
            Track t;
            t.priority = static_cast<Prio>(r.priority);
            t.ack = r.ackRequired;
            t.payload = r.payload;
            t.windowStartUs = r.windowStartUs;
            t.windowEndUs = r.windowEndUs;
            t.held = held;
            tracks_[r.messageId] = t;
            if (r.ackRequired)
                o.deliveries.push_back({r.messageId, t.priority, Delivery::Queued, Chan::Satcom, 0});
        }
        if (!held && !pipe_.submit(r.messageId, r.priority, r.ackRequired, r.payload, o.records))
            tracks_.erase(r.messageId);
        else if (!held && !key.empty())
            pipe_.setKey(r.messageId, key);
    }
}

// A ROC command that is a TBSS command (payload schema 9.1) becomes a TbssRequest for the PCS (CR-DDS-42, DEC-46); true = it is not for the TMS
bool CssCore::routeTbss(uint32_t messageId, bool mavlink, Chan c, bool authenticated, const Bytes &payload, const Inputs &in, Outputs &o)
{
    const TbssRoc::Parsed p = tbss_.fromRoc(messageId, mavlink, c, authenticated, payload, in.nowMs, in.nowUs);
    if (!p.tbss)
        return false;
    if (p.forward)
    {
        o.tbssRequests.push_back(p.request);
        o.records.push_back(std::string("ROC TBSS command ") + tbssCommandName(p.request.kind) + (p.request.kind == 1 ? " section " + std::to_string(p.request.section) : "") +
                            " (message " + std::to_string(messageId) + ", class P" + std::to_string(static_cast<int>(p.request.priority)) + ", " + toName(c) +
                            (authenticated ? "" : ", NOT authenticated") + ") to the PCS as request " + std::to_string(p.request.commandId));
    }
    else
        o.records.push_back("ROC TBSS command (message " + std::to_string(messageId) + ") refused by css: " + std::string(payload.begin(), payload.end()));
    return true;
}

void CssCore::deliveryTimers(const Inputs &in, Outputs &o, bool &failed)
{
    const uint64_t now = in.nowMs;
    if (hbPending_ && now - hbSentMs_ >= ms(cfg_.tAckS))
    {
        hbPending_ = false;
        failed = true;
        o.records.push_back("heartbeat not answered within T_ACK");
    }
    for (auto it = tracks_.begin(); it != tracks_.end();)
    {
        Track &t = it->second;
        const uint32_t id = it->first;
        bool erase = false;
        if (t.held && in.nowUs >= t.windowStartUs)
        {
            t.held = false;
            pipe_.submit(id, static_cast<int>(t.priority), t.ack, t.payload, o.records);
        }
        if (t.windowEndUs && in.nowUs > t.windowEndUs && (t.held || t.state == Delivery::Queued || t.state == Delivery::Retry))
        {
            pipe_.dropMessage(id);
            if (t.ack)
                o.deliveries.push_back({id, t.priority, Delivery::Expired, t.channel, t.retry});
            erase = true;
        }
        else if (t.state == Delivery::AwaitingAck && now - t.sentMs >= ms(cfg_.tAckS))
        {
            if (t.retry < cfg_.nRetry)
            {
                ++t.retry;
                t.state = Delivery::Retry;
                pipe_.resubmit(id, t.priority, t.ack, t.payload);
                o.deliveries.push_back({id, t.priority, Delivery::Retry, t.channel, t.retry});
            }
            else
            {
                o.deliveries.push_back({id, t.priority, Delivery::Failed, t.channel, t.retry});
                event(o, 1, "comms", "MSG_DELIVERY_FAILED",
                      "message " + std::to_string(id) + " on " + toName(t.channel) + " not acknowledged after " + std::to_string(t.retry) + " retries");
                failed = true;
                if (!latched_ && active_ >= 0) // request fallback; this alone does not declare LOC-T1
                    failedUntilMs_[static_cast<size_t>(active_)] = now + ms(cfg_.tFbS);
                erase = true;
            }
        }
        it = erase ? tracks_.erase(it) : std::next(it);
    }
    if (gw_ && active_ >= 0 && isMav(static_cast<Chan>(active_)))
    {
        const uint64_t ref = std::max(gw_->lastRocHeartbeatMs(static_cast<Chan>(active_)), mavSinceMs_);
        const uint64_t limit = ms(cfg_.mav.linkTimeoutS);
        if (now - ref >= limit && now - mavFailMs_ >= limit)
        {
            failed = true; // no ROC heartbeat: the end-to-end exchange failed
            mavFailMs_ = now;
        }
    }
    pipe_.expire(now);
}

void CssCore::heartbeat(const Inputs &in, Outputs &o, bool run)
{
    if (!run)
        return;
    // MAVLink channels: the link heartbeat of the gateway (on every active MAVLink channel of the emergency set under an override)
    if (gw_ && in.nowMs >= nextMavHbMs_)
    {
        bool sent = false;
        if (latched_)
        {
            for (Chan ch : emList_)
                if (em_[static_cast<int>(ch)].active && isMav(ch))
                {
                    sendRaw(ch, gw_->heartbeat(ch, true), o);
                    sent = true;
                }
        }
        else if (active_ >= 0 && isMav(static_cast<Chan>(active_)))
        {
            sendRaw(static_cast<Chan>(active_), gw_->heartbeat(static_cast<Chan>(active_), false), o);
            sent = true;
        }
        if (sent)
            nextMavHbMs_ = in.nowMs + ms(cfg_.mav.heartbeatPeriodS);
    }
    // the other channels: the unified heartbeat probe
    int c = -1;
    if (latched_)
    {
        for (Chan ch : emList_)
            if (em_[static_cast<int>(ch)].active && !isMav(ch))
            {
                c = static_cast<int>(ch);
                break;
            }
    }
    else if (active_ >= 0 && !isMav(static_cast<Chan>(active_)))
        c = active_;
    if (c < 0 || hbPending_ || in.nowMs < nextHbMs_ || !mayTransmit(static_cast<Chan>(c), in))
        return;
    Bytes raw;
    bool fault = false;
    const uint32_t id = nextHbId_++;
    if (!pipe_.control(PType::Heartbeat, Prio::P0, id, id, {}, static_cast<Chan>(c), raw, fault))
    {
        cipherFault_ = cipherFault_ || fault;
        return;
    }
    sendRaw(static_cast<Chan>(c), raw, o);
    hbPending_ = true;
    hbPacketId_ = id;
    hbSentMs_ = in.nowMs;
    nextHbMs_ = in.nowMs + ms(stage_ >= Stage::T2 ? cfg_.reestablishIntervalS : cfg_.tHbS);
}

void CssCore::transmit(const Inputs &in, Outputs &o)
{
    const uint64_t now = in.nowMs;
    bool fault = false;
    // SAF-010: the P0 emergency payload repeats on every active channel of the emergency set
    if (latched_)
        for (Chan c : emList_)
        {
            EmergencyChannel &e = em_[static_cast<int>(c)];
            if (!e.active || now < e.nextTxMs || !mayTransmit(c, in))
                continue;
            Bytes raw;
            if (isMav(c))
            {
                const bool pos = lastNav_.present && lastNav_.positionValid; // never zero when absent (SRS-COM-SAF-017)
                sendRaw(c, gw_->emergency(c, latch_.assertionId, latch_.causes, pos, lastNav_.lat, lastNav_.lon), o);
                e.nextTxMs = now + ms(cfg_.tEmergRepeatS);
            }
            else if (pipe_.control(PType::Emergency, Prio::P0, 0, latch_.assertionId, emergencyPayload(), c, raw, fault))
            {
                sendRaw(c, raw, o);
                e.nextTxMs = now + ms(cfg_.tEmergRepeatS);
            }
        }
    if (active_ < 0)
    {
        cipherFault_ = cipherFault_ || fault;
        return;
    }
    const Chan c = static_cast<Chan>(active_);
    if (isMav(c))
    {
        // message-oriented link: whole units, translated to MAVLink messages; there is no per-message acknowledgement on this link,
        // an acknowledged unit is DELIVERED when it is sent (OP-CSS-15)
        uint32_t id = 0;
        Prio pr = Prio::P1;
        bool ack = false;
        Bytes payload;
        for (int n = 0; n < 32 && pipe_.nextUnit(lastPermit_.tx, id, pr, ack, payload); ++n)
        {
            const MavlinkGateway::Down d = gw_->downlink(c, payload);
            for (const Bytes &f : d.frames)
                sendRaw(c, f, o);
            if (!d.note.empty())
                o.records.push_back(d.note);
            if (!d.mapped && unmappedCount_[d.type]++ % 100 == 0) // the first unit of a type, then every 100th (TBSS telemetry comes every few seconds)
                o.records.push_back("unit " + std::to_string(id) + " (" + (d.type.empty() ? "not JSON" : d.type) + ") has no MAVLink message in the dialect: not sent on " + toName(c) +
                                    (d.type.rfind("TBSS_", 0) == 0 ? " (OP-CSS-26)" : " (OP-CSS-13)") + ", " + std::to_string(unmappedCount_[d.type]) + " so far");
            auto it = tracks_.find(id);
            if (it != tracks_.end())
            {
                if (it->second.ack)
                    o.deliveries.push_back({id, pr, Delivery::Delivered, c, it->second.retry});
                tracks_.erase(it);
            }
        }
        return;
    }
    if (mayTransmit(c, in))
    {
        const size_t mtu = cfg_.mtu[static_cast<size_t>(active_)];
        const size_t perStep = static_cast<size_t>(cfg_.bitrate[static_cast<size_t>(active_)] / 8.0 * cfg_.controlPeriodMs / 1000.0);
        size_t budget = std::max(mtu, perStep);
        for (int n = 0; n < 64 && budget > 0; ++n)
        {
            Bytes raw;
            uint32_t id = 0;
            bool last = false;
            Prio pr = Prio::P1;
            if (!pipe_.next(c, mtu, lastPermit_.tx, raw, id, last, pr, fault))
                break;
            sendRaw(c, raw, o);
            budget = raw.size() >= budget ? 0 : budget - raw.size();
            auto it = tracks_.find(id);
            if (last && it != tracks_.end())
            {
                it->second.channel = c;
                if (it->second.ack)
                {
                    it->second.state = Delivery::AwaitingAck;
                    it->second.sentMs = now;
                    o.deliveries.push_back({id, pr, Delivery::AwaitingAck, c, it->second.retry});
                }
                else
                    tracks_.erase(it);
            }
        }
    }
    if (fault && !cipherFault_)
        o.records.push_back("encryption fault: plaintext transmission on wireless channels inhibited (SRS-COM-SEC-004)");
    cipherFault_ = cipherFault_ || fault;
}

// ---------------------------------------------------------------- LOC_T3_TRIGGER (SRS-COM-SAF-003 / 004 / 005)
void CssCore::trigger(const Inputs &in, Outputs &o)
{
    const uint64_t now = in.nowMs;
    const bool t3 = stage_ == Stage::T3;
    TriggerOut &t = o.trigger;
    t.snapshot = avail_;
    t.sinceContactS = clockMs_ / 1000.0;
    if (t3 && !t3Active_)
    {
        t3Active_ = true;
        ++triggerId_;
        t3EnteredMs_ = now;
        lastTriggerMs_ = 0;
        event(o, 2, "safety", "LOC_T3_TRIGGER", "LOC_T3_TRIGGER sent to SES as a request (SES decides the override)");
    }
    if (!t3 && t3Active_)
    {
        t3Active_ = false;
        t.publish = true;
        t.active = false;
        t.id = triggerId_;
        sesUnresponsive_ = false;
        return;
    }
    if (!t3Active_)
        return;
    t.id = triggerId_;
    t.active = true;
    if (!lastTriggerMs_ || now - lastTriggerMs_ >= 1000) // re-asserted at 1 Hz while active
    {
        t.publish = true;
        lastTriggerMs_ = now ? now : 1;
    }
    if (!t3Acked_ && now - t3EnteredMs_ >= ms(cfg_.tSesResponseS))
    {
        if (!sesUnresponsive_ || now - lastUnresponsiveMs_ >= ms(cfg_.tSesResponseS * 6))
        {
            event(o, 2, "safety", "SES_UNRESPONSIVE", "LOC_T3_TRIGGER not acknowledged by SES within T_SES_RESPONSE; reported to TMS and PCS");
            lastUnresponsiveMs_ = now;
        }
        sesUnresponsive_ = true;
    }
    else if (t3Acked_)
        sesUnresponsive_ = false;
}

// ---------------------------------------------------------------- minimum survivable communication set (SRS-COM-FDIR-009)
bool CssCore::mscs(const Inputs &in) const
{
    if (in.nowMs - startMs_ < static_cast<uint64_t>(cfg_.startupGraceMs))
        return true;
    auto ok = [&](Chan c) { return usable(avail_[static_cast<size_t>(c)]); };
    if (surfaced_)
        return ok(Chan::Satcom) || ok(Chan::RfMesh) || ok(Chan::Cellular4g) || ok(Chan::Wifi);
    return ok(Chan::Acoustic1) || ok(Chan::Acoustic2);
}

void CssCore::finish(const Inputs &in, Outputs &o, bool ctxFault)
{
    const uint64_t now = in.nowMs;
    SupervisionOut &s = o.supervision;
    s.stage = stage_;
    s.cause = cause_;
    s.mode = mode_;
    s.sinceContactS = clockMs_ / 1000.0;
    s.stageElapsedS = now >= stageEnterMs_ ? static_cast<double>(now - stageEnterMs_) / 1000.0 : 0.0;
    s.commExpected = in.mission.commExpected;
    s.t3TriggerSent = t3Active_;
    s.t3Acknowledged = t3Active_ && t3Acked_;
    s.reestablished = reestablishedFlag_;

    if (!latched_)
    {
        o.active.channels.clear();
        if (active_ >= 0)
            o.active.channels.push_back(static_cast<Chan>(active_));
        o.active.selectedBySes = false;
    }
    o.active.packetSizeLimit = active_ >= 0 ? static_cast<uint32_t>(cfg_.mtu[static_cast<size_t>(active_)]) : 0;
    o.activeChanged = o.activeChanged || o.active.channels != lastActive_.channels || o.active.selectedBySes != lastActive_.selectedBySes;
    lastActive_ = o.active;

    o.pipeline.depth = pipe_.depth();
    o.pipeline.bytes = pipe_.bytes();
    o.pipeline.evictions = pipe_.evictions();
    o.pipeline.discardedRx = pipe_.discardedRx();
    o.pipeline.rejectedTx = pipe_.rejectedTx();

    o.latch = latch_;

    // SAF-018: confirmation of the override (latched state, active emergency channels, transmission status)
    if (latched_)
    {
        const bool any = !o.active.channels.empty();
        const std::string posture = any ? "ALL_CHANNELS_P0" : seq_ == Seq::Done ? "NO_CHANNEL_AVAILABLE" : "ACTIVATING";
        if (any && !responseMs_)
            responseMs_ = std::max<uint64_t>(1, now - assertMs_);
        if (posture != lastPosture_ || now - lastConfirmMs_ >= 1000)
        {
            std::string dev;
            if (!any && seq_ == Seq::Done)
                dev = "NO_CHANNEL_AVAILABLE after " + std::to_string(attempts_) + " attempt(s)";
            o.confirm = {true, latch_.assertionId, true, any, posture, static_cast<uint32_t>(responseMs_), dev};
            lastPosture_ = posture;
            lastConfirmMs_ = now;
        }
    }
    else
        responseMs_ = 0;

    // health
    HealthOut &h = o.health;
    h.timingConfigValid = timingValid_;
    h.mscs = mscs(in);
    if (!timingValid_)
        h.faultCodes.push_back("TIMING_CONFIG_INVALID");
    if (sesLinkFault_)
        h.faultCodes.push_back("SES_LINK_FAULT");
    if (sesUnresponsive_)
        h.faultCodes.push_back("SES_UNRESPONSIVE");
    if (cipherFault_)
        h.faultCodes.push_back("CIPHER_FAULT");
    if (ctxFault)
        h.faultCodes.push_back("MISSION_CONTEXT_STALE");
    if (stage_ == Stage::T2 && !in.recovery.present)
        h.faultCodes.push_back("RECOVERY_STATUS_ABSENT"); // treated as loiter not complete
    if (latched_ && o.active.channels.empty() && seq_ == Seq::Done)
        h.faultCodes.push_back("NO_CHANNEL_AVAILABLE");
    if (!h.mscs)
        h.faultCodes.push_back("MSCS_LOST");
    h.faults = static_cast<uint16_t>(h.faultCodes.size());
    h.state = (cipherFault_ || (latched_ && o.active.channels.empty() && seq_ == Seq::Done)) ? 2 : (stage_ != Stage::Nominal || h.faults) ? 1 : 0;
    char text[96];
    std::snprintf(text, sizeof text, "%s %s%s ch=%s", toName(stage_), toName(mode_), latched_ ? " OVERRIDE" : "",
                  active_ >= 0 ? toName(static_cast<Chan>(active_)) : "none");
    h.summary = text;
}

Outputs CssCore::step(const Inputs &in)
{
    Outputs o;
    if (!started_)
    {
        started_ = true;
        startMs_ = lastMs_ = in.nowMs;
        cycleStartUs_ = in.nowUs;
        nextHbMs_ = in.nowMs;
        stageEnterMs_ = in.nowMs;
        if (latched_) // restored latch: emergency mode from the first step
        {
            o.latchChanged = false;
            assertMs_ = in.nowMs;
            latchedStarted_ = true;
        }
    }
    const uint64_t dt = in.nowMs >= lastMs_ ? in.nowMs - lastMs_ : 0; // monotonic, immune to UTC steps (SRS-COM-FDIR-002)
    lastMs_ = in.nowMs;
    stageChangedThisStep_ = false;
    if (in.nav.present && in.nav.positionValid)
        lastNav_ = in.nav;
    surfaced_ = in.recovery.present && in.recovery.surfaced;
    if (holdRecovery_ && in.recovery.present && in.recovery.recoveryComplete)
        holdRecovery_ = false;

    if (gw_)
        gw_->setTime(in.nowMs, in.nowUs);
    assessChannels(in, o);
    applySchedule(in, o);
    processSes(in, o);
    handlePostures(in, o);
    bool ctxFault = false;
    const bool run = expectedEffective(in, ctxFault);
    mode_ = computeMode(in);
    if (!lastPermitValid_)
        computePermit(o);
    int exchanges = 0;
    bool failed = false;
    receive(in, o, exchanges);
    if (gw_)
        for (const MavlinkGateway::Timed &t : gw_->tick())
        {
            sendRaw(t.channel, t.frame, o);
            event(o, 1, "comms", "ROC_CMD_TIMEOUT", "a ROC command was not answered by the TMS in time: COMMAND_ACK FAILED sent");
        }
    deliveryTimers(in, o, failed);
    updateSupervision(in, o, dt, run, exchanges, failed);
    computePermit(o);
    manageChannels(in, o, run);
    if (active_ != prevActive_)
    {
        prevActive_ = active_;
        mavSinceMs_ = in.nowMs;
        nextMavHbMs_ = in.nowMs;
    }
    ingestRequests(in, o);
    heartbeat(in, o, run);
    transmit(in, o);
    trigger(in, o);
    acousticSchedule(in, o);
    finish(in, o, ctxFault);
    return o;
}

} // namespace css
