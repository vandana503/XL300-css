#pragma once
// Simulated channel drivers and ROC peer. A channel is simulated when its driver is "sim" (channelBackend, ConfigLoad.hpp): the channels
// without a device ICD yet (OPEN_POINTS OP-CSS-01: SATCOM, RF, Wi-Fi, 4G, Mesh, Ethernet) and the acoustic channels with acoustic_loopback. A simulated channel has
// metrics from the configuration and the control file, power requests that take effect after a delay, and a ROC that answers heartbeats and acknowledgements
// (roc_answers / roc_ack per channel) and can send uplink data. A channel on "mavlink" or "usbl" is not simulated here.
#include "ConfigLoad.hpp"
#include "RocPeer.hpp"
#include "core/Pipeline.hpp"

#include <array>
#include <vector>

namespace css {

class SimChannels
{
  public:
    SimChannels(const CssConfig &cfg, const DriverConfig &drv);
    void poll(uint64_t nowMs);                             // re-read the control file (once a second)
    void fill(Inputs &in, uint64_t nowMs) const;           // metrics of the simulated channels
    void applyPower(const PowerReqOut &p, uint64_t nowMs); // power request -> powered after the delay
    // a transmission of the core: the ROC peer answers (replies are returned by takeReplies on the next cycle)
    void onTransmit(const TxOut &t, uint64_t nowMs);
    std::vector<RxPacket> takeReplies();
    bool simulated(Chan c) const { return c != Chan::EmergencyBeacon && channelBackend(cfg_, drv_, c) == "sim"; }
    bool anySimulated() const;
    bool rocAnswers(Chan c) const { return rocAnswers_[static_cast<size_t>(c)]; }

  private:
    struct State
    {
        bool up = true, powered = true;
        double quality = 0.9, latencyMs = 200, lossPct = 0;
        bool powerPending = false, powerTarget = true;
        uint64_t powerAtMs = 0;
    };
    CssConfig cfg_;
    DriverConfig drv_;
    TestCipher cipher_;
    Pipeline peer_;
    std::array<State, kChanCount> st_{};
    std::vector<RxPacket> replies_;
    RocPeer rocPeer_;          // the operator console of the simulated MAVLink channels
    uint64_t nextRocHbMs_ = 0;
    std::array<bool, kChanCount> rocAnswers_{}, rocAck_{};
    uint64_t lastPollMs_ = 0;
    int lastUplinkSeq_ = 0;
    void settlePower(uint64_t nowMs);
};

} // namespace css
