#pragma once
// RocPeer - the operator console side of the MAVLink ROC link, for the simulated drivers (SimChannels) and the bench tool tools/roc_sim.
// Builds the frames a ROC / GCS sends (heartbeat, commands, mission upload) and decodes the frames it receives from css, with optional
// MAVLink 2 signing. Not part of the vehicle software.
#include "core/Types.hpp"

#include <memory>
#include <string>
#include <vector>

namespace css {

class RocPeer
{
  public:
    explicit RocPeer(const std::string &signingKeyHex = std::string(), uint8_t systemId = 255, uint8_t componentId = 190, uint8_t vehicleSystem = 1);
    ~RocPeer();
    RocPeer(const RocPeer &) = delete;
    RocPeer &operator=(const RocPeer &) = delete;

    Bytes heartbeat();
    Bytes command(uint16_t command, float p1 = 0, float p2 = 0, float p3 = 0, float p4 = 0, float p5 = 0, float p6 = 0, float p7 = 0);
    Bytes semiAuto(float yawDeg, float depthM, float speedMps, uint16_t timeS);
    Bytes ftp(uint8_t opcode, uint8_t session, uint16_t seq, uint32_t offset, const Bytes &data);
    // a whole mission file as FTP frames (create, write chunks, terminate)
    std::vector<Bytes> uploadFile(const std::string &name, const std::string &content);

    // decoded frames of the vehicle as one JSON text each (heartbeat, command_ack, overview, health, propulsion, ftp, other)
    std::vector<std::string> describe(const Bytes &raw);

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace css
