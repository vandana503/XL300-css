#include "MavlinkGateway.hpp"

#include "common/mavlink.h"

#include <algorithm>
#include <cctype>
#include <set>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace css {

namespace {

bool acceptUnsignedYes(const mavlink_status_t *, uint32_t) { return true; }
bool acceptUnsignedNo(const mavlink_status_t *, uint32_t) { return false; }

constexpr uint8_t kFtpTerminate = 1, kFtpReset = 2, kFtpCreate = 6, kFtpWrite = 7, kFtpAck = 128, kFtpNak = 129;
constexpr uint8_t kFtpErrFail = 1, kFtpErrFailErrno = 2, kFtpErrInvalidSession = 4, kFtpErrUnknownCommand = 7;

#pragma pack(push, 1)
struct FtpHeader
{
    uint16_t seq;
    uint8_t session, opcode, size, reqOpcode, burstComplete, padding;
    uint32_t offset;
};
#pragma pack(pop)
static_assert(sizeof(FtpHeader) == 12, "MAVLink FTP header");

const char *modeName(int m)
{
    switch (m)
    {
    case 0: return "STANDBY";
    case 1: return "MANUAL";
    case 2: return "SEMI_AUTO";
    case 3: return "AUTO";
    case 4: return "PLC";
    default: return nullptr;
    }
}

// ROC control modes (OVERVIEW_DATA.control_mode / autonomy_status use the enum AUTONOMY_STATUS: 0 unknown, 1 manual, 2 autonomous, 3 standby) against
// the MAV_MODE of the commands and of the heartbeat (0 standby, 1 manual, 2 semi-auto, 3 auto, 4 PLC). Semi-auto is not available at platform level
// (the TMS refuses it) and PLC has no ROC meaning, so both have no AUTONOMY_STATUS value.
uint16_t autonomyOfMavMode(int m)
{
    switch (m)
    {
    case 0: return 3;
    case 1: return 1;
    case 3: return 2;
    default: return 0;
    }
}

int mavModeOfAutonomy(int a)
{
    switch (a)
    {
    case 3: return 0;
    case 1: return 1;
    case 2: return 3;
    default: return -1;
    }
}

// "control_mode" / "autonomy_status" of a TMS report: a name (STANDBY, MANUAL, AUTONOMOUS or AUTO, UNKNOWN) or the AUTONOMY_STATUS number; -1 = not a value
int autonomyOfJson(const json &v)
{
    if (v.is_number_integer())
        return v.get<int>() >= 0 && v.get<int>() <= 3 ? v.get<int>() : -1;
    if (!v.is_string())
        return -1;
    std::string n = v.get<std::string>();
    for (char &c : n)
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    if (n == "UNKNOWN") return 0;
    if (n == "MANUAL") return 1;
    if (n == "AUTONOMOUS" || n == "AUTO") return 2;
    if (n == "STANDBY") return 3;
    return -1;
}

uint16_t commandOfName(const std::string &c)
{
    if (c == "START") return MAV_CMD_MISSION_START;
    if (c == "ABORT") return MAV_CMD_MISSION_ABORT;
    if (c == "SET_MODE") return MAV_CMD_DO_SET_MODE;
    if (c == "HOLD" || c == "FLOAT" || c == "SURFACE" || c == "GOTO") return MAV_CMD_REQUEST_ACTION;
    if (c == "SHUTDOWN") return MAV_CMD_SHUTDOWN;
    if (c == "DROP_WEIGHT") return MAV_CMD_DROP_WEIGHT;
    return 0;
}

// The words of CMD_RESULT.result (TMS) against MAV_RESULT. IN_PROGRESS is not final: the command stays open until a final result follows.
//   ACCEPTED DONE OK COMPLETED            -> ACCEPTED
//   IN_PROGRESS RECEIVED STARTED          -> IN_PROGRESS (more results follow)
//   REFUSED REJECTED DENIED               -> DENIED
//   UNSUPPORTED                           -> UNSUPPORTED
//   BUSY TEMPORARILY_REJECTED             -> TEMPORARILY_REJECTED
//   anything else (FAILED, TIMED_OUT, ...) -> FAILED
uint8_t resultOf(const std::string &r)
{
    if (r == "ACCEPTED" || r == "DONE" || r == "OK" || r == "COMPLETED") return MAV_RESULT_ACCEPTED;
    if (r == "IN_PROGRESS" || r == "RECEIVED" || r == "STARTED") return MAV_RESULT_IN_PROGRESS;
    if (r == "REFUSED" || r == "REJECTED" || r == "DENIED") return MAV_RESULT_DENIED;
    if (r == "UNSUPPORTED") return MAV_RESULT_UNSUPPORTED;
    if (r == "BUSY" || r == "TEMPORARILY_REJECTED") return MAV_RESULT_TEMPORARILY_REJECTED;
    return MAV_RESULT_FAILED;
}

std::string safeName(const std::string &path)
{
    std::string base = path;
    const size_t slash = base.find_last_of("/\\");
    if (slash != std::string::npos)
        base = base.substr(slash + 1);
    std::string out;
    for (char c : base)
        if (std::isalnum(static_cast<unsigned char>(c)) || c == '.' || c == '_' || c == '-')
            out.push_back(c);
    if (out.empty() || out[0] == '.')
        out = "mission.json";
    return out;
}

} // namespace

