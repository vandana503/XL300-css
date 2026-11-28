#pragma once
// CSS core types: enumerations, configuration, inputs, outputs. No DDS, no clock, no threads.
// Units: s (configuration timers), ms (tick = steady milliseconds), us (UTC sample time), bytes, dBm, dB, bit/s.
#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace css {

using Bytes = std::vector<uint8_t>;

// Priority classes (SAD Table 3). A value outside P0..P3 on the bus is rejected (SRS-COM-FUN-002).
enum class Prio : uint8_t { P0 = 0, P1 = 1, P2 = 2, P3 = 3 };
constexpr int kPrioCount = 4;

// Channel instances in the order of the contract enum ChannelId (xl300::comms::ChannelId)
// the order of the contract enum ChannelId 3.10.0 (RF_LOS and MESH are one medium, RF_MESH: CR-DDS-34)
enum class Chan : uint8_t { Satcom, Wifi, Cellular4g, RfMesh, Ethernet, Acoustic1, Acoustic2, EmergencyBeacon, Count };
constexpr int kChanCount = static_cast<int>(Chan::Count);
const char *toName(Chan c);
bool chanFromName(const std::string &s, Chan &out);
bool isWireless(Chan c); // encryption applies (COM-F3); only Ethernet is a controlled physical interface
bool isMastDependent(Chan c);
bool isAcoustic(Chan c);

enum class Avail { Available, Degraded, Unavailable, Unknown };
const char *toName(Avail a);
inline bool usable(Avail a) { return a == Avail::Available || a == Avail::Degraded; }

// LoC supervision stage (SAD 5.3)
enum class Stage { Nominal, T1, T2, T3 };
const char *toName(Stage s);
enum class Cause { None, TimerT1, TimerT2, FallbackExhausted, SafeLoiterCompleted };
const char *toName(Cause c);

// Communication mode (SAD Table 2). Recovery is not a value of the contract enum CommMode (OPEN_POINTS OP-CSS-04).
enum class Mode { Harbour, SurfaceTransit, Submerged, Covert, Popup, Recovery, Emergency };
const char *toName(Mode m);

enum class Delivery { Queued, AwaitingAck, Delivered, Retry, Failed, Expired };
const char *toName(Delivery d);

enum class SafeLoiter { Unknown, NotStarted, Active, Completed, Aborted };
enum class Discretion { Open, Reduced, Covert };

// Packet types of the unified packet format (SRS-COM-FUN-011)
enum class PType : uint8_t { Data = 0, Ack = 1, Heartbeat = 2, HeartbeatResponse = 3, Emergency = 4 };

struct ChannelThresholds
{
    double degradedQuality = 0.4;    // signal quality below this: DEGRADED
    double unavailableQuality = 0.1; // below this: UNAVAILABLE
    double maxLatencyMs = 5000.0;    // above this: DEGRADED
    double degradedLossPct = 20.0;
    double unavailableLossPct = 80.0;
};


// Link protocol of a channel: Unified = the packet format of Pipeline.hpp (acoustic, SATCOM, 4G); Mavlink = MAVLink 2 of the ROC
// link (Wi-Fi, direct Ethernet, RF with Ethernet pass-through), handled by MavlinkGateway.
enum class Link : uint8_t { Unified, Mavlink };

