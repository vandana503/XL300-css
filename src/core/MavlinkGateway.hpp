#pragma once
// MavlinkGateway - the ROC link protocol of the IP channels (Wi-Fi, direct Ethernet, RF with Ethernet pass-through): MAVLink 2 with the
// XL300 dialect (third_party/mavlink). SRS-COM-IF-010: Comms is the only gateway between the ROC and the vehicle; ROC traffic is translated
// to and from contract data, no ROC-side participant joins the bus.
//
//   downlink  the application data units of the TMS (JSON reports on xl300/tms/comms_request) -> MAVLink frames
//               STATUS, ENERGY, PHASE, WAYPOINT -> OVERVIEW_DATA     HEALTH -> HEALTH_STATUS_DATA     PROPULSION -> PROPULSION_STATUS
//               TBSS -> TBSS_DATA (trim and ballast: MBT vents / levels, VBT valves / levels, draft, freeboard, system status)
//               FIN_ANGLE -> FIN_ANGLE; HYDRAULIC_STATUS -> HYDRAULIC_STATUS
//               SUPPLY_PRESSURE / RETURN_PRESSURE -> SCALED_PRESSURE / SCALED_PRESSURE2
//               CMD_RESULT -> COMMAND_ACK (of the ROC command with that uplink message id)
//   uplink    MAVLink frames from the ROC -> JSON commands for the TMS (xl300/comms/uplink), {"cmd": ...}
//               COMMAND_LONG: DO_SET_MODE, MISSION_START, MISSION_ABORT, REQUEST_ACTION, SHUTDOWN, DROP_WEIGHT; SEMI_AUTO_DATA;
//               COMMAND_LONG SET_DO_MBT_OPERATION / SET_DO_VBT_OPERATION (standby only) -> {"cmd":"TBSS_OPERATION","system":"MBT"|"VBT","param1","param2","param3"}
//               FILE_TRANSFER_PROTOCOL (mission file upload) -> {"cmd":"MISSION_LOAD","mission":{...}}
//   local     HEARTBEAT (link liveness: the ROC heartbeat is the end-to-end exchange), SET_MESSAGE_INTERVAL, REQUEST_MESSAGE
// No sockets and no clock: bytes in, frames out, time as argument. One instance serves all MAVLink channels.
#include "Types.hpp"

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace css {

class MavlinkGateway
{
  public:
    explicit MavlinkGateway(MavlinkConfig cfg);
    ~MavlinkGateway();
    MavlinkGateway(const MavlinkGateway &) = delete;
    MavlinkGateway &operator=(const MavlinkGateway &) = delete;

    void setTime(uint64_t nowMs, uint64_t nowUs) { nowMs_ = nowMs; nowUs_ = nowUs; }
    bool valid() const { return error_.empty(); }
    const std::string &error() const { return error_; }

    // one command for the TMS: JSON text, class, id (the TMS echoes it as "msg" in CMD_RESULT)
    struct UplinkAdu
    {
        uint32_t messageId = 0;
        Prio priority = Prio::P1;
        bool authenticated = false;
        std::string text;
    };
    struct Rx
    {
        int rocHeartbeats = 0;
        std::vector<UplinkAdu> uplink;
        std::vector<Bytes> replies; // to send back on the same channel (COMMAND_ACK, FTP)
        std::vector<std::string> records;
        int badFrames = 0, badSignatures = 0, unsupported = 0;
        std::vector<UplinkAdu> tbssOperations;
    };
    Rx receive(Chan channel, const Bytes &raw);

    struct Down
    {
        std::vector<Bytes> frames;
        bool mapped = false; // false: the unit has no MAVLink message in the dialect
        std::string type;    // the "t" of the unit
        std::string note;    // a record for the log (for example a CMD_RESULT that is not sent), empty = none
    };
    Down downlink(Chan channel, const Bytes &adu);
    // Decode MAVLink 2 frames for debug logging (including the HSS telemetry fields).
    static std::string describe(const Bytes &frame);
    Bytes heartbeat(Chan channel, bool emergency);
    // P0 emergency transmission under an SES override: OVERVIEW_DATA with the last valid position and the causes
    Bytes emergency(Chan channel, uint32_t assertionId, const std::vector<std::string> &causes, bool havePosition, double lat, double lon);
    // command time-outs: COMMAND_ACK FAILED for a ROC command the TMS did not answer
    struct Timed
    {
        Chan channel;
        Bytes frame;
    };
    std::vector<Timed> tick();

    uint64_t lastRocHeartbeatMs(Chan c) const;
    uint64_t rocHeartbeats() const { return totalRocHeartbeats_; }
    int mode() const { return mode_; }
    uint32_t unmappedUnits() const { return unmapped_; }

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    MavlinkConfig cfg_;
    std::string error_;
    uint64_t nowMs_ = 0, nowUs_ = 0;
    uint64_t totalRocHeartbeats_ = 0;
    int mode_ = 0; // MAV_MODE of the vehicle as accepted by the TMS
    uint32_t unmapped_ = 0;
    std::array<uint64_t, kChanCount> lastRocHb_{};
    bool modeKnown_ = false;
};

} // namespace css