struct MavlinkGateway::Impl
{
    MavlinkGateway &g;
    mavlink_signing_t signing{};
    mavlink_signing_streams_t streams{};
    std::map<Chan, uint8_t> chanIndex;
    struct Pending
    {
        uint16_t command = 0;
        Chan channel = Chan::Wifi;
        uint8_t sys = 255, comp = 0;
        uint64_t sentMs = 0;
        int modeRequested = -1;
    };
    std::map<uint32_t, Pending> pending;
    uint32_t nextId = 1;
    uint8_t lastRocSys = 255, lastRocComp = 0;
    mavlink_overview_data_t overview{};
    uint16_t controlMode = 0, autonomyStatus = 0; // AUTONOMY_STATUS of the ROC; control_mode from the TMS report, else from the accepted SET_MODE
    bool autonomyExplicit = false;               // the TMS gave autonomy_status itself; otherwise it follows control_mode
    mavlink_health_status_data_t health{};
    mavlink_propulsion_status_t propulsion{};
    bool haveOverview = false, haveHealth = false, havePropulsion = false;
    std::map<uint32_t, int64_t> intervalMs;          // msgid -> interval (-1 disabled, 0 default)
    std::map<uint32_t, uint64_t> lastSent;           // msgid -> tick
    // FTP mission upload
    bool ftpOpen = false;
    uint8_t ftpSession = 1;
    std::string ftpName;
    Bytes ftpBuffer;
    std::set<std::string> unmappedSeen;

    void syncTimestamp()
    {
        const uint64_t units = g.nowUs_ > 1420070400000000ULL ? (g.nowUs_ - 1420070400000000ULL) / 10 : 1;
        if (signing.timestamp < units)
            signing.timestamp = units;
    }

    explicit Impl(MavlinkGateway &gw) : g(gw)
    {
        std::memset(&overview, 0, sizeof overview);
        const float nan = std::numeric_limits<float>::quiet_NaN();
        if (g.cfg_.unknownAsNan)
        {
            overview.latitude = overview.longitude = std::numeric_limits<double>::quiet_NaN();
            for (float *f : {&overview.depth, &overview.altitude, &overview.speed, &overview.roll_angle, &overview.pitch_angle, &overview.yaw_angle, &overview.sog,
                             &overview.cog, &overview.vel_e, &overview.vel_n, &overview.safety_radius_m, &overview.dist_covered, &overview.dist_travelled,
                             &overview.battery_voltage, &overview.battery_temp_c, &overview.rem_cap_kwh, &overview.full_cap_kwh, &overview.water_temp,
                             &overview.salinity, &overview.sound_velocity, &overview.water_density, &overview.current_speed, &overview.current_direction})
                *f = nan;
        }
    }

    uint8_t chan(Chan c)
    {
        auto it = chanIndex.find(c);
        if (it != chanIndex.end())
            return it->second;
        const uint8_t idx = static_cast<uint8_t>(std::min<size_t>(chanIndex.size(), MAVLINK_COMM_NUM_BUFFERS - 1));
        chanIndex[c] = idx;
        mavlink_reset_channel_status(idx);
        mavlink_status_t *st = mavlink_get_channel_status(idx);
        st->current_tx_seq = 0; // the status of a channel is static data of the process: every gateway starts its own sequence at 0
        st->signing = &signing;
        st->signing_streams = &streams;
        return idx;
    }

    Bytes bytes(const mavlink_message_t &m)
    {
        uint8_t buf[MAVLINK_MAX_PACKET_LEN];
        const uint16_t n = mavlink_msg_to_send_buffer(buf, &m);
        return Bytes(buf, buf + n);
    }

    bool due(uint32_t msgid)
    {
        const auto it = intervalMs.find(msgid);
        const int64_t iv = it == intervalMs.end() ? 0 : it->second;
        if (iv < 0)
            return false;
        const uint64_t last = lastSent.count(msgid) ? lastSent[msgid] : 0;
        if (iv > 0 && last && g.nowMs_ >= last && g.nowMs_ - last < static_cast<uint64_t>(iv))
            return false;
        lastSent[msgid] = g.nowMs_ ? g.nowMs_ : 1;
        return true;
    }

    Bytes ackFrame(Chan c, uint16_t command, uint8_t result, uint8_t targetSys, uint8_t targetComp, uint8_t progress = 255, int32_t resultParam2 = 0)
    {
        mavlink_command_ack_t a{};
        a.command = command;
        a.result = result;
        a.progress = progress; // 255: unknown (only an IN_PROGRESS result carries 0 .. 100)
        a.result_param2 = resultParam2; // command specific (TBSS command: TbssStateKind + 1, OP-CSS-26), 0 = unused
        a.target_system = targetSys;
        a.target_component = targetComp;
        mavlink_message_t m{};
        mavlink_msg_command_ack_encode_chan(g.cfg_.systemId, g.cfg_.componentId, chan(c), &m, &a);
        return bytes(m);
    }

    // ---- FTP (mission upload): create, write, terminate, reset
    Bytes ftpReply(Chan c, uint8_t targetSys, uint8_t targetComp, uint16_t seq, uint8_t session, uint8_t opcode, uint8_t req, uint8_t errCode = 0)
    {
        uint8_t payload[251];
        std::memset(payload, 0, sizeof payload);
        FtpHeader h{};
        h.seq = seq;
        h.session = session;
        h.opcode = opcode;
        h.reqOpcode = req;
        if (opcode == kFtpNak)
        {
            h.size = 1;
            payload[sizeof h] = errCode;
        }
        std::memcpy(payload, &h, sizeof h);
        if (payload[250] == 0)
            payload[250] = 0xA5; // keeps the full 251 bytes: MAVLink 2 trims trailing zeros (as the old CSS did)
        mavlink_message_t m{};
        mavlink_msg_file_transfer_protocol_pack_chan(g.cfg_.systemId, g.cfg_.componentId, chan(c), &m, 0, targetSys, targetComp, payload);
        return bytes(m);
    }

