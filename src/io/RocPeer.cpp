#include "RocPeer.hpp"

#include "common/mavlink.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace css {

namespace {
constexpr uint8_t kChan = 3;
json num(double v) { return std::isnan(v) ? json(nullptr) : json(v); }
Bytes toBytes(const mavlink_message_t &m)
{
    uint8_t buf[MAVLINK_MAX_PACKET_LEN];
    const uint16_t n = mavlink_msg_to_send_buffer(buf, &m);
    return Bytes(buf, buf + n);
}
} // namespace

struct RocPeer::Impl
{
    mavlink_signing_t signing{};
    mavlink_signing_streams_t streams{};
    uint8_t sys = 255, comp = 190, target = 1;
};

RocPeer::RocPeer(const std::string &keyHex, uint8_t sys, uint8_t comp, uint8_t target) : impl_(new Impl)
{
    Impl &i = *impl_;
    i.sys = sys;
    i.comp = comp;
    i.target = target;
    std::memset(&i.signing, 0, sizeof i.signing);
    std::memset(&i.streams, 0, sizeof i.streams);
    i.signing.accept_unsigned_callback = [](const mavlink_status_t *, uint32_t) { return true; }; // the vehicle may or may not sign
    if (keyHex.size() == 64)
    {
        for (int k = 0; k < 32; ++k)
        {
            unsigned v = 0;
            std::sscanf(keyHex.substr(2 * static_cast<size_t>(k), 2).c_str(), "%2x", &v);
            i.signing.secret_key[k] = static_cast<uint8_t>(v);
        }
        i.signing.flags = MAVLINK_SIGNING_FLAG_SIGN_OUTGOING;
        const uint64_t us = static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::system_clock::now().time_since_epoch()).count());
        i.signing.timestamp = (us - 1420070400000000ULL) / 10;
    }
    mavlink_reset_channel_status(kChan);
    mavlink_status_t *st = mavlink_get_channel_status(kChan);
    st->signing = &i.signing;
    st->signing_streams = &i.streams;
}

RocPeer::~RocPeer() = default;

// the signing timestamp follows real time (10 microsecond units since 2015-01-01) and never goes back
static void syncTimestamp(mavlink_signing_t &s)
{
    const uint64_t us = static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::system_clock::now().time_since_epoch()).count());
    const uint64_t units = (us - 1420070400000000ULL) / 10;
    if (s.timestamp < units)
        s.timestamp = units;
}

Bytes RocPeer::heartbeat()
{
    syncTimestamp(impl_->signing);
    mavlink_message_t m{};
    mavlink_msg_heartbeat_pack_chan(impl_->sys, impl_->comp, kChan, &m, MAV_TYPE_GCS, MAV_AUTOPILOT_INVALID, 0, 0, MAV_STATE_ACTIVE);
    return toBytes(m);
}

Bytes RocPeer::command(uint16_t cmd, float p1, float p2, float p3, float p4, float p5, float p6, float p7)
{
    syncTimestamp(impl_->signing);
    mavlink_message_t m{};
    mavlink_msg_command_long_pack_chan(impl_->sys, impl_->comp, kChan, &m, impl_->target, 1, cmd, 0, p1, p2, p3, p4, p5, p6, p7);
    return toBytes(m);
}

Bytes RocPeer::semiAuto(float yaw, float depth, float speed, uint16_t t)
{
    syncTimestamp(impl_->signing);
    mavlink_message_t m{};
    mavlink_msg_semi_auto_data_pack_chan(impl_->sys, impl_->comp, kChan, &m, yaw, depth, speed, t);
    return toBytes(m);
}

Bytes RocPeer::ftp(uint8_t opcode, uint8_t session, uint16_t seq, uint32_t offset, const Bytes &data)
{
    syncTimestamp(impl_->signing);
    uint8_t payload[251] = {0};
    payload[0] = static_cast<uint8_t>(seq & 0xFF);
    payload[1] = static_cast<uint8_t>(seq >> 8);
    payload[2] = session;
    payload[3] = opcode;
    payload[4] = static_cast<uint8_t>(data.size());
    std::memcpy(payload + 8, &offset, 4);
    if (!data.empty())
        std::memcpy(payload + 12, data.data(), data.size());
    mavlink_message_t m{};
    mavlink_msg_file_transfer_protocol_pack_chan(impl_->sys, impl_->comp, kChan, &m, 0, impl_->target, 1, payload);
    return toBytes(m);
}

