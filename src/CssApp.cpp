#include "CssApp.hpp"

#include "io/LatchStore.hpp"
#include "xl300/Clock.hpp"
#include "xl300/Log.hpp"
#include "xl300/Shutdown.hpp"

#include <chrono>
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
      confirmWriter_(dds_, t::kCommsSesConfirmation, config_.core.node, &role_),
      mission_(dds_.reader<xx::tms::MissionContextPubSubType>(t::kTmsMissionContext)),
      recovery_(dds_.reader<xx::pcs::RecoveryStatusPubSubType>(t::kPcsRecoveryStatus)),
      sesOverride_(dds_.reader<xx::ses::SesOverridePubSubType>(t::kSesOverride)), sesState_(dds_.reader<xx::ses::SesStatePubSubType>(t::kSesState)),
      navState_(dds_.reader<xx::nss::NavStatePubSubType>(t::kNssState)),
      request_(dds_.reader<xx::tms::CommsRequestPubSubType>(t::kTmsCommsRequest)),
      schedule_(dds_.reader<xx::tms::CommsSchedulePubSubType>(t::kTmsCommsSchedule)),
      posture_(dds_.reader<xx::pcs::CommsPostureCommandPubSubType>(t::kPcsCommsCommand)),
      modemRx_(dds_.reader<xx::usbl::AcousticModemFramePubSubType>(t::kUsblModemRx)), usblHealth_(dds_.reader<xx::HeartbeatPubSubType>(t::kUsblHealth)),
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
}

CssApp::~CssApp() { shutdown(); }

void CssApp::shutdown()
{
    role_.stop();
    heartbeat_.stop();
}

void CssApp::drainInputs(uint64_t tick)
{
    drain<xx::tms::MissionContext>(mission_, [&](const auto &s) { applyMission(s, tick, inputs_); });
    drain<xx::pcs::RecoveryStatus>(recovery_, [&](const auto &s) { applyRecovery(s, inputs_); });
    drain<xx::ses::SesOverride>(sesOverride_, [&](const auto &s) { applySesOverride(s, tick, inputs_); });
    drain<xx::ses::SesState>(sesState_, [&](const auto &s) { applySesState(s, tick, inputs_); });
    drain<xx::nss::NavState>(navState_, [&](const auto &s) { applyNav(s, tick, inputs_); });
    drain<xx::tms::CommsRequest>(request_, [&](const auto &s) { applyRequest(s, inputs_); });
    drain<xx::tms::CommsSchedule>(schedule_, [&](const auto &s) { applySchedule(s, inputs_); });
    drain<xx::pcs::CommsPostureCommand>(posture_, [&](const auto &s) { applyPosture(s, inputs_); });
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
    if (sim_.simulated(Chan::Acoustic1) || !acoustic_.seen)
        return;
    const bool ok = acoustic_.health == xx::HealthState::HEALTH_STATE_OK || acoustic_.health == xx::HealthState::HEALTH_STATE_DEGRADED;
    const bool recentFrame = acoustic_.frameTick && tick - acoustic_.frameTick < 60000;
    float q = recentFrame ? acoustic_.integrity : 0.6f;
    if (acoustic_.health == xx::HealthState::HEALTH_STATE_DEGRADED)
        q = std::min(q, 0.35f);
    for (Chan c : {Chan::Acoustic1, Chan::Acoustic2})
    {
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
    for (const PowerReqOut &p : o.powerRequests)
    {
        auto s = toPowerRequest(p, ++commandCounter_);
        powerWriter_.publish(s, sampleUs);
    }
    for (const TxOut &x : o.tx)
        if (x.unit > 0 && !sim_.simulated(x.channel))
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

void CssApp::reportHealth(const Outputs &o)
{
    xl300::common::HealthReport h;
    h.state = o.health.state == 2 ? xx::HealthState::HEALTH_STATE_FAULT
              : o.health.state == 1 ? xx::HealthState::HEALTH_STATE_DEGRADED
                                    : xx::HealthState::HEALTH_STATE_OK;
    h.activeFaults = o.health.faults;
    h.summary = o.health.summary + (role_.isActive() ? "" : " [standby]");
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
        acousticMetrics(tick);
        for (RxPacket &p : sim_.takeReplies())
            inputs_.rx.push_back(std::move(p));
        inputs_.nowMs = tick;
        inputs_.nowUs = xl300::common::utcNowUs();
        const Outputs out = core_.step(inputs_);
        inputs_.requests.clear();
        inputs_.postures.clear();
        inputs_.rx.clear();
        inputs_.rejectedIssuers.clear();
        if (out.latchChanged && !saveLatch(config_.core.latchFile, out.latch))
            xl300::common::log::error("CSS", "override latch not stored in %s (SRS-COM-SAF-012)", config_.core.latchFile.c_str());
        publishCycle(out, tick);
        for (const PowerReqOut &p : out.powerRequests)
            sim_.applyPower(p, tick); // the simulated PDU follows the request after a delay
        for (const TxOut &x : out.tx)
            sim_.onTransmit(x, tick);
        reportHealth(out);
        next += period;
        std::this_thread::sleep_until(next);
    }
    machine_.transitionTo(AdaptorState::Stopping, "SIGTERM");
    shutdown();
}

} // namespace css
