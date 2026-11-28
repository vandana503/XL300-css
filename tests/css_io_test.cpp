// css_io_test - configuration (valid / refused), contract mapping, override latch store and simulated drivers of the CSS (TC-CSS-M-nn):
// bus samples -> core inputs and core outputs -> bus samples, on the xl300-dds-v3 types. Exit code = number of failed checks.
#include "ConfigLoad.hpp"
#include "LatchStore.hpp"
#include "Mapping.hpp"
#include "MavlinkLinks.hpp"
#include "RocPeer.hpp"
#include "SimChannels.hpp"
#include "core/CssCore.hpp"

#include <arpa/inet.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <fstream>
#include <stdexcept>
#include <string>

#ifndef CSS_SHIPPED_PATH
#define CSS_SHIPPED_PATH "config/css.json"
#endif
#ifndef CSS_CONFIG_PATH
#define CSS_CONFIG_PATH "config/css.json"
#endif

using namespace css;

namespace {

int gChecks = 0, gFailures = 0;
void check(bool ok, const char *id, const std::string &what)
{
    ++gChecks;
    if (!ok)
        ++gFailures;
    std::printf("%s %s %s\n", ok ? "PASS" : "FAIL", id, what.c_str());
}

bool refused(const std::string &json)
{
    try
    {
        parseConfig(json);
    }
    catch (const std::exception &)
    {
        return true;
    }
    return false;
}

} // namespace