    void onFtp(Chan c, const mavlink_message_t &msg, bool authenticated, Rx &rx)
    {
        mavlink_file_transfer_protocol_t f{};
        mavlink_msg_file_transfer_protocol_decode(&msg, &f);
        if (f.target_system != 0 && f.target_system != g.cfg_.systemId)
            return;
        FtpHeader h{};
        std::memcpy(&h, f.payload, sizeof h);
        const uint8_t *data = f.payload + sizeof h;
        const size_t len = std::min<size_t>(h.size, sizeof f.payload - sizeof h);
        auto ack = [&](uint8_t session) { rx.replies.push_back(ftpReply(c, msg.sysid, msg.compid, h.seq, session, kFtpAck, h.opcode)); };
        auto nak = [&](uint8_t session, uint8_t err) { rx.replies.push_back(ftpReply(c, msg.sysid, msg.compid, h.seq, session, kFtpNak, h.opcode, err)); };
        switch (h.opcode)
        {
        case kFtpReset:
            ftpOpen = false;
            ftpName.clear();
            ftpBuffer.clear();
            ack(0);
            break;
        case kFtpCreate:
        {
            std::string path(reinterpret_cast<const char *>(data), len);
            while (!path.empty() && path.back() == '\0')
                path.pop_back();
            if (path.empty())
            {
                nak(0, kFtpErrFail);
                break;
            }
            ftpName = safeName(path);
            ftpBuffer.clear();
            ftpOpen = true;
            ftpSession = 1;
            rx.records.push_back("FTP create " + ftpName);
            ack(ftpSession);
            break;
        }
        case kFtpWrite:
            if (!ftpOpen || h.session != ftpSession)
            {
                nak(h.session, kFtpErrInvalidSession);
                break;
            }
            if (h.offset + len > g.cfg_.maxMissionBytes)
            {
                nak(h.session, kFtpErrFail);
                break;
            }
            if (ftpBuffer.size() < h.offset + len)
                ftpBuffer.resize(h.offset + len);
            if (len)
                std::memcpy(ftpBuffer.data() + h.offset, data, len);
            ack(ftpSession);
            break;
        case kFtpTerminate:
        {
            if (!ftpOpen || (h.session != 0 && h.session != ftpSession))
            {
                nak(h.session, kFtpErrInvalidSession);
                break;
            }
            const std::string text(ftpBuffer.begin(), ftpBuffer.end());
            const std::string name = ftpName;
            ftpOpen = false;
            ftpName.clear();
            ftpBuffer.clear();
            json mission = json::parse(text, nullptr, false);
            if (mission.is_discarded() || !mission.is_object())
            {
                rx.records.push_back("FTP " + name + " is not a JSON mission file: refused");
                nak(ftpSession, kFtpErrFail);
                break;
            }
            if (!g.cfg_.missionDir.empty())
            {
                std::error_code ec;
                std::filesystem::create_directories(g.cfg_.missionDir, ec);
                std::ofstream out(std::filesystem::path(g.cfg_.missionDir) / name, std::ios::binary | std::ios::trunc);
                if (out)
                    out.write(text.data(), static_cast<std::streamsize>(text.size()));
                else
                    rx.records.push_back("FTP cannot store " + name + " in " + g.cfg_.missionDir + ": forwarded to the TMS anyway");
            }
            json cmd = {{"cmd", "MISSION_LOAD"}, {"file", name}, {"mission", mission}};
            std::string adu = cmd.dump();
            if (adu.size() > g.cfg_.uplinkUnitBytes)
            {
                rx.records.push_back("MISSION_TOO_LARGE: " + name + " is " + std::to_string(adu.size()) + " bytes compact, the uplink unit is " +
                                     std::to_string(g.cfg_.uplinkUnitBytes) + " (OP-CSS-14)");
                nak(ftpSession, kFtpErrFail);
                break;
            }
            UplinkAdu u;
            u.messageId = nextId++;
            u.priority = Prio::P1;
            u.authenticated = authenticated;
            u.text = std::move(adu);
            rx.uplink.push_back(std::move(u));
            rx.records.push_back("mission file " + name + " received (" + std::to_string(text.size()) + " bytes) and forwarded to the TMS");
            ack(ftpSession);
            break;
        }
        default:
            nak(h.session, kFtpErrUnknownCommand);
            break;
        }
    }

    UplinkAdu command(Chan c, const mavlink_message_t &msg, uint16_t mavCmd, const json &j, Prio prio, bool authenticated, int modeRequested = -1)
    {
        UplinkAdu u;
        u.messageId = nextId++;
        u.priority = prio;
        u.authenticated = authenticated;
        u.text = j.dump();
        Pending p;
        p.command = mavCmd;
        p.channel = c;
        p.sys = msg.sysid;
        p.comp = msg.compid;
        p.sentMs = g.nowMs_;
        p.modeRequested = modeRequested;
        pending[u.messageId] = p;
        return u;
    }

    // class of ABORT, SHUTDOWN and DROP_WEIGHT: P1 as in UMS-SD-003 6.5, P0 when configured (ideal: safety actions, see MavlinkConfig)
    Prio safetyClass() const { return g.cfg_.safetyCommandClass == "P0" ? Prio::P0 : Prio::P1; }

