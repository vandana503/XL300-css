#include "Types.hpp"

namespace css {

const char *toName(Chan c)
{
    switch (c)
    {
    case Chan::Satcom: return "SATCOM";
    case Chan::Wifi: return "WIFI";
    case Chan::Cellular4g: return "CELLULAR_4G";
    case Chan::RfMesh: return "RF_MESH";
    case Chan::Ethernet: return "ETHERNET";
    case Chan::Acoustic1: return "ACOUSTIC_1";
    case Chan::Acoustic2: return "ACOUSTIC_2";
    case Chan::EmergencyBeacon: return "EMERGENCY_BEACON";
    default: return "?";
    }
}

bool chanFromName(const std::string &s, Chan &out)
{
    if (s == "RF_LOS" || s == "MESH") // the names before contract 3.10.0: one medium, RF_MESH
    {
        out = Chan::RfMesh;
        return true;
    }
    for (int i = 0; i < kChanCount; ++i)
        if (s == toName(static_cast<Chan>(i)))
        {
            out = static_cast<Chan>(i);
            return true;
        }
    return false;
}

bool isWireless(Chan c) { return c != Chan::Ethernet && c != Chan::EmergencyBeacon; }
// The antennas of Wi-Fi, RF, cellular and SATCOM are on one fixed mast that nobody operates (contract DEC-43): "mast dependent" means usable only while
// the vehicle is surfaced (the antenna is above the waterline then), never that a mast must be deployed.
bool isMastDependent(Chan c)
{
    return c == Chan::Satcom || c == Chan::Wifi || c == Chan::Cellular4g || c == Chan::RfMesh;
}
bool isAcoustic(Chan c) { return c == Chan::Acoustic1 || c == Chan::Acoustic2; }

const char *toName(Avail a)
{
    switch (a)
    {
    case Avail::Available: return "AVAILABLE";
    case Avail::Degraded: return "DEGRADED";
    case Avail::Unavailable: return "UNAVAILABLE";
    case Avail::Unknown: return "UNKNOWN";
    }
    return "?";
}

const char *toName(Stage s)
{
    switch (s)
    {
    case Stage::Nominal: return "NOMINAL";
    case Stage::T1: return "LOC-T1";
    case Stage::T2: return "LOC-T2";
    case Stage::T3: return "LOC-T3";
    }
    return "?";
}

const char *toName(Cause c)
{
    switch (c)
    {
    case Cause::None: return "NONE";
    case Cause::TimerT1: return "TIMER_T_LOC_1";
    case Cause::TimerT2: return "TIMER_T_LOC_2";
    case Cause::FallbackExhausted: return "FALLBACK_EXHAUSTED";
    case Cause::SafeLoiterCompleted: return "SAFE_LOITER_COMPLETED";
    }
    return "?";
}

const char *toName(Mode m)
{
    switch (m)
    {
    case Mode::Harbour: return "HARBOUR";
    case Mode::SurfaceTransit: return "SURFACE_TRANSIT";
    case Mode::Submerged: return "SUBMERGED";
    case Mode::Covert: return "COVERT_PATROL";
    case Mode::Popup: return "POPUP";
    case Mode::Recovery: return "RECOVERY";
    case Mode::Emergency: return "EMERGENCY";
    }
    return "?";
}

const char *toName(Delivery d)
{
    switch (d)
    {
    case Delivery::Queued: return "QUEUED";
    case Delivery::AwaitingAck: return "AWAITING_ACK";
    case Delivery::Delivered: return "DELIVERED";
    case Delivery::Retry: return "RETRY";
    case Delivery::Failed: return "FAILED";
    case Delivery::Expired: return "EXPIRED";
    }
    return "?";
}

// SAD defaults: Table 2 (channel usage policy), 6.3 / SRS-COM-SAF-009 (emergency order), Table 4 (timers, set in the member initialisers)
CssConfig::CssConfig()
{
    using C = Chan;
    policy[Mode::Harbour] = {C::Wifi, C::RfMesh, C::Ethernet};
    policy[Mode::SurfaceTransit] = {C::Satcom, C::RfMesh};
    policy[Mode::Submerged] = {C::Acoustic1, C::Acoustic2};
    policy[Mode::Covert] = {};
    policy[Mode::Popup] = {C::Satcom};
    policy[Mode::Recovery] = {C::Satcom, C::RfMesh, C::Wifi, C::Cellular4g};
    emergencySurfaced = {C::Satcom, C::RfMesh, C::Cellular4g, C::Wifi};
    emergencySubmerged = {C::Acoustic1, C::Acoustic2};
    emergencyHoldS.fill(30.0); // t_activation_s: a channel must be confirmed for this long before it transmits for the override
    mtu = {256, 1400, 1400, 1400, 1400, 900, 900, 64};          // Iridium SBD-class burst, IP links, acoustic frame
    bitrate = {2400, 5e7, 1e7, 1e6, 1e8, 1000, 1000, 100};
    acousticSlots = {{"POSITIONING", 2000}, {"MESSAGING", 2000}, {"IDLE", 1000}};
}

} // namespace css