int main()
{
    setenv("CSS_MAVLINK_KEY", "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f", 1); // the bench key; the shipped file has none
    // TC-CSS-M-01 the shipped configuration loads with the SAD values
    {
        const AppConfig a = loadConfig(CSS_CONFIG_PATH);
        const CssConfig &c = a.core;
        check(c.node == "css_a" && c.controlPeriodMs == 100 && c.tHbS == 300 && c.tAckS == 30 && c.nRetry == 3 && c.tFbS == 120 && c.tLoc1S == 1800 &&
                  c.tLoc2S == 7200 && c.tSafeLoiterS == 1800,
              "TC-CSS-M-01", "shipped css.json loads: css_a, 100 ms, T_HB 5 min, T_ACK 30 s, N_RETRY 3, T_FB 2 min, T_LOC_1 30 min, T_LOC_2 2 h, T_SAFE_LOITER 30 min");
        check(c.policy.at(Mode::Harbour) == std::vector<Chan>{Chan::Wifi, Chan::RfMesh, Chan::Ethernet} &&
                  c.policy.at(Mode::SurfaceTransit) == std::vector<Chan>{Chan::Satcom, Chan::RfMesh} && c.policy.at(Mode::Covert).empty() &&
                  c.policy.at(Mode::Submerged) == std::vector<Chan>{Chan::Acoustic1, Chan::Acoustic2},
              "TC-CSS-M-02", "channel usage policy of SAD Table 2");
        check(c.emergencySurfaced == std::vector<Chan>{Chan::Satcom, Chan::RfMesh, Chan::Cellular4g, Chan::Wifi} &&
                  c.emergencySubmerged == std::vector<Chan>{Chan::Acoustic1, Chan::Acoustic2},
              "TC-CSS-M-03", "emergency channel order: submerged acoustic A then B, surfaced SATCOM, RF, 4G, Wi-Fi");
        check(a.drivers.backend == "sim" && c.mtu[static_cast<size_t>(Chan::Satcom)] == 256 && c.acousticSlots.size() == 3, "TC-CSS-M-04", "driver backend, MTU and acoustic slots");
        const CssConfig d; // the built-in defaults equal the shipped file
        check(d.tHbS == c.tHbS && d.policy == c.policy && d.mtu == c.mtu, "TC-CSS-M-05", "the built-in defaults equal the shipped configuration");
    }
    // TC-CSS-M-06 out-of-range and inconsistent values are refused (SR-19, SRS-COM-CFG-002)
    {
        const bool all = refused("{\"control_period_ms\": 5}") && refused("{\"timers\": {\"t_loc_1_s\": 100, \"t_loc_2_s\": 50}}") &&
                         refused("{\"timers\": {\"t_ack_s\": 0}}") && refused("{\"timers\": {\"n_retry\": 50}}") && refused("{\"timers\": {\"n_recovery\": 0}}") &&
                         refused("{\"policy\": {\"submerged\": [\"LASER\"]}}") && refused("{\"policy\": {\"orbital\": [\"SATCOM\"]}}") &&
                         refused("{\"mtu\": {\"SATCOM\": 10}}") && refused("{\"mtu\": {\"ACOUSTIC_1\": 4000}}") &&
                         refused("{\"acoustic_slots\": [{\"use\": \"POSITIONING\", \"duration_ms\": 1000}]}") &&
                         refused("{\"acoustic_slots\": [{\"use\": \"DANCE\", \"duration_ms\": 1000}]}") &&
                         refused("{\"emergency_set\": {\"submerged\": []}}") &&
                         refused("{\"thresholds\": {\"degraded_quality\": 0.1, \"unavailable_quality\": 0.5}}") && refused("{\"queue_capacity_bytes\": 10}") &&
                         refused("{\"context_stale_ms\": 500}") && refused("{\"drivers\": {\"backend\": \"modem\"}}");
        check(all, "TC-CSS-M-06", "each out-of-range or inconsistent configuration value is refused");
    }
    // TC-CSS-M-07 ingest
    {
        Inputs in;
        x::tms::MissionContext m;
        m.header().source("tms_a");
        m.segment(x::MissionSegment::MISSION_SEGMENT_OM_3);
        m.comm_expected(false);
        m.comm_expected_validity(x::Validity::VALIDITY_VALID);
        m.discretion(x::tms::DiscretionLevel::DISCRETION_LEVEL_COVERT);
        applyMission(m, 500, in);
        check(in.mission.present && in.mission.rxTick == 500 && in.mission.segment == 3 && !in.mission.commExpected && in.mission.expectedValid &&
                  in.mission.discretion == Discretion::Covert,
              "TC-CSS-M-07", "mission context: segment OM_3, COMM_EXPECTED false valid, covert");
        m.comm_expected_validity(x::Validity::VALIDITY_STALE);
        applyMission(m, 600, in);
        check(!in.mission.expectedValid, "TC-CSS-M-08", "a STALE COMM_EXPECTED is not valid (the core then treats it as TRUE)");

        x::pcs::RecoveryStatus r;
        r.safe_loiter("COMPLETED");
        r.surfaced(true);
        applyRecovery(r, in);
        check(in.recovery.present && in.recovery.safeLoiter == SafeLoiter::Completed && in.recovery.surfaced, "TC-CSS-M-09", "recovery status: safe loiter COMPLETED, surfaced");
        r.safe_loiter("WHATEVER");
        applyRecovery(r, in);
        check(in.recovery.safeLoiter == SafeLoiter::Unknown, "TC-CSS-M-10", "an unknown safe-loiter value is not 'complete' (SRS-COM-IF-009)");

        x::ses::SesOverride s;
        s.header().source("ses_b");
        s.state(x::ses::OverrideState::OVERRIDE_STATE_ASSERTED);
        s.assertion_id(33);
        s.causes({eprosima::fastcdr::fixed_string<24>("SES-LOC-T3"), eprosima::fastcdr::fixed_string<24>("SES-WATER-INGRESS")});
        applySesOverride(s, 700, in);
        check(in.ses.authentic && in.ses.overrideState == 1 && in.ses.assertionId == 33 && in.ses.causes.size() == 2, "TC-CSS-M-11", "SES override from an ses node: authentic, asserted, two causes");
        s.header().source("tms_a");
        applySesOverride(s, 800, in);
        check(!in.ses.authentic, "TC-CSS-M-12", "an override sample from a node that is not the SES is not authentic");

        x::ses::SesState st;
        st.active_triggers({eprosima::fastcdr::fixed_string<24>("SES-LOC-T3")});
        applySesState(st, 900, in);
        check(in.ses.statePresent && in.ses.locT3Active, "TC-CSS-M-13", "SES lists SES-LOC-T3: acknowledgement of the trigger");

        x::nss::NavState n;
        n.position().lat(13.2);
        n.position().lon(80.3);
        n.position_validity(x::Validity::VALIDITY_VALID);
        applyNav(n, 1000, in);
        check(in.nav.positionValid && in.nav.lat == 13.2 && in.nav.lon == 80.3, "TC-CSS-M-14", "navigation position for the emergency payload");
        n.position_validity(x::Validity::VALIDITY_NOT_AVAILABLE);
        applyNav(n, 1100, in);
        check(!in.nav.positionValid, "TC-CSS-M-15", "a NOT_AVAILABLE position is not valid");

        x::tms::CommsRequest q;
        q.header().source("tms_c");
        q.message_id(77);
        q.priority(x::MessagePriority::MESSAGE_PRIORITY_P2);
        q.acknowledged(true);
        q.payload({1, 2, 3});
        applyRequest(q, in);
        check(in.requests.size() == 1 && in.requests[0].messageId == 77 && in.requests[0].priority == 2 && in.requests[0].ackRequired && in.requests[0].payload.size() == 3,
              "TC-CSS-M-16", "comms request from the TMS: id, class P2, acknowledgement, payload");
        q.header().source("payload_fusion");
        applyRequest(q, in);
        check(in.requests.size() == 1 && in.rejectedIssuers.size() == 1, "TC-CSS-M-17", "a request from a party other than the TMS is rejected (SRS-COM-FUN-001)");

        x::tms::CommsSchedule sc;
        sc.t_loc_1_s(60);
        sc.t_loc_2_s(120);
        sc.n_retry(2);
        sc.valid(true);
        sc.config_version("m-7");
        applySchedule(sc, in);
        check(in.schedule.present && in.schedule.valid && in.schedule.tLoc2S == 120 && in.schedule.configVersion == "m-7", "TC-CSS-M-18", "comms schedule");

        x::pcs::CommsPostureCommand p;
        p.command().issuer(x::Party::PARTY_PLATFORM_CONTROLLER);
        p.posture(x::pcs::CommsPosture::COMMS_POSTURE_POP_UP);
        p.window_duration_s(120);
        applyPosture(p, in);
        p.command().issuer(x::Party::PARTY_TMS);
        applyPosture(p, in);
        check(in.postures.size() == 1 && in.postures[0].posture == 2 && in.postures[0].windowDurationS == 120 && in.rejectedIssuers.size() == 2, "TC-CSS-M-19",
              "pop-up command from the PC accepted, from another issuer rejected");

        x::usbl::AcousticModemFrame f;
        f.unit_id(2);
        f.payload({9, 8, 7});
        applyModemFrame(f, in);
        check(in.rx.size() == 1 && in.rx[0].channel == Chan::Acoustic2 && in.rx[0].bytes.size() == 3, "TC-CSS-M-20", "modem frame of unit 2 becomes a packet of ACOUSTIC_2");
    }
    // TC-CSS-M-21 publish
    {
        SupervisionOut so;
        so.stage = Stage::T3;
        so.cause = Cause::SafeLoiterCompleted;
        so.mode = Mode::Recovery;
        so.sinceContactS = 8000;
        so.t3TriggerSent = true;
        const auto s = toSupervision(so);
        check(s.stage() == x::comms::CommSupervision::COMM_SUPERVISION_EXTENDED_LOSS_T3 && s.cause() == x::comms::LocCause::LOC_CAUSE_SAFE_LOITER_COMPLETED &&
                  s.comm_mode() == x::comms::CommMode::COMM_MODE_CM_2_SURFACE_TRANSIT && s.loc_t3_trigger_sent() && s.time_since_last_contact_s() == 8000,
              "TC-CSS-M-21", "supervision state: stage, cause, mode (Recovery shown as CM_2, OP-CSS-04), trigger flag");
        PermitOut po;
        po.tx = {true, true, false, false};
        po.rx = {true, true, true, true};
        po.writer = "ses_adapter";
        const auto pm = toPermit(po);
        check(pm.tx_permitted().size() == 4 && pm.tx_permitted()[1] && !pm.tx_permitted()[2] && pm.rx_permitted().size() == 4 && pm.writer().to_string() == "ses_adapter", "TC-CSS-M-22",
              "traffic permit: four classes per direction and the writer");
        ChannelOut co;
        co.channel = Chan::Acoustic2;
        co.availability = Avail::Unknown;
        co.quality = 0.5f;
        const auto cs = toChannelState(co);
        check(cs.channel() == x::comms::ChannelId::CHANNEL_ID_ACOUSTIC_2 && cs.availability() == x::comms::ChannelAvailability::CHANNEL_AVAILABILITY_UNKNOWN && cs.signal_quality() == 0.5f,
              "TC-CSS-M-23", "channel state keyed by channel, UNKNOWN availability");
        ActiveOut ao;
        ao.channels = {Chan::Satcom, Chan::RfMesh};
        ao.selectedBySes = true;
        ao.packetSizeLimit = 256;
        const auto ac = toActive(ao);
        check(ac.channels().size() == 2 && ac.selected_by_ses() && ac.packet_size_limit() == 256, "TC-CSS-M-24", "active channel selection");
        DeliveryOut dl;
        dl.messageId = 5;
        dl.state = Delivery::Failed;
        dl.priority = Prio::P0;
        dl.retry = 3;
        const auto dm = toDelivery(dl);
        check(dm.message_id() == 5 && dm.state() == x::comms::DeliveryState::DELIVERY_STATE_FAILED && dm.priority() == x::MessagePriority::MESSAGE_PRIORITY_P0 && dm.retry_count() == 3,
              "TC-CSS-M-25", "message delivery");
        TriggerOut tr;
        tr.active = true;
        tr.id = 4;
        tr.snapshot.fill(Avail::Unavailable);
        const auto tm = toTrigger(tr);
        check(tm.active() && tm.trigger_id() == 4 && tm.channel_snapshot().size() == kChanCount, "TC-CSS-M-26", "LOC_T3_TRIGGER with the availability snapshot of nine channels");
        TxOut tx;
        tx.channel = Chan::Acoustic1;
        tx.unit = 1;
        tx.bytes = Bytes(2000, 7);
        const auto at = toAcousticTx(tx, 12, 9);
        check(at.unit_id() == 1 && at.destination_address() == 12 && at.command().issuer() == x::Party::PARTY_COMMS && at.payload().size() == 1024, "TC-CSS-M-27",
              "acoustic transmit frame: unit, destination, issuer COMMS, payload limited to 1024");
        ScheduleOut sch;
        sch.unit = 2;
        sch.slots = {{"POSITIONING", 2000}, {"MESSAGING", 2000}, {"IDLE", 1000}};
        sch.emissionPermitted = false;
        const auto sm = toAcousticSchedule(sch);
        check(sm.unit_id() == 2 && sm.slots().size() == 3 && sm.slots()[1].use() == x::comms::AcousticUse::ACOUSTIC_USE_MESSAGING && !sm.emission_permitted(), "TC-CSS-M-28",
              "acoustic schedule per unit, emission control");
        PowerReqOut pr{Chan::Satcom, true, std::string(100, 'r')};
        const auto pw = toPowerRequest(pr, 3);
        check(pw.channel() == x::comms::ChannelId::CHANNEL_ID_SATCOM && pw.power_on() && pw.reason().to_string().size() == 63, "TC-CSS-M-29", "power request, reason clipped to the field");
        EventOut ev{2, "safety", "SES_OVERRIDE_ASSERTED", std::string(300, 't'), true};
        const auto em = toEvent(ev, 8);
        check(em.severity() == x::Severity::SEVERITY_CRITICAL && em.code().to_string() == "SES_OVERRIDE_ASSERTED" && em.text().to_string().size() == 127, "TC-CSS-M-30",
              "event: severity, code and clipped text");
        ConfirmOut cf{true, 12, true, true, "ALL_CHANNELS_P0", 400, ""};
        const auto cm = toSesConfirmation(cf, 0);
        check(cm.party() == x::Party::PARTY_COMMS && cm.assertion_id() == 12 && cm.posture_achieved() && cm.achieved_posture().to_string() == "ALL_CHANNELS_P0", "TC-CSS-M-31",
              "override confirmation of the Comms party");
        const auto pl = toPipeline(PipelineOut{{1, 2, 3, 4}, {10, 20, 30, 40}, 0, 0, 0});
        check(pl.queue_depth().size() == 4 && pl.queued_bytes()[3] == 40, "TC-CSS-M-32", "pipeline status: depth and bytes per class");
        UplinkOut up;
        up.messageId = 9;
        up.payload = Bytes(5000, 1);
        check(toUplink(up).payload().size() == 4096, "TC-CSS-M-33", "uplink payload limited to the contract bound");
    }
    // TC-CSS-M-34 latch store
    {
        const std::string path = "/tmp/css_latch_test/latch.json";
        LatchRecord w{true, 77, {"SES-A", "SES-B"}, 123456789};
        LatchRecord r;
        check(saveLatch(path, w) && loadLatch(path, r) && r.asserted && r.assertionId == 77 && r.causes == w.causes && r.assertedTimeUs == w.assertedTimeUs, "TC-CSS-M-34",
              "override latch written and read back (SRS-COM-SAF-012)");
        LatchRecord none;
        check(!loadLatch("/tmp/css_latch_test/absent.json", none), "TC-CSS-M-35", "no store: nothing restored");
        std::ofstream("/tmp/css_latch_test/bad.json") << "{ not json";
        check(!loadLatch("/tmp/css_latch_test/bad.json", none), "TC-CSS-M-36", "an unreadable store is not restored (and not trusted)");
    }
    // TC-CSS-M-37 simulated drivers and ROC
    {
        AppConfig a = loadConfig(CSS_CONFIG_PATH);
        a.drivers.controlFile = "/tmp/css_latch_test/sim.json";
        a.drivers.acousticLoopback = true;
        SimChannels sim(a.core, a.drivers);
        Inputs in;
        sim.fill(in, 1000);
        check(in.channels[static_cast<size_t>(Chan::Satcom)].present && in.channels[static_cast<size_t>(Chan::Satcom)].registered && in.channels[static_cast<size_t>(Chan::Acoustic1)].present,
              "TC-CSS-M-37", "simulated channels report metrics, acoustic included with the loopback");
        // the control file switches a channel off and the ROC silent
        std::ofstream("/tmp/css_latch_test/sim.json") << "{\"roc_answers\": false, \"channels\": {\"SATCOM\": {\"up\": false}}}";
        sim.poll(5000);
        sim.fill(in, 5000);
        check(!in.channels[static_cast<size_t>(Chan::Satcom)].registered && !sim.rocAnswers(Chan::Satcom), "TC-CSS-M-38", "control file read: SATCOM down, ROC silent");
        // power request: powered after the delay
        sim.applyPower({Chan::Cellular4g, false, "test"}, 5000);
        sim.fill(in, 5000);
        const bool before = in.channels[static_cast<size_t>(Chan::Cellular4g)].powered;
        sim.poll(8000);
        sim.fill(in, 8000);
        check(before && !in.channels[static_cast<size_t>(Chan::Cellular4g)].powered, "TC-CSS-M-39", "a power-off request takes effect after the PDU delay");
        // closed loop of the core with the simulated ROC: heartbeats answered, supervision stays nominal
        AppConfig b = loadConfig(CSS_CONFIG_PATH);
        b.core.tHbS = 5;
        b.core.tAckS = 2;
        b.core.startupGraceMs = 0;
        b.drivers.controlFile = "/tmp/css_latch_test/none.json";
        CssCore core(b.core);
        SimChannels loop(b.core, b.drivers);
        Inputs li;
        Outputs o;
        for (uint64_t t = 1000; t < 1000 + 60000; t += 100)
        {
            loop.fill(li, t);
            li.mission = {true, t, 2, true, true, Discretion::Open};
            li.ses.overridePresent = li.ses.statePresent = true;
            li.ses.overrideRxTick = li.ses.stateRxTick = t;
            li.ses.authentic = true;
            for (RxPacket &p : loop.takeReplies())
                li.rx.push_back(std::move(p));
            li.nowMs = t;
            li.nowUs = t * 1000;
            o = core.step(li);
            li.rx.clear();
            for (const TxOut &x : o.tx)
                loop.onTransmit(x, t);
        }
        check(o.supervision.stage == Stage::Nominal && o.supervision.sinceContactS < 6.0 && !o.active.channels.empty() && o.active.channels[0] == Chan::Satcom, "TC-CSS-M-40",
              "core with the simulated ROC for one simulated minute: heartbeats answered, nominal on SATCOM");
    }

    // TC-CSS-M-41 MAVLink configuration
    {
        const AppConfig a = loadConfig(CSS_CONFIG_PATH);
        const CssConfig &c = a.core;
        check(c.link[static_cast<size_t>(Chan::Wifi)] == Link::Mavlink && c.link[static_cast<size_t>(Chan::Ethernet)] == Link::Mavlink && c.link[static_cast<size_t>(Chan::RfMesh)] == Link::Mavlink &&
                  c.link[static_cast<size_t>(Chan::Satcom)] == Link::Unified && c.link[static_cast<size_t>(Chan::Acoustic1)] == Link::Unified,
              "TC-CSS-M-41", "Wi-Fi, Ethernet and RF are MAVLink channels, SATCOM and acoustic keep the unified packet");
        check((c.mav.authentication != "signing" || c.mav.signingKeyHex.size() == 64) && c.mav.systemId == 1 && c.mav.heartbeatPeriodS == 1.0 && c.mav.uplinkUnitBytes == 4096, "TC-CSS-M-42",
              "MAVLink settings: signing with the key from CSS_MAVLINK_KEY, system 1, heartbeat 1 s, uplink unit 4096");
        check(a.drivers.mavlinkLinks.at(Chan::Wifi).platformPort == 1245 && a.drivers.mavlinkLinks.at(Chan::Wifi).rocPort == 1234 && !a.drivers.mavlinkLinks.at(Chan::Wifi).rocIp.empty() &&
                  a.drivers.mavlinkLinks.count(Chan::Ethernet) && a.drivers.mavlinkLinks.count(Chan::RfMesh),
              "TC-CSS-M-43", "UDP link entries for the three MAVLink channels with the ports of the old CSS (platform 1245, ROC 1234); the addresses are the deployment's");
        const bool bad = refused("{\"mavlink\": {\"channels\": [\"WIFI\"], \"authentication\": \"bogus\"}}") && 
                         refused("{\"mavlink\": {\"channels\": [\"WIFI\"], \"heartbeat_period_s\": 5, \"link_timeout_s\": 3}}") &&
                         refused("{\"mavlink\": {\"channels\": [\"WIFI\"], \"uplink_unit_bytes\": 100}}") && refused("{\"mavlink\": {\"channels\": [\"LASER\"]}}") &&
                         refused("{\"mavlink\": {\"channels\": [\"WIFI\"]}, \"drivers\": {\"mavlink\": {\"enabled\": true, \"links\": {}}}}") &&
                         refused("{\"mavlink\": {\"channels\": [\"WIFI\"]}, \"drivers\": {\"mavlink\": {\"enabled\": true, \"links\": {\"WIFI\": {\"roc\": \"nonsense\"}}}}}");
        check(bad, "TC-CSS-M-44", "MAVLink configuration errors are refused at load: bad mode or key, timing, unit size, unknown channel, missing link entry, bad endpoint");
        unsetenv("CSS_MAVLINK_KEY");
        const bool shortKey = refused("{\"mavlink\": {\"channels\": [\"WIFI\"], \"signing_key_hex\": \"00\"}}");
        const bool noKey = shortKey && refused("{\"mavlink\": {\"channels\": [\"WIFI\"], \"authentication\": \"signing\"}}");
        setenv("CSS_MAVLINK_KEY", "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f", 1);
        check(noKey, "TC-CSS-M-45", "signing without a key (neither CSS_MAVLINK_KEY nor the file), or with a key of the wrong length, is refused at start");
    }
    // TC-CSS-M-46 UDP links on the loopback
    {
        AppConfig a = loadConfig(CSS_CONFIG_PATH);
        a.drivers.mavlinkEnabled = true;
        a.drivers.mavlinkLinks.clear();
        DriverConfig::UdpLink l;
        l.platformIp = "127.0.0.1";
        l.platformPort = 41245;
        l.rocIp = "127.0.0.1";
        l.rocPort = 41234;
        a.drivers.mavlinkLinks[Chan::Wifi] = l;
        MavlinkLinks links(a.core, a.drivers);
        const bool opened = links.open(1000) == 1 && links.state(Chan::Wifi) == MavlinkLinks::State::Bound;
        check(opened && links.handles(Chan::Wifi) && !links.handles(Chan::Ethernet), "TC-CSS-M-46", "the UDP link of the Wi-Fi channel opens on the platform address");
        const int roc = ::socket(AF_INET, SOCK_DGRAM, 0);
        sockaddr_in me{};
        me.sin_family = AF_INET;
        me.sin_port = htons(41234);
        ::inet_pton(AF_INET, "127.0.0.1", &me.sin_addr);
        ::bind(roc, reinterpret_cast<sockaddr *>(&me), sizeof me);
        timeval tv{0, 200000};
        ::setsockopt(roc, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
        Inputs in;
        links.poll(1000, in);
        check(in.channels[static_cast<size_t>(Chan::Wifi)].present && in.channels[static_cast<size_t>(Chan::Wifi)].powered && in.channels[static_cast<size_t>(Chan::Wifi)].quality < 0.5f && in.rx.empty(),
              "TC-CSS-M-47", "before the ROC is heard the link is usable but unproven (low quality)");
        RocPeer peer(a.core.mav.signingKeyHex);
        const Bytes hb = peer.heartbeat();
        sockaddr_in to{};
        to.sin_family = AF_INET;
        to.sin_port = htons(41245);
        ::inet_pton(AF_INET, "127.0.0.1", &to.sin_addr);
        ::sendto(roc, hb.data(), hb.size(), 0, reinterpret_cast<sockaddr *>(&to), sizeof to);
        usleep(50000);
        links.poll(2000, in);
        check(in.rx.size() == 1 && in.rx[0].channel == Chan::Wifi && in.rx[0].bytes == hb && in.channels[static_cast<size_t>(Chan::Wifi)].quality > 0.8f, "TC-CSS-M-48",
              "a datagram from the ROC arrives as a packet of the channel, the link becomes proven (high quality)");
        const bool sent = links.send(Chan::Wifi, Bytes{1, 2, 3}, 2000);
        uint8_t buf[16];
        const ssize_t got = ::recv(roc, buf, sizeof buf, 0);
        check(sent && got == 3 && buf[2] == 3, "TC-CSS-M-49", "a frame for the ROC leaves the socket to the configured ROC address");
        ::close(roc);
    }
    // TC-CSS-M-51 a link can be disabled; a link that cannot bind does not stop css and is retried
    {
        AppConfig a = loadConfig(CSS_CONFIG_PATH);
        a.drivers.mavlinkEnabled = true;
        a.drivers.mavlinkLinks.clear();
        DriverConfig::UdpLink off, bad, good;
        off.platformIp = "127.0.0.1";
        off.platformPort = 41301;
        off.enabled = false;
        bad.platformIp = "203.0.113.77"; // not an address of this node
        bad.platformPort = 41302;
        good.platformIp = "127.0.0.1";
        good.platformPort = 41303;
        good.rocIp = "127.0.0.1";
        good.rocPort = 41304;
        a.drivers.mavlinkLinks[Chan::Wifi] = off;
        a.drivers.mavlinkLinks[Chan::Ethernet] = bad;
        a.drivers.mavlinkLinks[Chan::RfMesh] = good;
        MavlinkLinks links(a.core, a.drivers);
        const int bound = links.open(1000);
        Inputs in;
        links.poll(1500, in);
        const ChannelIn &w = in.channels[static_cast<size_t>(Chan::Wifi)], &e = in.channels[static_cast<size_t>(Chan::Ethernet)], &r = in.channels[static_cast<size_t>(Chan::RfMesh)];
        check(bound == 1 && links.state(Chan::Wifi) == MavlinkLinks::State::Disabled && links.state(Chan::Ethernet) == MavlinkLinks::State::Failed && links.state(Chan::RfMesh) == MavlinkLinks::State::Bound &&
                  links.failedLinks() == 1 && links.detail(Chan::Wifi) == "disabled",
              "TC-CSS-M-51", "disabled link: no socket; unbindable link: Failed, reason kept; the other link binds - css starts anyway");
        check(w.present && !w.powered && !e.powered && !e.registered && r.powered && r.registered, "TC-CSS-M-52",
              "a disabled or failed link is an unpowered channel (UNAVAILABLE for the channel manager), the good one is powered");
        const auto changes = links.takeChanges();
        bool logged = false;
        for (const std::string &line : changes)
            logged = logged || line.find("Ethernet") != std::string::npos || line.find("ETHERNET") != std::string::npos;
        check(logged && links.takeChanges().empty(), "TC-CSS-M-53", "the failure is reported once as a change line (for the log)");
        links.poll(1500 + 2000, in);
        check(links.takeChanges().empty(), "TC-CSS-M-54", "no retry before 5 s, no log spam");
        links.poll(1500 + 6000, in);
        check(links.state(Chan::Ethernet) == MavlinkLinks::State::Failed && links.takeChanges().empty(), "TC-CSS-M-55", "the retry after 5 s fails the same way without a new line");
        check(refused("{\"mavlink\": {\"channels\": [\"WIFI\"]}, \"drivers\": {\"mavlink\": {\"enabled\": true, \"links\": {\"WIFI\": {\"platform\": \"300.1.1.1:1245\"}}}}}") &&
                  refused("{\"mavlink\": {\"channels\": [\"WIFI\"]}, \"drivers\": {\"mavlink\": {\"enabled\": true, \"links\": {\"WIFI\": {\"roc\": \"auto\"}}}}}"),
              "TC-CSS-M-56", "an address that is not IPv4, or roc auto without learn_peer, is refused at load");
        const AppConfig shipped = loadConfig(CSS_CONFIG_PATH);
        check(shipped.drivers.mavlinkLinks.size() == 3 && shipped.drivers.mavlinkLinks.count(Chan::Wifi) == 1 && shipped.drivers.mavlinkLinks.count(Chan::RfMesh) == 1, "TC-CSS-M-57", "the shipped links (Wi-Fi, Ethernet, RF_MESH) carry the enabled flag and parse");
    }
    // TC-CSS-M-62 the start mode is configured (default submerged); a mode that is not a start mode is refused
    {
        check(loadConfig(CSS_CONFIG_PATH).core.initialMode == Mode::Submerged, "TC-CSS-M-62", "shipped configuration starts in submerged mode");
        check(parseConfig("{\"initial_mode\": \"surface_transit\"}").core.initialMode == Mode::SurfaceTransit && refused("{\"initial_mode\": \"modem\"}") &&
                  refused("{\"initial_mode\": \"emergency\"}"),
              "TC-CSS-M-63", "initial_mode surface_transit is accepted; an unknown mode is refused at load");
    }
    // TC-CSS-M-58..60 each channel has its own driver, the wrong backend for a channel is refused, roc_answers / roc_ack per channel
    {
        const AppConfig a = loadConfig(CSS_CONFIG_PATH);
        check(channelBackend(a.core, a.drivers, Chan::Satcom) == "sim" && channelBackend(a.core, a.drivers, Chan::Wifi) == "mavlink" &&
                  channelBackend(a.core, a.drivers, Chan::Acoustic1) == "sim" && channelBackend(a.core, a.drivers, Chan::RfMesh) == "mavlink",
              "TC-CSS-M-58", "the shipped configuration: each channel has its own driver (SATCOM, 4G simulated, Wi-Fi, Ethernet and RF_MESH on UDP, acoustic loopback)");
        check(refused("{\"drivers\": {\"channels\": {\"ACOUSTIC_1\": {\"backend\": \"mavlink\"}}}}") && refused("{\"drivers\": {\"channels\": {\"SATCOM\": {\"backend\": \"mavlink\"}}}}") &&
                  refused("{\"drivers\": {\"channels\": {\"WIFI\": {\"backend\": \"usbl\"}}}}") && refused("{\"drivers\": {\"channels\": {\"MESH\": {\"backend\": \"modem\"}}}}"),
              "TC-CSS-M-59", "a backend that does not fit the channel (or is unknown) is refused at load: mavlink on a unified channel, usbl on a non-acoustic one");
        const AppConfig z = parseConfig("{\"drivers\": {\"channels\": {\"ACOUSTIC_1\": {\"backend\": \"none\"}, \"ACOUSTIC_2\": {\"backend\": \"sim\"}, \"SATCOM\": {\"backend\": \"none\"}, \"CELLULAR_4G\": {\"backend\": \"sim\"}}}}");
        check(channelBackend(z.core, z.drivers, Chan::Acoustic1) == "none" && channelBackend(z.core, z.drivers, Chan::Acoustic2) == "sim" && channelBackend(z.core, z.drivers, Chan::Satcom) == "none" &&
                  channelBackend(z.core, z.drivers, Chan::Cellular4g) == "sim",
              "TC-CSS-M-59b", "none (no driver) and sim fit every channel, the acoustic channels included");
        const AppConfig b = parseConfig("{\"drivers\": {\"roc_answers\": true, \"channels\": {\"MESH\": {\"roc_answers\": false, \"roc_ack\": false}, \"SATCOM\": {\"backend\": \"none\"}}}}");
        check(channelBackend(b.core, b.drivers, Chan::Satcom) == "none" && channelRocAnswers(b.drivers, Chan::RfMesh) == false && channelRocAck(b.drivers, Chan::RfMesh) == false &&
                  channelRocAnswers(b.drivers, Chan::Satcom) == true,
              "TC-CSS-M-60", "a channel's own backend and roc flags; the other channels keep the defaults");
    }
    // TC-CSS-M-61 the control file: top-level roc flags apply to every channel, a channel's own keys override them
    {
        AppConfig a = loadConfig(CSS_CONFIG_PATH);
        a.drivers.controlFile = "/tmp/css_latch_test/roc.json";
        std::ofstream("/tmp/css_latch_test/roc.json") << "{\"roc_answers\": false, \"channels\": {\"SATCOM\": {\"roc_answers\": true}}}";
        SimChannels sim(a.core, a.drivers);
        sim.poll(1000);
        check(sim.rocAnswers(Chan::Satcom) && !sim.rocAnswers(Chan::RfMesh) && !sim.rocAnswers(Chan::Cellular4g), "TC-CSS-M-61", "control file: roc_answers false for all, SATCOM overridden to true");
    }
    // TC-CSS-M-50 simulated MAVLink channel: the simulated ROC signs its heartbeats, the core accepts them and stays nominal
    {
        AppConfig a = loadConfig(CSS_CONFIG_PATH);
        a.core.tHbS = 5;
        a.core.tAckS = 2;
        a.core.startupGraceMs = 0;
        a.drivers.mavlinkEnabled = false; // the simulated console, whatever the deployment file says
        for (Chan c : {Chan::Wifi, Chan::Ethernet, Chan::RfMesh})
            a.drivers.settings[c].backend = "sim";
        a.drivers.controlFile = "/tmp/css_latch_test/none2.json";
        CssCore core(a.core);
        SimChannels sim(a.core, a.drivers);
        Inputs li;
        Outputs o;
        int uplinkTotal = 0;
        for (uint64_t t = 1000; t < 1000 + 40000; t += 100)
        {
            sim.poll(t);
            sim.fill(li, t);
            li.mission = {true, t, 1, true, true, Discretion::Open};
            li.ses.overridePresent = li.ses.statePresent = true;
            li.ses.overrideRxTick = li.ses.stateRxTick = t;
            li.ses.authentic = true;
            for (RxPacket &p : sim.takeReplies())
                li.rx.push_back(std::move(p));
            li.nowMs = t;
            li.nowUs = t * 1000;
            o = core.step(li);
            li.rx.clear();
            uplinkTotal += static_cast<int>(o.uplink.size());
        }
        check(o.supervision.stage == Stage::Nominal && o.supervision.sinceContactS < 3.0 && !o.active.channels.empty() && o.active.channels[0] == Chan::Wifi && uplinkTotal == 0, "TC-CSS-M-50",
              "harbour on a simulated MAVLink channel for 40 s: signed ROC heartbeats keep the supervision nominal on Wi-Fi");
    }

    // TC-CSS-M-68 mavlink.safety_command_class is P1 (default) or P0
    {
        const AppConfig a = loadConfig(CSS_CONFIG_PATH);
        check(a.core.mav.safetyCommandClass == "P1" && parseConfig("{\"mavlink\": {\"safety_command_class\": \"P0\"}}").core.mav.safetyCommandClass == "P0" &&
                  refused("{\"mavlink\": {\"safety_command_class\": \"P2\"}}"),
              "TC-CSS-M-68", "safety_command_class: P1 by default, P0 accepted, anything else refused at load");
    }
    // TC-CSS-M-69 replace_types
    {
        const AppConfig a = loadConfig(CSS_CONFIG_PATH);
        const AppConfig b = parseConfig("{\"replace_types\": [\"STATUS\"]}");
        check(!a.core.replaceTypes.empty() && b.core.replaceTypes.size() == 1 && refused("{\"replace_types\": [\"\"]}") && refused("{\"replace_types\": [1]}"), "TC-CSS-M-69",
              "replace_types: a list of report types; an empty or non-text entry is refused at load");
    }
    // TC-CSS-M-70 ROC TBSS path (CR-DDS-42): TbssRequest out, PCS answer and TBSS state in
    {
        TbssRequestOut r;
        r.commandId = 41;
        r.kind = 1; // DEBALLAST
        r.section = 3;
        r.channel = Chan::RfMesh;
        r.authenticated = true;
        r.priority = Prio::P1;
        r.expiryUs = 123456789;
        const auto q = toTbssRequest(r);
        TbssRequestOut stop = r;
        stop.kind = 6;
        stop.priority = Prio::P0;
        const auto qs = toTbssRequest(stop);
        check(q.command().command_id() == 41 && q.command().issuer() == x::Party::PARTY_COMMS && q.command().expiry_time_us() == 123456789 &&
                  q.kind() == x::comms::TbssRequestKind::TBSS_REQUEST_KIND_DEBALLAST && q.section_id() == 3 && q.channel() == x::comms::ChannelId::CHANNEL_ID_RF_MESH && q.authenticated() &&
                  q.priority() == x::MessagePriority::MESSAGE_PRIORITY_P1 && qs.kind() == x::comms::TbssRequestKind::TBSS_REQUEST_KIND_STOP &&
                  qs.priority() == x::MessagePriority::MESSAGE_PRIORITY_P0,
              "TC-CSS-M-70", "xl300/comms/tbss_request: command id, issuer COMMS, expiry, kind, MBT group, channel, authenticated, class (STOP P0)");
        Inputs in;
        x::CommandStatus st;
        st.command_id(41);
        st.issuer(x::Party::PARTY_COMMS);
        st.command_topic("xl300/comms/tbss_request");
        st.state(x::CommandState::COMMAND_STATE_EXECUTING);
        st.reason("stage 1");
        x::CommandStatus other = st;
        other.issuer(x::Party::PARTY_TMS);
        other.command_topic("xl300/tms/operational_request");
        const bool a = applyTbssAnswer(st, in), b = applyTbssAnswer(other, in);
        check(a && !b && in.tbssAnswers.size() == 1 && in.tbssAnswers[0].commandId == 41 && in.tbssAnswers[0].state == 3 && in.tbssAnswers[0].reason == "stage 1", "TC-CSS-M-71",
              "xl300/pcs/command_status: only the answers to xl300/comms/tbss_request (issuer COMMS) are taken, with state and reason");
        x::tbss::TbssState ts;
        ts.state(x::tbss::TbssStateKind::TBSS_STATE_KIND_VBT_NOSE_DOWN);
        ts.sub_state(x::tbss::TbssSubState::TBSS_SUB_STATE_PUMPING);
        ts.stage(0);
        ts.reason("");
        ts.run_time_s(4.5);
        ts.ballast_complete(true);
        applyTbssState(ts, 777, in);
        x::tbss::PumpState ps;
        ps.pump_id(2);
        ps.state(x::tbss::PumpStateKind::PUMP_STATE_KIND_RUNNING_OUT);
        ps.powered(true);
        ps.validity(x::Validity::VALIDITY_VALID);
        applyPumpState(ps, in);
        x::tbss::ValveState vs;
        vs.valve_id(6);
        vs.kind(x::tbss::ValveKind::VALVE_KIND_VBT_TWO_POSITION);
        vs.position(x::tbss::ValvePositionKind::VALVE_POSITION_KIND_WATER_OUT);
        vs.commanded_position(x::tbss::ValvePositionKind::VALVE_POSITION_KIND_WATER_OUT);
        applyValveState(vs, in);
        x::tbss::TankState tk;
        tk.tank_id(4);
        tk.kind(x::tbss::TankKind::TANK_KIND_VBT);
        tk.level(55.0);
        tk.isolation(x::tbss::IsolationStateKind::ISOLATION_STATE_KIND_ISOLATED);
        applyTankState(tk, in);
        x::Event ev;
        ev.severity(x::Severity::SEVERITY_CRITICAL);
        ev.code("TB-FAULT");
        applyTbssEvent(ev, in);
        check(in.tbss.present && in.tbss.rxTick == 777 && in.tbss.state == 9 && in.tbss.subState == 5 && in.tbss.ballastComplete && in.tbssPumps.at(2).state == 2 && in.tbssPumps.at(2).powered &&
                  in.tbssPumps.at(2).valid && in.tbssValves.at(6).kind == 6 && in.tbssValves.at(6).position == 6 && in.tbssTanks.at(4).kind == 1 && in.tbssTanks.at(4).isolation == 1 &&
                  in.tbssEvents.size() == 1 && in.tbssEvents[0].severity == 3,
              "TC-CSS-M-72", "xl300/tbss/state, pump_state, valve_state, tank_state and event map to the core (enum order of contract 3.12.0)");
        const AppConfig def = loadConfig(CSS_CONFIG_PATH);
        const AppConfig off = parseConfig("{\"tbss\": {\"enabled\": false, \"refresh_s\": 2}, \"mavlink\": {\"tbss_command_id\": 50300}}");
        check(def.core.tbss.enabled && def.core.mav.tbssCommandId == 50195 && !off.core.tbss.enabled && off.core.tbss.refreshS == 2.0 && off.core.mav.tbssCommandId == 50300 &&
                  refused("{\"mavlink\": {\"tbss_command_id\": 50193}}") && refused("{\"tbss\": {\"refresh_s\": -1}}") &&
                  std::find(def.core.replaceTypes.begin(), def.core.replaceTypes.end(), "TBSS_STATE") != def.core.replaceTypes.end(),
              "TC-CSS-M-73", "tbss section and mavlink.tbss_command_id load; a command id the gateway already handles (DROP_WEIGHT) or a negative refresh is refused");
    }
    // TC-CSS-M-62..67 the media / sim / mavlink layout: the shipped file loads, a disabled medium, the switches sim.enabled and mavlink.enabled, the older layout
    {
        const AppConfig shipped = loadConfig(CSS_SHIPPED_PATH);
        check(shipped.core.policy.count(Mode::Harbour) == 1, "TC-CSS-M-62", "the shipped config/css.json loads (media / sim / mavlink layout)");
        const std::string base = "{\"media\": {\"SATCOM\": {\"protocol\": \"unified\", \"backend\": \"sim\"}, \"WIFI\": {\"enabled\": false, \"protocol\": \"unified\", \"backend\": \"sim\"}, "
                                 "\"CELLULAR_4G\": {\"protocol\": \"unified\", \"backend\": \"sim\"}, \"ACOUSTIC_1\": {\"backend\": \"sim\"}, \"ACOUSTIC_2\": {\"backend\": \"sim\"}}, \"sim\": {\"enabled\": true}}";
        const AppConfig a = parseConfig(base);
        const auto &h = a.core.policy.at(Mode::Harbour);
        check(!channelEnabled(a.drivers, Chan::Wifi) && channelEnabled(a.drivers, Chan::Satcom) && channelBackend(a.core, a.drivers, Chan::Wifi) == "none" &&
                  std::find(h.begin(), h.end(), Chan::Wifi) == h.end() && std::find(a.core.emergencySurfaced.begin(), a.core.emergencySurfaced.end(), Chan::Wifi) == a.core.emergencySurfaced.end(),
              "TC-CSS-M-63", "a medium with enabled false has no driver and leaves the policies and the emergency set");
        check(refused("{\"media\": {\"SATCOM\": {\"backend\": \"sim\"}}, \"sim\": {\"enabled\": false}}") && !refused(base), "TC-CSS-M-64", "backend sim with sim.enabled false is refused");
        const AppConfig b = parseConfig("{\"media\": {\"WIFI\": {\"protocol\": \"mavlink\", \"backend\": \"mavlink\"}, \"SATCOM\": {\"backend\": \"sim\"}}, \"mavlink\": {\"enabled\": false}, \"sim\": {\"enabled\": true}}");
        check(!channelEnabled(b.drivers, Chan::Wifi) && b.core.link[static_cast<size_t>(Chan::Wifi)] == Link::Unified && !anyMavlinkLink(b.core, b.drivers),
              "TC-CSS-M-65", "mavlink.enabled false turns the MAVLink media off: no link, no key needed");
        check(refused("{\"media\": {\"WIFI\": {\"protocol\": \"mavlink\", \"backend\": \"mavlink\"}}, \"mavlink\": {\"enabled\": true, \"authentication\": \"none\"}}") &&
                  refused("{\"media\": {\"WIFI\": {\"protocol\": \"smtp\"}}}") && refused("{\"media\": {\"SATCOM\": {\"backend\": \"modem\"}}}"),
              "TC-CSS-M-66", "a mavlink backend without a links entry, an unknown protocol and an unknown backend are refused at load");
        check(!refused("{\"drivers\": {\"backend\": \"sim\"}}") && channelEnabled(parseConfig("{}").drivers, Chan::Wifi), "TC-CSS-M-67", "the older drivers layout is still read");
    }

    std::printf("checks=%d failures=%d\n", gChecks, gFailures);
    return gFailures;
}
