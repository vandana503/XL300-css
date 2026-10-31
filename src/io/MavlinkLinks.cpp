#include "MavlinkLinks.hpp"

#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

namespace css {

namespace {
constexpr uint64_t kRetryMs = 5000;
sockaddr_in &asAddr(unsigned char (&raw)[16]) { return *reinterpret_cast<sockaddr_in *>(raw); }
static_assert(sizeof(sockaddr_in) <= 16, "sockaddr_in must fit the peer storage");
} // namespace

MavlinkLinks::MavlinkLinks(const CssConfig &cfg, const DriverConfig &drv) : cfg_(cfg), drv_(drv)
{
    for (const auto &[c, l] : drv_.mavlinkLinks)
    {
        if (channelBackend(cfg_, drv_, c) != "mavlink") // a link entry for a channel that is simulated or not driven is not opened
            continue;
        L s;
        s.learn = l.learnPeer;
        s.enabled = l.enabled;
        links_[c] = s;
    }
}

MavlinkLinks::~MavlinkLinks()
{
    for (auto &[c, l] : links_)
        if (l.fd >= 0)
            ::close(l.fd);
}

bool MavlinkLinks::tryBind(Chan c, L &l, uint64_t nowMs)
{
    const DriverConfig::UdpLink &u = drv_.mavlinkLinks.at(c);
    l.lastTryMs = nowMs ? nowMs : 1;
    auto fail = [&](const std::string &why) {
        if (l.fd >= 0)
        {
            ::close(l.fd);
            l.fd = -1;
        }
        if (l.error != why)
            changes_.push_back(std::string("MAVLink link ") + toName(c) + " not available: " + why + " (retry every " + std::to_string(kRetryMs / 1000) + " s)");
        l.error = why;
        l.bound = false;
        return false;
    };
    l.fd = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (l.fd < 0)
        return fail(std::string("socket: ") + std::strerror(errno));
    ::fcntl(l.fd, F_SETFL, ::fcntl(l.fd, F_GETFL, 0) | O_NONBLOCK);
    const int reuse = 1;
    ::setsockopt(l.fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof reuse);
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(u.platformPort);
    if (u.platformIp == "0.0.0.0")
        a.sin_addr.s_addr = htonl(INADDR_ANY);
    else if (::inet_pton(AF_INET, u.platformIp.c_str(), &a.sin_addr) != 1)
        return fail("platform address is not an IPv4 address: " + u.platformIp);
    if (::bind(l.fd, reinterpret_cast<sockaddr *>(&a), sizeof a) < 0)
        return fail("bind " + u.platformIp + ":" + std::to_string(u.platformPort) + ": " + std::strerror(errno));
    sockaddr_in &peer = asAddr(l.peer);
    peer = sockaddr_in{};
    peer.sin_family = AF_INET;
    peer.sin_port = htons(u.rocPort);
    if (!u.rocIp.empty() && u.rocIp != "auto" && ::inet_pton(AF_INET, u.rocIp.c_str(), &peer.sin_addr) == 1)
        l.havePeer = true;
    else if (!l.learn)
        return fail("ROC address is not an IPv4 address and learn_peer is off: " + u.rocIp);
    l.bound = true;
    l.error.clear();
    changes_.push_back(std::string("MAVLink link ") + toName(c) + " bound " + u.platformIp + ":" + std::to_string(u.platformPort) +
                       (l.havePeer ? " ROC " + u.rocIp + ":" + std::to_string(u.rocPort) : std::string(" ROC learned from its first frame")));
    return true;
}

int MavlinkLinks::open(uint64_t nowMs)
{
    int bound = 0;
    for (auto &[c, l] : links_)
    {
        if (!l.enabled)
        {
            changes_.push_back(std::string("MAVLink link ") + toName(c) + " disabled in the configuration");
            continue;
        }
        bound += tryBind(c, l, nowMs) ? 1 : 0;
    }
    return bound;
}

void MavlinkLinks::poll(uint64_t nowMs, Inputs &in)
{
    for (auto &[c, l] : links_)
    {
        ChannelIn &m = in.channels[static_cast<size_t>(c)];
        m.present = true;
        m.rxTick = nowMs;
        if (!l.enabled)
        {
            m.powered = m.registered = false; // a link that is switched off is an unpowered channel: UNAVAILABLE
            m.quality = 0.0f;
            continue;
        }
        if (!l.bound && nowMs >= l.lastTryMs && nowMs - l.lastTryMs >= kRetryMs)
            tryBind(c, l, nowMs);
        if (l.bound && l.fd >= 0)
            for (int n = 0; n < 256; ++n)
            {
                uint8_t buf[2048];
                sockaddr_in from{};
                socklen_t len = sizeof from;
                const ssize_t got = ::recvfrom(l.fd, buf, sizeof buf, 0, reinterpret_cast<sockaddr *>(&from), &len);
                if (got <= 0)
                    break;
                l.lastRxMs = nowMs ? nowMs : 1;
                if (l.learn)
                {
                    asAddr(l.peer) = from; // the ROC is answered where it was last heard
                    l.havePeer = true;
                }
                in.rx.push_back({c, Bytes(buf, buf + got)});
            }
        const uint64_t window = static_cast<uint64_t>(cfg_.mav.linkTimeoutS * 1000.0);
        const bool heard = l.lastRxMs && nowMs >= l.lastRxMs && nowMs - l.lastRxMs <= window;
        const bool failing = l.lastErrMs && nowMs >= l.lastErrMs && nowMs - l.lastErrMs <= window;
        m.powered = l.bound;
        m.registered = l.bound;
        m.quality = !l.bound ? 0.0f : failing ? 0.05f : heard ? 0.9f : 0.3f; // usable but unproven until the ROC is heard
        m.latencyMs = 50.0f;
        m.lossPct = 0.0f;
    }
}

bool MavlinkLinks::send(Chan c, const Bytes &frame, uint64_t nowMs)
{
    auto it = links_.find(c);
    if (it == links_.end() || !it->second.bound || it->second.fd < 0 || !it->second.havePeer || frame.empty())
        return false;
    L &l = it->second;
    const ssize_t n = ::sendto(l.fd, frame.data(), frame.size(), 0, reinterpret_cast<const sockaddr *>(l.peer), sizeof(sockaddr_in));
    if (n < 0)
    {
        ++sendErrors_;
        l.lastErrMs = nowMs ? nowMs : 1; // marks the link as failing for one window
        return false;
    }
    return true;
}

uint64_t MavlinkLinks::lastRxMs(Chan c) const
{
    auto it = links_.find(c);
    return it == links_.end() ? 0 : it->second.lastRxMs;
}

MavlinkLinks::State MavlinkLinks::state(Chan c) const
{
    auto it = links_.find(c);
    if (it == links_.end() || !it->second.enabled)
        return State::Disabled;
    return it->second.bound ? State::Bound : State::Failed;
}

std::string MavlinkLinks::detail(Chan c) const
{
    auto it = links_.find(c);
    if (it == links_.end() || !it->second.enabled)
        return "disabled";
    if (it->second.bound)
        return "bound " + drv_.mavlinkLinks.at(c).platformIp + ":" + std::to_string(drv_.mavlinkLinks.at(c).platformPort);
    return it->second.error;
}

int MavlinkLinks::failedLinks() const
{
    int n = 0;
    for (const auto &[c, l] : links_)
        n += (l.enabled && !l.bound) ? 1 : 0;
    return n;
}

std::vector<std::string> MavlinkLinks::takeChanges()
{
    std::vector<std::string> out;
    out.swap(changes_);
    return out;
}

} // namespace css
