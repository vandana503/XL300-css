#pragma once
// Simulated channel drivers and ROC peer (driver backend "sim"): the non-acoustic channels have no device ICD yet (OPEN_POINTS OP-CSS-01),
// so SATCOM, RF, Wi-Fi, 4G, Mesh and Ethernet (and the acoustic channels with acoustic_loopback) are simulated in process: metrics from the configuration and a control file, power requests
// that take effect after a delay, and a ROC that answers heartbeats and acknowledgements (and can send uplink data). With
// acoustic_loopback the acoustic channels are simulated too (no acoustic_adaptor needed); without it they use xl300/usbl/*.
#include "ConfigLoad.hpp"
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
    bool simulated(Chan c) const { return drv_.backend == "sim" && c != Chan::EmergencyBeacon && (!isAcoustic(c) || drv_.acousticLoopback); }
    bool rocAnswers() const { return rocAnswers_; }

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
    bool rocAnswers_, rocAck_;
    uint64_t lastPollMs_ = 0;
    int lastUplinkSeq_ = 0;
    void settlePower(uint64_t nowMs);
};

} // namespace css
