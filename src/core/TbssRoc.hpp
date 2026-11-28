#pragma once
// TbssRoc - the ROC TBSS commands and the TBSS telemetry for the ROC (CR-DDS-42, DEC-46; payload schema docs/TMS_PAYLOADS.md section 9).
// Decision of 26 Nov 2026: the ROC TBSS commands go ROC <-> css <-> PCS -> TBSS, the TMS is not in the path. No DDS, no clock.
//   uplink     ROC JSON command {"cmd": BALLAST | DEBALLAST | VBT_WATER_IN | VBT_WATER_OUT | VBT_NOSE_UP | VBT_NOSE_DOWN | STOP_BALLAST | RESET_TBSS}
//              (from the MAVLink gateway, or the payload of a unified packet) -> TbssRequestOut for xl300/comms/tbss_request; STOP_BALLAST class P0,
//              the others P1. The command never reaches the TMS.
//   answers    xl300/pcs/command_status of the request -> CMD_RESULT unit (COMMAND_ACK on a MAVLink channel): RECEIVED / ACCEPTED / EXECUTING give
//              IN_PROGRESS (with the progress of the TBSS operation), COMPLETED gives ACCEPTED, REJECTED gives REFUSED (DENIED), the others FAILED.
//              While the TBSS runs the operation an IN_PROGRESS follows every state change and every half command time-out (the ROC command stays open).
//   telemetry  xl300/tbss/state -> TBSS_STATE (P1); pump_state -> TBSS_PUMPS, valve_state -> TBSS_VALVES, tank_state -> TBSS_TANKS (P2);
//              xl300/tbss/event -> TBSS_EVENT (P1 from DEGRADED, else P2). On a MAVLink channel (Wi-Fi, RF mesh): on change and refreshed;
//              on a slow channel (SATCOM, cellular, acoustic): TBSS_STATE on a change of the state only and TBSS_EVENT from DEGRADED.
#include "Types.hpp"

#include <map>
#include <string>
#include <vector>

namespace css {

// TbssRequestKind 0 BALLAST .. 7 RESET against the ROC command names of the payload schema
const char *tbssCommandName(int kind);         // BALLAST, DEBALLAST, VBT_WATER_IN, VBT_WATER_OUT, VBT_NOSE_UP, VBT_NOSE_DOWN, STOP_BALLAST, RESET_TBSS
int tbssKindOfCommand(const std::string &cmd); // -1: not a TBSS command (STOP and RESET are accepted as aliases)
const char *tbssStateName(int s);              // TbssStateKind
const char *tbssSubStateName(int s);           // TbssSubState
const char *pumpStateName(int s);              // PumpStateKind
const char *valvePositionName(int p);          // ValvePositionKind
const char *severityName(int s);               // Severity

class TbssRoc
{
  public:
    explicit TbssRoc(const CssConfig &cfg) : cfg_(cfg) {}

    struct Parsed
    {
        bool tbss = false;    // the payload is a ROC TBSS command (it does not go to the TMS)
        bool forward = false; // a TbssRequest for the PCS follows (false: refused here, a CMD_RESULT REFUSED / UNSUPPORTED is queued)
        TbssRequestOut request;
    };
    // a command of the ROC. messageId: the id the ROC knows (gateway uplink id on a MAVLink channel, the packet message id on a unified one).
    // mavlink: the gateway keeps the ROC command open under this id, so it is also the command id of the request.
    Parsed fromRoc(uint32_t messageId, bool mavlink, Chan channel, bool authenticated, const Bytes &payload, uint64_t nowMs, uint64_t nowUs);

    struct Unit
    {
        Prio priority = Prio::P1;
        std::string json;
    };
    // one step: PCS answers, keep-alive of the open ROC commands, telemetry. rich = the active channel is a MAVLink channel.
    void step(const Inputs &in, bool rich, std::vector<Unit> &units, std::vector<std::string> &records);
    size_t openCommands() const { return open_.size(); }

  private:
    struct Open
    {
        uint32_t rocMessage = 0;
        int kind = 0;
        Prio priority = Prio::P1;
        uint64_t openedMs = 0, lastAckMs = 0;
        bool accepted = false; // PCS answered RECEIVED / ACCEPTED / EXECUTING
        std::string lastSig;   // TBSS state signature of the last IN_PROGRESS
    };
    const CssConfig &cfg_;
    std::map<uint32_t, Open> open_; // command id of the request
    std::vector<Unit> queued_;      // refusals of fromRoc, sent at the next step
    uint32_t nextUnifiedId_ = 0xA0000001u;
    std::string stateSig_, slowSig_, pumpSig_, valveSig_, tankSig_;
    uint64_t lastStateMs_ = 0;
    bool haveState_ = false;

    std::string result(const Open &o, uint32_t commandId, const std::string &word, const std::string &detail, const TbssStateIn &t) const;
    static int progress(const TbssStateIn &t);
    static bool running(const TbssStateIn &t);
};

} // namespace css