    void onCommandLong(Chan c, const mavlink_message_t &msg, bool authenticated, Rx &rx)
    {
        mavlink_command_long_t cl{};
        mavlink_msg_command_long_decode(&msg, &cl);
        if (cl.target_system != 0 && cl.target_system != g.cfg_.systemId)
            return;
        auto reply = [&](uint8_t result) { rx.replies.push_back(ackFrame(c, cl.command, result, msg.sysid, msg.compid)); };
        if (cl.command == g.cfg_.tbssCommandId)
        {
            // ROC TBSS command (CR-DDS-42, proposal OP-CSS-26): param2 TBSS request 1..8, param3 MBT group 0..4 (DEBALLAST). css hands it to the PCS
            // (xl300/comms/tbss_request), not to the TMS; the PCS answer comes back as CMD_RESULT. STOP_BALLAST is class P0, the others P1.
            static const char *names[] = {"BALLAST", "DEBALLAST", "VBT_WATER_IN", "VBT_WATER_OUT", "VBT_NOSE_UP", "VBT_NOSE_DOWN", "STOP_BALLAST", "RESET_TBSS"};
            const int k = static_cast<int>(std::lround(cl.param2));
            if (k < 1 || k > 8)
            {
                rx.records.push_back("TBSS command with request " + std::to_string(k) + " refused: 1..8 (BALLAST .. RESET_TBSS)");
                reply(MAV_RESULT_DENIED);
                return;
            }
            json j = {{"cmd", names[k - 1]}};
            if (k == 2)
                j["section"] = static_cast<int>(std::lround(cl.param3));
            rx.uplink.push_back(command(c, msg, cl.command, j, k == 7 ? Prio::P0 : Prio::P1, authenticated));
            return;
        }
        switch (cl.command)
        {
        case MAV_CMD_DO_SET_MODE:
        {
            const int mode = static_cast<int>(cl.param1);
            const char *name = modeName(mode);
            if (!name)
            {
                reply(MAV_RESULT_DENIED);
                break;
            }
            rx.uplink.push_back(command(c, msg, cl.command, {{"cmd", "SET_MODE"}, {"mode", name}, {"mode_id", mode}}, Prio::P1, authenticated, mode));
            break;
        }
        case MAV_CMD_MISSION_START:
            rx.uplink.push_back(command(c, msg, cl.command,
                                        {{"cmd", "START"}, {"first_item", static_cast<int>(cl.param1)}, {"last_item", static_cast<int>(cl.param2)}, {"on_end", static_cast<int>(cl.param3)}},
                                        Prio::P1, authenticated));
            break;
        case MAV_CMD_MISSION_ABORT:
            rx.uplink.push_back(command(c, msg, cl.command, {{"cmd", "ABORT"}, {"action", static_cast<int>(cl.param2)}}, safetyClass(), authenticated));
            break;
        case MAV_CMD_REQUEST_ACTION:
        {
            const int action = static_cast<int>(cl.param2);
            json j;
            if (action == ACTION_HOVERING_REQ)
                j = {{"cmd", "HOLD"}};
            else if (action == ACTION_FLOATING_REQ)
                j = {{"cmd", "FLOAT"}};
            else if (action == ACTION_SURFACING_REQ)
                j = {{"cmd", "SURFACE"}};
            else if (action == ACTION_GOTOWP_REQ)
                j = {{"cmd", "GOTO"}, {"radius_m", cl.param3}, {"speed_mps", cl.param4 / 100.0}, {"lat", cl.param5}, {"lon", cl.param6}, {"alt_m", cl.param7}};
            else
            {
                reply(MAV_RESULT_DENIED);
                break;
            }
            rx.uplink.push_back(command(c, msg, cl.command, j, Prio::P1, authenticated));
            break;
        }
        case MAV_CMD_SHUTDOWN:
            rx.uplink.push_back(command(c, msg, cl.command, {{"cmd", "SHUTDOWN"}, {"what", static_cast<int>(cl.param2)}}, safetyClass(), authenticated));
            break;
        case MAV_CMD_DROP_WEIGHT:
            rx.uplink.push_back(command(c, msg, cl.command, {{"cmd", "DROP_WEIGHT"}, {"action", static_cast<int>(cl.param2)}}, safetyClass(), authenticated));
            break;
        case MAV_CMD_SET_MESSAGE_INTERVAL:
        {
            const uint32_t id = static_cast<uint32_t>(cl.param1);
            intervalMs[id] = cl.param2 < 0 ? -1 : static_cast<int64_t>(cl.param2 / 1000.0);
            reply(MAV_RESULT_ACCEPTED);
            break;
        }
        case MAV_CMD_REQUEST_MESSAGE:
        {
            const uint32_t id = static_cast<uint32_t>(cl.param1);
            mavlink_message_t m{};
            if (id == MAVLINK_MSG_ID_OVERVIEW_DATA && haveOverview)
                mavlink_msg_overview_data_encode_chan(g.cfg_.systemId, g.cfg_.componentId, chan(c), &m, &overview);
            else if (id == MAVLINK_MSG_ID_HEALTH_STATUS_DATA && haveHealth)
                mavlink_msg_health_status_data_encode_chan(g.cfg_.systemId, g.cfg_.componentId, chan(c), &m, &health);
            else if (id == MAVLINK_MSG_ID_PROPULSION_STATUS && havePropulsion)
                mavlink_msg_propulsion_status_encode_chan(g.cfg_.systemId, g.cfg_.componentId, chan(c), &m, &propulsion);
            else if (id == MAVLINK_MSG_ID_HEARTBEAT)
                mavlink_msg_heartbeat_pack_chan(g.cfg_.systemId, g.cfg_.componentId, chan(c), &m, g.cfg_.vehicleType, MAV_AUTOPILOT_GENERIC, 0, static_cast<uint32_t>(g.mode_),
                                                MAV_STATE_ACTIVE);
            else
            {
                reply(MAV_RESULT_TEMPORARILY_REJECTED); // nothing known yet
                break;
            }
            reply(MAV_RESULT_ACCEPTED);
            rx.replies.push_back(bytes(m));
            break;
        }
        default:
            ++rx.unsupported;
            reply(MAV_RESULT_UNSUPPORTED);
            break;
        }
    }

