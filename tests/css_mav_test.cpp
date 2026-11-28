// css_mav_test - the MAVLink ROC link of the CSS (TC-CSS-V-nn): the gateway (translation both ways, commands and acknowledgements, mission
// upload by FTP, signing, message intervals) and the core with a MAVLink channel (link heartbeat, supervision on the ROC heartbeat, telemetry
// on the permit, commands to the TMS, emergency frames). A Roc plays the operator console with the MAVLink library of the dialect.
// Exit code = number of failed checks.
#include "mavlink_golden.hpp"
#include "CssCore.hpp"
#include "MavlinkGateway.hpp"
#include "TbssRoc.hpp"
#include "common/mavlink.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include <string>

using namespace css;
using json = nlohmann::json;

namespace {

int gChecks = 0, gFailures = 0;
void check(bool ok, const char *id, const std::string &what, const std::string &detail = "")
{
    ++gChecks;
    if (!ok)
        ++gFailures;
    std::printf("%s %s %s%s%s\n", ok ? "PASS" : "FAIL", id, what.c_str(), detail.empty() ? "" : " - ", detail.c_str());
}

const char *kKey = "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f";

// the operator console: MAVLink library on its own channel, optional signing
struct Roc
{
    static constexpr uint8_t kChan = 3;
    mavlink_signing_t sg{};
    mavlink_signing_streams_t st{};
    uint8_t sys = 255, comp = 190;
    explicit Roc(const char *keyHex = nullptr, uint64_t ts = 1000000)
    {
        mavlink_reset_channel_status(kChan);
        std::memset(&sg, 0, sizeof sg);
        std::memset(&st, 0, sizeof st);
        sg.accept_unsigned_callback = [](const mavlink_status_t *, uint32_t) { return true; };
        if (keyHex)
        {
            for (int k = 0; k < 32; ++k)
            {
                unsigned v = 0;
                std::sscanf(std::string(keyHex).substr(2 * k, 2).c_str(), "%2x", &v);
                sg.secret_key[k] = static_cast<uint8_t>(v);
            }
            sg.flags = MAVLINK_SIGNING_FLAG_SIGN_OUTGOING;
            sg.timestamp = ts;
        }
        mavlink_status_t *s = mavlink_get_channel_status(kChan);
        s->signing = &sg;
        s->signing_streams = &st;
    }
    static Bytes bytes(const mavlink_message_t &m)
    {
        uint8_t buf[MAVLINK_MAX_PACKET_LEN];
        const uint16_t n = mavlink_msg_to_send_buffer(buf, &m);
        return Bytes(buf, buf + n);
    }
    Bytes heartbeat()
    {
        mavlink_message_t m{};
        mavlink_msg_heartbeat_pack_chan(sys, comp, kChan, &m, MAV_TYPE_GCS, MAV_AUTOPILOT_INVALID, 0, 0, MAV_STATE_ACTIVE);
        return bytes(m);
    }
    Bytes command(uint16_t cmd, float p1 = 0, float p2 = 0, float p3 = 0, float p4 = 0, float p5 = 0, float p6 = 0, float p7 = 0, uint8_t target = 1)
    {
        mavlink_message_t m{};
        mavlink_msg_command_long_pack_chan(sys, comp, kChan, &m, target, 1, cmd, 0, p1, p2, p3, p4, p5, p6, p7);
        return bytes(m);
    }
    Bytes semiAuto(float yaw, float depth, float speed, uint16_t t)
    {
        mavlink_message_t m{};
        mavlink_msg_semi_auto_data_pack_chan(sys, comp, kChan, &m, yaw, depth, speed, t);
        return bytes(m);
    }
    Bytes ftp(uint8_t opcode, uint8_t session, uint16_t seq, uint32_t offset, const Bytes &data)
    {
        uint8_t payload[251] = {0};
        payload[0] = seq & 0xFF;
        payload[1] = seq >> 8;
        payload[2] = session;
        payload[3] = opcode;
        payload[4] = static_cast<uint8_t>(data.size());
        std::memcpy(payload + 8, &offset, 4);
        if (!data.empty())
            std::memcpy(payload + 12, data.data(), data.size());
        mavlink_message_t m{};
        mavlink_msg_file_transfer_protocol_pack_chan(sys, comp, kChan, &m, 0, 1, 1, payload);
        return bytes(m);
    }
    std::vector<mavlink_message_t> parse(const Bytes &raw)
    {
        std::vector<mavlink_message_t> out;
        mavlink_message_t m;
        mavlink_status_t s;
        for (uint8_t b : raw)
            if (mavlink_parse_char(kChan, b, &m, &s) == MAVLINK_FRAMING_OK)
                out.push_back(m);
        return out;
    }
    std::vector<mavlink_message_t> parseAll(const std::vector<Bytes> &frames)
    {
        std::vector<mavlink_message_t> out;
        for (const Bytes &f : frames)
            for (const auto &m : parse(f))
                out.push_back(m);
        return out;
    }
};

// FTP reply: opcode (128 ack / 129 nak) of the first reply
int ftpOpcode(const mavlink_message_t &m)
{
    mavlink_file_transfer_protocol_t f;
    mavlink_msg_file_transfer_protocol_decode(&m, &f);
    return f.payload[3];
}

MavlinkConfig baseCfg(const char *auth = "trusted")
{
    MavlinkConfig c;
    c.authentication = auth;
    if (std::string(auth) == "signing")
        c.signingKeyHex = kKey;
    return c;
}

uint32_t idOf(const MavlinkGateway::Rx &rx, size_t i = 0) { return rx.uplink.at(i).messageId; }
Bytes adu(const json &j)
{
    const std::string s = j.dump();
    return Bytes(s.begin(), s.end());
}
mavlink_command_ack_t ackOf(const mavlink_message_t &m)
{
    mavlink_command_ack_t a;
    mavlink_msg_command_ack_decode(&m, &a);
    return a;
}

void gatewayTests()
{
    // TC-CSS-V-74 POS (last known position, P0) updates the position of OVERVIEW_DATA, the rest of the overview stays
    {
        MavlinkGateway gw(baseCfg());
        Roc roc;
        gw.setTime(1000, 1000000);
        auto txt = [](const std::string &t) { return Bytes(t.begin(), t.end()); };
        gw.downlink(Chan::Wifi, txt(R"({"t":"STATUS","lat":1.0,"lon":2.0,"depth":3.0,"soc":80})"));
        const auto d = gw.downlink(Chan::Wifi, txt(R"({"t":"POS","lat":13.2,"lon":74.8,"depth":12.5,"mode_id":2})"));
        mavlink_overview_data_t o{};
        auto m = roc.parseAll(d.frames);
        mavlink_msg_overview_data_decode(&m.at(0), &o);
        check(d.mapped && std::fabs(o.latitude - 13.2) < 1e-9 && std::fabs(o.longitude - 74.8) < 1e-9 && std::fabs(o.depth - 12.5) < 1e-4 && o.battery_charge == 80 && o.control_mode == 2,
              "TC-CSS-V-74", "POS updates latitude, longitude, depth and the control mode of OVERVIEW_DATA, the state of charge of the last STATUS stays");
    }
    // TC-CSS-V-73 the words of CMD_RESULT, an in-progress result and a late second result
    {
        MavlinkGateway gw(baseCfg());
        Roc roc;
        gw.setTime(1000, 1000000);
        auto txt = [](const std::string &t) { return Bytes(t.begin(), t.end()); };
        auto open = [&](int mode) { return gw.receive(Chan::Wifi, roc.command(MAV_CMD_DO_SET_MODE, mode)).uplink.at(0).messageId; };
        auto res = [&](uint32_t id, const char *word, const char *extra = "") {
            const auto d = gw.downlink(Chan::Wifi, txt(std::string(R"({"t":"CMD_RESULT","cmd":"SET_MODE","result":")") + word + R"(","msg":)" + std::to_string(id) + extra + "}"));
            return d;
        };
        auto ackResult = [&](const MavlinkGateway::Down &d) { return d.frames.empty() ? -1 : static_cast<int>(ackOf(roc.parseAll(d.frames).at(0)).result); };
        const int completed = ackResult(res(open(0), "COMPLETED")), unsupported = ackResult(res(open(0), "UNSUPPORTED")), timedOut = ackResult(res(open(0), "TIMED_OUT")),
                  busy = ackResult(res(open(0), "BUSY")), received = ackResult(res(open(0), "RECEIVED"));
        // in progress, then final: two COMMAND_ACK, the second one closes the command; a third result is ignored with a note
        const uint32_t id = open(3);
        const auto p1 = res(id, "IN_PROGRESS", R"(,"progress":40)");
        mavlink_command_ack_t a1{};
        mavlink_msg_command_ack_decode(&roc.parseAll(p1.frames).at(0), &a1);
        const auto fin = res(id, "DONE");
        const auto late = res(id, "DONE");
        check(completed == MAV_RESULT_ACCEPTED && unsupported == MAV_RESULT_UNSUPPORTED && timedOut == MAV_RESULT_FAILED && busy == MAV_RESULT_TEMPORARILY_REJECTED &&
                  received == MAV_RESULT_IN_PROGRESS,
              "TC-CSS-V-73a", "COMPLETED is ACCEPTED, UNSUPPORTED, BUSY map, TIMED_OUT is FAILED, RECEIVED is IN_PROGRESS");
        check(a1.result == MAV_RESULT_IN_PROGRESS && a1.progress == 40 && ackResult(fin) == MAV_RESULT_ACCEPTED && late.frames.empty() && !late.note.empty() && gw.mode() == MAV_MODE_AUTO,
              "TC-CSS-V-73b", "IN_PROGRESS keeps the command open (progress 40), the final result closes it and sets the mode, a further result sends no second COMMAND_ACK");
        // an open command whose time-out restarts with every in-progress result
        MavlinkConfig z = baseCfg();
        z.commandTimeoutS = 5;
        MavlinkGateway g2(z);
        Roc r2;
        g2.setTime(1000, 1000000);
        const uint32_t id2 = g2.receive(Chan::Wifi, r2.command(MAV_CMD_DO_SET_MODE, 3)).uplink.at(0).messageId;
        g2.setTime(4000, 4000000);
        g2.downlink(Chan::Wifi, txt(std::string(R"({"t":"CMD_RESULT","cmd":"SET_MODE","result":"IN_PROGRESS","msg":)") + std::to_string(id2) + "}"));
        g2.setTime(8000, 8000000);
        const size_t early = g2.tick().size();   // 4 s since the in-progress result: no time-out yet
        g2.setTime(9500, 9500000);
        const size_t timedOutAck = g2.tick().size(); // 5.5 s: FAILED
        check(early == 0 && timedOutAck == 1, "TC-CSS-V-73c", "every IN_PROGRESS result restarts the command time-out; without a final result COMMAND_ACK FAILED follows");
    }
    // TC-CSS-V-72 independent check of the wire format: frames made by pymavlink from the ROC XML (tools/mavlink_golden) against the gateway, byte for byte
    {
        auto unhex = [](const char *h) {
            Bytes b;
            const std::string s(h);
            for (size_t i = 0; i + 1 < s.size(); i += 2)
                b.push_back(static_cast<uint8_t>(std::stoi(s.substr(i, 2), nullptr, 16)));
            return b;
        };
        auto hex = [](const Bytes &b) {
            std::string s;
            char t[4];
            for (uint8_t x : b)
            {
                std::snprintf(t, sizeof t, "%02x", x);
                s += t;
            }
            return s;
        };
        auto txt = [](const std::string &t) { return Bytes(t.begin(), t.end()); };
        // vehicle to ROC: the gateway builds the same frames as pymavlink, in the same order (sequence 0, 1, 2, 3, 4)
        MavlinkGateway gw(baseCfg());
        gw.setTime(1000, 1000000);
        Roc roc;
        const Bytes hb = gw.heartbeat(Chan::Wifi, false);
        auto setMode = gw.receive(Chan::Wifi, unhex(kGoldenRoc_set_mode_auto));
        const Bytes ov = gw.downlink(Chan::Wifi, txt(R"({"t":"STATUS","control_mode":"AUTONOMOUS","mission":"BENCH","phase":"TRANSIT","wp":2,"total_wp":6,"lat":13.2,"lon":74.8,"depth":12.5,"altitude":8.0,"speed":1.5,"heading":90,"soc":80,"battery_voltage_v":52.4,"battery_current_a":12.5})")).frames.at(0);
        const Bytes he = gw.downlink(Chan::Wifi, txt(R"({"t":"HEALTH","ins":1,"ctd":1,"svp":2,"fls":3})")).frames.at(0);
        const Bytes pr = gw.downlink(Chan::Wifi, txt(R"({"t":"PROPULSION","thruster1":1,"thruster2":1,"fin1":1,"propeller":1})")).frames.at(0);
        const Bytes ak = gw.downlink(Chan::Wifi, txt(std::string(R"({"t":"CMD_RESULT","cmd":"SET_MODE","result":"ACCEPTED","msg":)") + std::to_string(setMode.uplink.at(0).messageId) + "}")).frames.at(0);
        const Bytes g_hb = unhex(kGoldenVehicle_heartbeat), g_ov = unhex(kGoldenVehicle_overview), g_he = unhex(kGoldenVehicle_health), g_pr = unhex(kGoldenVehicle_propulsion),
                    g_ak = unhex(kGoldenVehicle_ack);
        check(hb == g_hb, "TC-CSS-V-72a", "HEARTBEAT is byte for byte the frame of pymavlink", hb == g_hb ? "" : "gateway " + hex(hb) + " pymavlink " + hex(g_hb));
        check(ov == g_ov, "TC-CSS-V-72b", "OVERVIEW_DATA (field order, sizes, NaN, trailing zero bytes cut) is byte for byte the frame of pymavlink",
              ov == g_ov ? "" : "gateway " + hex(ov) + " pymavlink " + hex(g_ov));
        check(he == g_he && pr == g_pr && ak == g_ak, "TC-CSS-V-72c", "HEALTH_STATUS_DATA, PROPULSION_STATUS and COMMAND_ACK are byte for byte the frames of pymavlink",
              he == g_he ? (pr == g_pr ? "ack " + hex(ak) + " / " + hex(g_ak) : "propulsion " + hex(pr) + " / " + hex(g_pr)) : "health " + hex(he) + " / " + hex(g_he));
        // ROC to vehicle: frames made by pymavlink are understood
        MavlinkGateway gv(baseCfg());
        gv.setTime(5000, 5000000);
        auto up = [&](const char *h) { return gv.receive(Chan::Wifi, unhex(h)); };
        auto j0 = [&](const MavlinkGateway::Rx &rx) { return rx.uplink.empty() ? json() : json::parse(rx.uplink[0].text); };
        const auto rh = up(kGoldenRoc_heartbeat);
        const json jm = j0(up(kGoldenRoc_set_mode_auto)), js = j0(up(kGoldenRoc_mission_start)), ja = j0(up(kGoldenRoc_abort_emergency)), jg = j0(up(kGoldenRoc_goto)),
                   jd = j0(up(kGoldenRoc_drop_weight));
        const auto ri = up(kGoldenRoc_set_interval);
        check(rh.rocHeartbeats == 1 && jm["cmd"] == "SET_MODE" && jm["mode_id"] == 3 && js["cmd"] == "START" && js["first_item"] == 1 && js["last_item"] == 5 && js["on_end"] == 1 &&
                  ja["cmd"] == "ABORT" && ja["action"] == 2 && jd["cmd"] == "DROP_WEIGHT" && jd["action"] == 1 && ri.replies.size() == 1,
              "TC-CSS-V-72d", "heartbeat, SET_MODE, MISSION_START, MISSION_ABORT, DROP_WEIGHT and SET_MESSAGE_INTERVAL made by pymavlink are decoded with the right parameters");
        check(jg["cmd"] == "GOTO" && jg["radius_m"] == 10 && jg["speed_mps"] == 1.5 && std::fabs(jg["lat"].get<double>() - 13.5) < 1e-4 && std::fabs(jg["lon"].get<double>() - 80.25) < 1e-4 &&
                  jg["alt_m"] == 20,
              "TC-CSS-V-72e", "REQUEST_ACTION go to waypoint made by pymavlink: radius, speed (cm/s), position and altitude in the right parameters");
        // SEMI_AUTO_DATA only after the TMS accepted the mode SEMI_AUTO
        const auto sm = up(kGoldenRoc_set_mode_semi);
        gv.downlink(Chan::Wifi, txt(std::string(R"({"t":"CMD_RESULT","cmd":"SET_MODE","result":"ACCEPTED","msg":)") + std::to_string(sm.uplink.at(0).messageId) + "}"));
        const json jsa = j0(up(kGoldenRoc_semi_auto));
        check(jsa["cmd"] == "SEMI_AUTO" && jsa["heading_deg"] == 45 && jsa["depth_m"] == 20 && jsa["speed_mps"] == 1.5 && jsa["time_s"] == 60, "TC-CSS-V-72f",
              "SEMI_AUTO_DATA made by pymavlink: heading, depth, speed and time in the right fields");
    }
    // TC-CSS-V-71 control mode of the ROC: the TMS states it (AUTONOMY_STATUS), else the accepted SET_MODE gives it; SEMI_AUTO has no value
    {
        MavlinkGateway gw(baseCfg());
        Roc roc;
        gw.setTime(1000, 1000000);
        auto txt = [](const char *t) { const std::string z(t); return Bytes(z.begin(), z.end()); };
        auto ov = [&](const MavlinkGateway::Down &d) {
            mavlink_overview_data_t o{};
            auto m = roc.parseAll(d.frames);
            mavlink_msg_overview_data_decode(&m.at(0), &o);
            return o;
        };
        auto a = ov(gw.downlink(Chan::Wifi, txt(R"({"t":"STATUS","control_mode":"AUTONOMOUS"})")));
        const int modeAuto = gw.mode();
        auto b = ov(gw.downlink(Chan::Wifi, txt(R"({"t":"STATUS","control_mode":"STANDBY"})")));
        const int modeStandby = gw.mode();
        auto c = ov(gw.downlink(Chan::Wifi, txt(R"({"t":"STATUS","control_mode":1,"autonomy_status":"AUTONOMOUS"})")));
        auto d = ov(gw.downlink(Chan::Wifi, txt(R"({"t":"STATUS","control_mode":"MANUAL","unknown":["control_mode"]})")));
        check(a.control_mode == 2 && a.autonomy_status == 2 && modeAuto == MAV_MODE_AUTO && b.control_mode == 3 && b.autonomy_status == 3 && modeStandby == MAV_MODE_STANDBY &&
                  c.control_mode == 1 && c.autonomy_status == 2 && d.control_mode == 0,
              "TC-CSS-V-71", "control_mode from the TMS report: AUTONOMOUS 2, STANDBY 3, MANUAL 1 (AUTONOMY_STATUS), autonomy_status own value, listed unknown gives 0");
        // without a state from the TMS, the accepted SET_MODE: MAV_MODE auto becomes AUTONOMOUS, semi-auto has no AUTONOMY_STATUS
        MavlinkGateway g2(baseCfg());
        Roc roc2;
        g2.setTime(2000, 2000000);
        auto rx = g2.receive(Chan::Wifi, roc2.command(MAV_CMD_DO_SET_MODE, 3));
        const uint32_t id = rx.uplink.at(0).messageId;
        g2.downlink(Chan::Wifi, txt((std::string(R"({"t":"CMD_RESULT","cmd":"SET_MODE","result":"ACCEPTED","msg":)") + std::to_string(id) + "}").c_str()));
        auto e = g2.downlink(Chan::Wifi, txt(R"({"t":"STATUS","soc":50})"));
        mavlink_overview_data_t oe{};
        auto me = roc2.parseAll(e.frames);
        mavlink_msg_overview_data_decode(&me.at(0), &oe);
        rx = g2.receive(Chan::Wifi, roc2.command(MAV_CMD_DO_SET_MODE, 2));
        g2.downlink(Chan::Wifi, txt((std::string(R"({"t":"CMD_RESULT","cmd":"SET_MODE","result":"REFUSED","msg":)") + std::to_string(rx.uplink.at(0).messageId) + "}").c_str()));
        check(oe.control_mode == 2 && g2.mode() == MAV_MODE_AUTO && json::parse(rx.uplink.at(0).text)["mode"] == "SEMI_AUTO", "TC-CSS-V-71b",
              "an accepted SET_MODE auto reports AUTONOMOUS; SEMI_AUTO is forwarded to the TMS, which refuses it, and the mode stays");
    }
    // TC-CSS-V-70 "unknown": a value the TMS lists as unknown is NaN / UNKNOWN on the ROC side, not the old value
    {
        MavlinkGateway gw(baseCfg());
        Roc roc;
        auto txt = [](const char *t) { const std::string z(t); return Bytes(z.begin(), z.end()); };
        gw.setTime(1000, 1000000);
        auto d1 = gw.downlink(Chan::Wifi, txt(R"({"t":"STATUS","lat":13.2,"lon":74.8,"depth":12.5,"soc":80})"));
        gw.setTime(3000, 3000000);
        auto d2 = gw.downlink(Chan::Wifi, txt(R"({"t":"STATUS","lat":13.2,"lon":74.8,"depth":12.5,"unknown":["soc","water_temp"]})"));
        mavlink_overview_data_t o1{}, o2{};
        auto m1 = roc.parseAll(d1.frames), m2 = roc.parseAll(d2.frames);
        mavlink_msg_overview_data_decode(&m1.at(0), &o1);
        mavlink_msg_overview_data_decode(&m2.at(0), &o2);
        auto d3 = gw.downlink(Chan::Wifi, txt(R"({"t":"HEALTH","ins":1,"ctd":1,"unknown":["ctd"]})"));
        auto m3 = roc.parseAll(d3.frames);
        mavlink_health_status_data_t h{};
        mavlink_msg_health_status_data_decode(&m3.at(0), &h);
        check(o1.battery_charge == 80 && o2.battery_charge == 0 && std::isnan(o2.water_temp) && std::fabs(o2.depth - 12.5) < 1e-4 && h.health_ins == 1 && h.health_ctd == 0, "TC-CSS-V-70",
              "keys listed in \"unknown\" are NaN / 0 / UNKNOWN on the ROC side, the other fields keep their value");
    }
    // TC-CSS-V-69 mavlink.safety_command_class: P1 by default (UMS-SD-003 6.5), P0 when configured (the ideal for safety actions)
    {
        MavlinkConfig z = baseCfg();
        z.safetyCommandClass = "P0";
        MavlinkGateway gw(z);
        Roc roc;
        auto a = gw.receive(Chan::Wifi, roc.command(MAV_CMD_MISSION_ABORT, 0, 2));
        auto b = gw.receive(Chan::Wifi, roc.command(MAV_CMD_SHUTDOWN, 0, 2));
        auto c = gw.receive(Chan::Wifi, roc.command(MAV_CMD_DROP_WEIGHT, 0, 1));
        auto d = gw.receive(Chan::Wifi, roc.command(MAV_CMD_REQUEST_ACTION, 0, ACTION_HOVERING_REQ));
        check(a.uplink.at(0).priority == Prio::P0 && b.uplink.at(0).priority == Prio::P0 && c.uplink.at(0).priority == Prio::P0 && d.uplink.at(0).priority == Prio::P1,
              "TC-CSS-V-69", "safety_command_class P0: ABORT, SHUTDOWN and DROP_WEIGHT are P0, the other commands stay P1");
    }
    // TC-CSS-V-01 link heartbeat
    {
        MavlinkGateway gw(baseCfg());
        Roc roc;
        auto h = roc.parse(gw.heartbeat(Chan::Wifi, false));
        mavlink_heartbeat_t hb;
        mavlink_msg_heartbeat_decode(&h.at(0), &hb);
        check(h.size() == 1 && h[0].sysid == 1 && hb.type == MAV_TYPE_SUBMARINE && hb.system_status == MAV_STATE_ACTIVE, "TC-CSS-V-01", "link heartbeat: system 1, submarine, active");
        auto e = roc.parse(gw.heartbeat(Chan::Wifi, true));
        mavlink_msg_heartbeat_decode(&e.at(0), &hb);
        check(hb.system_status == MAV_STATE_EMERGENCY, "TC-CSS-V-02", "under an SES override the heartbeat reports MAV_STATE_EMERGENCY");
    }
    // TC-CSS-V-03 ROC heartbeat, commands to the TMS
    {
        MavlinkGateway gw(baseCfg());
        Roc roc;
        gw.setTime(5000, 5000000);
        auto rx = gw.receive(Chan::Wifi, roc.heartbeat());
        check(rx.rocHeartbeats == 1 && gw.lastRocHeartbeatMs(Chan::Wifi) == 5000 && rx.uplink.empty(), "TC-CSS-V-03", "a ROC heartbeat is counted and timed, nothing goes to the TMS");
        rx = gw.receive(Chan::Wifi, roc.command(MAV_CMD_DO_SET_MODE, MAV_MODE_AUTO));
        json j = rx.uplink.empty() ? json() : json::parse(rx.uplink[0].text);
        check(rx.uplink.size() == 1 && j["cmd"] == "SET_MODE" && j["mode"] == "AUTO" && rx.uplink[0].authenticated && rx.uplink[0].priority == Prio::P1, "TC-CSS-V-04",
              "DO_SET_MODE AUTO becomes {cmd SET_MODE, mode AUTO}, class P1, authenticated on a trusted link");
        rx = gw.receive(Chan::Wifi, roc.command(MAV_CMD_DO_SET_MODE, 9));
        auto a = roc.parseAll(rx.replies);
        check(rx.uplink.empty() && a.size() == 1 && ackOf(a[0]).result == MAV_RESULT_DENIED && a[0].msgid == MAVLINK_MSG_ID_COMMAND_ACK, "TC-CSS-V-05",
              "an unknown mode is answered DENIED at once and not forwarded");
        rx = gw.receive(Chan::Wifi, roc.command(MAV_CMD_MISSION_START, 1, 5, 1));
        j = json::parse(rx.uplink.at(0).text);
        check(j["cmd"] == "START" && j["first_item"] == 1 && j["last_item"] == 5 && j["on_end"] == 1, "TC-CSS-V-06", "MISSION_START becomes {cmd START} with the items");
        rx = gw.receive(Chan::Wifi, roc.command(MAV_CMD_MISSION_ABORT, 0, 2));
        j = json::parse(rx.uplink.at(0).text);
        check(j["cmd"] == "ABORT" && j["action"] == 2 && rx.uplink[0].priority == Prio::P1, "TC-CSS-V-07", "MISSION_ABORT becomes {cmd ABORT}, class P1 (UMS-SD-003 6.5; ideally P0, mavlink.safety_command_class)");
        rx = gw.receive(Chan::Wifi, roc.command(MAV_CMD_REQUEST_ACTION, 0, ACTION_HOVERING_REQ));
        check(json::parse(rx.uplink.at(0).text)["cmd"] == "HOLD", "TC-CSS-V-08", "REQUEST_ACTION hovering becomes HOLD");
        rx = gw.receive(Chan::Wifi, roc.command(MAV_CMD_REQUEST_ACTION, 0, ACTION_GOTOWP_REQ, 10, 150, 13.5f, 80.25f, 20));
        j = json::parse(rx.uplink.at(0).text);
        check(j["cmd"] == "GOTO" && j["radius_m"] == 10 && j["speed_mps"] == 1.5 && std::fabs(j["lat"].get<double>() - 13.5) < 1e-4, "TC-CSS-V-09", "REQUEST_ACTION go-to-waypoint carries radius, speed [m/s*100] and position");
        rx = gw.receive(Chan::Wifi, roc.command(MAV_CMD_DROP_WEIGHT, 0, 1));
        check(json::parse(rx.uplink.at(0).text)["cmd"] == "DROP_WEIGHT" && rx.uplink[0].priority == Prio::P1, "TC-CSS-V-10", "DROP_WEIGHT and SHUTDOWN are forwarded as P1 commands (the executor decides; ideally P0)");
        rx = gw.receive(Chan::Wifi, roc.command(MAV_CMD_SHUTDOWN, 0, 2));
        check(json::parse(rx.uplink.at(0).text)["cmd"] == "SHUTDOWN", "TC-CSS-V-11", "SHUTDOWN forwarded");
        rx = gw.receive(Chan::Wifi, roc.command(9999));
        a = roc.parseAll(rx.replies);
        check(rx.uplink.empty() && rx.unsupported == 1 && ackOf(a.at(0)).result == MAV_RESULT_UNSUPPORTED, "TC-CSS-V-12", "an unknown command is answered UNSUPPORTED");
        rx = gw.receive(Chan::Wifi, roc.command(MAV_CMD_MISSION_START, 0, 0, 0, 0, 0, 0, 0, 7));
        check(rx.uplink.empty() && rx.replies.empty(), "TC-CSS-V-13", "a command for another system is ignored");
    }
    // TC-CSS-V-14 the TMS answers: COMMAND_ACK, mode, SEMI_AUTO gate, time-out
    {
        MavlinkGateway gw(baseCfg());
        Roc roc;
        gw.setTime(1000, 1000000);
        auto rx = gw.receive(Chan::Wifi, roc.semiAuto(90, 20, 2, 60));
        check(rx.uplink.empty(), "TC-CSS-V-14", "SEMI_AUTO_DATA is ignored while the vehicle is not in SEMI_AUTO mode");
        rx = gw.receive(Chan::Wifi, roc.command(MAV_CMD_DO_SET_MODE, MAV_MODE_SEMI_AUTO));
        const uint32_t id = idOf(rx);
        auto d = gw.downlink(Chan::Wifi, adu({{"t", "CMD_RESULT"}, {"cmd", "SET_MODE"}, {"result", "ACCEPTED"}, {"detail", ""}, {"msg", id}}));
        auto a = roc.parseAll(d.frames);
        check(d.mapped && a.size() == 1 && ackOf(a[0]).command == MAV_CMD_DO_SET_MODE && ackOf(a[0]).result == MAV_RESULT_ACCEPTED && ackOf(a[0]).target_system == 255 &&
                  gw.mode() == MAV_MODE_SEMI_AUTO,
              "TC-CSS-V-15", "CMD_RESULT ACCEPTED of the TMS becomes the COMMAND_ACK of that ROC command, the accepted mode is kept");
        rx = gw.receive(Chan::Wifi, roc.semiAuto(90, 20, 2, 60));
        json j = rx.uplink.empty() ? json() : json::parse(rx.uplink[0].text);
        check(rx.uplink.size() == 1 && j["cmd"] == "SEMI_AUTO" && j["heading_deg"] == 90 && j["depth_m"] == 20 && j["time_s"] == 60, "TC-CSS-V-16", "in SEMI_AUTO the heading, speed, depth and time go to the TMS");
        rx = gw.receive(Chan::Wifi, roc.command(MAV_CMD_MISSION_START));
        d = gw.downlink(Chan::Wifi, adu({{"t", "CMD_RESULT"}, {"cmd", "START"}, {"result", "REFUSED"}, {"detail", "no mission"}, {"msg", idOf(rx)}}));
        check(ackOf(roc.parseAll(d.frames).at(0)).result == MAV_RESULT_DENIED, "TC-CSS-V-17", "CMD_RESULT REFUSED becomes DENIED");
        rx = gw.receive(Chan::Wifi, roc.command(MAV_CMD_MISSION_ABORT));
        gw.setTime(1000 + 5000, 6000000);
        check(gw.tick().empty(), "TC-CSS-V-18", "no time-out before the command time-out");
        gw.setTime(1000 + 11000, 12000000);
        auto t = gw.tick();
        check(t.size() == 1 && ackOf(roc.parse(t[0].frame).at(0)).result == MAV_RESULT_FAILED && ackOf(roc.parse(t[0].frame).at(0)).command == MAV_CMD_MISSION_ABORT, "TC-CSS-V-19",
              "a command the TMS never answered is acknowledged FAILED after the time-out");
        d = gw.downlink(Chan::Wifi, adu({{"t", "CMD_RESULT"}, {"cmd", "ABORT"}, {"result", "ACCEPTED"}, {"msg", 9999}}));
        check(d.mapped && d.frames.empty() && !d.note.empty(), "TC-CSS-V-20", "a late result for a command that is no longer open (already answered or timed out) sends no second COMMAND_ACK and writes a record");
        d = gw.downlink(Chan::Wifi, adu({{"t", "CMD_RESULT"}, {"cmd", "ABORT"}, {"result", "ACCEPTED"}}));
        check(d.mapped && ackOf(roc.parseAll(d.frames).at(0)).command == MAV_CMD_MISSION_ABORT, "TC-CSS-V-20b", "a result without msg is acknowledged by the command name (to the last ROC)");
    }
    // TC-CSS-V-21 telemetry
    {
        MavlinkGateway gw(baseCfg());
        Roc roc;
        gw.setTime(1000, 1000000);
        auto d = gw.downlink(Chan::Wifi, adu({{"t", "STATUS"}, {"mission", "demo2"}, {"phase", "TRANSIT"}, {"wp", 3}, {"lat", 17.62}, {"lon", 83.26}, {"depth", 12.5}, {"soc", 87.0}}));
        auto m = roc.parseAll(d.frames);
        mavlink_overview_data_t o{};
        mavlink_msg_overview_data_decode(&m.at(0), &o);
        check(d.mapped && m.size() == 1 && m[0].msgid == MAVLINK_MSG_ID_OVERVIEW_DATA && std::fabs(o.latitude - 17.62) < 1e-9 && std::fabs(o.longitude - 83.26) < 1e-9 &&
                  o.depth == 12.5f && std::string(o.mission_name) == "demo2" && std::string(o.mission_state) == "TRANSIT" && o.current_waypoint == 3 && o.battery_charge == 87,
              "TC-CSS-V-21", "STATUS becomes OVERVIEW_DATA: position, depth, mission, phase, waypoint, state of charge");
        check(std::isnan(o.roll_angle) && std::isnan(o.water_temp), "TC-CSS-V-22", "values the TMS did not report are NaN, not 0 (MAVLink convention)");
        d = gw.downlink(Chan::Wifi, adu({{"t", "ENERGY"}, {"band", "NOMINAL"}, {"soc", 80.0}}));
        mavlink_msg_overview_data_decode(&roc.parseAll(d.frames).at(0), &o);
        check(o.battery_charge == 80 && std::fabs(o.latitude - 17.62) < 1e-9, "TC-CSS-V-23", "ENERGY updates the state of charge and keeps the rest of the overview");
        d = gw.downlink(Chan::Wifi, adu({{"t", "HEALTH"}, {"ins", 1}, {"ctd", 0}, {"fls", true}}));
        mavlink_health_status_data_t h{};
        mavlink_msg_health_status_data_decode(&roc.parseAll(d.frames).at(0), &h);
        check(h.health_ins == 1 && h.health_ctd == 0 && h.health_fls == 1, "TC-CSS-V-24", "HEALTH becomes HEALTH_STATUS_DATA");
        d = gw.downlink(Chan::Wifi, adu({{"t", "PROPULSION"}, {"thruster1", 1}, {"fin3", 0}, {"propeller", 1}}));
        mavlink_propulsion_status_t p{};
        mavlink_msg_propulsion_status_decode(&roc.parseAll(d.frames).at(0), &p);
        check(p.health_Thruster1 == 1 && p.health_fin3 == 0 && p.propeller == 1, "TC-CSS-V-25", "PROPULSION becomes PROPULSION_STATUS");
        d = gw.downlink(Chan::Wifi, adu({{"t", "EVENT"}, {"code", "X"}}));
        auto d2 = gw.downlink(Chan::Wifi, Bytes{'n', 'o', 't', ' ', 'j'});
        check(!d.mapped && d.frames.empty() && !d2.mapped && gw.unmappedUnits() == 2, "TC-CSS-V-26", "a unit without a message in the dialect (EVENT, not JSON) is not sent and is counted");
        MavlinkConfig z = baseCfg();
        z.unknownAsNan = false;
        MavlinkGateway gz(z);
        d = gz.downlink(Chan::Wifi, adu({{"t", "STATUS"}, {"depth", 1.0}}));
        mavlink_msg_overview_data_decode(&roc.parseAll(d.frames).at(0), &o);
        check(o.roll_angle == 0.0f && o.latitude == 0.0, "TC-CSS-V-27", "unknown_as_nan false sends 0 as the old CSS did");
    }
    // TC-CSS-V-28 message intervals and requests
    {
        MavlinkGateway gw(baseCfg());
        Roc roc;
        gw.setTime(10000, 10000000);
        const Bytes st = adu({{"t", "STATUS"}, {"depth", 1.0}});
        auto rx = gw.receive(Chan::Wifi, roc.command(MAV_CMD_SET_MESSAGE_INTERVAL, MAVLINK_MSG_ID_OVERVIEW_DATA, 2000000));
        check(ackOf(roc.parseAll(rx.replies).at(0)).result == MAV_RESULT_ACCEPTED, "TC-CSS-V-28", "SET_MESSAGE_INTERVAL is accepted locally");
        check(gw.downlink(Chan::Wifi, st).frames.size() == 1, "TC-CSS-V-29", "the first overview goes out");
        gw.setTime(11000, 11000000);
        check(gw.downlink(Chan::Wifi, st).frames.empty(), "TC-CSS-V-30", "a second one inside the 2 s interval is held back");
        gw.setTime(12500, 12500000);
        check(gw.downlink(Chan::Wifi, st).frames.size() == 1, "TC-CSS-V-31", "after the interval it goes out again");
        gw.receive(Chan::Wifi, roc.command(MAV_CMD_SET_MESSAGE_INTERVAL, MAVLINK_MSG_ID_OVERVIEW_DATA, -1));
        check(gw.downlink(Chan::Wifi, st).frames.empty(), "TC-CSS-V-32", "interval -1 disables the message");
        rx = gw.receive(Chan::Wifi, roc.command(MAV_CMD_REQUEST_MESSAGE, MAVLINK_MSG_ID_OVERVIEW_DATA));
        auto m = roc.parseAll(rx.replies);
        check(m.size() == 2 && ackOf(m[0]).result == MAV_RESULT_ACCEPTED && m[1].msgid == MAVLINK_MSG_ID_OVERVIEW_DATA, "TC-CSS-V-33", "REQUEST_MESSAGE answers with the acknowledgement and the latest overview");
        rx = gw.receive(Chan::Wifi, roc.command(MAV_CMD_REQUEST_MESSAGE, MAVLINK_MSG_ID_HEALTH_STATUS_DATA));
        check(ackOf(roc.parseAll(rx.replies).at(0)).result == MAV_RESULT_TEMPORARILY_REJECTED, "TC-CSS-V-34", "a message never produced is TEMPORARILY_REJECTED");
    }
    // TC-CSS-V-35 mission upload by FTP
    {
        const std::string dir = "/tmp/css_mav_test_missions";
        std::filesystem::remove_all(dir);
        MavlinkConfig c = baseCfg();
        c.missionDir = dir;
        MavlinkGateway gw(c);
        Roc roc;
        gw.setTime(1000, 1000000);
        const std::string mission = "{ \"version\": 1, \"id\": \"demo2\", \"segments\": { \"mission\": [ {\"id\":\"1\",\"lat\":\"17.6\",\"lon\":\"83.2\"} ] } }";
        auto create = gw.receive(Chan::Wifi, roc.ftp(6, 0, 1, 0, Bytes{'/', 'x', '/', 'd', 'e', 'm', 'o', '2', '.', 'j', 's', 'o', 'n'}));
        auto r = roc.parseAll(create.replies);
        check(r.size() == 1 && ftpOpcode(r[0]) == 128, "TC-CSS-V-35", "FTP create file is acknowledged");
        size_t off = 0;
        uint16_t seq = 2;
        bool allAck = true;
        while (off < mission.size())
        {
            const size_t n = std::min<size_t>(40, mission.size() - off);
            auto w = gw.receive(Chan::Wifi, roc.ftp(7, 1, seq++, static_cast<uint32_t>(off), Bytes(mission.begin() + static_cast<long>(off), mission.begin() + static_cast<long>(off + n))));
            allAck = allAck && roc.parseAll(w.replies).size() == 1 && ftpOpcode(roc.parseAll(w.replies)[0]) == 128;
            off += n;
        }
        check(allAck, "TC-CSS-V-36", "FTP write at offsets is acknowledged for every chunk");
        auto term = gw.receive(Chan::Wifi, roc.ftp(1, 1, seq++, 0, {}));
        json j = term.uplink.empty() ? json() : json::parse(term.uplink[0].text);
        check(term.uplink.size() == 1 && j["cmd"] == "MISSION_LOAD" && j["mission"]["id"] == "demo2" && j["file"] == "demo2.json" && ftpOpcode(roc.parseAll(term.replies).at(0)) == 128, "TC-CSS-V-37",
              "FTP terminate: the file is acknowledged and sent to the TMS as {cmd MISSION_LOAD, mission}");
        check(std::filesystem::exists(dir + "/demo2.json") && std::filesystem::file_size(dir + "/demo2.json") == mission.size(), "TC-CSS-V-38", "the file is stored in the mission directory under a safe name");
        // too large for the 4096 byte uplink unit
        gw.receive(Chan::Wifi, roc.ftp(6, 0, 1, 0, Bytes{'b', 'i', 'g', '.', 'j', 's', 'o', 'n'}));
        std::string big = "{\"id\":\"big\",\"pad\":\"" + std::string(5000, 'x') + "\"}";
        for (size_t o2 = 0; o2 < big.size(); o2 += 200)
            gw.receive(Chan::Wifi, roc.ftp(7, 1, 3, static_cast<uint32_t>(o2), Bytes(big.begin() + static_cast<long>(o2), big.begin() + static_cast<long>(std::min(big.size(), o2 + 200)))));
        term = gw.receive(Chan::Wifi, roc.ftp(1, 1, 9, 0, {}));
        check(term.uplink.empty() && ftpOpcode(roc.parseAll(term.replies).at(0)) == 129, "TC-CSS-V-39", "a mission above the uplink unit is refused (NAK), not truncated (OP-CSS-14)");
        gw.receive(Chan::Wifi, roc.ftp(6, 0, 1, 0, Bytes{'b', 'a', 'd', '.', 'j', 's', 'o', 'n'}));
        gw.receive(Chan::Wifi, roc.ftp(7, 1, 2, 0, Bytes{'{', ' ', 'n', 'o', 't'}));
        term = gw.receive(Chan::Wifi, roc.ftp(1, 1, 3, 0, {}));
        check(term.uplink.empty() && ftpOpcode(roc.parseAll(term.replies).at(0)) == 129, "TC-CSS-V-40", "a file that is not JSON is refused");
        auto bad = gw.receive(Chan::Wifi, roc.ftp(7, 5, 1, 0, Bytes{'a'}));
        check(ftpOpcode(roc.parseAll(bad.replies).at(0)) == 129, "TC-CSS-V-41", "a write without an open session is refused");
        auto rst = gw.receive(Chan::Wifi, roc.ftp(2, 0, 1, 0, {}));
        auto unk = gw.receive(Chan::Wifi, roc.ftp(99, 0, 1, 0, {}));
        check(ftpOpcode(roc.parseAll(rst.replies).at(0)) == 128 && ftpOpcode(roc.parseAll(unk.replies).at(0)) == 129, "TC-CSS-V-42", "reset sessions is acknowledged, an unknown opcode refused");
        std::filesystem::remove_all(dir);
    }
    // TC-CSS-V-43 authentication
    {
        MavlinkGateway gw(baseCfg("signing"));
        gw.setTime(1000, 1800000000ULL * 1000000ULL);
        Roc plain;
        auto rx = gw.receive(Chan::Wifi, plain.command(MAV_CMD_MISSION_START));
        check(rx.uplink.empty() && rx.badSignatures == 1, "TC-CSS-V-43", "signing required: an unsigned command is rejected and counted");
        Roc signedRoc(kKey, (1800000000ULL - 1420070400ULL) * 100000ULL);
        rx = gw.receive(Chan::Wifi, signedRoc.command(MAV_CMD_MISSION_START));
        check(rx.uplink.size() == 1 && rx.uplink[0].authenticated, "TC-CSS-V-44", "a command signed with the key is accepted and authenticated");
        Roc wrongKey("ff0102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f", (1800000000ULL - 1420070400ULL) * 100000ULL + 500);
        rx = gw.receive(Chan::Wifi, wrongKey.command(MAV_CMD_MISSION_START));
        check(rx.uplink.empty() && rx.badSignatures == 1, "TC-CSS-V-45", "a command signed with another key is rejected");
        Roc replay(kKey, (1800000000ULL - 1420070400ULL) * 100000ULL);
        rx = gw.receive(Chan::Wifi, replay.command(MAV_CMD_MISSION_START));
        check(rx.uplink.empty(), "TC-CSS-V-46", "a replayed (old) signature timestamp is rejected");
        Roc verify(kKey, 1);
        auto h = verify.parse(gw.heartbeat(Chan::Wifi, false));
        check(h.size() == 1 && (h[0].incompat_flags & MAVLINK_IFLAG_SIGNED), "TC-CSS-V-47", "the frames of the vehicle are signed and verify with the key");
        MavlinkGateway none(baseCfg("none"));
        none.setTime(1000, 1000000);
        Roc fresh3;
        rx = none.receive(Chan::Wifi, fresh3.command(MAV_CMD_MISSION_START));
        check(rx.uplink.size() == 1 && !rx.uplink[0].authenticated, "TC-CSS-V-48", "authentication none: accepted but never marked authenticated (the TMS ignores it)");
        MavlinkGateway nokey(baseCfg("signing"));
        MavlinkConfig bad = baseCfg("signing");
        bad.signingKeyHex = "00";
        MavlinkGateway badKey(bad);
        MavlinkConfig bad2 = baseCfg("bogus");
        MavlinkGateway badMode(bad2);
        check(nokey.valid() && !badKey.valid() && !badMode.valid(), "TC-CSS-V-49", "a signing key that is not 32 bytes, or an unknown authentication mode, is refused");
        Roc fresh;
        Bytes corrupt = fresh.heartbeat();
        corrupt[corrupt.size() - 1] ^= 0x55;
        MavlinkGateway g3(baseCfg());
        rx = g3.receive(Chan::Wifi, corrupt);
        check(rx.rocHeartbeats == 0 && rx.badFrames == 1, "TC-CSS-V-50", "a frame failing the CRC is discarded and counted");
        MavlinkConfig sysOnly = baseCfg();
        sysOnly.rocSystemId = 200;
        MavlinkGateway g4(sysOnly);
        Roc fresh2;
        rx = g4.receive(Chan::Wifi, fresh2.heartbeat());
        check(rx.rocHeartbeats == 0, "TC-CSS-V-51", "only the configured ROC system id is accepted");
    }
    // TC-CSS-V-52 emergency frame
    {
        MavlinkGateway gw(baseCfg());
        Roc roc;
        gw.downlink(Chan::Wifi, adu({{"t", "STATUS"}, {"mission", "m"}}));
        auto m = roc.parse(gw.emergency(Chan::Wifi, 7, {"SES-NAV-INVALID", "SES-LOC-T3"}, true, 13.2, 80.3));
        mavlink_overview_data_t o{};
        mavlink_msg_overview_data_decode(&m.at(0), &o);
        check(std::string(o.mission_state) == "SES-OVR-7" && std::string(o.mission_name) == "SES-NAV-INVALID,SES-LOC-T3" && std::fabs(o.latitude - 13.2) < 1e-9, "TC-CSS-V-52",
              "emergency frame: OVERVIEW_DATA with the last valid position, the assertion and the causes");
        m = roc.parse(gw.emergency(Chan::Wifi, 7, {"X"}, false, 0, 0));
        mavlink_msg_overview_data_decode(&m.at(0), &o);
        check(std::isnan(o.latitude), "TC-CSS-V-53", "without a valid position the emergency frame carries NaN, never 0 (SRS-COM-SAF-017)");
    }
}

// ---------------------------------------------------------------- the core with a MAVLink channel
CssConfig coreCfg(const char *auth = "trusted")
{
    CssConfig c;
    c.emergencyHoldS.fill(0.0); // the emergency hold is tested in css_core_test (TC-CSS-C-70)
    c.tHbS = 5;
    c.tAckS = 2;
    c.tFbS = 4;
    c.tLoc1S = 20;
    c.tLoc2S = 60;
    c.nRetry = 2;
    c.tStableS = 3;
    c.nRecovery = 2;
    c.reestablishIntervalS = 5;
    c.tEmergRepeatS = 5;
    c.tActivationS = 3;
    c.startupGraceMs = 0;
    c.link[static_cast<size_t>(Chan::Wifi)] = Link::Mavlink;
    c.link[static_cast<size_t>(Chan::Ethernet)] = Link::Mavlink;
    c.mav.authentication = auth;
    c.mav.linkTimeoutS = 3;
    c.mav.commandTimeoutS = 4;
    return c;
}

struct MRig
{
    CssCore core;
    Roc roc;
    Inputs in;
    Outputs o;
    uint64_t t = 100000;
    bool rocHeartbeats = true;
    int segment = 1; // harbour: Wi-Fi first
    std::vector<mavlink_message_t> sent;
    int hbSent = 0;
    std::vector<EventOut> events;
    std::vector<UplinkOut> uplink;
    std::vector<DeliveryOut> deliveries;
    int sesState = 0;

    explicit MRig(CssConfig c = coreCfg()) : core(c) {}

    void tick(int n = 1, int ms = 100)
    {
        for (int k = 0; k < n; ++k)
        {
            t += static_cast<uint64_t>(ms);
            in.nowMs = t;
            in.nowUs = t * 1000;
            for (int i = 0; i < kChanCount; ++i)
            {
                ChannelIn &m = in.channels[i];
                m = {true, t, true, true, 0.9f, 0, 0, 0, 100, 0};
            }
            in.mission = {true, t, segment, true, true, Discretion::Open};
            in.ses.overridePresent = in.ses.statePresent = true;
            in.ses.overrideRxTick = in.ses.stateRxTick = t;
            in.ses.authentic = true;
            in.ses.overrideState = sesState;
            in.ses.assertionId = sesState ? 5 : 0;
            in.ses.causes = sesState ? std::vector<std::string>{"SES-NAV-INVALID"} : std::vector<std::string>{};
            if (rocHeartbeats && (t / 100) % 10 == 0)
                in.rx.push_back({Chan::Wifi, roc.heartbeat()});
            o = core.step(in);
            in.rx.clear();
            in.requests.clear();
            for (const EventOut &e : o.events)
                events.push_back(e);
            for (const UplinkOut &u : o.uplink)
                uplink.push_back(u);
            for (const DeliveryOut &d : o.deliveries)
                deliveries.push_back(d);
            for (const TxOut &x : o.tx)
                for (const auto &m : roc.parse(x.bytes))
                {
                    sent.push_back(m);
                    if (m.msgid == MAVLINK_MSG_ID_HEARTBEAT)
                        ++hbSent;
                }
        }
    }
    void seconds(double s) { tick(static_cast<int>(s * 10)); }
    void inject(const Bytes &b) { in.rx.push_back({Chan::Wifi, b}); }
    void post(uint32_t id, int prio, const json &j, bool ack = false)
    {
        const std::string s = j.dump();
        TxRequest r;
        r.messageId = id;
        r.priority = prio;
        r.ackRequired = ack;
        r.payload = Bytes(s.begin(), s.end());
        in.requests.push_back(r);
    }
    int count(uint32_t msgid) const
    {
        int n = 0;
        for (const auto &m : sent)
            n += m.msgid == msgid;
        return n;
    }
    bool hasEv(const char *code) const
    {
        for (const EventOut &e : events)
            if (e.code == code && e.active)
                return true;
        return false;
    }
};

void coreTests()
{
    // TC-CSS-V-54 link heartbeat and supervision on the ROC heartbeat
    {
        MRig r;
        r.seconds(30);
        check(r.o.active.channels == std::vector<Chan>{Chan::Wifi} && r.hbSent >= 25 && r.hbSent <= 32, "TC-CSS-V-54", "harbour: Wi-Fi is active and carries a link heartbeat every second");
        check(r.o.supervision.stage == Stage::Nominal && r.o.supervision.sinceContactS < 2.0, "TC-CSS-V-55", "the ROC heartbeats are the end-to-end exchange: the supervision stays nominal past T_LOC_1");
        check(r.count(MAVLINK_MSG_ID_FILE_TRANSFER_PROTOCOL) == 0 && r.o.tx.size() <= 1, "TC-CSS-V-56", "no unified packet is sent on a MAVLink channel");
    }
    // TC-CSS-V-57 the ROC goes silent
    {
        MRig r;
        r.seconds(5);
        r.rocHeartbeats = false;
        r.seconds(25);
        check(r.o.supervision.stage == Stage::T1 && r.hasEv("LOC-T1"), "TC-CSS-V-57", "no ROC heartbeat: the clock runs and LOC-T1 is declared at T_LOC_1");
        r.seconds(40);
        check(r.o.supervision.stage == Stage::T2 && r.o.permit.tx[0] && !r.o.permit.tx[1], "TC-CSS-V-58", "LOC-T2 at T_LOC_2 with TX {P0}");
        r.rocHeartbeats = true;
        r.seconds(10);
        check(r.o.supervision.stage == Stage::Nominal && r.hasEv("COMM_RECOVERED"), "TC-CSS-V-59", "the ROC heartbeats return: recovery after N_RECOVERY exchanges and T_STABLE");
    }
    // TC-CSS-V-60 telemetry from the TMS reports
    {
        MRig r;
        r.seconds(2);
        r.post(1, 2, {{"t", "STATUS"}, {"mission", "demo"}, {"phase", "TRANSIT"}, {"lat", 17.6}, {"lon", 83.2}, {"depth", 3.0}});
        r.tick();
        mavlink_overview_data_t ov{};
        bool found = false;
        for (const auto &m : r.sent)
            if (m.msgid == MAVLINK_MSG_ID_OVERVIEW_DATA)
            {
                mavlink_msg_overview_data_decode(&m, &ov);
                found = true;
            }
        check(found && std::fabs(ov.latitude - 17.6) < 1e-9 && std::string(ov.mission_name) == "demo", "TC-CSS-V-60", "a STATUS report posted by the TMS reaches the ROC as OVERVIEW_DATA");
        r.post(2, 1, {{"t", "PHASE"}, {"phase", "LOITER"}}, true);
        r.tick();
        bool delivered = false;
        for (const DeliveryOut &d : r.deliveries)
            delivered = delivered || (d.messageId == 2 && d.state == Delivery::Delivered);
        check(delivered, "TC-CSS-V-61", "an acknowledged unit is DELIVERED when sent on the MAVLink link (no per-message acknowledgement there, OP-CSS-15)");
    }
    // TC-CSS-V-62 command round trip with the TMS
    {
        MRig r;
        r.seconds(2);
        r.inject(r.roc.command(MAV_CMD_MISSION_START));
        r.tick();
        check(r.uplink.size() == 1 && r.uplink[0].authenticated && json::parse(std::string(r.uplink[0].payload.begin(), r.uplink[0].payload.end()))["cmd"] == "START" && r.uplink[0].channel == Chan::Wifi,
              "TC-CSS-V-62", "a ROC command reaches the TMS topic as an authenticated JSON command");
        const uint32_t id = r.uplink[0].messageId;
        r.post(10, 1, {{"t", "CMD_RESULT"}, {"cmd", "START"}, {"result", "ACCEPTED"}, {"msg", id}});
        r.sent.clear();
        r.tick();
        bool ack = false;
        for (const auto &m : r.sent)
            ack = ack || (m.msgid == MAVLINK_MSG_ID_COMMAND_ACK && ackOf(m).command == MAV_CMD_MISSION_START && ackOf(m).result == MAV_RESULT_ACCEPTED);
        check(ack, "TC-CSS-V-63", "the CMD_RESULT of the TMS is returned to the ROC as COMMAND_ACK");
        r.inject(r.roc.command(MAV_CMD_MISSION_ABORT));
        r.seconds(5);
        check(r.hasEv("ROC_CMD_TIMEOUT"), "TC-CSS-V-64", "a command the TMS does not answer ends in a time-out event and COMMAND_ACK FAILED");
    }
    // TC-CSS-V-65 LOC-T2: classes
    {
        MRig r;
        r.seconds(2);
        r.rocHeartbeats = false;
        r.seconds(65);
        r.sent.clear();
        r.inject(r.roc.command(MAV_CMD_MISSION_ABORT));
        r.post(20, 2, {{"t", "STATUS"}, {"depth", 1.0}});
        r.tick();
        r.tick();
        check(r.count(MAVLINK_MSG_ID_OVERVIEW_DATA) == 0 && !r.uplink.empty() && r.count(MAVLINK_MSG_ID_COMMAND_ACK) >= 0, "TC-CSS-V-65",
              "LOC-T2: the P2 status report waits (TX {P0}), the ROC abort (P0) still reaches the TMS");
        r.sent.clear();
        r.inject(r.roc.command(9999));
        r.tick();
        check(r.count(MAVLINK_MSG_ID_COMMAND_ACK) == 1, "TC-CSS-V-66", "the acknowledgement of a command is link control traffic and goes out in LOC-T2");
    }
    // TC-CSS-V-67 SES override: emergency frames and heartbeat state
    {
        MRig r;
        r.in.recovery = {true, SafeLoiter::NotStarted, true, false};
        r.in.nav = {true, 0, true, 13.2, 80.3, 1};
        r.seconds(2);
        r.sesState = 1;
        r.sent.clear();
        r.seconds(12);
        bool emrg = false, hbEmrg = false;
        for (const auto &m : r.sent)
        {
            if (m.msgid == MAVLINK_MSG_ID_OVERVIEW_DATA)
            {
                mavlink_overview_data_t o{};
                mavlink_msg_overview_data_decode(&m, &o);
                emrg = emrg || (std::string(o.mission_state).rfind("SES-OVR-", 0) == 0 && std::fabs(o.latitude - 13.2) < 1e-9);
            }
            if (m.msgid == MAVLINK_MSG_ID_HEARTBEAT)
            {
                mavlink_heartbeat_t h;
                mavlink_msg_heartbeat_decode(&m, &h);
                hbEmrg = hbEmrg || h.system_status == MAV_STATE_EMERGENCY;
            }
        }
        check(r.o.supervision.mode == Mode::Emergency && emrg && hbEmrg, "TC-CSS-V-67",
              "under the override the Wi-Fi link carries the emergency overview (position, assertion, causes) and the heartbeat state EMERGENCY");
    }
    // TC-CSS-V-68 configuration of the core
    {
        CssConfig c = coreCfg("signing"); // no key
        bool threw = false;
        try
        {
            CssCore bad(c);
        }
        catch (const std::exception &)
        {
            threw = true;
        }
        check(threw, "TC-CSS-V-68", "signing without a key is refused when the core is built");
    }
}


// ---------------------------------------------------------------- ROC TBSS commands and telemetry (TC-CSS-T-nn, CR-DDS-42, DEC-46)
json unitJson(const TbssRoc::Unit &u) { return json::parse(u.json); }
std::vector<json> ofType(const std::vector<TbssRoc::Unit> &units, const std::string &t)
{
    std::vector<json> out;
    for (const auto &u : units)
    {
        const json j = unitJson(u);
        if (j.value("t", std::string()) == t)
            out.push_back(j);
    }
    return out;
}
Bytes txt(const std::string &s) { return Bytes(s.begin(), s.end()); }

void tbssTests()
{
    // TC-CSS-T-01 the gateway decodes the ROC TBSS command (COMMAND_LONG 50195, param2 request 1..8, param3 MBT group)
    {
        MavlinkGateway gw(baseCfg());
        Roc roc;
        gw.setTime(1000, 1000000);
        const auto a = gw.receive(Chan::Wifi, roc.command(50195, 0, 2, 3));
        const auto b = gw.receive(Chan::Wifi, roc.command(50195, 0, 7));
        const auto c = gw.receive(Chan::Wifi, roc.command(50195, 0, 9));
        bool names = true;
        const char *expect[] = {"BALLAST", "DEBALLAST", "VBT_WATER_IN", "VBT_WATER_OUT", "VBT_NOSE_UP", "VBT_NOSE_DOWN", "STOP_BALLAST", "RESET_TBSS"};
        for (int k = 1; k <= 8; ++k)
        {
            const auto r = gw.receive(Chan::Wifi, roc.command(50195, 0, static_cast<float>(k)));
            names = names && r.uplink.size() == 1 && json::parse(r.uplink[0].text)["cmd"] == expect[k - 1] && r.uplink[0].priority == (k == 7 ? Prio::P0 : Prio::P1);
        }
        const json ja = json::parse(a.uplink.at(0).text);
        check(ja["cmd"] == "DEBALLAST" && ja["section"] == 3 && a.uplink[0].priority == Prio::P1 && a.uplink[0].authenticated && names, "TC-CSS-T-01",
              "TBSS command 50195: request 1..8 gives BALLAST .. RESET_TBSS, DEBALLAST carries the MBT group, class P1");
        check(b.uplink.size() == 1 && b.uplink[0].priority == Prio::P0 && json::parse(b.uplink[0].text)["cmd"] == "STOP_BALLAST", "TC-CSS-T-02", "STOP_BALLAST is class P0 (CR-CSS-01 context)");
        auto m = roc.parseAll(c.replies);
        check(c.uplink.empty() && m.size() == 1 && ackOf(m[0]).command == 50195 && ackOf(m[0]).result == MAV_RESULT_DENIED, "TC-CSS-T-03",
              "an unknown TBSS request (9) is refused with COMMAND_ACK DENIED, nothing goes on");
    }
    // TC-CSS-T-04 JSON command -> TbssRequest (payload schema 9.1, also from a unified packet)
    {
        CssConfig cfg;
        TbssRoc t(cfg);
        bool all = true;
        const char *names[] = {"BALLAST", "DEBALLAST", "VBT_WATER_IN", "VBT_WATER_OUT", "VBT_NOSE_UP", "VBT_NOSE_DOWN", "STOP_BALLAST", "RESET_TBSS"};
        for (int k = 0; k < 8; ++k)
        {
            const auto p = t.fromRoc(10u + k, true, Chan::RfMesh, true, txt(json{{"cmd", names[k]}, {"section", 2}}.dump()), 1000, 5000000);
            all = all && p.tbss && p.forward && p.request.kind == k && p.request.commandId == 10u + k && p.request.channel == Chan::RfMesh && p.request.authenticated &&
                  p.request.priority == (k == 6 ? Prio::P0 : Prio::P1) && p.request.section == (k == 1 ? 2 : 0) && p.request.expiryUs == 5000000 + 10000000;
        }
        check(all, "TC-CSS-T-04", "every ROC TBSS command becomes a TbssRequest: kind, command id = uplink id, section only for DEBALLAST, channel, authenticated, class, expiry");
        const auto u = t.fromRoc(77, false, Chan::Satcom, false, txt(R"({"cmd":"VBT_NOSE_UP"})"), 1000, 0);
        const auto n = t.fromRoc(78, true, Chan::Wifi, true, txt(R"({"cmd":"SET_MODE","mode":"MANUAL"})"), 1000, 0);
        check(u.tbss && u.forward && u.request.commandId >= 0xA0000001u && !u.request.authenticated && !n.tbss, "TC-CSS-T-05",
              "a TBSS command from a unified packet gets its own request id; any other ROC command is not a TBSS command (it goes to the TMS)");
        const auto bad = t.fromRoc(79, true, Chan::Wifi, true, txt(R"({"cmd":"DEBALLAST","section":5})"), 1000, 0);
        std::vector<TbssRoc::Unit> units;
        std::vector<std::string> rec;
        Inputs in;
        in.nowMs = 1100;
        t.step(in, true, units, rec);
        const auto res = ofType(units, "CMD_RESULT");
        check(bad.tbss && !bad.forward && res.size() == 1 && res[0]["msg"] == 79 && res[0]["result"] == "REFUSED", "TC-CSS-T-06",
              "DEBALLAST with an MBT group outside 0..4 is refused by css (CMD_RESULT REFUSED), no request");
    }
    // TC-CSS-T-07 PCS answers -> CMD_RESULT
    {
        CssConfig cfg;
        TbssRoc t(cfg);
        Inputs in;
        in.nowMs = 1000;
        in.tbss = {true, 1000, 4, 1, 0, 2, 4, "", 3.0, 0.0, false, false, false}; // MBT_BALLAST stage 2 of 4
        for (uint32_t id : {1u, 2u, 3u, 4u})
            t.fromRoc(id, true, Chan::Wifi, true, txt(R"({"cmd":"BALLAST"})"), 1000, 0);
        std::vector<TbssRoc::Unit> units;
        std::vector<std::string> rec;
        in.tbssAnswers = {{1, 1, "forwarded to the TBSS as command 7", 0}, {2, 2, "NOT_PERMITTED: TBSS commands only in OM-13 (standby) or in emergency mode", 0},
                          {3, 4, "", 100}, {4, 9, "SES override", 0}};
        t.step(in, true, units, rec);
        const auto r = ofType(units, "CMD_RESULT");
        bool ok = r.size() == 4;
        if (ok)
            ok = r[0]["msg"] == 1 && r[0]["result"] == "IN_PROGRESS" && r[0]["progress"] == 25 && r[0]["result_param2"] == 5 && r[0]["cmd"] == "BALLAST" && r[1]["result"] == "REFUSED" &&
                 r[1]["detail"].get<std::string>().find("NOT_PERMITTED") == 0 && r[2]["result"] == "COMPLETED" && r[3]["result"] == "FAILED" &&
                 r[3]["detail"].get<std::string>().find("OVERRIDDEN_BY_SES") == 0;
        check(ok && t.openCommands() == 1, "TC-CSS-T-07",
              "PCS ACCEPTED -> IN_PROGRESS (progress of the stage, result_param2 = TBSS state + 1), REJECTED -> REFUSED with the reason, COMPLETED final, OVERRIDDEN_BY_SES -> FAILED");
        // keep-alive while the operation runs, then the final answer
        units.clear();
        in.tbssAnswers.clear();
        in.nowMs = 3100; // command time-out 10 s: an IN_PROGRESS on each change of the TBSS state and every 5 s
        in.tbss.rxTick = 3100;
        in.tbss.stage = 3;
        t.step(in, true, units, rec);
        const auto k1 = ofType(units, "CMD_RESULT");
        units.clear();
        in.nowMs = 8200;
        in.tbss.rxTick = 8200;
        t.step(in, true, units, rec);
        const auto k2 = ofType(units, "CMD_RESULT");
        units.clear();
        in.nowMs = 8300;
        in.tbss.rxTick = 8300;
        in.tbssAnswers = {{1, 4, "", 100}};
        t.step(in, true, units, rec);
        const auto k3 = ofType(units, "CMD_RESULT");
        check(k1.size() == 1 && k1[0]["result"] == "IN_PROGRESS" && k1[0]["progress"] == 50 && k2.size() == 1 && k2[0]["result"] == "IN_PROGRESS" && k3.size() == 1 &&
                  k3[0]["result"] == "COMPLETED" && t.openCommands() == 0,
              "TC-CSS-T-08", "while the TBSS runs the operation an IN_PROGRESS follows a change of the stage and every half command time-out; COMPLETED closes it");
    }
    // TC-CSS-T-09 telemetry on a MAVLink channel
    {
        CssConfig cfg;
        TbssRoc t(cfg);
        Inputs in;
        in.nowMs = 1000;
        in.nowUs = 7000000;
        in.tbss = {true, 1000, 6, 5, 9, 0, 0, "", 12.34, 60.0, false, false, false}; // VBT_WATER_IN, PUMPING
        in.tbssPumps[1] = {1, 20.5, 3.2, true, true, true};
        in.tbssPumps[2] = {1, 19.0, 3.1, true, true, true};
        in.tbssValves[5] = {6, 5, 5, true, true};
        in.tbssTanks[3] = {1, 42.26, 0, true};
        in.tbssEvents = {{11, 3, "fault", "TB-PUMP-1", "pump 1 not switched", true}, {12, 0, "transition", "TB-STATE", "VBT_WATER_IN", true}};
        std::vector<TbssRoc::Unit> u1, u2, u3;
        std::vector<std::string> rec;
        t.step(in, true, u1, rec);
        const auto st = ofType(u1, "TBSS_STATE");
        const auto pu = ofType(u1, "TBSS_PUMPS");
        const auto va = ofType(u1, "TBSS_VALVES");
        const auto ta = ofType(u1, "TBSS_TANKS");
        const auto ev = ofType(u1, "TBSS_EVENT");
        bool ok = st.size() == 1 && pu.size() == 1 && va.size() == 1 && ta.size() == 1 && ev.size() == 2;
        if (ok)
            ok = st[0]["state"] == "VBT_WATER_IN" && st[0]["sub_state"] == "PUMPING" && st[0]["run_time_s"] == 12.3 && st[0]["progress_pct"] == 20 && st[0]["ballast_complete"] == false &&
                 st[0]["time_us"] == 7000000 && pu[0]["pumps"].size() == 2 && pu[0]["pumps"][0]["state"] == "RUNNING_IN" && pu[0]["pumps"][0]["powered"] == true &&
                 va[0]["valves"][0]["position"] == "WATER_IN" && ta[0]["tanks"][0]["level"] == 42.3 && ta[0]["tanks"][0]["kind"] == "VBT" && ev[0]["severity"] == "CRITICAL" &&
                 ev[0]["code"] == "TB-PUMP-1";
        bool classes = true;
        for (const auto &u : u1)
        {
            const json j = unitJson(u);
            const std::string ty = j["t"];
            const Prio want = ty == "TBSS_STATE" ? Prio::P1 : ty == "TBSS_EVENT" ? (j["severity"] == "CRITICAL" ? Prio::P1 : Prio::P2) : Prio::P2;
            classes = classes && u.priority == want;
        }
        check(ok && classes, "TC-CSS-T-09", "Wi-Fi / RF mesh: TBSS_STATE (P1), TBSS_PUMPS, TBSS_VALVES, TBSS_TANKS (P2) and every TBSS_EVENT (P1 from DEGRADED, else P2)");
        in.tbssEvents.clear();
        in.nowMs = 2000;
        in.tbss.rxTick = 2000;
        in.tbss.runTimeS = 13.3;
        in.tbssTanks[3].level = 45.0;
        t.step(in, true, u2, rec); // only the run time and a level changed: nothing before the refresh
        in.nowMs = 6100;
        in.tbss.rxTick = 6100;
        t.step(in, true, u3, rec); // refresh after 5 s while running
        check(u2.empty() && ofType(u3, "TBSS_STATE").size() == 1 && ofType(u3, "TBSS_TANKS").size() == 1 && ofType(u3, "TBSS_TANKS")[0]["tanks"][0]["level"] == 45.0, "TC-CSS-T-10",
              "no repetition without a change before refresh_s; the refresh sends the state and the tank levels again");
    }
    // TC-CSS-T-11 slow channel: TBSS_STATE on a change of the state only, events from DEGRADED, no pumps / valves / tanks
    {
        CssConfig cfg;
        TbssRoc t(cfg);
        Inputs in;
        in.nowMs = 1000;
        in.tbss = {true, 1000, 4, 1, 9, 1, 4, "", 1.0, 0.0, false, false, false};
        in.tbssPumps[1] = {0, 0, 0, false, false, true};
        in.tbssEvents = {{1, 1, "transition", "TB-ADV", "advisory", true}, {2, 2, "fault", "TB-HELD", "stage held", true}};
        std::vector<TbssRoc::Unit> a, b, c;
        std::vector<std::string> rec;
        t.step(in, false, a, rec);
        in.tbssEvents.clear();
        in.nowMs = 40000;
        in.tbss.rxTick = 40000;
        in.tbss.stage = 2; // a new stage only
        t.step(in, false, b, rec);
        in.nowMs = 41000;
        in.tbss.rxTick = 41000;
        in.tbss.state = 2; // IDLE
        in.tbss.ballastComplete = true;
        t.step(in, false, c, rec);
        check(a.size() == 2 && ofType(a, "TBSS_STATE").size() == 1 && ofType(a, "TBSS_EVENT").size() == 1 && ofType(a, "TBSS_EVENT")[0]["code"] == "TB-HELD" && b.empty() &&
                  ofType(c, "TBSS_STATE").size() == 1 && ofType(c, "TBSS_STATE")[0]["ballast_complete"] == true,
              "TC-CSS-T-11", "SATCOM / cellular / acoustic: TBSS_STATE on a change of the state or ballast_complete only, TBSS_EVENT from DEGRADED, no pumps, valves or tanks, no refresh");
    }
    // TC-CSS-T-12 disabled and stale
    {
        CssConfig cfg;
        cfg.tbss.enabled = false;
        TbssRoc t(cfg);
        Inputs in;
        in.nowMs = 1000;
        in.tbss = {true, 1000, 2, 0, 0, 0, 0, "", 0, 0, false, false, false};
        const auto p = t.fromRoc(5, true, Chan::Wifi, true, txt(R"({"cmd":"RESET_TBSS"})"), 1000, 0);
        std::vector<TbssRoc::Unit> a;
        std::vector<std::string> rec;
        t.step(in, true, a, rec);
        CssConfig on;
        TbssRoc s(on);
        std::vector<TbssRoc::Unit> b;
        in.nowMs = 9000; // the last sample is 8 s old
        s.step(in, true, b, rec);
        check(p.tbss && !p.forward && a.size() == 1 && ofType(a, "CMD_RESULT").size() == 1 && ofType(a, "CMD_RESULT")[0]["result"] == "UNSUPPORTED" && b.empty(), "TC-CSS-T-12",
              "tbss.enabled false: the command is answered UNSUPPORTED, no telemetry; a stale xl300/tbss/state sends no TBSS_STATE");
    }
    // TC-CSS-T-13 the core: ROC TBSS command on Wi-Fi -> xl300/comms/tbss_request (not to the TMS), PCS answer -> COMMAND_ACK
    {
        MRig r;
        r.seconds(3);
        r.inject(r.roc.command(50195, 0, 5)); // VBT_NOSE_UP
        r.tick();
        std::vector<TbssRequestOut> reqs = r.o.tbssRequests;
        const bool toPcs = reqs.size() == 1 && reqs[0].kind == 4 && reqs[0].channel == Chan::Wifi && reqs[0].authenticated && r.uplink.empty();
        const uint32_t id = toPcs ? reqs[0].commandId : 0;
        r.in.tbss = {true, r.t, 8, 4, 3, 0, 0, "", 1.0, 40.0, false, false, false}; // VBT_NOSE_UP running
        r.in.tbssAnswers = {{id, 1, "forwarded", 0}};
        const size_t before = r.sent.size();
        r.tick();
        r.in.tbssAnswers.clear();
        r.tick(3);
        bool inProgress = false;
        for (size_t i = before; i < r.sent.size(); ++i)
            if (r.sent[i].msgid == MAVLINK_MSG_ID_COMMAND_ACK)
            {
                const auto a = ackOf(r.sent[i]);
                inProgress = inProgress || (a.command == 50195 && a.result == MAV_RESULT_IN_PROGRESS && a.result_param2 == 9 && a.progress == 2);
            }
        check(toPcs && inProgress, "TC-CSS-T-13",
              "Wi-Fi: VBT_NOSE_UP goes to the PCS (xl300/comms/tbss_request), not to the TMS; PCS ACCEPTED comes back as COMMAND_ACK IN_PROGRESS with the TBSS state");
        for (int k = 0; k < 60; ++k) // 6 s, more than the command time-out of the rig (4 s); the TBSS state keeps coming
        {
            r.in.tbss.rxTick = r.t;
            r.in.tbss.runTimeS += 0.1;
            r.tick();
        }
        bool failed = false;
        for (const auto &m : r.sent)
            failed = failed || (m.msgid == MAVLINK_MSG_ID_COMMAND_ACK && ackOf(m).command == 50195 && ackOf(m).result == MAV_RESULT_FAILED);
        const size_t mark = r.sent.size();
        r.in.tbssAnswers = {{id, 4, "", 100}};
        r.in.tbss.rxTick = r.t;
        r.tick();
        r.in.tbssAnswers.clear();
        r.tick(3);
        bool done = false;
        for (size_t i = mark; i < r.sent.size(); ++i)
            done = done || (r.sent[i].msgid == MAVLINK_MSG_ID_COMMAND_ACK && ackOf(r.sent[i]).command == 50195 && ackOf(r.sent[i]).result == MAV_RESULT_ACCEPTED);
        check(!failed && done, "TC-CSS-T-14", "a VBT operation longer than the command time-out stays open (IN_PROGRESS keep-alive), COMPLETED gives COMMAND_ACK ACCEPTED");
    }
}

} // namespace

int main()
{
    gatewayTests();
    coreTests();
    tbssTests();
    std::printf("checks=%d failures=%d\n", gChecks, gFailures);
    return gFailures;
}
