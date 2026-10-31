#pragma once
// MavlinkLinks - the UDP sockets of the MAVLink ROC channels (Wi-Fi, direct Ethernet, RF with Ethernet pass-through): one socket per channel,
// bound to the platform address, frames to and from the ROC. POSIX sockets (the target is Linux).
//   enabled false   the link is not opened (a vehicle without that interface); the channel is reported unpowered, so UNAVAILABLE
//   bind failure    (interface down, address not on this node): logged, the channel is UNAVAILABLE and the bind is retried every few seconds;
//                   css keeps running, a missing network never stops the communication subsystem
//   state           bound = powered and registered; quality is high while a ROC frame arrived within the link time-out, low (but usable)
//                   before the ROC was heard
#include "ConfigLoad.hpp"

#include <map>

namespace css {

class MavlinkLinks
{
  public:
    MavlinkLinks(const CssConfig &cfg, const DriverConfig &drv);
    ~MavlinkLinks();
    MavlinkLinks(const MavlinkLinks &) = delete;
    MavlinkLinks &operator=(const MavlinkLinks &) = delete;

    // first attempt for every enabled link; never fails (the failures are in status()); returns the number of links bound
    int open(uint64_t nowMs = 0);
    void poll(uint64_t nowMs, Inputs &in);         // retries failed binds, receives waiting datagrams into in.rx, sets the channel metrics
    bool send(Chan c, const Bytes &frame, uint64_t nowMs); // to the ROC of that channel; false when there is no peer yet or the send failed
    bool handles(Chan c) const { return links_.count(c) != 0; }
    uint64_t lastRxMs(Chan c) const;
    uint64_t sendErrors() const { return sendErrors_; }

    enum class State { Disabled, Bound, Failed };
    State state(Chan c) const;
    std::string detail(Chan c) const;              // "disabled", "bound 192.168.0.10:1245" or the reason of the failure
    int failedLinks() const;                       // enabled links that are not bound
    std::vector<std::string> takeChanges();        // log lines about bind / failure transitions since the last call

  private:
    struct L
    {
        int fd = -1;
        unsigned char peer[16] = {0}; // sockaddr_in
        bool havePeer = false, learn = false, bound = false, enabled = true;
        uint64_t lastRxMs = 0, lastErrMs = 0, lastTryMs = 0;
        std::string error;
    };
    bool tryBind(Chan c, L &l, uint64_t nowMs);
    CssConfig cfg_;
    DriverConfig drv_;
    std::map<Chan, L> links_;
    std::vector<std::string> changes_;
    uint64_t sendErrors_ = 0;
};

} // namespace css
