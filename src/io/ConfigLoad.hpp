#pragma once
#include "core/PlatformSim.hpp"
#include "core/Types.hpp"

#include <optional>
#include <set>
#include <string>

namespace css {

// Channel driver layer settings. Every channel runs on one driver (channelBackend):
//   sim       simulated in process (bench, SIL, tests): metrics from drivers.channels and the control file, a ROC that answers
//   none      no driver: the channel stays UNKNOWN
//   mavlink   real UDP link of a MAVLink channel (drivers.mavlink.links)
//   usbl      acoustic channel on xl300/usbl/* of the acoustic_adaptor
// drivers.channels.<NAME>.backend sets it per channel. Without it the defaults apply: drivers.backend (sim or none) for the IP-less
// channels, mavlink for a MAVLink channel when drivers.mavlink.enabled, and for an acoustic channel sim with acoustic_loopback, else usbl.
// The configuration file has two layouts: media / sim / mavlink (current: every medium in "media" with enabled, protocol and backend) and the
// older drivers / mavlink.channels, which is still read. The media layout is translated into the older one before it is parsed (mediaToLegacy).
// roc_answers / roc_ack (defaults for every channel, drivers.channels.<NAME> overrides) control the simulated ROC.
struct DriverConfig
{
    std::string backend = "sim";
    std::string controlFile = "/tmp/css_sim.json"; // re-read once a second: channel states and ROC behaviour (tools/css_tester)
    bool rocAnswers = true, rocAck = true, acousticLoopback = true;
    struct Sim { bool up = true; double quality = 0.9, latencyMs = 200, lossPct = 0; };
    // UDP sockets of the MAVLink channels (real ROC link): bound to the platform address, the ROC at roc (or learned from its first frame)
    struct UdpLink { std::string platformIp = "0.0.0.0"; uint16_t platformPort = 1245; std::string rocIp = "127.0.0.1"; uint16_t rocPort = 1234; bool learnPeer = false; bool enabled = true; };
    bool mavlinkEnabled = false;  // default for the MAVLink channels: false simulated (SimChannels, ROC heartbeats), true real UDP links
    std::map<Chan, UdpLink> mavlinkLinks;
    struct ChannelSetting { std::string backend; std::optional<bool> rocAnswers, rocAck; }; // empty / unset: the default applies
    std::map<Chan, ChannelSetting> settings;
    std::map<Chan, Sim> channels;
    std::set<Chan> disabled; // media.<NAME>.enabled false (or a MAVLink medium while mavlink.enabled is false): no driver, no link, not in a policy
};

struct AppConfig
{
    CssConfig core;
    DriverConfig drivers;
    // "platform_sim": the TMS, the trim and ballast system, the SES, the PC and the navigation simulated inside css (core/PlatformSim.hpp).
    // Off by default; CSS_PLATFORM_SIM=1 / 0 overrides "enabled". Use it instead of tools/css_tester, not together with it.
    PlatformSimConfig platform;
};

// the driver of a channel: "sim", "none", "mavlink" or "usbl" (see above)
std::string channelBackend(const CssConfig &cfg, const DriverConfig &drv, Chan c);
bool channelRocAnswers(const DriverConfig &drv, Chan c);
bool channelRocAck(const DriverConfig &drv, Chan c);
bool channelEnabled(const DriverConfig &drv, Chan c);
// at least one channel runs on a real UDP link (MavlinkLinks is needed)
bool anyMavlinkLink(const CssConfig &cfg, const DriverConfig &drv);

AppConfig loadConfig(const std::string &path);
AppConfig parseConfig(const std::string &text);

} // namespace css