struct MavlinkConfig
{
    uint8_t systemId = 1, componentId = 1; // the vehicle
    uint8_t rocSystemId = 0;               // 0 = accept any sender system
    uint8_t vehicleType = 12;              // MAV_TYPE_SUBMARINE
    double heartbeatPeriodS = 1.0;         // link heartbeat on a MAVLink channel
    double linkTimeoutS = 5.0;             // no ROC heartbeat for this long: the link is not proven (a failed exchange)
    double commandTimeoutS = 10.0;         // no TMS answer to a ROC command: COMMAND_ACK FAILED
    // authentication of the uplink (the TMS accepts authenticated commands only):
    //   signing  MAVLink 2 signature required (key below); unsigned frames are rejected
    //   trusted  unsigned frames accepted on a controlled interface and marked authenticated (bench, direct cable); a signature present must be valid
    //   none     frames accepted but never marked authenticated: the TMS ignores the commands, telemetry still flows
    std::string authentication = "signing";
    std::string signingKeyHex;             // 64 hex characters (32 bytes)
    bool rocHeartbeatIsExchange = true;    // a ROC heartbeat is the end-to-end exchange of the supervision clock
    bool unknownAsNan = true;              // telemetry without a value is NaN (MAVLink convention); false = 0 (the old CSS)
    std::string missionDir;                // mission files received by FTP are stored here (empty: not stored)
    size_t maxMissionBytes = 8u * 1024u * 1024u;
    size_t uplinkUnitBytes = 4096;         // UplinkMessage.payload bound of the contract
    // class of the ROC commands ABORT, SHUTDOWN and DROP_WEIGHT towards the TMS. UMS-SD-003 6.5 lists abort / return commands under P1 (C2),
    // so the default is P1. WARNING: these are safety actions; ideally they are P0 (never discarded, still allowed in every LoC stage and
    // under an SES override). Set "P0" here once the SD / SAD are changed (see docs/XL300-CSS-RPT-001, change request CR-CSS-01).
    std::string safetyCommandClass = "P1";
    // ROC TBSS command (CR-DDS-42, DEC-46): COMMAND_LONG with this command id, param2 = TBSS request 1..8, param3 = MBT group 0..4.
    // The ROC dialect has no TBSS command yet; 50195 is the value proposed to the ROC team (OP-CSS-26).
    uint16_t tbssCommandId = 50195;
};

// ROC TBSS telemetry and requests (CR-DDS-42, DEC-46): ROC <-> css <-> PCS -> TBSS, the TMS is not in the path
struct TbssConfig
{
    bool enabled = true;          // translate the ROC TBSS commands and send the TBSS telemetry items
    double refreshS = 5.0;        // TBSS_STATE / TBSS_PUMPS / TBSS_VALVES / TBSS_TANKS again after this while an operation runs (on a MAVLink channel)
    double idleRefreshS = 30.0;   // the same while the TBSS is not running an operation
    double requestExpiryS = 10.0; // TbssRequest.command.expiry_time_us = reception + this (PCS rejects it EXPIRED after)
};

struct CssConfig
{
    std::string node = "css_a", nodeAgent = "node_agent_a", roleSource = "node_agent", configVersion = "0.1.0", logLevel = "info";
    std::string latchFile = "/var/lib/xl300/css/override_latch.json"; // SRS-COM-SAF-012 (non-volatile)
    int controlPeriodMs = 100;
    // LoC timing parameters, SI seconds (SAD Table 4; SRS-COM-CFG-001). TMS may replace them from xl300/tms/comms_schedule.
    double tHbS = 300.0, tAckS = 30.0, tFbS = 120.0, tLoc1S = 1800.0, tLoc2S = 7200.0, tSafeLoiterS = 1800.0;
    int nRetry = 3;
    double tEmergRepeatS = 30.0;   // T_EMERG_REPEAT
    double tActivationS = 30.0;    // T_ACTIVATION: a channel not confirmed within this is failed
    double tSesResponseS = 10.0;   // T_SES_RESPONSE: LOC_T3_TRIGGER not acknowledged
    double tStableS = 60.0;        // T_STABLE
    int nRecovery = 3;             // N_RECOVERY consecutive bidirectional exchanges
    double reestablishIntervalS = 60.0; // probe interval during LOC-T2 / T3 (SRS-COM-FDIR-005)
    int contextStaleMs = 3500;     // mission context is published at 1 Hz
    int channelStaleMs = 3500;     // channel metrics older than this: UNKNOWN (SRS-COM-FUN-014)
    int sesStaleMs = 2000;         // SES override / state are published at 10 Hz
    int startupGraceMs = 10000;    // before missing sources are faults
    size_t queueCapacityBytes = 262144;
    // periodic reports of the TMS (payload {"t": <type>}): a newer unit of one of these types replaces an older one of the same type and class that has not
    // been sent yet (no stale telemetry behind a slow or absent channel). Events, command results and acknowledged units are never replaced.
    std::vector<std::string> replaceTypes = {"STATUS", "ENERGY", "HEALTH", "PROPULSION", "POS", "NC_POS", "NC_STATE", "TBSS_STATE", "TBSS_PUMPS", "TBSS_VALVES", "TBSS_TANKS"};
    int reassemblyTimeoutMs = 30000;
    bool p3AnySegment = false;     // true = TMS authorised P3 outside harbour / recovery (SRS-COM-FUN-006)
    Mode initialMode = Mode::Submerged; // mode until a TMS mission context or a PCS recovery status says otherwise (after a start, no state is kept)
    bool ethernetBypass = false;   // encryption bypass on the controlled physical interface (SRS-COM-SEC-003)
    uint8_t nodeId = 1, rocId = 100; // packet source / destination
    uint16_t acousticAddress = 0;  // remote modem address for acoustic transmissions
    ChannelThresholds thresholds;
    std::array<Link, kChanCount> link{}; // all Unified by default; css.json sets the IP channels to Mavlink
    MavlinkConfig mav;
    TbssConfig tbss;
    std::map<Chan, ChannelThresholds> channelThresholds;
    std::array<size_t, kChanCount> mtu{};          // maximum packet size per channel (bytes), set by defaults()
    std::array<double, kChanCount> bitrate{};      // nominal data rate bit/s (constraint reported to the pipeline)
    std::map<Mode, std::vector<Chan>> policy;      // channel usage policy per mode (SAD Table 2), in tie-break order
    std::vector<Chan> emergencySurfaced, emergencySubmerged; // SAD 6.3 / SRS-COM-SAF-009 order
    std::array<double, kChanCount> emergencyHoldS{};         // under an SES override a channel is activated only after it has been usable this long, and lost only after this long unusable (s)
    struct Slot { std::string use; uint32_t durationMs; };
    std::vector<Slot> acousticSlots;               // one cycle of the acoustic schedule (DEC-29)
    CssConfig();                                    // fills the SAD defaults
};