    void onMessage(Chan c, const mavlink_message_t &msg, bool signedFlag, Rx &rx)
    {
        if (g.cfg_.rocSystemId != 0 && msg.sysid != g.cfg_.rocSystemId)
        {
            ++rx.unsupported;
            return;
        }
        const bool authenticated = g.cfg_.authentication == "signing" ? signedFlag : g.cfg_.authentication == "trusted";
        lastRocSys = msg.sysid;
        lastRocComp = msg.compid;
        switch (msg.msgid)
        {
        case MAVLINK_MSG_ID_HEARTBEAT:
            ++rx.rocHeartbeats;
            ++g.totalRocHeartbeats_;
            g.lastRocHb_[static_cast<size_t>(c)] = g.nowMs_ ? g.nowMs_ : 1;
            break;
        case MAVLINK_MSG_ID_COMMAND_LONG: onCommandLong(c, msg, authenticated, rx); break;
        case MAVLINK_MSG_ID_FILE_TRANSFER_PROTOCOL: onFtp(c, msg, authenticated, rx); break;
        case MAVLINK_MSG_ID_SEMI_AUTO_DATA:
        {
            if (g.mode_ != MAV_MODE_SEMI_AUTO)
            {
                rx.records.push_back("SEMI_AUTO_DATA ignored: the vehicle is not in SEMI_AUTO mode");
                break;
            }
            mavlink_semi_auto_data_t d{};
            mavlink_msg_semi_auto_data_decode(&msg, &d);
            UplinkAdu u;
            u.messageId = nextId++;
            u.priority = Prio::P1;
            u.authenticated = authenticated;
            u.text = json{{"cmd", "SEMI_AUTO"}, {"heading_deg", d.yaw_angle}, {"speed_mps", d.speed}, {"depth_m", d.depth}, {"time_s", d.leg_time_sec}}.dump();
            rx.uplink.push_back(std::move(u));
            break;
        }
        default:
            ++rx.unsupported;
            rx.records.push_back("MAVLink message " + std::to_string(msg.msgid) + " from the ROC is not supported");
            break;
        }
    }

    // ---- downlink: the reports of the TMS
    // keys the TMS lists in "unknown": the value is not known: NaN for a real number (0 when mavlink.unknown_as_nan is false), 0 for an integer, 0 (UNKNOWN) for a state
    std::set<std::string> unknownKeys;
    void collectUnknown(const json &j)
    {
        unknownKeys.clear();
        if (j.contains("unknown") && j["unknown"].is_array())
            for (const json &k : j["unknown"])
                if (k.is_string())
                    unknownKeys.insert(k.get<std::string>());
    }
    template <class T> void num(const json &j, const char *key, T &field, double scale = 1.0)
    {
        if (unknownKeys.count(key))
        {
            field = std::is_floating_point<T>::value && g.cfg_.unknownAsNan ? static_cast<T>(std::numeric_limits<double>::quiet_NaN()) : static_cast<T>(0);
            return;
        }
        if (j.contains(key) && j[key].is_number())
            field = static_cast<T>(j[key].get<double>() * scale);
    }
    template <size_t N> static void text(const json &j, const char *key, char (&field)[N])
    {
        if (j.contains(key) && j[key].is_string())
        {
            std::memset(field, 0, N);
            std::strncpy(field, j[key].get<std::string>().c_str(), N - 1);
        }
    }

