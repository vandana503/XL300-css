// css_io_test - configuration (valid / refused), contract mapping, override latch store and simulated drivers of the CSS (TC-CSS-M-nn):
// bus samples -> core inputs and core outputs -> bus samples, on the xl300-dds-v3 types. Exit code = number of failed checks.
#include "ConfigLoad.hpp"
#include "LatchStore.hpp"
#include "Mapping.hpp"
#include "SimChannels.hpp"
#include "core/CssCore.hpp"

#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <string>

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
    // TC-CSS-M-01 the shipped configuration loads with the SAD values
    {
        const AppConfig a = loadConfig(CSS_CONFIG_PATH);
        const CssConfig &c = a.core;
        check(c.node == "css_a" && c.controlPeriodMs == 100 && c.tHbS == 300 && c.tAckS == 30 && c.nRetry == 3 && c.tFbS == 120 && c.tLoc1S == 1800 &&
                  c.tLoc2S == 7200 && c.tSafeLoiterS == 1800,
              "TC-CSS-M-01", "shipped css.json loads: css_a, 100 ms, T_HB 5 min, T_ACK 30 s, N_RETRY 3, T_FB 2 min, T_LOC_1 30 min, T_LOC_2 2 h, T_SAFE_LOITER 30 min");
        check(c.policy.at(Mode::Harbour) == std::vector<Chan>{Chan::Wifi, Chan::Mesh, Chan::Ethernet} &&
                  c.policy.at(Mode::SurfaceTransit) == std::vector<Chan>{Chan::Satcom, Chan::Mesh} && c.policy.at(Mode::Covert).empty() &&
                  c.policy.at(Mode::Submerged) == std::vector<Chan>{Chan::Acoustic1, Chan::Acoustic2},
              "TC-CSS-M-02", "channel usage policy of SAD Table 2");
        check(c.emergencySurfaced == std::vector<Chan>{Chan::Satcom, Chan::RfLos, Chan::Cellular4g, Chan::Wifi} &&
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
        ao.channels = {Chan::Satcom, Chan::RfLos};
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
        check(!in.channels[static_cast<size_t>(Chan::Satcom)].registered && !sim.rocAnswers(), "TC-CSS-M-38", "control file read: SATCOM down, ROC silent");
        // power request: powered after the delay
        sim.applyPower({Chan::Mesh, false, "test"}, 5000);
        sim.fill(in, 5000);
        const bool before = in.channels[static_cast<size_t>(Chan::Mesh)].powered;
        sim.poll(8000);
        sim.fill(in, 8000);
        check(before && !in.channels[static_cast<size_t>(Chan::Mesh)].powered, "TC-CSS-M-39", "a power-off request takes effect after the PDU delay");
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

    std::printf("checks=%d failures=%d\n", gChecks, gFailures);
    return gFailures;
}