// ---------------------------------------------------------------- inputs
struct MissionIn // xl300/tms/mission_context, one atomic sample (SRS-COM-IF-008)
{
    bool present = false;
    uint64_t rxTick = 0;
    int segment = 0; // 0 NONE, 1..13 = OM_1..OM_13
    bool commExpected = true, expectedValid = false;
    Discretion discretion = Discretion::Open;
};
struct RecoveryIn // xl300/pcs/recovery_status (SRS-COM-IF-009)
{
    bool present = false;
    SafeLoiter safeLoiter = SafeLoiter::Unknown;
    bool surfaced = false, recoveryComplete = false;
};
struct SesIn // xl300/ses/override and xl300/ses/state
{
    bool overridePresent = false, statePresent = false;
    uint64_t overrideRxTick = 0, stateRxTick = 0;
    bool authentic = false;                 // sample from an ses node on the safety partition
    int overrideState = 0;                  // 0 NOT_ASSERTED, 1 ASSERTED, 2 RELEASING
    uint32_t assertionId = 0;
    std::vector<std::string> causes;
    bool commsDirective = false;            // PostureDirectives.comms == ALL_CHANNELS_P0
    bool locT3Active = false;               // SES lists SES-LOC-T3 among its active triggers: acknowledges LOC_T3_TRIGGER
    uint64_t assertedTimeUs = 0;
};
struct NavIn // xl300/nss/state, route independent of the TMS (SRS-COM-SAF-017)
{
    bool present = false;
    uint64_t rxTick = 0;
    bool positionValid = false;
    double lat = 0.0, lon = 0.0;
    uint64_t sampleTimeUs = 0;
};
struct ChannelIn // from the channel driver layer (SRS-COM-IF-004)
{
    bool present = false;
    uint64_t rxTick = 0;
    bool powered = false, registered = false;
    float quality = 0.0f, rssi = 0.0f, snr = 0.0f, throughput = 0.0f, latencyMs = 0.0f, lossPct = 0.0f;
};
struct ScheduleIn // xl300/tms/comms_schedule (SRS-COM-CFG-001/002)
{
    bool present = false, valid = false;
    double tHbS = 0, tAckS = 0, tFbS = 0, tLoc1S = 0, tLoc2S = 0, tSafeLoiterS = 0, tEmergRepeatS = 0;
    int nRetry = 0;
    std::string configVersion;
};
struct TxRequest // xl300/tms/comms_request
{
    uint32_t messageId = 0;
    int priority = 1; // raw: validated by the core
    bool ackRequired = false;
    uint64_t windowStartUs = 0, windowEndUs = 0;
    Bytes payload;
};
struct PostureCmd // xl300/pcs/comms_command
{
    uint32_t commandId = 0;
    int posture = 0; // 0 NONE, 1 SURFACE_WINDOW, 2 POP_UP, 3 LOITER, 4 STATION_KEEP, 5 SUBMERGED_ACOUSTIC
    double windowDurationS = 0.0;
    std::vector<std::string> channels;
};
struct RxPacket
{
    Chan channel = Chan::Satcom;
    Bytes bytes;
};
// ---- TBSS (CR-DDS-42): the PCS answer to a ROC TBSS request and the TBSS state for the ROC telemetry
struct TbssAnswerIn // xl300/pcs/command_status of a request of xl300/comms/tbss_request (issuer COMMS)
{
    uint32_t commandId = 0;
    int state = 0; // CommandState: 0 RECEIVED, 1 ACCEPTED, 2 REJECTED, 3 EXECUTING, 4 COMPLETED, 5 FAILED, 6 TIMED_OUT, 7 CANCELLED, 8 SUPERSEDED, 9 OVERRIDDEN_BY_SES
    std::string reason;
    float progress = 0.0f;
};
struct TbssStateIn // xl300/tbss/state
{
    bool present = false;
    uint64_t rxTick = 0;
    int state = 0, subState = 0; // TbssStateKind (0 POWER_ON_RESET .. 11 SES_OVERRIDE), TbssSubState (0 NONE .. 5 PUMPING)
    uint32_t commandId = 0;
    int stage = 0, stageCount = 0;
    std::string reason;
    double runTimeS = 0.0, runTimeLimitS = 0.0;
    bool ballastComplete = false, sesDominant = false, outputsHeld = false;
};
struct TbssPumpIn // xl300/tbss/pump_state, per pump
{
    int state = 4; // PumpStateKind: 0 STOPPED, 1 RUNNING_IN, 2 RUNNING_OUT, 3 FAULT, 4 UNKNOWN
    double flow = 0.0, current = 0.0;
    bool powerRequested = false, powered = false, valid = false;
};
struct TbssValveIn // xl300/tbss/valve_state, per valve
{
    int kind = 0;     // ValveKind (6 = VBT_TWO_POSITION)
    int position = 4; // ValvePositionKind: 0 CLOSED, 1 OPEN, 2 TRANSIT, 3 FAULT, 4 UNKNOWN, 5 WATER_IN, 6 WATER_OUT
    int commanded = 4;
    bool commandedOpen = false, valid = false;
};
struct TbssTankIn // xl300/tbss/tank_state, per tank
{
    int kind = 0; // 0 MBT, 1 VBT
    double level = 0.0;
    int isolation = 0; // 0 NORMAL, 1 ISOLATED, 2 ISOLATION_FAILED
    bool valid = false;
};
struct TbssEventIn // xl300/tbss/event
{
    uint32_t eventId = 0;
    int severity = 0; // Severity: 0 INFO, 1 ADVISORY, 2 DEGRADED, 3 CRITICAL
    std::string category, code, text;
    bool active = true;
};