    void updateOverview(const json &j)
    {
        collectUnknown(j);
        mavlink_overview_data_t &o = overview;
        num(j, "lat", o.latitude);
        num(j, "lon", o.longitude);
        num(j, "depth", o.depth);
        num(j, "altitude", o.altitude);
        num(j, "speed", o.speed);
        num(j, "roll", o.roll_angle);
        num(j, "pitch", o.pitch_angle);
        num(j, "heading", o.yaw_angle);
        num(j, "sog", o.sog);
        num(j, "cog", o.cog);
        num(j, "vel_e", o.vel_e);
        num(j, "vel_n", o.vel_n);
        num(j, "water_temp", o.water_temp);
        num(j, "salinity", o.salinity);
        num(j, "sound_velocity", o.sound_velocity);
        num(j, "water_density", o.water_density);
        num(j, "current_speed", o.current_speed);
        num(j, "current_direction", o.current_direction);
        num(j, "battery_voltage_v", o.battery_voltage, 1000.0); // mV
        num(j, "battery_temp_c", o.battery_temp_c);
        num(j, "battery_current_a", o.battery_current, 100.0);  // cA
        num(j, "battery_rem_capacity_ah", o.battery_rem_capacity);
        num(j, "rem_cap_kwh", o.rem_cap_kwh);
        num(j, "full_cap_kwh", o.full_cap_kwh);
        num(j, "soc", o.battery_charge);
        num(j, "soh", o.battery_soh);
        num(j, "safety_radius_m", o.safety_radius_m);
        num(j, "dist_covered", o.dist_covered);
        num(j, "dist_travelled", o.dist_travelled);
        num(j, "runtime_s", o.runtime_sec);
        num(j, "wp", o.current_waypoint);
        num(j, "total_wp", o.total_waypoints);
        num(j, "completed_wp", o.completed_waypoints);
        num(j, "leg", o.current_leg);
        num(j, "leg_time_s", o.leg_time_sec);
        num(j, "endurance_total_min", o.endurance_total_min);
        num(j, "endurance_elapsed_min", o.endurance_elapsed_min);
        num(j, "progress_pct", o.mission_progress_pct);
        num(j, "charging", o.charging_state);
        num(j, "battery_health", o.health_status);
        text(j, "mission", o.mission_name);
        text(j, "phase", o.mission_state);
        // control mode of the ROC: the TMS states it (it knows the platform operation mode OM-1 .. OM-13); without it the mode of the last accepted SET_MODE
        if (j.contains("control_mode"))
        {
            const int a = unknownKeys.count("control_mode") ? 0 : autonomyOfJson(j["control_mode"]);
            if (a >= 0)
            {
                controlMode = static_cast<uint16_t>(a);
                if (mavModeOfAutonomy(a) >= 0)
                    g.mode_ = mavModeOfAutonomy(a);
            }
        }
        if (j.contains("autonomy_status"))
        {
            const int a = unknownKeys.count("autonomy_status") ? 0 : autonomyOfJson(j["autonomy_status"]);
            if (a >= 0)
            {
                autonomyStatus = static_cast<uint16_t>(a);
                autonomyExplicit = true;
            }
        }
        o.control_mode = controlMode;
        o.autonomy_status = static_cast<uint8_t>(autonomyExplicit ? autonomyStatus : controlMode);
        haveOverview = true;
    }

    Down overviewFrame(Chan c)
    {
        Down d;
        d.mapped = true;
        if (!due(MAVLINK_MSG_ID_OVERVIEW_DATA))
            return d;
        mavlink_message_t m{};
        mavlink_msg_overview_data_encode_chan(g.cfg_.systemId, g.cfg_.componentId, chan(c), &m, &overview);
        d.frames.push_back(bytes(m));
        return d;
    }

    Down onAdu(Chan c, const json &j)
    {
        Down d;
        const std::string t = j.value("t", std::string());
        d.type = t;
        if (t == "STATUS" || t == "ENERGY" || t == "PHASE" || t == "WAYPOINT")
        {
            if (t == "WAYPOINT" && j.contains("wp") && j["wp"].is_number())
                overview.completed_waypoints = static_cast<uint16_t>(j["wp"].get<int>() + 1);
            updateOverview(j);
            return overviewFrame(c);
        }
        if (t == "POS") // the last known position (class P0): the ROC XML has no position message, so it updates the position fields of OVERVIEW_DATA
        {
            json p = {{"lat", j.value("lat", json())}, {"lon", j.value("lon", json())}, {"depth", j.value("depth", json())}};
            if (j.contains("unknown"))
                p["unknown"] = j["unknown"];
            if (j.contains("mode_id"))
                p["control_mode"] = j["mode_id"]; // AUTONOMY_STATUS number
            updateOverview(p);
            return overviewFrame(c);
        }
        if (t == "HEALTH")
        {
            collectUnknown(j);
            auto h = [&](const char *k, uint8_t &f) {
                if (unknownKeys.count(k))
                    f = 0; // UNKNOWN
                else if (j.contains(k))
                    f = j[k].is_boolean() ? (j[k].get<bool>() ? 1 : 0) : static_cast<uint8_t>(j[k].get<int>());
            };
            h("ins", health.health_ins);
            h("ctd", health.health_ctd);
            h("svp", health.health_svp);
            h("current_meter", health.health_current_meter);
            h("oas", health.health_oas);
            h("fls", health.health_fls);
            h("masss", health.health_masss);
            h("cameras", health.health_cameras);
            h("eoir", health.health_eoir);
            h("esm", health.health_esm);
            h("tas", health.health_tas);
            h("fas", health.health_fas);
            haveHealth = true;
            d.mapped = true;
            if (due(MAVLINK_MSG_ID_HEALTH_STATUS_DATA))
            {
                mavlink_message_t m{};
                mavlink_msg_health_status_data_encode_chan(g.cfg_.systemId, g.cfg_.componentId, chan(c), &m, &health);
                d.frames.push_back(bytes(m));
            }
            return d;
        }
        if (t == "PROPULSION")
        {
            collectUnknown(j);
            auto h = [&](const char *k, uint8_t &f) {
                if (unknownKeys.count(k))
                    f = 0; // UNKNOWN
                else if (j.contains(k))
                    f = j[k].is_boolean() ? (j[k].get<bool>() ? 1 : 0) : static_cast<uint8_t>(j[k].get<int>());
            };
            h("thruster1", propulsion.health_Thruster1);
            h("thruster2", propulsion.health_Thruster2);
            h("fin1", propulsion.health_fin1);
            h("fin2", propulsion.health_fin2);
            h("fin3", propulsion.health_fin3);
            h("fin4", propulsion.health_fin4);
            h("fin5", propulsion.health_fin5);
            h("fin6", propulsion.health_fin6);
            h("propeller", propulsion.propeller);
            havePropulsion = true;
            d.mapped = true;
            if (due(MAVLINK_MSG_ID_PROPULSION_STATUS))
            {
                mavlink_message_t m{};
                mavlink_msg_propulsion_status_encode_chan(g.cfg_.systemId, g.cfg_.componentId, chan(c), &m, &propulsion);
                d.frames.push_back(bytes(m));
            }
            return d;
        }
        if (t == "CMD_RESULT")
        {
            d.mapped = true;
            const std::string word = j.value("result", std::string());
            const uint8_t result = resultOf(word);
            const uint32_t id = j.contains("msg") && j["msg"].is_number() ? j["msg"].get<uint32_t>() : 0;
            const std::string detail = j.value("detail", std::string());
            const int32_t param2 = j.contains("result_param2") && j["result_param2"].is_number_integer() ? j["result_param2"].get<int32_t>() : 0;
            auto it = pending.find(id);
            if (it != pending.end())
            {
                Pending &p = it->second;
                if (result == MAV_RESULT_IN_PROGRESS)
                {
                    // not final: the command stays open and its time-out starts again; progress 0 .. 100 is optional
                    uint8_t progress = 255;
                    if (j.contains("progress") && j["progress"].is_number())
                        progress = static_cast<uint8_t>(std::max(0.0, std::min(100.0, j["progress"].get<double>())));
                    p.sentMs = g.nowMs_;
                    d.frames.push_back(ackFrame(c, p.command, result, p.sys, p.comp, progress, param2));
                    return d;
                }
                const Pending done = p;
                pending.erase(it);
                if (done.modeRequested >= 0 && result == MAV_RESULT_ACCEPTED)
                {
                    g.mode_ = done.modeRequested;
                    controlMode = autonomyOfMavMode(done.modeRequested);
                    overview.control_mode = controlMode;
                    if (!autonomyExplicit)
                        overview.autonomy_status = static_cast<uint8_t>(controlMode);
                }
                if (result != MAV_RESULT_ACCEPTED && !detail.empty())
                    d.note = "command " + j.value("cmd", std::string()) + " (message " + std::to_string(id) + ") " + word + ": " + detail;
                d.frames.push_back(ackFrame(c, done.command, result, done.sys, done.comp, 255, param2));
            }
            else if (id != 0)
            {
                // the command is not open: already answered with a final result (a second result is not sent as a second COMMAND_ACK), timed out, or unknown
                d.note = "CMD_RESULT " + word + " for message " + std::to_string(id) + " ignored: no open command (already answered, timed out or unknown)";
            }
            else if (const uint16_t cmd = commandOfName(j.value("cmd", std::string())))
                d.frames.push_back(ackFrame(c, cmd, result, lastRocSys, lastRocComp)); // no msg: answered to the last ROC by the command name
            else
                d.mapped = false;
            return d;
        }
        return d; // PHASE-less events, contacts, mission results, log export: no message in the dialect (OP-CSS-13)
    }
};

