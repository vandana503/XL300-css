#pragma once
// Contract mapping of the CSS (xl300-dds-v3 3.6.0, model/20_comms.yaml): bus samples -> core inputs, core outputs -> bus samples.
// Pure functions, no DDS entities.
#include "core/Types.hpp"
#include "xl300_commonPubSubTypes.hpp"
#include "xl300_commsPubSubTypes.hpp"
#include "xl300_nssPubSubTypes.hpp"
#include "xl300_pcsPubSubTypes.hpp"
#include "xl300_sesPubSubTypes.hpp"
#include "xl300_tbssPubSubTypes.hpp"
#include "xl300_tmsPubSubTypes.hpp"
#include "xl300_usblPubSubTypes.hpp"

namespace css {

namespace x = ::xl300;

// ---- ingest (tick = the steady tick of the reception)
void applyMission(const x::tms::MissionContext &s, uint64_t tick, Inputs &in);
void applyRecovery(const x::pcs::RecoveryStatus &s, Inputs &in);
void applySesOverride(const x::ses::SesOverride &s, uint64_t tick, Inputs &in);
void applySesState(const x::ses::SesState &s, uint64_t tick, Inputs &in);
void applyNav(const x::nss::NavState &s, uint64_t tick, Inputs &in);
void applyRequest(const x::tms::CommsRequest &s, Inputs &in);          // only the TMS may submit (SRS-COM-FUN-001)
void applySchedule(const x::tms::CommsSchedule &s, Inputs &in);
void applyPosture(const x::pcs::CommsPostureCommand &s, Inputs &in);   // pop-up window from the PC execution path
void applyModemFrame(const x::usbl::AcousticModemFrame &s, Inputs &in); // received acoustic frame -> RxPacket of ACOUSTIC_n
bool fromSesNode(const std::string &source);                            // authenticated writer of the safety partition
// ROC TBSS path (CR-DDS-42): the PCS answer to a request of xl300/comms/tbss_request (false: a status of another command), the TBSS state and events
bool applyTbssAnswer(const x::CommandStatus &s, Inputs &in);
void applyTbssState(const x::tbss::TbssState &s, uint64_t tick, Inputs &in);
void applyPumpState(const x::tbss::PumpState &s, Inputs &in);
void applyValveState(const x::tbss::ValveState &s, Inputs &in);
void applyTankState(const x::tbss::TankState &s, Inputs &in);
void applyTbssEvent(const x::Event &s, Inputs &in);

// ---- publish
x::comms::CommSupervisionState toSupervision(const SupervisionOut &s);
x::comms::TrafficPermit toPermit(const PermitOut &p);
x::comms::ChannelState toChannelState(const ChannelOut &c);
x::comms::ActiveChannelSelection toActive(const ActiveOut &a);
x::comms::MessageDelivery toDelivery(const DeliveryOut &d);
x::comms::UplinkMessage toUplink(const UplinkOut &u);
x::comms::TbssRequest toTbssRequest(const TbssRequestOut &r);
x::comms::PipelineStatus toPipeline(const PipelineOut &p);
x::comms::LocTriggerRequest toTrigger(const TriggerOut &t);
x::comms::AcousticTxFrame toAcousticTx(const TxOut &t, uint16_t destination, uint32_t commandId);
x::comms::AcousticSchedule toAcousticSchedule(const ScheduleOut &s);
x::comms::ChannelPowerRequest toPowerRequest(const PowerReqOut &p, uint32_t commandId);
x::Event toEvent(const EventOut &e, uint32_t eventId);
x::SesConfirmation toSesConfirmation(const ConfirmOut &c, uint32_t startedMs);

// enum bridges (also used by the tests)
x::comms::ChannelId toChannelId(Chan c);
Chan fromChannelId(x::comms::ChannelId c);
x::comms::CommMode toCommMode(Mode m);

} // namespace css