struct Inputs
{
    uint64_t nowMs = 0; // steady tick
    uint64_t nowUs = 0; // UTC
    MissionIn mission;
    RecoveryIn recovery;
    SesIn ses;
    NavIn nav;
    std::array<ChannelIn, kChanCount> channels{};
    ScheduleIn schedule;
    std::vector<TxRequest> requests;   // events: cleared by the caller after each step
    std::vector<PostureCmd> postures;  // events
    std::vector<RxPacket> rx;          // events
    std::vector<std::string> rejectedIssuers; // events: command from a party that is not the authorised writer (logged, SRS-COM-FUN-001)
    // TBSS (CR-DDS-42): answers and events are cleared by the caller after each step, the states are the last samples
    std::vector<TbssAnswerIn> tbssAnswers;
    std::vector<TbssEventIn> tbssEvents;
    TbssStateIn tbss;
    std::map<int, TbssPumpIn> tbssPumps;   // pump_id
    std::map<int, TbssValveIn> tbssValves; // valve_id
    std::map<int, TbssTankIn> tbssTanks;   // tank_id
};

// ---------------------------------------------------------------- outputs
struct SupervisionOut
{
    Stage stage = Stage::Nominal;
    Cause cause = Cause::None;
    Mode mode = Mode::Submerged;
    double sinceContactS = 0.0, stageElapsedS = 0.0;
    bool commExpected = true, t3TriggerSent = false, t3Acknowledged = false, reestablished = false;
};
struct PermitOut
{
    std::array<bool, kPrioCount> tx{}, rx{};
    std::string writer = "supervision"; // "supervision" or "ses_adapter" (under override)
};
struct ChannelOut
{
    Chan channel = Chan::Satcom;
    Avail availability = Avail::Unknown;
    bool powered = false, registered = false, mastDependent = false;
    float quality = 0, rssi = 0, snr = 0, throughput = 0, latencyMs = 0, lossPct = 0;
};
struct ActiveOut
{
    std::vector<Chan> channels;
    uint32_t packetSizeLimit = 0;
    bool selectedBySes = false;
};
struct DeliveryOut
{
    uint32_t messageId = 0;
    Prio priority = Prio::P1;
    Delivery state = Delivery::Queued;
    Chan channel = Chan::Satcom;
    uint8_t retry = 0;
};
struct PipelineOut
{
    std::array<uint32_t, kPrioCount> depth{}, bytes{};
    uint32_t evictions = 0, discardedRx = 0, rejectedTx = 0;
};
struct TriggerOut
{
    bool publish = false; // re-asserted 1 Hz while active, and on entry / clear
    bool active = false;
    uint32_t id = 0;
    double sinceContactS = 0.0;
    std::array<Avail, kChanCount> snapshot{};
};
struct SlotOut { std::string use; uint32_t durationMs; };
struct ScheduleOut
{
    uint8_t unit = 1;
    uint64_t cycleStartUs = 0;
    std::vector<SlotOut> slots;
    bool emissionPermitted = true;
};
struct PowerReqOut
{
    Chan channel = Chan::Satcom;
    bool on = true;
    std::string reason;
};
struct TxOut { Chan channel = Chan::Satcom; Bytes bytes; uint8_t unit = 0; };
struct UplinkOut { uint32_t messageId = 0; Prio priority = Prio::P1; Chan channel = Chan::Satcom; bool authenticated = true; Bytes payload; };
// a ROC TBSS command for the PCS on xl300/comms/tbss_request (CR-DDS-42); kind: TbssRequestKind 0 BALLAST .. 7 RESET
struct TbssRequestOut
{
    uint32_t commandId = 0; // the uplink message id: PCS answers with it on xl300/pcs/command_status
    int kind = 0;
    int section = 0;        // DEBALLAST: MBT group 0..4 (0 = all)
    Chan channel = Chan::Wifi;
    bool authenticated = false;
    Prio priority = Prio::P1;
    uint64_t expiryUs = 0;
};
struct EventOut { int severity = 0; std::string category, code, text; bool active = true; }; // severity 0 info, 1 warning, 2 critical
struct ConfirmOut
{
    bool publish = false;
    uint32_t assertionId = 0;
    bool received = false, achieved = false;
    std::string posture; // ALL_CHANNELS_P0 / ACTIVATING / NO_CHANNEL_AVAILABLE / RELEASED
    uint32_t responseMs = 0;
    std::string deviation;
};
// the override latch kept in non-volatile memory (SRS-COM-SAF-012)
struct LatchRecord
{
    bool asserted = false;
    uint32_t assertionId = 0;
    std::vector<std::string> causes;
    uint64_t assertedTimeUs = 0;
};
struct HealthOut
{
    int state = 0; // 0 OK, 1 DEGRADED, 2 FAULT
    uint16_t faults = 0;
    std::string summary;
    bool timingConfigValid = true, mscs = true;
    std::vector<std::string> faultCodes; // TIMING_CONFIG_INVALID, SES_LINK_FAULT, SES_UNRESPONSIVE, CIPHER_FAULT, RECOVERY_STATUS_STALE ...
};

struct Outputs
{
    SupervisionOut supervision;
    PermitOut permit;
    std::array<ChannelOut, kChanCount> channels{};
    ActiveOut active;
    std::vector<DeliveryOut> deliveries; // state changes of this step
    PipelineOut pipeline;
    TriggerOut trigger;
    std::vector<ScheduleOut> schedules; // both acoustic units
    std::vector<PowerReqOut> powerRequests;
    std::vector<TxOut> tx;
    std::vector<UplinkOut> uplink;
    std::vector<TbssRequestOut> tbssRequests;
    std::vector<EventOut> events;
    ConfirmOut confirm;
    HealthOut health;
    LatchRecord latch;
    bool latchChanged = false;
    bool permitChanged = false, activeChanged = false, scheduleChanged = false;
    std::vector<std::string> records; // log lines (SRS-COM-LOG-001)
};

} // namespace css