MavlinkGateway::MavlinkGateway(MavlinkConfig cfg) : cfg_(std::move(cfg))
{
    impl_.reset(new Impl(*this)); // after cfg_: the constructor of Impl reads it
    Impl &i = *impl_;
    if (cfg_.authentication != "signing" && cfg_.authentication != "trusted" && cfg_.authentication != "none")
        error_ = "mavlink.authentication must be signing, trusted or none";
    std::memset(&i.signing, 0, sizeof i.signing);
    std::memset(&i.streams, 0, sizeof i.streams);
    if (cfg_.authentication == "signing")
    {
        if (cfg_.signingKeyHex.size() != 64)
            error_ = "mavlink.signing_key_hex must be 64 hex characters (32 bytes) when authentication is signing";
        else
            for (size_t k = 0; k < 32; ++k)
            {
                unsigned v = 0;
                if (std::sscanf(cfg_.signingKeyHex.substr(2 * k, 2).c_str(), "%2x", &v) != 1)
                    error_ = "mavlink.signing_key_hex is not hexadecimal";
                i.signing.secret_key[k] = static_cast<uint8_t>(v);
            }
        i.signing.flags = MAVLINK_SIGNING_FLAG_SIGN_OUTGOING;
        i.signing.accept_unsigned_callback = acceptUnsignedNo;
    }
    else
        i.signing.accept_unsigned_callback = acceptUnsignedYes;
}

MavlinkGateway::~MavlinkGateway() = default;

MavlinkGateway::Rx MavlinkGateway::receive(Chan channel, const Bytes &raw)
{
    Rx rx;
    Impl &i = *impl_;
    const uint8_t ch = i.chan(channel);
    // the signing timestamp: 10 microsecond units since 2015-01-01 (the library increments it per signed frame)
    i.syncTimestamp();
    mavlink_message_t msg;
    mavlink_status_t st;
    for (uint8_t b : raw)
    {
        const uint8_t r = mavlink_frame_char(ch, b, &msg, &st);
        if (r == MAVLINK_FRAMING_OK)
            i.onMessage(channel, msg, (msg.incompat_flags & MAVLINK_IFLAG_SIGNED) != 0, rx);
        else if (r == MAVLINK_FRAMING_BAD_CRC)
            ++rx.badFrames;
        else if (r == MAVLINK_FRAMING_BAD_SIGNATURE)
        {
            ++rx.badSignatures;
            rx.records.push_back(std::string("MAVLink frame rejected on ") + toName(channel) + ": signature missing or invalid");
        }
    }
    return rx;
}

