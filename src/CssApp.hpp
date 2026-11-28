#pragma once
// css - XL300 Communication Subsystem (owner comms, UMS-SAD-003). Tier A replicated: css_a / css_b / css_c, roles from the local node agent.
// Every replica runs the full core on the same inputs (hot standby: the LoC clock, the latched override and the emergency sequence are on
// every node); only the ACTIVE one writes (GatedWriter), so a node failover keeps the override and the supervision state.
// Cycle (control_period_ms, 100): drain every reader on the cycle thread (nothing is done in DDS callbacks), run ONE CssCore::step,
// publish what is due, hand the transmissions to the channel drivers.
// Lifecycle state machine: Starting --cycle running--> Running --SIGTERM--> Stopping
#include "core/CssCore.hpp"
#include "io/ConfigLoad.hpp"
#include "io/Mapping.hpp"
#include "io/MavlinkLinks.hpp"
#include "io/SimChannels.hpp"
#include "xl300/Banner.hpp"
#include "xl300/Dds.hpp"
#include "xl300/Heartbeat.hpp"
#include "xl300/Role.hpp"
#include "xl300/StateMachine.hpp"

#include <array>
#include <map>

namespace css {

enum class AdaptorState { Starting, Running, Stopping };
const char *toName(AdaptorState s);

class CssApp
{
  public:
    explicit CssApp(AppConfig config);
    ~CssApp();
    void run(); // until SIGTERM

  private:
    using DataReader = eprosima::fastdds::dds::DataReader;
    template <class P> using Writer = xl300::common::GatedWriter<P>;

    AppConfig config_;
    xl300::common::StateMachine<AdaptorState> machine_;
    xl300::common::DdsContext dds_;
    xl300::common::RoleMonitor role_;
    xl300::common::HeartbeatPublisher heartbeat_;
    Writer<::xl300::comms::CommSupervisionStatePubSubType> supervisionWriter_;
    Writer<::xl300::comms::TrafficPermitPubSubType> permitWriter_;
    Writer<::xl300::comms::ChannelStatePubSubType> channelWriter_;
    Writer<::xl300::comms::ActiveChannelSelectionPubSubType> activeWriter_;
    Writer<::xl300::comms::MessageDeliveryPubSubType> deliveryWriter_;
    Writer<::xl300::comms::UplinkMessagePubSubType> uplinkWriter_;
    Writer<::xl300::comms::PipelineStatusPubSubType> pipelineWriter_;
    Writer<::xl300::comms::LocTriggerRequestPubSubType> triggerWriter_;
    Writer<::xl300::comms::AcousticTxFramePubSubType> acousticTxWriter_;
    Writer<::xl300::comms::AcousticSchedulePubSubType> scheduleWriter_;
    Writer<::xl300::comms::ChannelPowerRequestPubSubType> powerWriter_;
    Writer<::xl300::EventPubSubType> eventWriter_;
    Writer<::xl300::SesConfirmationPubSubType> confirmWriter_;
    Writer<::xl300::comms::TbssRequestPubSubType> tbssWriter_; // ROC TBSS commands to the PCS (CR-DDS-42)
    DataReader *mission_, *recovery_, *sesOverride_, *sesState_, *navState_, *request_, *schedule_, *posture_, *modemRx_, *usblHealth_;
    DataReader *pcsStatus_, *tbssState_, *pumpState_, *valveState_, *tankState_, *tbssEvent_; // ROC TBSS path (CR-DDS-42)

    CssCore core_;
    SimChannels sim_;
    std::unique_ptr<MavlinkLinks> links_; // real UDP links of the MAVLink channels (drivers.mavlink.enabled)
    Inputs inputs_;
    struct AcousticLink
    {
        bool seen = false;
        uint64_t tick = 0;
        ::xl300::HealthState health = ::xl300::HealthState::HEALTH_STATE_OFFLINE;
        float integrity = 0.6f, rssi = -100.0f;
        uint64_t frameTick = 0;
    } acoustic_;
    // what was published last, for the 1 Hz / on-change rules
    uint64_t lastSupervisionMs_ = 0, lastChannelsMs_ = 0, lastPipelineMs_ = 0, lastScheduleMs_ = 0;
    SupervisionOut lastSupervision_;
    bool haveSupervision_ = false;
    std::array<Avail, kChanCount> lastAvail_{};
    uint32_t eventCounter_ = 0, commandCounter_ = 0;

    void drainInputs(uint64_t tick);
    void publishCycle(const Outputs &o, uint64_t tick);
    void reportHealth(const Outputs &o);
    void acousticMetrics(uint64_t tick);
    void shutdown();
    void logLinkChanges();
    void logMedia() const;
    bool debug_ = false; // log_level debug: every item received from the TMS and the ROC and every item sent, one line each
    std::string lastMissionSig_;
    void logDebugOutputs(const Outputs &o);
};

} // namespace css