std::vector<Bytes> RocPeer::uploadFile(const std::string &name, const std::string &content)
{
    std::vector<Bytes> out;
    uint16_t seq = 1;
    out.push_back(ftp(6, 0, seq++, 0, Bytes(name.begin(), name.end())));
    for (size_t off = 0; off < content.size(); off += 200)
    {
        const size_t n = std::min<size_t>(200, content.size() - off);
        out.push_back(ftp(7, 1, seq++, static_cast<uint32_t>(off), Bytes(content.begin() + static_cast<long>(off), content.begin() + static_cast<long>(off + n))));
    }
    out.push_back(ftp(1, 1, seq++, 0, {}));
    return out;
}

std::vector<std::string> RocPeer::describe(const Bytes &raw)
{
    std::vector<std::string> out;
    mavlink_message_t m;
    mavlink_status_t st;
    for (uint8_t b : raw)
    {
        if (mavlink_parse_char(kChan, b, &m, &st) != MAVLINK_FRAMING_OK)
            continue;
        json j = {{"sysid", static_cast<int>(m.sysid)}, {"msgid", static_cast<uint32_t>(m.msgid)}, {"signed", (m.incompat_flags & MAVLINK_IFLAG_SIGNED) != 0}};
        switch (m.msgid)
        {
        case MAVLINK_MSG_ID_HEARTBEAT:
        {
            mavlink_heartbeat_t h;
            mavlink_msg_heartbeat_decode(&m, &h);
            j["msg"] = "HEARTBEAT";
            j["type"] = h.type;
            j["status"] = h.system_status;
            j["custom_mode"] = h.custom_mode;
            break;
        }
        case MAVLINK_MSG_ID_COMMAND_ACK:
        {
            mavlink_command_ack_t a;
            mavlink_msg_command_ack_decode(&m, &a);
            j["msg"] = "COMMAND_ACK";
            j["command"] = a.command;
            j["result"] = a.result;
            break;
        }
        case MAVLINK_MSG_ID_OVERVIEW_DATA:
        {
            mavlink_overview_data_t o;
            mavlink_msg_overview_data_decode(&m, &o);
            j["msg"] = "OVERVIEW_DATA";
            j["lat"] = num(o.latitude);
            j["lon"] = num(o.longitude);
            j["depth"] = num(o.depth);
            j["soc"] = o.battery_charge;
            j["wp"] = o.current_waypoint;
            j["mission"] = std::string(o.mission_name, strnlen(o.mission_name, sizeof o.mission_name));
            j["state"] = std::string(o.mission_state, strnlen(o.mission_state, sizeof o.mission_state));
            break;
        }
        case MAVLINK_MSG_ID_HEALTH_STATUS_DATA:
        {
            mavlink_health_status_data_t h;
            mavlink_msg_health_status_data_decode(&m, &h);
            j["msg"] = "HEALTH_STATUS_DATA";
            j["ins"] = h.health_ins;
            j["ctd"] = h.health_ctd;
            break;
        }
        case MAVLINK_MSG_ID_PROPULSION_STATUS:
        {
            mavlink_propulsion_status_t p;
            mavlink_msg_propulsion_status_decode(&m, &p);
            j["msg"] = "PROPULSION_STATUS";
            j["thruster1"] = p.health_Thruster1;
            j["propeller"] = p.propeller;
            break;
        }
        case MAVLINK_MSG_ID_FILE_TRANSFER_PROTOCOL:
        {
            mavlink_file_transfer_protocol_t f;
            mavlink_msg_file_transfer_protocol_decode(&m, &f);
            j["msg"] = "FTP";
            j["opcode"] = f.payload[3];
            j["req_opcode"] = f.payload[5];
            break;
        }
        default: j["msg"] = "OTHER"; break;
        }
        out.push_back(j.dump());
    }
    return out;
}

} // namespace css