MavlinkGateway::Down MavlinkGateway::downlink(Chan channel, const Bytes &adu)
{
    Impl &i = *impl_;
    i.syncTimestamp();
    const json j = json::parse(adu.begin(), adu.end(), nullptr, false);
    Down d;
    if (j.is_discarded() || !j.is_object())
    {
        ++unmapped_;
        return d;
    }
    d = i.onAdu(channel, j);
    if (!d.mapped)
        ++unmapped_;
    return d;
}

Bytes MavlinkGateway::heartbeat(Chan channel, bool emergency)
{
    Impl &i = *impl_;
    i.syncTimestamp();
    mavlink_message_t m{};
    mavlink_msg_heartbeat_pack_chan(cfg_.systemId, cfg_.componentId, i.chan(channel), &m, cfg_.vehicleType, MAV_AUTOPILOT_GENERIC, 0, static_cast<uint32_t>(mode_),
                                    emergency ? MAV_STATE_EMERGENCY : MAV_STATE_ACTIVE);
    return i.bytes(m);
}

Bytes MavlinkGateway::emergency(Chan channel, uint32_t assertionId, const std::vector<std::string> &causes, bool havePosition, double lat, double lon)
{
    Impl &i = *impl_;
    i.syncTimestamp();
    mavlink_overview_data_t o = i.overview;
    if (havePosition)
    {
        o.latitude = lat;
        o.longitude = lon;
    }
    std::memset(o.mission_state, 0, sizeof o.mission_state);
    std::snprintf(o.mission_state, sizeof o.mission_state, "SES-OVR-%u", assertionId % 1000000);
    std::string c;
    for (const std::string &s : causes)
        c += (c.empty() ? "" : ",") + s;
    std::memset(o.mission_name, 0, sizeof o.mission_name);
    std::strncpy(o.mission_name, c.c_str(), sizeof o.mission_name - 1);
    mavlink_message_t m{};
    mavlink_msg_overview_data_encode_chan(cfg_.systemId, cfg_.componentId, i.chan(channel), &m, &o);
    return i.bytes(m);
}

std::vector<MavlinkGateway::Timed> MavlinkGateway::tick()
{
    std::vector<Timed> out;
    Impl &i = *impl_;
    i.syncTimestamp();
    const uint64_t limit = static_cast<uint64_t>(cfg_.commandTimeoutS * 1000.0);
    for (auto it = i.pending.begin(); it != i.pending.end();)
    {
        if (nowMs_ >= it->second.sentMs && nowMs_ - it->second.sentMs >= limit)
        {
            out.push_back({it->second.channel, i.ackFrame(it->second.channel, it->second.command, MAV_RESULT_FAILED, it->second.sys, it->second.comp)});
            it = i.pending.erase(it);
        }
        else
            ++it;
    }
    return out;
}

std::string MavlinkGateway::describe(const Bytes &f)
{
    if (f.size() < 12 || f[0] != 0xFD)
        return "not a MAVLink 2 frame, " + std::to_string(f.size()) + " bytes";
    const uint32_t id = f[7] | (static_cast<uint32_t>(f[8]) << 8) | (static_cast<uint32_t>(f[9]) << 16);
    const uint8_t len = f[1];
    struct Named { const char *name; uint32_t id; };
    static const Named names[] = MAVLINK_MESSAGE_NAMES; // {"HEARTBEAT", 0}, ... of the dialect
    std::string name = "msg" + std::to_string(id);
    for (const Named &nm : names)
        if (nm.id == id)
            name = nm.name;
    std::string out = name + " seq=" + std::to_string(f[4]) + " sys=" + std::to_string(f[5]) + " comp=" + std::to_string(f[6]) +
                      " len=" + std::to_string(len) + ((f[2] & MAVLINK_IFLAG_SIGNED) ? " signed" : "");
    mavlink_message_t m{};
    m.len = len;
    m.msgid = id;
    if (10u + len <= f.size())
        std::memcpy(_MAV_PAYLOAD_NON_CONST(&m), f.data() + 10, len);
    if (id == MAVLINK_MSG_ID_COMMAND_LONG)
    {
        mavlink_command_long_t c{};
        mavlink_msg_command_long_decode(&m, &c);
        out += " command=" + std::to_string(c.command) + " param1=" + std::to_string(c.param1) + " param2=" + std::to_string(c.param2);
    }
    else if (id == MAVLINK_MSG_ID_COMMAND_ACK)
    {
        mavlink_command_ack_t a{};
        mavlink_msg_command_ack_decode(&m, &a);
        out += " command=" + std::to_string(a.command) + " result=" + std::to_string(a.result);
    }
    else if (id == MAVLINK_MSG_ID_HEARTBEAT)
    {
        mavlink_heartbeat_t h{};
        mavlink_msg_heartbeat_decode(&m, &h);
        out += " custom_mode=" + std::to_string(h.custom_mode) + " system_status=" + std::to_string(h.system_status);
    }
    else if (id == MAVLINK_MSG_ID_OVERVIEW_DATA)
    {
        mavlink_overview_data_t o{};
        mavlink_msg_overview_data_decode(&m, &o);
        char b[200];
        std::snprintf(b, sizeof b, " lat=%.6f lon=%.6f depth=%.1f soc=%u control_mode=%u phase=%.15s", o.latitude, o.longitude, static_cast<double>(o.depth), static_cast<unsigned>(o.battery_charge),
                      static_cast<unsigned>(o.control_mode), o.mission_state);
        out += b;
    }
    return out;
}

uint64_t MavlinkGateway::lastRocHeartbeatMs(Chan c) const { return lastRocHb_[static_cast<size_t>(c)]; }

} // namespace css
