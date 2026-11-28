#include "Mapping.hpp"

#include <algorithm>

namespace css {

namespace {

std::string clip(const std::string &s, size_t n) { return s.size() <= n ? s : s.substr(0, n); }
bool startsWith(const std::string &s, const char *p) { return s.rfind(p, 0) == 0; }

template <size_t N> std::vector<eprosima::fastcdr::fixed_string<N>> bounded(const std::vector<std::string> &in)
{
    std::vector<eprosima::fastcdr::fixed_string<N>> out;
    for (const std::string &s : in)
        out.emplace_back(clip(s, N));
    return out;
}

x::MessagePriority toPriority(Prio p)
{
    switch (p)
    {
    case Prio::P0: return x::MessagePriority::MESSAGE_PRIORITY_P0;
    case Prio::P1: return x::MessagePriority::MESSAGE_PRIORITY_P1;
    case Prio::P2: return x::MessagePriority::MESSAGE_PRIORITY_P2;
    case Prio::P3: return x::MessagePriority::MESSAGE_PRIORITY_P3;
    }
    return x::MessagePriority::MESSAGE_PRIORITY_P1;
}

x::comms::ChannelAvailability toAvailability(Avail a)
{
    switch (a)
    {
    case Avail::Available: return x::comms::ChannelAvailability::CHANNEL_AVAILABILITY_AVAILABLE;
    case Avail::Degraded: return x::comms::ChannelAvailability::CHANNEL_AVAILABILITY_DEGRADED;
    case Avail::Unavailable: return x::comms::ChannelAvailability::CHANNEL_AVAILABILITY_UNAVAILABLE;
    case Avail::Unknown: return x::comms::ChannelAvailability::CHANNEL_AVAILABILITY_UNKNOWN;
    }
    return x::comms::ChannelAvailability::CHANNEL_AVAILABILITY_UNKNOWN;
}

x::comms::DeliveryState toDeliveryState(Delivery d)
{
    switch (d)
    {
    case Delivery::Queued: return x::comms::DeliveryState::DELIVERY_STATE_QUEUED;
    case Delivery::AwaitingAck: return x::comms::DeliveryState::DELIVERY_STATE_AWAITING_ACK;
    case Delivery::Delivered: return x::comms::DeliveryState::DELIVERY_STATE_DELIVERED;
    case Delivery::Retry: return x::comms::DeliveryState::DELIVERY_STATE_RETRY;
    case Delivery::Failed: return x::comms::DeliveryState::DELIVERY_STATE_FAILED;
    case Delivery::Expired: return x::comms::DeliveryState::DELIVERY_STATE_EXPIRED;
    }
    return x::comms::DeliveryState::DELIVERY_STATE_QUEUED;
}

x::comms::AcousticUse toUse(const std::string &u)
{
    if (u == "POSITIONING")
        return x::comms::AcousticUse::ACOUSTIC_USE_POSITIONING;
    if (u == "MESSAGING")
        return x::comms::AcousticUse::ACOUSTIC_USE_MESSAGING;
    return x::comms::AcousticUse::ACOUSTIC_USE_IDLE;
}

x::CommandHeader commandHeader(uint32_t id)
{
    x::CommandHeader h;
    h.command_id(id);
    h.issuer(x::Party::PARTY_COMMS);
    return h;
}

} // namespace

bool fromSesNode(const std::string &source) { return startsWith(source, "ses_"); }

x::comms::ChannelId toChannelId(Chan c)
{
    switch (c)
    {
    case Chan::Satcom: return x::comms::ChannelId::CHANNEL_ID_SATCOM;
    case Chan::Wifi: return x::comms::ChannelId::CHANNEL_ID_WIFI;
    case Chan::Cellular4g: return x::comms::ChannelId::CHANNEL_ID_CELLULAR_4G;
    case Chan::RfMesh: return x::comms::ChannelId::CHANNEL_ID_RF_MESH;
    case Chan::Ethernet: return x::comms::ChannelId::CHANNEL_ID_ETHERNET;
    case Chan::Acoustic1: return x::comms::ChannelId::CHANNEL_ID_ACOUSTIC_1;
    case Chan::Acoustic2: return x::comms::ChannelId::CHANNEL_ID_ACOUSTIC_2;
    default: return x::comms::ChannelId::CHANNEL_ID_EMERGENCY_BEACON;
    }
}

Chan fromChannelId(x::comms::ChannelId c)
{
    switch (c)
    {
    case x::comms::ChannelId::CHANNEL_ID_SATCOM: return Chan::Satcom;
    case x::comms::ChannelId::CHANNEL_ID_WIFI: return Chan::Wifi;
    case x::comms::ChannelId::CHANNEL_ID_CELLULAR_4G: return Chan::Cellular4g;
    case x::comms::ChannelId::CHANNEL_ID_RF_MESH: return Chan::RfMesh;
    case x::comms::ChannelId::CHANNEL_ID_ETHERNET: return Chan::Ethernet;
    case x::comms::ChannelId::CHANNEL_ID_ACOUSTIC_1: return Chan::Acoustic1;
    case x::comms::ChannelId::CHANNEL_ID_ACOUSTIC_2: return Chan::Acoustic2;
    default: return Chan::EmergencyBeacon;
    }
}

// The contract enum has no Recovery mode (OPEN_POINTS OP-CSS-04): it is published as surface transit, the nearest channel policy.
x::comms::CommMode toCommMode(Mode m)
{
    switch (m)
    {
    case Mode::Harbour: return x::comms::CommMode::COMM_MODE_CM_1_HARBOUR;
    case Mode::SurfaceTransit:
    case Mode::Recovery: return x::comms::CommMode::COMM_MODE_CM_2_SURFACE_TRANSIT;
    case Mode::Submerged: return x::comms::CommMode::COMM_MODE_CM_3_SUBMERGED;
    case Mode::Covert: return x::comms::CommMode::COMM_MODE_CM_4_COVERT_PATROL;
    case Mode::Popup: return x::comms::CommMode::COMM_MODE_CM_5_POPUP;
    case Mode::Emergency: return x::comms::CommMode::COMM_MODE_CM_6_EMERGENCY;
    }
    return x::comms::CommMode::COMM_MODE_CM_3_SUBMERGED;
}

// ---------------------------------------------------------------- ingest
void applyMission(const x::tms::MissionContext &s, uint64_t tick, Inputs &in)
{
    MissionIn &m = in.mission;
    m.present = true;
    m.rxTick = tick;
    m.segment = static_cast<int>(s.segment()) - static_cast<int>(x::MissionSegment::MISSION_SEGMENT_NONE);
    if (m.segment < 0 || m.segment > 13)
        m.segment = 0;
    m.commExpected = s.comm_expected();
    // the expectation counts only with a usable validity; INVALID / STALE / NOT_AVAILABLE is handled as TRUE by the core (FDIR-001)
    m.expectedValid = s.comm_expected_validity() == x::Validity::VALIDITY_VALID || s.comm_expected_validity() == x::Validity::VALIDITY_DEGRADED;
    switch (s.discretion())
    {
    case x::tms::DiscretionLevel::DISCRETION_LEVEL_COVERT: m.discretion = Discretion::Covert; break;
    case x::tms::DiscretionLevel::DISCRETION_LEVEL_REDUCED: m.discretion = Discretion::Reduced; break;
    default: m.discretion = Discretion::Open; break;
    }
}

void applyRecovery(const x::pcs::RecoveryStatus &s, Inputs &in)
{
    in.recovery.present = true;
    const std::string l = s.safe_loiter().to_string();
    in.recovery.safeLoiter = l == "COMPLETED"     ? SafeLoiter::Completed
                             : l == "ACTIVE"      ? SafeLoiter::Active
                             : l == "NOT_STARTED" ? SafeLoiter::NotStarted
                             : l == "ABORTED"     ? SafeLoiter::Aborted
                                                  : SafeLoiter::Unknown; // an unknown value is 'not complete' (SRS-COM-IF-009)
    in.recovery.surfaced = s.surfaced();
    in.recovery.recoveryComplete = s.recovery_complete();
}

void applySesOverride(const x::ses::SesOverride &s, uint64_t tick, Inputs &in)
{
    SesIn &o = in.ses;
    o.overridePresent = true;
    o.overrideRxTick = tick;
    o.authentic = fromSesNode(s.header().source().to_string());
    o.overrideState = s.state() == x::ses::OverrideState::OVERRIDE_STATE_ASSERTED   ? 1
                      : s.state() == x::ses::OverrideState::OVERRIDE_STATE_RELEASING ? 2
                                                                                      : 0;
    o.assertionId = s.assertion_id();
    o.causes.clear();
    for (const auto &c : s.causes())
        o.causes.push_back(c.to_string());
    o.commsDirective = s.directives().comms() == x::ses::CommsPostureSes::COMMS_POSTURE_SES_ALL_CHANNELS_P0;
    o.assertedTimeUs = s.asserted_time_us();
}

void applySesState(const x::ses::SesState &s, uint64_t tick, Inputs &in)
{
    in.ses.statePresent = true;
    in.ses.stateRxTick = tick;
    in.ses.locT3Active = false;
    for (const auto &t : s.active_triggers())
        if (t.to_string() == "SES-LOC-T3")
            in.ses.locT3Active = true; // SES takes the trigger into account: the acknowledgement of LOC_T3_TRIGGER
}

void applyNav(const x::nss::NavState &s, uint64_t tick, Inputs &in)
{
    NavIn &n = in.nav;
    n.present = true;
    n.rxTick = tick;
    n.positionValid = s.position_validity() == x::Validity::VALIDITY_VALID || s.position_validity() == x::Validity::VALIDITY_DEGRADED;
    n.lat = s.position().lat();
    n.lon = s.position().lon();
    n.sampleTimeUs = s.header().sample_time_us();
}

void applyRequest(const x::tms::CommsRequest &s, Inputs &in)
{
    const std::string source = s.header().source().to_string();
    if (!startsWith(source, "tms_"))
    {
        in.rejectedIssuers.push_back(source);
        return;
    }
    TxRequest r;
    r.messageId = s.message_id();
    r.priority = static_cast<int>(s.priority()) - static_cast<int>(x::MessagePriority::MESSAGE_PRIORITY_P0);
    r.ackRequired = s.acknowledged();
    r.windowStartUs = s.window_start_us();
    r.windowEndUs = s.window_end_us();
    r.payload.assign(s.payload().begin(), s.payload().end());
    in.requests.push_back(std::move(r));
}

void applySchedule(const x::tms::CommsSchedule &s, Inputs &in)
{
    ScheduleIn &c = in.schedule;
    c.present = true;
    c.valid = s.valid();
    c.tHbS = s.t_hb_s();
    c.tAckS = s.t_ack_s();
    c.tFbS = s.t_fb_s();
    c.tLoc1S = s.t_loc_1_s();
    c.tLoc2S = s.t_loc_2_s();
    c.tSafeLoiterS = s.t_safe_loiter_s();
    c.tEmergRepeatS = s.t_emergency_repeat_s();
    c.nRetry = s.n_retry();
    c.configVersion = s.config_version().to_string();
}

void applyPosture(const x::pcs::CommsPostureCommand &s, Inputs &in)
{
    if (s.command().issuer() != x::Party::PARTY_PLATFORM_CONTROLLER)
    {
        in.rejectedIssuers.push_back("pcs command from " + std::to_string(static_cast<int>(s.command().issuer())));
        return;
    }
    PostureCmd p;
    p.commandId = s.command().command_id();
    p.posture = static_cast<int>(s.posture()) - static_cast<int>(x::pcs::CommsPosture::COMMS_POSTURE_NONE);
    p.windowDurationS = s.window_duration_s();
    for (const auto &c : s.activate_channels())
        p.channels.push_back(c.to_string());
    in.postures.push_back(std::move(p));
}

void applyModemFrame(const x::usbl::AcousticModemFrame &s, Inputs &in)
{
    RxPacket p;
    p.channel = s.unit_id() == 2 ? Chan::Acoustic2 : Chan::Acoustic1;
    p.bytes.assign(s.payload().begin(), s.payload().end());
    in.rx.push_back(std::move(p));
}

// ---------------------------------------------------------------- publish
x::comms::CommSupervisionState toSupervision(const SupervisionOut &o)
{
    x::comms::CommSupervisionState s;
    using C = x::comms::CommSupervision;
    s.stage(o.stage == Stage::T1 ? C::COMM_SUPERVISION_DEGRADED_T1
            : o.stage == Stage::T2 ? C::COMM_SUPERVISION_LOST_T2
            : o.stage == Stage::T3 ? C::COMM_SUPERVISION_EXTENDED_LOSS_T3
                                   : C::COMM_SUPERVISION_NOMINAL);
    using L = x::comms::LocCause;
    s.cause(o.cause == Cause::TimerT1 ? L::LOC_CAUSE_TIMER_T_LOC_1
            : o.cause == Cause::TimerT2 ? L::LOC_CAUSE_TIMER_T_LOC_2
            : o.cause == Cause::FallbackExhausted ? L::LOC_CAUSE_FALLBACK_EXHAUSTED
            : o.cause == Cause::SafeLoiterCompleted ? L::LOC_CAUSE_SAFE_LOITER_COMPLETED
                                                    : L::LOC_CAUSE_NONE);
    s.comm_mode(toCommMode(o.mode));
    s.time_since_last_contact_s(o.sinceContactS);
    s.stage_elapsed_s(o.stageElapsedS);
    s.comm_expected(o.commExpected);
    s.loc_t3_trigger_sent(o.t3TriggerSent);
    s.loc_t3_acknowledged(o.t3Acknowledged);
    s.reestablished(o.reestablished);
    return s;
}

x::comms::TrafficPermit toPermit(const PermitOut &p)
{
    x::comms::TrafficPermit s;
    s.tx_permitted(std::vector<bool>(p.tx.begin(), p.tx.end()));
    s.rx_permitted(std::vector<bool>(p.rx.begin(), p.rx.end()));
    s.writer(clip(p.writer, 15));
    return s;
}

x::comms::ChannelState toChannelState(const ChannelOut &c)
{
    x::comms::ChannelState s;
    s.channel(toChannelId(c.channel));
    s.availability(toAvailability(c.availability));
    s.powered(c.powered);
    s.registered(c.registered);
    s.mast_dependent(c.mastDependent);
    s.signal_quality(c.quality);
    s.rssi(c.rssi);
    s.snr(c.snr);
    s.throughput(c.throughput);
    s.latency_ms(c.latencyMs);
    s.packet_loss(c.lossPct);
    return s;
}

x::comms::ActiveChannelSelection toActive(const ActiveOut &a)
{
    x::comms::ActiveChannelSelection s;
    std::vector<x::comms::ChannelId> ids;
    for (Chan c : a.channels)
        ids.push_back(toChannelId(c));
    s.channels(ids);
    s.packet_size_limit(a.packetSizeLimit);
    s.selected_by_ses(a.selectedBySes);
    return s;
}

x::comms::MessageDelivery toDelivery(const DeliveryOut &d)
{
    x::comms::MessageDelivery s;
    s.message_id(d.messageId);
    s.priority(toPriority(d.priority));
    s.state(toDeliveryState(d.state));
    s.channel(toChannelId(d.channel));
    s.retry_count(d.retry);
    return s;
}

x::comms::UplinkMessage toUplink(const UplinkOut &u)
{
    x::comms::UplinkMessage s;
    s.message_id(u.messageId);
    s.priority(toPriority(u.priority));
    s.channel(toChannelId(u.channel));
    s.authenticated(u.authenticated);
    s.payload(std::vector<uint8_t>(u.payload.begin(), u.payload.begin() + static_cast<long>(std::min<size_t>(u.payload.size(), 4096))));
    return s;
}

x::comms::TbssRequest toTbssRequest(const TbssRequestOut &r)
{
    x::comms::TbssRequest s;
    x::CommandHeader h = commandHeader(r.commandId); // issuer COMMS on behalf of the ROC
    h.expiry_time_us(r.expiryUs);
    s.command(h);
    s.kind(static_cast<x::comms::TbssRequestKind>(static_cast<int>(x::comms::TbssRequestKind::TBSS_REQUEST_KIND_BALLAST) + std::max(0, std::min(7, r.kind))));
    s.section_id(static_cast<uint8_t>(std::max(0, std::min(4, r.section))));
    s.channel(toChannelId(r.channel));
    s.authenticated(r.authenticated);
    s.priority(toPriority(r.priority));
    return s;
}

// ---- TBSS (CR-DDS-42)
bool applyTbssAnswer(const x::CommandStatus &s, Inputs &in)
{
    if (s.issuer() != x::Party::PARTY_COMMS || std::string(s.command_topic().c_str()) != "xl300/comms/tbss_request")
        return false;
    TbssAnswerIn a;
    a.commandId = s.command_id();
    a.state = static_cast<int>(s.state()) - static_cast<int>(x::CommandState::COMMAND_STATE_RECEIVED);
    a.reason = s.reason().to_string();
    a.progress = s.progress();
    in.tbssAnswers.push_back(a);
    return true;
}

namespace {
bool usable(x::Validity v) { return v == x::Validity::VALIDITY_VALID || v == x::Validity::VALIDITY_DEGRADED; }
} // namespace

void applyTbssState(const x::tbss::TbssState &s, uint64_t tick, Inputs &in)
{
    TbssStateIn &t = in.tbss;
    t.present = true;
    t.rxTick = tick;
    t.state = static_cast<int>(s.state()) - static_cast<int>(x::tbss::TbssStateKind::TBSS_STATE_KIND_POWER_ON_RESET);
    t.subState = static_cast<int>(s.sub_state()) - static_cast<int>(x::tbss::TbssSubState::TBSS_SUB_STATE_NONE);
    t.commandId = s.command_id();
    t.stage = s.stage();
    t.stageCount = s.stage_count();
    t.reason = s.reason().to_string();
    t.runTimeS = s.run_time_s();
    t.runTimeLimitS = s.run_time_limit_s();
    t.ballastComplete = s.ballast_complete();
    t.sesDominant = s.ses_dominant();
    t.outputsHeld = s.outputs_held();
}

void applyPumpState(const x::tbss::PumpState &s, Inputs &in)
{
    TbssPumpIn &p = in.tbssPumps[s.pump_id()];
    p.state = static_cast<int>(s.state()) - static_cast<int>(x::tbss::PumpStateKind::PUMP_STATE_KIND_STOPPED);
    p.flow = s.flow();
    p.current = s.current();
    p.powerRequested = s.power_requested();
    p.powered = s.powered();
    p.valid = usable(s.validity());
}

void applyValveState(const x::tbss::ValveState &s, Inputs &in)
{
    TbssValveIn &v = in.tbssValves[s.valve_id()];
    v.kind = static_cast<int>(s.kind()) - static_cast<int>(x::tbss::ValveKind::VALVE_KIND_MBT_FLOOD);
    v.position = static_cast<int>(s.position()) - static_cast<int>(x::tbss::ValvePositionKind::VALVE_POSITION_KIND_CLOSED);
    v.commanded = static_cast<int>(s.commanded_position()) - static_cast<int>(x::tbss::ValvePositionKind::VALVE_POSITION_KIND_CLOSED);
    v.commandedOpen = s.commanded_open();
    v.valid = usable(s.validity());
}

void applyTankState(const x::tbss::TankState &s, Inputs &in)
{
    TbssTankIn &k = in.tbssTanks[s.tank_id()];
    k.kind = static_cast<int>(s.kind()) - static_cast<int>(x::tbss::TankKind::TANK_KIND_MBT);
    k.level = s.level();
    k.isolation = static_cast<int>(s.isolation()) - static_cast<int>(x::tbss::IsolationStateKind::ISOLATION_STATE_KIND_NORMAL);
    k.valid = usable(s.validity());
}

void applyTbssEvent(const x::Event &s, Inputs &in)
{
    TbssEventIn e;
    e.eventId = s.event_id();
    e.severity = static_cast<int>(s.severity()) - static_cast<int>(x::Severity::SEVERITY_INFO);
    e.category = s.category().to_string();
    e.code = s.code().to_string();
    e.text = s.text().to_string();
    e.active = s.active();
    in.tbssEvents.push_back(e);
}

x::comms::PipelineStatus toPipeline(const PipelineOut &p)
{
    x::comms::PipelineStatus s;
    s.queue_depth(std::vector<uint32_t>(p.depth.begin(), p.depth.end()));
    s.queued_bytes(std::vector<uint32_t>(p.bytes.begin(), p.bytes.end()));
    return s;
}

x::comms::LocTriggerRequest toTrigger(const TriggerOut &t)
{
    x::comms::LocTriggerRequest s;
    s.trigger_id(t.id);
    s.active(t.active);
    s.time_since_last_contact_s(t.sinceContactS);
    std::vector<x::comms::ChannelAvailability> snap;
    for (const Avail a : t.snapshot)
        snap.push_back(toAvailability(a));
    s.channel_snapshot(snap);
    return s;
}

x::comms::AcousticTxFrame toAcousticTx(const TxOut &t, uint16_t destination, uint32_t commandId)
{
    x::comms::AcousticTxFrame s;
    s.command(commandHeader(commandId));
    s.unit_id(t.unit);
    s.destination_address(destination);
    s.priority(x::MessagePriority::MESSAGE_PRIORITY_P0); // the packet header carries the real class; the modem frame is transport
    s.payload(std::vector<uint8_t>(t.bytes.begin(), t.bytes.begin() + static_cast<long>(std::min<size_t>(t.bytes.size(), 1024))));
    return s;
}

x::comms::AcousticSchedule toAcousticSchedule(const ScheduleOut &o)
{
    x::comms::AcousticSchedule s;
    s.unit_id(o.unit);
    s.cycle_start_us(o.cycleStartUs);
    std::vector<x::comms::AcousticSlot> slots;
    for (const SlotOut &sl : o.slots)
    {
        x::comms::AcousticSlot a;
        a.use(toUse(sl.use));
        a.duration_ms(sl.durationMs);
        slots.push_back(a);
    }
    s.slots(slots);
    s.emission_permitted(o.emissionPermitted);
    return s;
}

x::comms::ChannelPowerRequest toPowerRequest(const PowerReqOut &p, uint32_t commandId)
{
    x::comms::ChannelPowerRequest s;
    s.command(commandHeader(commandId));
    s.channel(toChannelId(p.channel));
    s.power_on(p.on);
    s.reason(clip(p.reason, 63));
    return s;
}

x::Event toEvent(const EventOut &e, uint32_t eventId)
{
    x::Event s;
    s.event_id(eventId);
    s.severity(e.severity >= 2 ? x::Severity::SEVERITY_CRITICAL : e.severity == 1 ? x::Severity::SEVERITY_DEGRADED : x::Severity::SEVERITY_INFO);
    s.category(clip(e.category, 23));
    s.code(clip(e.code, 31));
    s.active(e.active);
    s.text(clip(e.text, 127));
    return s;
}

x::SesConfirmation toSesConfirmation(const ConfirmOut &c, uint32_t)
{
    x::SesConfirmation s;
    s.assertion_id(c.assertionId);
    s.party(x::Party::PARTY_COMMS);
    s.directive_received(c.received);
    s.posture_achieved(c.achieved);
    s.achieved_posture(clip(c.posture, 31));
    s.response_time_ms(c.responseMs);
    s.deviation(clip(c.deviation, 95));
    return s;
}

} // namespace css
