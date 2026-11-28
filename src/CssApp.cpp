#include "CssApp.hpp"

#include "core/MavlinkGateway.hpp"
#include "io/LatchStore.hpp"
#include "xl300/Clock.hpp"
#include "xl300/Log.hpp"
#include "xl300/Shutdown.hpp"

#include <chrono>
#include <stdexcept>
#include <cstdio>
#include <thread>

#ifndef CSS_VERSION
#define CSS_VERSION "0.0.0"
#endif
#ifndef XL300_BUILD_HASH
#define XL300_BUILD_HASH "dev"
#endif

namespace css {

namespace t = xl300::v3::topics;
namespace xx = ::xl300;

namespace {
const char *segmentText(int s)
{
    static const char *n[] = {"NONE", "OM_1 harbour", "OM_2 surface transit", "OM_3 submerged transit", "OM_4 endurance", "OM_5 passive sonar", "OM_6 SAS / MA-SSS", "OM_7 sprint",
                              "OM_8 station keeping", "OM_9 pop-up", "OM_10 recovery", "OM_11 collision avoidance", "OM_12 emergency safe state", "OM_13 standby"};
    return s >= 0 && s <= 13 ? n[s] : "?";
}
// printable text of a payload for the log, cut to max characters; "(N bytes)" when it is not text
std::string textOf(const css::Bytes &b, size_t max = 220)
{
    if (b.empty())
        return "";
    for (uint8_t c : b)
        if (c < 0x20 || c > 0x7E)
            return "(" + std::to_string(b.size()) + " bytes)";
    std::string t(b.begin(), b.end());
    return t.size() > max ? t.substr(0, max) + "..." : t;
}
} // namespace

const char *toName(AdaptorState s)
{
    switch (s)
    {
    case AdaptorState::Starting: return "Starting";
    case AdaptorState::Running: return "Running";
    case AdaptorState::Stopping: return "Stopping";
    }
    return "?";
}

namespace {

template <class T, class F> void drain(eprosima::fastdds::dds::DataReader *reader, F fn)
{
    eprosima::fastdds::dds::SampleInfo info;
    for (;;)
    {
        T sample; // fresh sample per take
        if (reader->take_next_sample(&sample, &info) != eprosima::fastdds::dds::RETCODE_OK)
            break;
        if (info.valid_data)
            fn(sample);
    }
}

bool sameSupervision(const SupervisionOut &a, const SupervisionOut &b)
{
    return a.stage == b.stage && a.cause == b.cause && a.mode == b.mode && a.commExpected == b.commExpected && a.t3TriggerSent == b.t3TriggerSent &&
           a.t3Acknowledged == b.t3Acknowledged && a.reestablished == b.reestablished;
}

} // namespace

CssApp::CssApp(AppConfig config)
    : config_(std::move(config)), machine_("CSS", AdaptorState::Starting, toName), dds_(config_.core.node),
      role_(dds_, xl300::common::roleSourceFromString(config_.core.roleSource), config_.core.nodeAgent),
      heartbeat_(dds_, t::kCommsHealth, {config_.core.node, "css", CSS_VERSION, XL300_BUILD_HASH, config_.core.configVersion, xx::Party::PARTY_COMMS}, &role_),
      supervisionWriter_(dds_, t::kCommsSupervisionState, config_.core.node, &role_), permitWriter_(dds_, t::kCommsTrafficPermit, config_.core.node, &role_),
      channelWriter_(dds_, t::kCommsChannelState, config_.core.node, &role_), activeWriter_(dds_, t::kCommsActiveChannels, config_.core.node, &role_),
      deliveryWriter_(dds_, t::kCommsMessageDelivery, config_.core.node, &role_), uplinkWriter_(dds_, t::kCommsUplink, config_.core.node, &role_),
      pipelineWriter_(dds_, t::kCommsPipelineStatus, config_.core.node, &role_), triggerWriter_(dds_, t::kCommsLocTrigger, config_.core.node, &role_),
      acousticTxWriter_(dds_, t::kCommsAcousticTx, config_.core.node, &role_), scheduleWriter_(dds_, t::kCommsAcousticSchedule, config_.core.node, &role_),
      powerWriter_(dds_, t::kCommsPowerRequest, config_.core.node, &role_), eventWriter_(dds_, t::kCommsEvent, config_.core.node, &role_),
      confirmWriter_(dds_, t::kCommsSesConfirmation, config_.core.node, &role_), tbssWriter_(dds_, t::kCommsTbssRequest, config_.core.node, &role_),
      mission_(dds_.reader<xx::tms::MissionContextPubSubType>(t::kTmsMissionContext)),
      recovery_(dds_.reader<xx::pcs::RecoveryStatusPubSubType>(t::kPcsRecoveryStatus)),
      sesOverride_(dds_.reader<xx::ses::SesOverridePubSubType>(t::kSesOverride)), sesState_(dds_.reader<xx::ses::SesStatePubSubType>(t::kSesState)),
      navState_(dds_.reader<xx::nss::NavStatePubSubType>(t::kNssState)),
      request_(dds_.reader<xx::tms::CommsRequestPubSubType>(t::kTmsCommsRequest)),
      schedule_(dds_.reader<xx::tms::CommsSchedulePubSubType>(t::kTmsCommsSchedule)),
      posture_(dds_.reader<xx::pcs::CommsPostureCommandPubSubType>(t::kPcsCommsCommand)),
      modemRx_(dds_.reader<xx::usbl::AcousticModemFramePubSubType>(t::kUsblModemRx)), usblHealth_(dds_.reader<xx::HeartbeatPubSubType>(t::kUsblHealth)),
      pcsStatus_(dds_.reader<xx::CommandStatusPubSubType>(t::kPcsCommandStatus)), tbssState_(dds_.reader<xx::tbss::TbssStatePubSubType>(t::kTbssState)),
      pumpState_(dds_.reader<xx::tbss::PumpStatePubSubType>(t::kTbssPumpState)), valveState_(dds_.reader<xx::tbss::ValveStatePubSubType>(t::kTbssValveState)),
      tankState_(dds_.reader<xx::tbss::TankStatePubSubType>(t::kTbssTankState)), tbssEvent_(dds_.reader<xx::EventPubSubType>(t::kTbssEvent)),
      core_(config_.core), sim_(config_.core, config_.drivers)
{
    // the override latch is restored from the non-volatile store (SRS-COM-SAF-012)
    LatchRecord latch;
    if (loadLatch(config_.core.latchFile, latch) && latch.asserted)
    {
        core_.restoreLatch(latch);
        xl300::common::log::warn("CSS", "override latch %u restored from %s: Emergency mode from the first cycle", latch.assertionId,
                                 config_.core.latchFile.c_str());
    }
    lastAvail_.fill(Avail::Unknown);
    if (anyMavlinkLink(config_.core, config_.drivers))
    {
        links_ = std::make_unique<MavlinkLinks>(config_.core, config_.drivers);
        const int bound = links_->open(xl300::common::steadyNowMs());
        xl300::common::log::info("CSS", "MAVLink ROC links open: %d bound (authentication %s)", bound, config_.core.mav.authentication.c_str());
        logLinkChanges();
    }
    debug_ = config_.core.logLevel == "debug";
    if (debug_)
        xl300::common::log::info("CSS", "log_level debug: every item received from the TMS and the ROC and every item sent is logged, one line each (RX / TX)");
    logMedia();
}

CssApp::~CssApp() { shutdown(); }

// One line per communication channel, at start: its driver (channelBackend), and for a real UDP link the platform and ROC ip:port and whether it is opened.
// A simulated channel shows whether its ROC answers and acknowledges.
void CssApp::logMedia() const
{
    xl300::common::log::info("CSS", "communication media:");
    for (int i = 0; i < static_cast<int>(Chan::EmergencyBeacon); ++i)
    {
        const Chan c = static_cast<Chan>(i);
        const std::string backend = channelBackend(config_.core, config_.drivers, c);
        std::string line = std::string("  ") + toName(c) + ": ";
        if (!channelEnabled(config_.drivers, c))
            line += "disabled (media." + std::string(toName(c)) + ".enabled false): no driver, no link, not in a policy";
        else if (backend == "mavlink")
        {
            const DriverConfig::UdpLink &u = config_.drivers.mavlinkLinks.at(c);
            const std::string platform = u.platformIp + ":" + std::to_string(u.platformPort);
            const std::string roc = u.rocIp == "auto" ? "ROC learned from its first frame" : "ROC " + u.rocIp + ":" + std::to_string(u.rocPort);
            line += "MAVLink over UDP, ";
            if (!u.enabled)
                line += "disabled, platform " + platform + ", " + roc;
            else if (links_ && links_->state(c) == MavlinkLinks::State::Bound)
                line += "opened, platform " + platform + ", " + roc;
            else
                line += "NOT opened, platform " + platform + ", " + roc + " (" + (links_ ? links_->detail(c) : std::string("not started")) + ")";
        }
        else if (backend == "sim")
        {
            line += isAcoustic(c) ? "simulated acoustic loopback" : config_.core.link[static_cast<size_t>(i)] == Link::Mavlink ? "simulated MAVLink ROC" : "simulated";
            line += std::string(", ROC answers ") + (channelRocAnswers(config_.drivers, c) ? "yes" : "no") + ", acks " + (channelRocAck(config_.drivers, c) ? "yes" : "no");
        }
        else if (backend == "usbl")
            line += "acoustic modem via xl300/usbl/* (acoustic_adaptor)";
        else
            line += "not driven (backend none)";
        xl300::common::log::info("CSS", "%s", line.c_str());
    }
}

void CssApp::logLinkChanges()
{
    if (!links_)
        return;
    for (const std::string &line : links_->takeChanges())
        if (line.find("not available") != std::string::npos)
            xl300::common::log::error("CSS", "%s", line.c_str());
        else
            xl300::common::log::info("CSS", "%s", line.c_str());
}

void CssApp::shutdown()
{
    role_.stop();
    heartbeat_.stop();
}

void CssApp::drainInputs(uint64_t tick)
{
    drain<xx::tms::MissionContext>(mission_, [&](const auto &s) {
        applyMission(s, tick, inputs_);
        // a change of the mission context is always logged (info): the mode of css follows the segment. It arrives at 1 Hz, so only a change is written.
        const MissionIn &m = inputs_.mission;
        const std::string sig = std::to_string(m.segment) + "|" + std::to_string(m.commExpected) + "|" + std::to_string(static_cast<int>(m.discretion));
        if (sig != lastMissionSig_)
        {
            lastMissionSig_ = sig;
            xl300::common::log::info("CSS", "RX tms/mission_context: segment %s, comm_expected %s, discretion %s (the mode of css follows the segment)", segmentText(m.segment), m.commExpected ? "yes" : "no",
                                     m.discretion == Discretion::Covert ? "COVERT" : m.discretion == Discretion::Reduced ? "REDUCED" : "OPEN");
        }
    });
    drain<xx::pcs::RecoveryStatus>(recovery_, [&](const auto &s) { applyRecovery(s, inputs_); });
    drain<xx::ses::SesOverride>(sesOverride_, [&](const auto &s) { applySesOverride(s, tick, inputs_); });
    drain<xx::ses::SesState>(sesState_, [&](const auto &s) { applySesState(s, tick, inputs_); });
    drain<xx::nss::NavState>(navState_, [&](const auto &s) { applyNav(s, tick, inputs_); });
    drain<xx::tms::CommsRequest>(request_, [&](const auto &s) {
        applyRequest(s, inputs_);
        if (debug_)
        {
            const std::vector<uint8_t> p(s.payload().begin(), s.payload().end());
            xl300::common::log::debug("CSS", "RX tms/comms_request id=%u class=P%d ack=%s window_end=%s bytes=%zu %s", s.message_id(),
                                      static_cast<int>(s.priority()) - static_cast<int>(xx::MessagePriority::MESSAGE_PRIORITY_P0), s.acknowledged() ? "yes" : "no",
                                      s.window_end_us() ? "set" : "-", p.size(), textOf(p).c_str());
        }
    });
    drain<xx::tms::CommsSchedule>(schedule_, [&](const auto &s) {
        applySchedule(s, inputs_);
        if (debug_)
            xl300::common::log::debug("CSS", "RX tms/comms_schedule version %s: T_HB %.0f s, T_ACK %.0f s, T_LOC_1 %.0f s, T_LOC_2 %.0f s, valid %s", s.config_version().to_string().c_str(), s.t_hb_s(),
                                      s.t_ack_s(), s.t_loc_1_s(), s.t_loc_2_s(), s.valid() ? "yes" : "no");
    });
    drain<xx::pcs::CommsPostureCommand>(posture_, [&](const auto &s) { applyPosture(s, inputs_); });
    // ROC TBSS path (CR-DDS-42): the PCS answers to the requests of css, the TBSS state, pumps, valves, tanks and events for the ROC
    drain<xx::CommandStatus>(pcsStatus_, [&](const auto &s) {
        if (applyTbssAnswer(s, inputs_) && debug_)
            xl300::common::log::debug("CSS", "RX pcs/command_status of TBSS request %u: state %d, %s", s.command_id(),
                                      static_cast<int>(s.state()) - static_cast<int>(xx::CommandState::COMMAND_STATE_RECEIVED), s.reason().to_string().c_str());
    });
    drain<xx::tbss::TbssState>(tbssState_, [&](const auto &s) { applyTbssState(s, tick, inputs_); });
    drain<xx::tbss::PumpState>(pumpState_, [&](const auto &s) { applyPumpState(s, inputs_); });
    drain<xx::tbss::ValveState>(valveState_, [&](const auto &s) { applyValveState(s, inputs_); });
    drain<xx::tbss::TankState>(tankState_, [&](const auto &s) { applyTankState(s, inputs_); });
    drain<xx::Event>(tbssEvent_, [&](const auto &s) { applyTbssEvent(s, inputs_); });
    drain<xx::usbl::AcousticModemFrame>(modemRx_, [&](const auto &s) {
        applyModemFrame(s, inputs_);
        acoustic_.integrity = s.integrity();
        acoustic_.rssi = s.rssi();
        acoustic_.frameTick = tick;
    });
    drain<xx::Heartbeat>(usblHealth_, [&](const auto &s) {
        acoustic_.seen = true;
        acoustic_.tick = tick;
        acoustic_.health = s.state();
    });
}

// The two acoustic channels share the health of the acoustic adaptor (xl300/usbl/health is one heartbeat for both units) and the
// integrity of the last received frame. A healthy adaptor with no recent frame is 'usable, link not exercised' (OPEN_POINTS OP-CSS-02).
void CssApp::acousticMetrics(uint64_t tick)
{
    if (!acoustic_.seen)
        return;
    const bool ok = acoustic_.health == xx::HealthState::HEALTH_STATE_OK || acoustic_.health == xx::HealthState::HEALTH_STATE_DEGRADED;
    const bool recentFrame = acoustic_.frameTick && tick - acoustic_.frameTick < 60000;
    float q = recentFrame ? acoustic_.integrity : 0.6f;
    if (acoustic_.health == xx::HealthState::HEALTH_STATE_DEGRADED)
        q = std::min(q, 0.35f);
    for (Chan c : {Chan::Acoustic1, Chan::Acoustic2})
    {
        if (channelBackend(config_.core, config_.drivers, c) != "usbl") // sim: SimChannels::fill reports the metrics; none: no driver, the channel stays UNKNOWN
            continue;
        ChannelIn &m = inputs_.channels[static_cast<size_t>(c)];
        m.present = true;
        m.rxTick = acoustic_.tick;
        m.powered = ok;
        m.registered = ok;
        m.quality = ok ? q : 0.0f;
        m.rssi = recentFrame ? acoustic_.rssi : 0.0f;
        m.latencyMs = 1500.0f; // acoustic propagation and modem turnaround
        m.lossPct = 0.0f;
    }
}

void CssApp::publishCycle(const Outputs &o, uint64_t tick)
{
    const uint64_t sampleUs = xl300::common::utcNowUs();
    // the safety interface first: the trigger, then the override confirmation
    if (o.trigger.publish)
    {
        auto s = toTrigger(o.trigger);
        triggerWriter_.publish(s, sampleUs);
    }
    if (o.confirm.publish)
    {
        auto s = toSesConfirmation(o.confirm, 0);
        confirmWriter_.publish(s, sampleUs);
    }
    if (o.permitChanged)
    {
        auto s = toPermit(o.permit);
        permitWriter_.publish(s, sampleUs);
    }
    if (o.activeChanged)
    {
        auto s = toActive(o.active);
        activeWriter_.publish(s, sampleUs);
    }
    if (!haveSupervision_ || !sameSupervision(o.supervision, lastSupervision_) || tick - lastSupervisionMs_ >= 1000)
    {
        auto s = toSupervision(o.supervision);
        supervisionWriter_.publish(s, sampleUs);
        lastSupervision_ = o.supervision;
        lastSupervisionMs_ = tick;
        haveSupervision_ = true;
    }
    const bool channelsDue = tick - lastChannelsMs_ >= 1000;
    for (int i = 0; i < static_cast<int>(Chan::EmergencyBeacon); ++i) // the beacon belongs to the Safety Controller
        if (channelsDue || o.channels[static_cast<size_t>(i)].availability != lastAvail_[static_cast<size_t>(i)])
        {
            auto s = toChannelState(o.channels[static_cast<size_t>(i)]);
            channelWriter_.publish(s, sampleUs);
            lastAvail_[static_cast<size_t>(i)] = o.channels[static_cast<size_t>(i)].availability;
        }
    if (channelsDue)
        lastChannelsMs_ = tick;
    if (tick - lastPipelineMs_ >= 1000)
    {
        auto s = toPipeline(o.pipeline);
        pipelineWriter_.publish(s, sampleUs);
        lastPipelineMs_ = tick;
    }
    if (o.scheduleChanged || tick - lastScheduleMs_ >= 1000)
    {
        for (const ScheduleOut &sc : o.schedules)
        {
            auto s = toAcousticSchedule(sc);
            scheduleWriter_.publish(s, sampleUs);
        }
        lastScheduleMs_ = tick;
    }
    for (const DeliveryOut &d : o.deliveries)
    {
        auto s = toDelivery(d);
        deliveryWriter_.publish(s, sampleUs);
    }
    for (const UplinkOut &u : o.uplink)
    {
        auto s = toUplink(u);
        uplinkWriter_.publish(s, sampleUs);
    }
    for (const TbssRequestOut &r : o.tbssRequests)
    {
        auto s = toTbssRequest(r);
        tbssWriter_.publish(s, sampleUs);
    }
    for (const PowerReqOut &p : o.powerRequests)
    {
        auto s = toPowerRequest(p, ++commandCounter_);
        powerWriter_.publish(s, sampleUs);
    }
    for (const TxOut &x : o.tx)
        if (x.unit > 0 && channelBackend(config_.core, config_.drivers, x.channel) == "usbl") // only a channel on the acoustic adaptor
        {
            auto s = toAcousticTx(x, config_.core.acousticAddress, ++commandCounter_);
            acousticTxWriter_.publish(s, sampleUs);
        }
    for (const EventOut &e : o.events)
    {
        auto s = toEvent(e, ++eventCounter_);
        eventWriter_.publish(s, sampleUs);
    }
    for (const std::string &r : o.records)
        xl300::common::log::info("CSS", "%s", r.c_str());
}

void CssApp::logDebugOutputs(const Outputs &o)
{
    static std::string lastSup;
    const std::string sup = std::string(toName(o.supervision.stage)) + "|" + toName(o.supervision.mode) + "|" + toName(o.supervision.cause);
    if (sup != lastSup)
    {
        lastSup = sup;
        xl300::common::log::debug("CSS", "TX comms/supervision_state: stage %s, mode %s, cause %s, %.1f s since contact", toName(o.supervision.stage), toName(o.supervision.mode),
                                  toName(o.supervision.cause), o.supervision.sinceContactS);
    }
    if (o.activeChanged)
    {
        std::string ch;
        for (Chan c : o.active.channels)
            ch += std::string(ch.empty() ? "" : " + ") + toName(c);
        xl300::common::log::debug("CSS", "TX comms/active_channels: %s%s, packet size limit %u", ch.empty() ? "none" : ch.c_str(), o.active.selectedBySes ? " (selected by the SES)" : "", o.active.packetSizeLimit);
    }
    if (o.permitChanged)
    {
        std::string tx, rx;
        for (int i = 0; i < kPrioCount; ++i)
        {
            tx += o.permit.tx[static_cast<size_t>(i)] ? "P" + std::to_string(i) + " " : "";
            rx += o.permit.rx[static_cast<size_t>(i)] ? "P" + std::to_string(i) + " " : "";
        }
        xl300::common::log::debug("CSS", "TX comms/traffic_permit (%s): transmit {%s} receive {%s}", o.permit.writer.c_str(), tx.c_str(), rx.c_str());
    }
    for (const UplinkOut &u : o.uplink)
        xl300::common::log::debug("CSS", "TX comms/uplink to the TMS: id=%u class=P%d channel=%s authenticated=%s bytes=%zu %s", u.messageId, static_cast<int>(u.priority), toName(u.channel),
                                  u.authenticated ? "yes" : "no", u.payload.size(), textOf(u.payload).c_str());
    for (const TbssRequestOut &r : o.tbssRequests)
        xl300::common::log::debug("CSS", "TX comms/tbss_request to the PCS: id=%u %s section %d class=P%d channel=%s authenticated=%s", r.commandId, tbssCommandName(r.kind), r.section,
                                  static_cast<int>(r.priority), toName(r.channel), r.authenticated ? "yes" : "no");
    for (const DeliveryOut &d : o.deliveries)
        xl300::common::log::debug("CSS", "TX comms/message_delivery: id=%u class=P%d %s on %s, retry %d", d.messageId, static_cast<int>(d.priority), toName(d.state), toName(d.channel), d.retry);
    for (const PowerReqOut &p : o.powerRequests)
        xl300::common::log::debug("CSS", "TX comms/power_request: %s %s (%s)", toName(p.channel), p.on ? "ON" : "OFF", p.reason.c_str());
    for (const EventOut &e : o.events)
        xl300::common::log::debug("CSS", "TX comms/event: severity %d %s %s: %s", e.severity, e.category.c_str(), e.code.c_str(), e.text.c_str());
    for (const TxOut &x : o.tx)
    {
        if (links_ && links_->handles(x.channel))
            xl300::common::log::debug("CSS", "TX roc %s: %s", toName(x.channel), MavlinkGateway::describe(x.bytes).c_str());
        else
            xl300::common::log::debug("CSS", "TX %s: unified packet, %zu bytes%s", toName(x.channel), x.bytes.size(), x.unit ? " (acoustic frame)" : "");
    }
}

void CssApp::reportHealth(const Outputs &o)
{
    xl300::common::HealthReport h;
    h.state = o.health.state == 2 ? xx::HealthState::HEALTH_STATE_FAULT
              : o.health.state == 1 ? xx::HealthState::HEALTH_STATE_DEGRADED
                                    : xx::HealthState::HEALTH_STATE_OK;
    const int linkFaults = links_ ? links_->failedLinks() : 0; // an enabled MAVLink link that is not bound
    if (linkFaults && h.state == xx::HealthState::HEALTH_STATE_OK)
        h.state = xx::HealthState::HEALTH_STATE_DEGRADED;
    h.activeFaults = static_cast<uint16_t>(o.health.faults + linkFaults);
    h.summary = o.health.summary + (linkFaults ? " LINK-DOWN" : "") + (role_.isActive() ? "" : " [standby]");
    heartbeat_.report(h);
}

void CssApp::run()
{
    heartbeat_.start();
    machine_.transitionTo(AdaptorState::Running, config_.core.node.c_str());
    const auto period = std::chrono::milliseconds(config_.core.controlPeriodMs);
    auto next = std::chrono::steady_clock::now();
    while (!xl300::common::shutdownRequested())
    {
        const uint64_t tick = xl300::common::steadyNowMs();
        sim_.poll(tick);
        drainInputs(tick);
        sim_.fill(inputs_, tick);
        if (links_)
        {
            links_->poll(tick, inputs_);
            logLinkChanges();
        }
        acousticMetrics(tick);
        for (RxPacket &p : sim_.takeReplies())
            inputs_.rx.push_back(std::move(p));
        if (debug_)
        {
            for (const RxPacket &p : inputs_.rx)
            {
                if (links_ && links_->handles(p.channel))
                    xl300::common::log::debug("CSS", "RX roc %s: %s", toName(p.channel), MavlinkGateway::describe(p.bytes).c_str());
                else
                    xl300::common::log::debug("CSS", "RX %s: unified packet, %zu bytes", toName(p.channel), p.bytes.size());
            }
        }
        inputs_.nowMs = tick;
        inputs_.nowUs = xl300::common::utcNowUs();
        const Outputs out = core_.step(inputs_);
        inputs_.requests.clear();
        inputs_.postures.clear();
        inputs_.rx.clear();
        inputs_.rejectedIssuers.clear();
        inputs_.tbssAnswers.clear();
        inputs_.tbssEvents.clear();
        if (out.latchChanged && !saveLatch(config_.core.latchFile, out.latch))
            xl300::common::log::error("CSS", "override latch not stored in %s (SRS-COM-SAF-012)", config_.core.latchFile.c_str());
        if (debug_)
            logDebugOutputs(out);
        publishCycle(out, tick);
        for (const PowerReqOut &p : out.powerRequests)
            sim_.applyPower(p, tick); // the simulated PDU follows the request after a delay
        for (const TxOut &x : out.tx)
        {
            if (links_ && links_->handles(x.channel))
            {
                if (role_.isActive()) // only the ACTIVE replica talks to the ROC
                    links_->send(x.channel, x.bytes, tick);
            }
            else
                sim_.onTransmit(x, tick);
        }
        reportHealth(out);
        next += period;
        std::this_thread::sleep_until(next);
    }
    machine_.transitionTo(AdaptorState::Stopping, "SIGTERM");
    shutdown();
}

} // namespace css
