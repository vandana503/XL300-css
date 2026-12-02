#pragma once
// PlatformSim - the platform around css, simulated in the css process (bench, SIL, ROC integration without the other XL300 nodes).
// It is what tools/css_tester plays on the DDS bus, but in process and without DDS: css runs alone and a real ROC (or roc_sim) can be
// connected to it. It is off by default (platform_sim.enabled, or CSS_PLATFORM_SIM=1) and css_tester stays the tool when the bus is used.
//
//   plays the TMS   mission context (segment, COMM_EXPECTED), the reports STATUS / HEALTH / PROPULSION that become OVERVIEW_DATA,
//                   HEALTH_STATUS_DATA and PROPULSION_STATUS on the ROC link, and the answer CMD_RESULT to every ROC command (COMMAND_ACK)
//   plays the TBSS  trim and ballast: the MBT vents / HPA blow and the VBT pumps follow the ROC commands (TBSS_OPERATION), the tank levels move,
//                   and the state goes out as the report TBSS (TBSS_DATA, msg 181)
//   plays the PC / SES / navigation   recovery status, SES override (not asserted; optional automatic answer to LOC_T3_TRIGGER), position
// Pure logic like the core: no DDS, no clock, no threads, no sockets. The caller passes the time and applies the result to Inputs.
// Time of the platform: the reports are written into Inputs.requests exactly like a TMS sample read from xl300/tms/comms_request.
#include "Types.hpp"

#include <nlohmann/json.hpp>

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace css {

struct PlatformSimConfig
{
    bool enabled = true;
    // mission context of the TMS (default: OM_13 standby, the Wi-Fi link is usable in the harbour policy)
    int segment = 13;
    bool commExpected = true;
    std::string discretion = "OPEN";
    // position (navigation and STATUS)
    double lat = 13.2, lon = 80.3;
    bool navValid = true;
    // control mode of the ROC in the reports: STANDBY, MANUAL or AUTONOMOUS (an accepted SET_MODE changes it)
    std::string controlMode = "STANDBY";
    // what the simulation feeds (a feed that is off is a source that is absent or silent, as with css_tester feed=false)
    bool feedMission = true, feedRecovery = true, feedSes = true, feedNav = true;
    bool feedStatus = true, feedHealth = true, feedTbss = true, feedHSS = true;
    int reportPeriodMs = 1000;    // STATUS / HEALTH / PROPULSION (1 Hz like the TMS), also TBSS while nothing moves
    int tbssMovingPeriodMs = 250; // TBSS while a tank is moving
    // TMS model: answers every ROC command with a CMD_RESULT
    bool tmsAnswers = true;
    std::vector<std::string> refuse; // command names (START, ABORT, SET_MODE, TBSS_OPERATION ...) the TMS refuses
    // SES model: acknowledges LOC_T3_TRIGGER by asserting the override. Off: the override stays NOT_ASSERTED (an assertion latches css in Emergency)
    bool sesAuto = false;
    double sesDelayS = 2.0;
    // PC model: the safe loiter runs in LOC-T2 / LOC-T3 and completes after this
    bool pcsAuto = true;
    double loiterS = 5.0;
    // JSON overrides merged over simulated reports. HSS report generation belongs here;
    // MAVLink message encoding/decoding belongs to MavlinkGateway.
    std::string statusJson, healthJson, propulsionJson, finAngleJson, hydraulicJson, supplyPressureJson, returnPressureJson;
    // TBSS model
    double mbtFlowLps = 12.0; // litres per second through a pair of MBT while a vent is open (flood) or HPA is blown (empty)
    double vbtFlowLps = 3.0;  // litres per second of the VBT pump
    double initialMbtL = 0.0;
    std::array<double, 2> initialVbtL{{57.0, 42.0}}; // forward, aft (46 % and 34 % of 124 L as the ROC board starts)
    bool hpaAvailable = true, pumpAvailable = true;
    bool tankSensingOk = true, valveFeedbackOk = true;

    // "platform_sim" of the configuration file; keys that are not listed keep the defaults above. Throws std::runtime_error on a wrong value.
    static PlatformSimConfig fromJson(const nlohmann::json &j);
};

constexpr double kMbtCapacityL = 134.0; // litres of one MBT (TBSS_DATA MBT_capacity 0 .. 134)
constexpr double kVbtCapacityL = 124.0; // litres of one VBT

// state of the trim and ballast system (the content of TBSS_DATA)
struct TbssState
{
    enum class Vbt { Idle, PumpIn, PumpOut, BowUp, BowDown };
    std::array<double, 8> mbtL{};          // MBT-1 PORT, MBT-1 STBD, MBT-2 PORT ... MBT-4 STBD
    std::array<double, 2> vbtL{};          // VBT forward, aft
    std::array<bool, 4> vent{};            // vent of pair 1 .. 4 open
    std::array<bool, 4> hpa{};             // HPA blow of pair 1 .. 4 running
    Vbt vbt = Vbt::Idle;
    double draftM = 1.33, freeboardM = 0.27;
};

class PlatformSim
{
  public:
    explicit PlatformSim(PlatformSimConfig cfg);
    bool enabled() const { return cfg_.enabled; }
    const PlatformSimConfig &config() const { return cfg_; }
    const TbssState &tbss() const { return tbss_; }
    const std::string &controlMode() const { return controlMode_; }

    // Before the core step: moves the tanks, refreshes the source samples of Inputs (mission 1 Hz, SES 10 Hz, ...) and adds the reports and the
    // command results as TMS requests. nowMs is the steady tick of the core, nowUs the UTC time.
    void fill(Inputs &in, uint64_t nowMs, uint64_t nowUs);
    // After the core step: reads the ROC commands the core passed to the TMS (Outputs.uplink) and answers them, follows the LoC stage and the trigger.
    void observe(const Outputs &o, uint64_t nowMs);
    // lines for the log (commands received, results given); emptied by the call
    std::vector<std::string> takeRecords();
    // the JSON text of the TBSS report of the present state (what fill() queues)
    std::string tbssReport() const;

  private:
    void answer(const UplinkOut &u);
    std::string applyTbss(const nlohmann::json &cmd, std::string &detail); // "ACCEPTED" or "REFUSED"
    void advanceTbss(double dtS);
    void updateSeaLevel();
    void queueReport(const nlohmann::json &j, int priority, Inputs &in);
    bool tbssMoving() const { return moving_; }

    PlatformSimConfig cfg_;
    bool moving_ = false;
    TbssState tbss_;
    std::string controlMode_;
    uint32_t nextReport_ = 700000;
    uint64_t lastFillMs_ = 0, nextSlowMs_ = 0, nextFastMs_ = 0, nextReportMs_ = 0, nextTbssMs_ = 0;
    bool tbssDirty_ = true;
    std::vector<std::string> results_; // CMD_RESULT texts waiting for the next fill
    std::vector<std::string> records_;
    // models
    std::string safeLoiter_ = "NOT_STARTED";
    double stageT2SinceS_ = -1.0, triggerSinceS_ = -1.0;
    bool sesLatched_ = false, locT3_ = false;
    uint32_t sesId_ = 0, nextSesId_ = 1;
    std::vector<std::string> sesCauses_;
    Stage stage_ = Stage::Nominal;
    uint64_t nowMs_ = 0;
};

} // namespace css
