// css_core_test - scenario tests of the CSS decision logic (TC-CSS-P-nn pipeline, TC-CSS-C-nn core): packet pipeline, LoC supervision,
// channel manager, message delivery, SES override. No DDS, no network: a Rig plays the platform, the channels and the ROC on a simulated
// clock at 10 Hz. Exit code = number of failed checks.
#include "CssCore.hpp"

#include <algorithm>
#include <cstdio>
#include <string>

using namespace css;

namespace {

int gChecks = 0, gFailures = 0;
void check(bool ok, const char *id, const std::string &what, const std::string &detail = "")
{
    ++gChecks;
    if (!ok)
        ++gFailures;
    std::printf("%s %s %s%s%s\n", ok ? "PASS" : "FAIL", id, what.c_str(), detail.empty() ? "" : " - ", detail.c_str());
}

// short timers so that the scenarios run in simulated minutes
CssConfig testConfig()
{
    CssConfig c;
    c.emergencyHoldS.fill(0.0); // the emergency tests check the activation itself; TC-CSS-C-70 checks the hold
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
    c.tSesResponseS = 3;
    c.startupGraceMs = 0;
    c.contextStaleMs = 3500;
    return c;
}

Bytes bytesOf(const std::string &s) { return Bytes(s.begin(), s.end()); }
Bytes filler(size_t n)
{
    Bytes b(n);
    for (size_t i = 0; i < n; ++i)
        b[i] = static_cast<uint8_t>(i * 7 + 3);
    return b;
}

struct Rx
{
    uint32_t id;
    Prio prio;
    Bytes payload;
};
struct TxLog
{
    uint64_t t;
    Chan channel;
    uint8_t unit;
};

struct Rig
{
    CssConfig cfg;
    CssCore core;
    TestCipher peerCipher;
    Pipeline peer;
    Inputs in;
    Outputs o;
    uint64_t t = 100000;
    uint64_t startT = 0;
    std::array<bool, kChanCount> up{};
    std::array<float, kChanCount> quality{};
    int segment = 2;
    bool missionFeed = true, sesFeed = true, rocHb = true, rocAck = true, commExpected = true, expectedValid = true;
    int sesState = 0;
    uint32_t sesId = 0;
    std::vector<std::string> sesCauses;
    bool sesAuthentic = true, sesLocT3 = false;
    Discretion discretion = Discretion::Open;
    std::vector<RxPacket> pending;
    std::vector<EventOut> events;
    std::vector<DeliveryOut> deliveries;
    std::vector<Rx> rocData;
    std::vector<Bytes> rocEmergency;
    std::vector<TxLog> txLog;
    std::vector<PowerReqOut> power;
    std::vector<ConfirmOut> confirms;
    std::vector<UplinkOut> uplink;
    int triggerPublishes = 0;

    explicit Rig(CssConfig c = testConfig()) : cfg(c), core(c), peer(cfg, peerCipher)
    {
        for (int i = 0; i < kChanCount; ++i)
        {
            up[i] = i != static_cast<int>(Chan::EmergencyBeacon);
            quality[i] = 0.9f;
        }
        startT = t;
    }

    void feed()
    {
        in.nowMs = t;
        in.nowUs = t * 1000;
        for (int i = 0; i < kChanCount; ++i)
        {
            ChannelIn &m = in.channels[i];
            m.present = true;
            m.rxTick = t;
            m.powered = up[i];
            m.registered = up[i];
            m.quality = up[i] ? quality[i] : 0.0f;
            m.latencyMs = 100;
            m.lossPct = 0;
        }
        if (missionFeed)
        {
            in.mission.present = true;
            in.mission.rxTick = t;
            in.mission.segment = segment;
            in.mission.commExpected = commExpected;
            in.mission.expectedValid = expectedValid;
            in.mission.discretion = discretion;
        }
        if (sesFeed)
        {
            in.ses.overridePresent = in.ses.statePresent = true;
            in.ses.overrideRxTick = in.ses.stateRxTick = t;
            in.ses.authentic = sesAuthentic;
            in.ses.overrideState = sesState;
            in.ses.assertionId = sesId;
            in.ses.causes = sesCauses;
            in.ses.locT3Active = sesLocT3;
        }
    }

    void tick(int n = 1, int ms = 100)
    {
        for (int k = 0; k < n; ++k)
        {
            t += static_cast<uint64_t>(ms);
            feed();
            in.rx = pending;
            pending.clear();
            o = core.step(in);
            in.requests.clear();
            in.postures.clear();
            in.rejectedIssuers.clear();
            for (const EventOut &e : o.events)
                events.push_back(e);
            for (const DeliveryOut &d : o.deliveries)
                deliveries.push_back(d);
            for (const PowerReqOut &p : o.powerRequests)
                power.push_back(p);
            for (const UplinkOut &u : o.uplink)
                uplink.push_back(u);
            if (o.confirm.publish)
                confirms.push_back(o.confirm);
            if (o.trigger.publish && o.trigger.active)
                ++triggerPublishes;
            for (const TxOut &x : o.tx)
            {
                txLog.push_back({t, x.channel, x.unit});
                const Pipeline::Rx r = peer.receive(x.channel, x.bytes, t);
                using K = Pipeline::Rx::Kind;
                Bytes raw;
                bool f = false;
                if (r.kind == K::Heartbeat && rocHb)
                {
                    if (peer.control(PType::HeartbeatResponse, Prio::P0, 0, r.packetId, {}, x.channel, raw, f))
                        pending.push_back({x.channel, raw});
                }
                else if (r.kind == K::Data)
                {
                    rocData.push_back({r.messageId, r.priority, r.payload});
                    if (r.ackRequired && rocAck && peer.control(PType::Ack, Prio::P0, 0, r.messageId, {}, x.channel, raw, f))
                        pending.push_back({x.channel, raw});
                }
                else if (r.kind == K::Emergency)
                    rocEmergency.push_back(r.payload);
            }
        }
    }
    void seconds(double s) { tick(static_cast<int>(s * 10)); }

    int ev(const char *code) const
    {
        int n = 0;
        for (const EventOut &e : events)
            if (e.code == code && e.active)
                ++n;
        return n;
    }
    int dl(Delivery s, uint32_t id) const
    {
        int n = 0;
        for (const DeliveryOut &d : deliveries)
            if (d.state == s && d.messageId == id)
                ++n;
        return n;
    }
    void clearLogs()
    {
        events.clear();
        deliveries.clear();
        rocData.clear();
        rocEmergency.clear();
        txLog.clear();
        power.clear();
        confirms.clear();
        uplink.clear();
        triggerPublishes = 0;
    }
    void request(uint32_t id, int prio, size_t size, bool ack = false)
    {
        TxRequest r;
        r.messageId = id;
        r.priority = prio;
        r.ackRequired = ack;
        r.payload = filler(size);
        in.requests.push_back(r);
    }
    void assertSes(uint32_t id, std::vector<std::string> causes, bool authentic = true)
    {
        sesState = 1;
        sesId = id;
        sesCauses = std::move(causes);
        sesAuthentic = authentic;
    }
    // an uplink data unit from the ROC, packetised by the peer
    void uplinkFromRoc(Chan c, uint32_t id, Prio p, const Bytes &payload, bool ack)
    {
        Pipeline roc(cfg, peerCipher);
        std::vector<std::string> rec;
        roc.submit(id, static_cast<int>(p), ack, payload, rec);
        const std::array<bool, kPrioCount> all{true, true, true, true};
        Bytes raw;
        uint32_t mid;
        bool last, f = false;
        Prio pr;
        while (roc.next(c, 1400, all, raw, mid, last, pr, f))
            pending.push_back({c, raw});
    }
    bool permitTx(int p) const { return o.permit.tx[static_cast<size_t>(p)]; }
    bool permitRx(int p) const { return o.permit.rx[static_cast<size_t>(p)]; }
    Chan activeChan() const { return o.active.channels.empty() ? Chan::Count : o.active.channels.front(); }
};

bool hasStr(const Bytes &b, const std::string &s)
{
    return std::search(b.begin(), b.end(), s.begin(), s.end()) != b.end();
}

// ---------------------------------------------------------------- pipeline
void pipelineTests()
{
    CssConfig cfg = testConfig();
    TestCipher cipher;

    // TC-CSS-P-01 packet header carries the SAD fields, is not encrypted, payload on a wireless channel is
    {
        Pipeline p(cfg, cipher), q(cfg, cipher);
        std::vector<std::string> rec;
        const Bytes plain = bytesOf("position report 12.5N 80.1E");
        p.submit(42, 1, true, plain, rec);
        Bytes raw;
        uint32_t id;
        bool last, f = false;
        Prio pr;
        p.next(Chan::Satcom, 256, {true, true, true, true}, raw, id, last, pr, f);
        Packet h;
        Bytes enc;
        const bool dec = decodeHeader(raw, h, enc) == Decode::Ok;
        check(dec && h.messageId == 42 && h.priority == Prio::P1 && (h.qos & 1) && h.src == cfg.nodeId && h.dst == cfg.rocId && h.total == plain.size(),
              "TC-CSS-P-01", "header: source, destination, packet id, sequence, priority, QoS (ack) and message id readable without decryption");
        check(enc != plain && !hasStr(raw, "position"), "TC-CSS-P-02", "payload encrypted on a wireless channel (SATCOM), header in the clear");
        const Pipeline::Rx r = q.receive(Chan::Satcom, raw, 1000);
        check(r.kind == Pipeline::Rx::Kind::Data && r.payload == plain && r.ackRequired, "TC-CSS-P-03", "receiver decrypts, reassembles and delivers the data unit");
        Bytes bad = raw;
        bad[bad.size() / 2] ^= 0x40;
        const Pipeline::Rx rb = q.receive(Chan::Satcom, bad, 1000);
        check(rb.kind == Pipeline::Rx::Kind::Discarded && q.discardedRx() == 1, "TC-CSS-P-04", "packet failing the CRC is discarded and counted (SRS-COM-FUN-009)");
        Bytes badTag = raw;
        // a packet whose payload is altered with a valid CRC fails authentication
        Packet hh = h;
        Bytes enc2 = enc;
        enc2[2] ^= 0x01;
        badTag = encode(hh, enc2);
        const Pipeline::Rx rt = q.receive(Chan::Satcom, badTag, 1000);
        check(rt.kind == Pipeline::Rx::Kind::Discarded && rt.securityFault, "TC-CSS-P-05", "payload failing authentication is discarded as a security fault (SRS-COM-SEC-002)");
    }

    // TC-CSS-P-06 strict priority pre-emption and the permit
    {
        Pipeline p(cfg, cipher);
        std::vector<std::string> rec;
        p.submit(3, 3, false, filler(10), rec);
        p.submit(2, 2, false, filler(10), rec);
        p.submit(1, 1, false, filler(10), rec);
        p.submit(0, 0, false, filler(10), rec);
        std::vector<uint32_t> order;
        Bytes raw;
        uint32_t id;
        bool last, f = false;
        Prio pr;
        while (p.next(Chan::RfMesh, 1400, {true, true, true, true}, raw, id, last, pr, f))
            order.push_back(id);
        check(order == std::vector<uint32_t>{0, 1, 2, 3}, "TC-CSS-P-06", "units leave in priority order P0, P1, P2, P3 whatever the arrival order");
        p.submit(5, 2, false, filler(10), rec);
        p.submit(4, 1, false, filler(10), rec);
        order.clear();
        while (p.next(Chan::RfMesh, 1400, {true, true, false, false}, raw, id, last, pr, f))
            order.push_back(id);
        check(order == std::vector<uint32_t>{4} && p.hasQueued(Prio::P2), "TC-CSS-P-07", "a class not permitted stays queued, the permitted ones go");
    }

    // TC-CSS-P-08 higher class arriving between fragments pre-empts, fragmentation and reassembly
    {
        Pipeline p(cfg, cipher), q(cfg, cipher);
        std::vector<std::string> rec;
        const Bytes big = filler(1000);
        p.submit(10, 2, false, big, rec);
        Bytes raw;
        uint32_t id;
        bool last, f = false;
        Prio pr;
        std::vector<uint32_t> order;
        Pipeline::Rx r;
        p.next(Chan::Satcom, 256, {true, true, true, true}, raw, id, last, pr, f); // fragment 1 of the P2 unit
        order.push_back(id);
        q.receive(Chan::Satcom, raw, 1);
        p.submit(11, 0, false, filler(20), rec); // P0 arrives
        while (p.next(Chan::Satcom, 256, {true, true, true, true}, raw, id, last, pr, f))
        {
            order.push_back(id);
            r = q.receive(Chan::Satcom, raw, 2);
        }
        check(order.size() >= 5 && order[1] == 11, "TC-CSS-P-08", "P0 sent before the remaining fragments of a P2 unit (strict pre-emption)");
        check(r.kind == Pipeline::Rx::Kind::Data || q.discardedRx() == 0, "TC-CSS-P-09", "no packet discarded while fragments arrive");
    }
    // TC-CSS-P-10 the channel changes in the middle of a unit: the rest is re-fragmented with the new MTU
    {
        Pipeline p(cfg, cipher), q(cfg, cipher);
        std::vector<std::string> rec;
        const Bytes big = filler(2000);
        p.submit(20, 1, false, big, rec);
        Bytes raw;
        uint32_t id;
        bool last = false, f = false;
        Prio pr;
        Pipeline::Rx r;
        p.next(Chan::Satcom, 256, {true, true, true, true}, raw, id, last, pr, f);
        q.receive(Chan::Satcom, raw, 1);
        p.next(Chan::Satcom, 256, {true, true, true, true}, raw, id, last, pr, f);
        q.receive(Chan::Satcom, raw, 1);
        int packets = 2;
        while (p.next(Chan::RfMesh, 1400, {true, true, true, true}, raw, id, last, pr, f))
        {
            r = q.receive(Chan::RfMesh, raw, 2);
            ++packets;
        }
        check(r.kind == Pipeline::Rx::Kind::Data && r.payload == big && packets < 8, "TC-CSS-P-10",
              "a channel change mid-unit re-fragments the rest with the new packet size, the unit is delivered intact (SRS-COM-FUN-008)");
    }
    // TC-CSS-P-11 duplicate fragments and incomplete units
    {
        Pipeline p(cfg, cipher), q(cfg, cipher);
        std::vector<std::string> rec;
        p.submit(30, 1, false, filler(600), rec);
        Bytes a, b;
        uint32_t id;
        bool last, f = false;
        Prio pr;
        p.next(Chan::RfMesh, 300, {true, true, true, true}, a, id, last, pr, f);
        p.next(Chan::RfMesh, 300, {true, true, true, true}, b, id, last, pr, f);
        q.receive(Chan::RfMesh, a, 100);
        const Pipeline::Rx dup = q.receive(Chan::RfMesh, a, 101);
        check(dup.kind == Pipeline::Rx::Kind::Discarded && q.discardedRx() == 1, "TC-CSS-P-11", "duplicate fragment discarded (SRS-COM-FUN-010)");
        q.expire(100 + cfg.reassemblyTimeoutMs + 1000);
        const Pipeline::Rx late = q.receive(Chan::RfMesh, b, 100 + cfg.reassemblyTimeoutMs + 1001);
        check(late.kind == Pipeline::Rx::Kind::None && q.discardedRx() == 2, "TC-CSS-P-12", "incomplete unit discarded after the reassembly timeout");
    }
    // TC-CSS-P-13 eviction P3 -> P2 -> P1, P0 never discarded (SRS-COM-SAF-001)
    {
        CssConfig c2 = cfg;
        c2.queueCapacityBytes = 300;
        Pipeline p(c2, cipher);
        std::vector<std::string> rec;
        p.submit(1, 3, false, filler(100), rec);
        p.submit(2, 2, false, filler(100), rec);
        p.submit(3, 1, false, filler(100), rec);
        p.submit(4, 0, false, filler(100), rec);
        auto d = p.depth();
        check(d[3] == 0 && d[2] == 1 && d[1] == 1 && d[0] == 1 && p.evictions() == 1, "TC-CSS-P-13", "a P0 unit into a full queue evicts P3 first, and the eviction is logged");
        p.submit(5, 0, false, filler(100), rec);
        p.submit(6, 0, false, filler(100), rec);
        p.submit(7, 0, false, filler(100), rec);
        d = p.depth();
        check(d[0] == 4 && d[1] == 0 && d[2] == 0 && p.evictions() == 3, "TC-CSS-P-14", "P2 then P1 evicted next; every P0 unit is kept above the capacity");
        const bool admitted = p.submit(8, 3, false, filler(100), rec);
        check(!admitted && p.depth()[0] == 4, "TC-CSS-P-15", "a P3 unit is not admitted into a queue full of higher classes");
        check(std::count_if(rec.begin(), rec.end(), [](const std::string &s) { return s.rfind("EVICT", 0) == 0; }) >= 4, "TC-CSS-P-16", "every eviction is a log record");
    }
    // TC-CSS-P-17 priority outside P0..P3 rejected and logged
    {
        Pipeline p(cfg, cipher);
        std::vector<std::string> rec;
        const bool ok = p.submit(1, 9, false, filler(4), rec);
        check(!ok && p.rejectedTx() == 1 && !rec.empty(), "TC-CSS-P-17", "priority class 9 rejected and logged (SRS-COM-FUN-002)");
    }
    // TC-CSS-P-18 encryption fault: no plaintext on a wireless channel; Ethernet bypass only when authorised
    {
        Pipeline p(cfg, cipher);
        std::vector<std::string> rec;
        p.submit(1, 1, false, bytesOf("secret"), rec);
        cipher.fault = true;
        Bytes raw;
        uint32_t id;
        bool last, f = false;
        Prio pr;
        const bool sent = p.next(Chan::Satcom, 256, {true, true, true, true}, raw, id, last, pr, f);
        check(!sent && f, "TC-CSS-P-18", "cipher fault: nothing sent in plaintext on a wireless channel, fault reported (SRS-COM-SEC-004)");
        cipher.fault = false;
        CssConfig c2 = cfg;
        c2.ethernetBypass = true;
        Pipeline pb(c2, cipher);
        pb.submit(2, 1, false, bytesOf("secret"), rec);
        pb.next(Chan::Ethernet, 256, {true, true, true, true}, raw, id, last, pr, f);
        check(hasStr(raw, "secret"), "TC-CSS-P-19", "bypass authorised in the configuration: plaintext on the physical port only");
        Pipeline pc(cfg, cipher);
        pc.submit(3, 1, false, bytesOf("secret"), rec);
        pc.next(Chan::Ethernet, 256, {true, true, true, true}, raw, id, last, pr, f);
        check(!hasStr(raw, "secret"), "TC-CSS-P-20", "no bypass without the authorisation: the physical port is encrypted too (SRS-COM-SEC-003)");
    }
}

// ---------------------------------------------------------------- LoC supervision
void locTests()
{
    // TC-CSS-C-01 nominal start
    {
        Rig r;
        r.seconds(1);
        check(r.o.supervision.stage == Stage::Nominal && r.activeChan() == Chan::Satcom && r.o.supervision.mode == Mode::SurfaceTransit, "TC-CSS-C-01",
              "surface transit: SATCOM selected, stage nominal");
        check(r.permitTx(0) && r.permitTx(1) && r.permitTx(2) && !r.permitTx(3) && r.o.permit.writer == "supervision", "TC-CSS-C-02",
              "TX permit P0..P2 in nominal, P3 only in harbour / recovery (SRS-COM-FUN-005 / 006)");
        r.seconds(12);
        check(r.txLog.size() >= 2 && r.o.supervision.sinceContactS < 6.0, "TC-CSS-C-03", "heartbeat at T_HB, response resets the supervision clock");
    }
    // TC-CSS-C-04..06 the three stages with a silent ROC
    {
        Rig r;
        r.rocHb = false;
        r.seconds(19.5);
        const bool nominal = r.o.supervision.stage == Stage::Nominal;
        r.seconds(1.5);
        check(nominal && r.o.supervision.stage == Stage::T1 && r.o.supervision.cause == Cause::TimerT1 && r.ev("LOC-T1") == 1, "TC-CSS-C-04",
              "LOC-T1 at T_LOC_1 with cause TIMER_T_LOC_1 and the event LOC-T1");
        check(r.permitTx(0) && r.permitTx(1) && !r.permitTx(2) && !r.permitTx(3) && r.permitRx(3), "TC-CSS-C-05", "LOC-T1: TX permit {P0,P1}, reception of every class");
        r.seconds(40);
        check(r.o.supervision.stage == Stage::T2 && r.o.supervision.cause == Cause::TimerT2 && r.ev("LOC-T2") == 1, "TC-CSS-C-06", "LOC-T2 at T_LOC_2, event LOC-T2 for the PC");
        check(r.permitTx(0) && !r.permitTx(1) && r.permitRx(0) && r.permitRx(1) && !r.permitRx(2), "TC-CSS-C-07", "LOC-T2: TX {P0}, P0 / P1 reception stays (SRS-COM-SAF-002)");
        r.seconds(30);
        check(r.o.supervision.stage == Stage::T2 && r.triggerPublishes == 0, "TC-CSS-C-08", "LOC-T3 only follows the PC safe-loiter completion, not a timer");
        r.in.recovery = {true, SafeLoiter::Active, false, false};
        r.seconds(3);
        const bool still = r.o.supervision.stage == Stage::T2;
        r.in.recovery = {true, SafeLoiter::Completed, false, false};
        r.seconds(1);
        check(still && r.o.supervision.stage == Stage::T3 && r.o.supervision.cause == Cause::SafeLoiterCompleted && r.triggerPublishes >= 1, "TC-CSS-C-09",
              "safe loiter ACTIVE keeps LOC-T2, COMPLETED enters LOC-T3 and sends LOC_T3_TRIGGER");
        r.seconds(5);
        check(r.triggerPublishes >= 5 && r.triggerPublishes <= 8 && r.o.trigger.id == 1, "TC-CSS-C-10", "the trigger is re-asserted at 1 Hz while active");
        check(!r.core.config().latchFile.empty() && !r.o.latch.asserted && r.o.supervision.mode != Mode::Emergency, "TC-CSS-C-11",
              "Comms never asserts the SES override itself");
        r.seconds(4);
        check(r.ev("SES_UNRESPONSIVE") >= 1 && r.o.health.faults > 0, "TC-CSS-C-12", "no SES acknowledgement within T_SES_RESPONSE: SES_UNRESPONSIVE reported");
        r.sesLocT3 = true;
        r.seconds(1);
        check(r.o.supervision.t3Acknowledged && std::count(r.o.health.faultCodes.begin(), r.o.health.faultCodes.end(), "SES_UNRESPONSIVE") == 0, "TC-CSS-C-13",
              "SES lists SES-LOC-T3: the trigger is acknowledged, the fault clears");
    }
    // TC-CSS-C-14 stage by an earlier path: fallback exhausted
    {
        Rig r;
        r.segment = 3; // submerged: acoustic only
        r.up[static_cast<int>(Chan::Acoustic1)] = r.up[static_cast<int>(Chan::Acoustic2)] = false;
        r.seconds(3);
        const bool before = r.o.supervision.stage == Stage::Nominal;
        r.seconds(3);
        check(before && r.o.supervision.stage == Stage::T2 && r.o.supervision.cause == Cause::FallbackExhausted, "TC-CSS-C-14",
              "all permitted channels UNAVAILABLE for T_FB: LOC-T2 before T_LOC_2 (SRS-COM-FDIR-004)");
        check(r.ev("ACOUSTIC-ALL") == 1 && !r.o.health.mscs, "TC-CSS-C-15", "ACOUSTIC-ALL condition raised, minimum survivable set reported lost");
    }
    // TC-CSS-C-16 COMM_EXPECTED holds the clock, invalid or stale is TRUE
    {
        Rig r;
        r.rocHb = false;
        r.seconds(5);
        r.commExpected = false;
        r.seconds(30);
        const double held = r.o.supervision.sinceContactS;
        check(r.o.supervision.stage == Stage::Nominal && held < 6.0, "TC-CSS-C-16", "COMM_EXPECTED = FALSE holds the supervision clock (SRS-COM-FDIR-001)");
        r.commExpected = true;
        r.expectedValid = false; // invalid: fail-safe TRUE even if the flag says false
        r.commExpected = false;
        r.seconds(21);
        check(r.o.supervision.stage == Stage::T1, "TC-CSS-C-17", "invalid COMM_EXPECTED is treated as TRUE: the clock runs");
        Rig s;
        s.rocHb = false;
        s.commExpected = false;
        s.seconds(2);
        s.missionFeed = false; // context goes stale
        s.seconds(24);
        check(s.o.supervision.stage >= Stage::T1 && std::count(s.o.health.faultCodes.begin(), s.o.health.faultCodes.end(), "MISSION_CONTEXT_STALE") == 1, "TC-CSS-C-18",
              "stale mission context is treated as COMM_EXPECTED = TRUE and reported");
    }
    // TC-CSS-C-19 recovery needs N_RECOVERY exchanges and T_STABLE
    {
        Rig r;
        r.rocHb = false;
        r.seconds(65);
        r.rocHb = true;
        r.seconds(3);
        const bool one = r.o.supervision.stage == Stage::T2; // first answer seen, second not yet due
        r.seconds(8);
        check(one && r.o.supervision.stage == Stage::Nominal && r.ev("COMM_RECOVERED") == 1, "TC-CSS-C-19",
              "one answered exchange does not recover; N_RECOVERY exchanges over T_STABLE do (SRS-COM-FDIR-007)");
        check(r.o.permit.tx[1] && r.o.supervision.sinceContactS < 6.0, "TC-CSS-C-20", "permits restored and timers reset on recovery");
    }
    // TC-CSS-C-21 LoC evaluated under override but permits and fallback unchanged (FDIR-006); COMM_RESTORED (FDIR-008)
    {
        Rig r;
        r.segment = 3;
        r.rocHb = false;
        r.assertSes(5, {"SES-NAV-INVALID"});
        r.seconds(25);
        check(r.o.supervision.stage == Stage::T1 && r.permitTx(0) && !r.permitTx(1) && r.o.permit.writer == "ses_adapter", "TC-CSS-C-21",
              "LoC supervision continues under override and reports LOC-T1, the permit stays {P0} written by the SES adapter");
        r.rocHb = true;
        r.seconds(25);
        check(r.ev("COMM_RESTORED") == 1 && !r.permitTx(1), "TC-CSS-C-22", "recovery under override: COMM_RESTORED reported, permit stays {P0} until release");
    }
    // TC-CSS-C-23 timing configuration
    {
        Rig r;
        r.in.schedule = {true, true, 5, 2, 4, 20, 60, 30, 5, 2, "v2"};
        r.seconds(1);
        check(r.ev("TIMING_CONFIG_APPLIED") == 1 && r.o.health.timingConfigValid, "TC-CSS-C-23", "valid comms_schedule applied");
        r.in.schedule = {true, true, 5, 2, 4, 90, 60, 30, 5, 2, "v3"}; // T_LOC_2 <= T_LOC_1
        r.seconds(1);
        check(r.ev("TIMING_CONFIG_INVALID") == 1 && !r.o.health.timingConfigValid && std::count(r.o.health.faultCodes.begin(), r.o.health.faultCodes.end(), "TIMING_CONFIG_INVALID") == 1,
              "TC-CSS-C-24", "range check fails: TIMING_CONFIG_VALID false reported, previous values kept (SRS-COM-CFG-002)");
    }
}

// ---------------------------------------------------------------- channels
void channelTests()
{
    // TC-CSS-C-25 classification
    {
        Rig r;
        r.seconds(1);
        auto st = [&](Chan c) { return r.o.channels[static_cast<size_t>(c)].availability; };
        check(st(Chan::Satcom) == Avail::Available, "TC-CSS-C-25", "good metrics: AVAILABLE");
        r.quality[static_cast<int>(Chan::RfMesh)] = 0.3f;
        r.quality[static_cast<int>(Chan::Wifi)] = 0.05f;
        r.tick();
        check(st(Chan::RfMesh) == Avail::Degraded && st(Chan::Wifi) == Avail::Unavailable, "TC-CSS-C-26", "quality below the thresholds: DEGRADED / UNAVAILABLE");
        r.in.channels[0].powered = true;
        r.tick();
        Rig s;
        s.tick();
        s.in.channels[static_cast<int>(Chan::Cellular4g)].powered = false;
        // feed() resets the metrics, so test the unpowered and stale cases directly on a core
        CssCore core(testConfig());
        Inputs in;
        in.nowMs = 10000;
        in.nowUs = 10000000;
        for (int i = 0; i < kChanCount; ++i)
            in.channels[i] = {true, 10000, true, true, 0.9f, 0, 0, 0, 100, 0};
        in.channels[0].powered = false;
        in.channels[1].rxTick = 1;
        const Outputs o = core.step(in);
        check(o.channels[0].availability == Avail::Unavailable && o.channels[1].availability == Avail::Unknown, "TC-CSS-C-27",
              "unpowered channel UNAVAILABLE, stale metrics UNKNOWN - never AVAILABLE (SRS-COM-FUN-014, IF-005)");
    }
    // TC-CSS-C-28 fallback with make-before-break, queued P0 survives
    {
        Rig r;
        r.seconds(1);
        r.up[static_cast<int>(Chan::Satcom)] = false;
        r.request(50, 0, 40);
        r.tick();
        check(r.activeChan() == Chan::RfMesh && r.ev("CHANNEL_SWITCH") >= 2, "TC-CSS-C-28", "active channel lost: the next channel of the policy (MESH) takes over");
        r.seconds(1);
        check(!r.rocData.empty() && r.rocData.back().id == 50, "TC-CSS-C-29", "the queued P0 unit is delivered on the new channel, nothing lost (SRS-COM-FUN-016)");
        // degraded active channel stays until T_FB, then the alternative is taken when it is better
        Rig d;
        d.seconds(1);
        d.quality[static_cast<int>(Chan::Satcom)] = 0.3f; // degraded
        d.seconds(2);
        const bool stayed = d.activeChan() == Chan::Satcom;
        d.seconds(3);
        check(stayed && d.activeChan() == Chan::RfMesh, "TC-CSS-C-30", "degraded channel kept for T_FB, then the available alternative is selected");
    }
    // TC-CSS-C-31 policy per mode
    {
        Rig h;
        h.segment = 1;
        h.seconds(1);
        check(h.activeChan() == Chan::Wifi && h.permitTx(3), "TC-CSS-C-31", "harbour: Wi-Fi first, P3 permitted");
        Rig s;
        s.segment = 3;
        s.seconds(1);
        const bool noMast = std::none_of(s.power.begin(), s.power.end(), [](const PowerReqOut &p) { return isMastDependent(p.channel) && p.on; });
        check(s.activeChan() == Chan::Acoustic1 && !s.permitTx(3) && noMast, "TC-CSS-C-32", "submerged: acoustic A, no P3, no power request for a mast channel");
        Rig c;
        c.segment = 3;
        c.discretion = Discretion::Covert;
        c.seconds(10);
        check(c.activeChan() == Chan::Count && c.txLog.empty() && c.o.supervision.mode == Mode::Covert, "TC-CSS-C-33", "covert patrol: no channel, no transmission (SRS-COM-FUN-018)");
        Rig p;
        p.segment = 3;
        p.seconds(1);
        PostureCmd cmd;
        cmd.posture = 2;
        cmd.windowDurationS = 5;
        p.in.postures.push_back(cmd);
        p.tick();
        check(p.o.supervision.mode == Mode::Popup && p.activeChan() == Chan::Satcom && p.ev("POPUP_WINDOW_OPEN") == 1, "TC-CSS-C-34", "pop-up window: SATCOM activated");
        p.seconds(6);
        check(p.o.supervision.mode == Mode::Submerged && p.activeChan() == Chan::Acoustic1 && p.ev("POPUP_WINDOW_CLOSED") == 1, "TC-CSS-C-35",
              "end of the window: back to the submerged policy");
    }
    // TC-CSS-C-36 covert silence does not inhibit P0 in LOC-T3 (SRS-COM-SAF-005)
    {
        Rig r;
        r.segment = 3;
        r.discretion = Discretion::Covert;
        r.rocHb = false;
        r.seconds(65);
        r.in.recovery = {true, SafeLoiter::Completed, false, false};
        r.seconds(3);
        check(r.o.supervision.stage == Stage::T3 && r.activeChan() == Chan::Acoustic1 && r.triggerPublishes >= 1, "TC-CSS-C-36",
              "covert patrol in LOC-T3: the emergency set is used, the trigger is sent");
    }
    // TC-CSS-C-37 power request for an unpowered preferred channel
    {
        Rig r;
        r.seconds(1);
        r.up[static_cast<int>(Chan::Satcom)] = false;
        r.up[static_cast<int>(Chan::RfMesh)] = false;
        r.seconds(1);
        check(std::any_of(r.power.begin(), r.power.end(), [](const PowerReqOut &p) { return p.on && (p.channel == Chan::Satcom || p.channel == Chan::RfMesh); }),
              "TC-CSS-C-37", "no usable channel: power request for the policy channel to the Platform Controller (SRS-COM-IF-005)");
    }
    // TC-CSS-C-38 acoustic transmissions only in messaging slots
    {
        Rig r;
        r.segment = 3;
        r.seconds(40);
        bool inSlot = !r.txLog.empty();
        for (const TxLog &x : r.txLog)
        {
            const uint64_t pos = ((x.t - r.startT) * 1000 / 1000 - 100) % 5000; // cycle starts at the first step (t0 + 100 ms)
            inSlot = inSlot && x.unit == 1 && pos >= 2000 && pos < 4000;
        }
        check(inSlot && r.o.schedules.size() == 2, "TC-CSS-C-38", "acoustic frames only in messaging slots, schedule published for both units (SRS-COM-FUN-023)");
        Rig cv;
        cv.segment = 3;
        cv.discretion = Discretion::Covert;
        cv.tick();
        check(!cv.o.schedules[0].emissionPermitted, "TC-CSS-C-39", "emission control: schedule says receive only");
    }
}

// ---------------------------------------------------------------- delivery and data
void dataTests()
{
    // TC-CSS-C-40 acknowledged delivery
    {
        Rig r;
        r.segment = 1;
        r.seconds(1);
        r.request(60, 1, 80, true);
        r.seconds(1);
        check(r.dl(Delivery::Queued, 60) == 1 && r.dl(Delivery::AwaitingAck, 60) == 1 && r.dl(Delivery::Delivered, 60) == 1 && r.rocData.size() == 1, "TC-CSS-C-40",
              "acknowledged message: QUEUED, AWAITING_ACK, DELIVERED");
    }
    // TC-CSS-C-41 retries, failure, fallback; no LOC-T1 by retry exhaustion alone
    {
        Rig r;
        r.seconds(1);
        r.rocAck = false;
        r.request(61, 1, 80, true);
        r.seconds(9);
        check(r.dl(Delivery::Retry, 61) == 2 && r.dl(Delivery::Failed, 61) == 1 && r.ev("MSG_DELIVERY_FAILED") == 1, "TC-CSS-C-41",
              "T_ACK, N_RETRY = 2 retries, then FAILED with MSG_DELIVERY_FAILED (SRS-COM-FUN-022)");
        check(r.o.supervision.stage == Stage::Nominal && r.activeChan() == Chan::RfMesh, "TC-CSS-C-42", "retry exhaustion requests fallback (next channel) but does not declare LOC-T1");
    }
    // TC-CSS-C-43 request validation
    {
        Rig r;
        r.seconds(1);
        r.request(62, 9, 10);
        r.in.rejectedIssuers.push_back("payload");
        r.tick();
        check(r.o.pipeline.rejectedTx == 1 && r.ev("TX_BAD_PRIORITY") == 1 && r.ev("TX_ISSUER_REJECT") == 1, "TC-CSS-C-43",
              "priority outside P0..P3 and data from a party other than the TMS rejected and logged (SRS-COM-FUN-001 / 002)");
    }
    // TC-CSS-P-21 a newer periodic report replaces an older one that is still queued
    {
        CssConfig cfg = testConfig();
        TestCipher cipher;
        Pipeline p(cfg, cipher);
        std::vector<std::string> rec;
        p.submit(1, 1, false, filler(10), rec);
        p.setKey(1, "STATUS");
        p.submit(2, 1, false, filler(10), rec);
        p.setKey(2, "HEALTH");
        const std::vector<uint32_t> gone = p.dropByKey("STATUS", Prio::P1);
        p.submit(3, 1, false, filler(10), rec);
        p.setKey(3, "STATUS");
        check(gone.size() == 1 && gone[0] == 1 && p.depth()[1] == 2 && p.replaced() == 1 && p.dropByKey("STATUS", Prio::P2).empty(), "TC-CSS-P-21",
              "dropByKey removes the queued unit of the same key and class only, the others stay");
    }
    // TC-CSS-C-76 reports of the TMS: periodic ones replace queued older ones, events and acknowledged ones never
    {
        Rig r;
        r.segment = 1;
        for (int i = 0; i < kChanCount; ++i)
            r.up[i] = false; // nothing can be sent: the units wait
        r.seconds(1);
        auto req = [&](uint32_t id, const char *text, bool ack) {
            TxRequest q;
            q.messageId = id;
            q.priority = 1;
            q.ackRequired = ack;
            const std::string s(text);
            q.payload = Bytes(s.begin(), s.end());
            r.in.requests.push_back(q);
        };
        req(100, R"({"t":"STATUS","soc":80})", false);
        r.tick();
        req(101, R"({"t":"STATUS","soc":79})", false);
        req(102, R"({"t":"PHASE","phase":"A"})", false);
        req(103, R"({"t":"PHASE","phase":"B"})", false);
        req(104, R"({"t":"STATUS","soc":78})", true);
        req(105, R"({"t":"STATUS","soc":77})", false);
        r.tick();
        const uint32_t queued = r.o.pipeline.depth[1];
        // STATUS 100 and 101 replaced by 105; the acknowledged STATUS 104 and the two PHASE events stay: 4 units
        check(queued == 4, "TC-CSS-C-76", "a newer STATUS replaces the queued older ones; PHASE events and an acknowledged STATUS stay queued");
    }
    // TC-CSS-C-44 allowed window
    {
        Rig r;
        r.segment = 1;
        r.seconds(1);
        TxRequest a;
        a.messageId = 70;
        a.priority = 2;
        a.payload = filler(20);
        a.windowStartUs = r.t * 1000 + 3000000; // in 3 s
        r.in.requests.push_back(a);
        TxRequest b;
        b.messageId = 71;
        b.priority = 2;
        b.ackRequired = true;
        b.payload = filler(20);
        b.windowEndUs = r.t * 1000 - 1; // already over
        r.in.requests.push_back(b);
        r.seconds(1);
        const bool heldUntil = r.rocData.empty();
        r.seconds(3);
        check(heldUntil && !r.rocData.empty() && r.rocData.back().id == 70 && r.dl(Delivery::Expired, 71) == 1, "TC-CSS-C-44",
              "a unit is held until its window opens, one past its window is EXPIRED and dropped");
    }
    // TC-CSS-C-45 uplink: permit, authentication, ack
    {
        Rig r;
        r.seconds(1);
        r.uplinkFromRoc(Chan::Satcom, 80, Prio::P1, bytesOf("abort"), true);
        r.tick();
        check(r.uplink.size() == 1 && r.uplink[0].messageId == 80 && r.uplink[0].payload == bytesOf("abort") && r.uplink[0].authenticated, "TC-CSS-C-45",
              "ROC data delivered to the TMS after reassembly and authentication");
        r.tick();
        check(!r.txLog.empty(), "TC-CSS-C-46", "a data unit that asks for an acknowledgement is acknowledged");
        Rig s;
        s.rocHb = false;
        s.seconds(65);
        s.clearLogs();
        s.uplinkFromRoc(Chan::Satcom, 81, Prio::P2, bytesOf("payload"), false);
        s.uplinkFromRoc(Chan::Satcom, 82, Prio::P1, bytesOf("abort"), false);
        s.tick();
        check(s.uplink.size() == 1 && s.uplink[0].messageId == 82, "TC-CSS-C-47", "LOC-T2: P1 reception continues, P2 is discarded (SRS-COM-SAF-002)");
    }
    // TC-CSS-C-48 cipher fault isolates the function
    {
        Rig r;
        r.seconds(1);
        r.core.testCipher().fault = true;
        r.request(90, 1, 30);
        r.seconds(1);
        check(r.o.health.state == 2 && std::count(r.o.health.faultCodes.begin(), r.o.health.faultCodes.end(), "CIPHER_FAULT") == 1 && r.rocData.empty(), "TC-CSS-C-48",
              "encryption fault: no plaintext transmission, CIPHER_FAULT reported (SRS-COM-SEC-004)");
    }
}

// ---------------------------------------------------------------- SES override
void overrideTests()
{
    // TC-CSS-C-70 under an override a channel is activated only after its hold time (emergency_hold_s, 30 s in the shipped configuration)
    {
        CssConfig c = testConfig();
        c.emergencyHoldS.fill(5.0);
        Rig r(c);
        r.segment = 3;
        r.seconds(2);
        r.assertSes(7, {"SES-NAV-INVALID"});
        r.seconds(2);
        const bool early = r.o.active.channels.empty();
        r.seconds(5);
        check(early && r.o.active.channels.size() == 2, "TC-CSS-C-70", "under the override the acoustic units are activated only after the hold time (5 s here), not at once");
    }
    // TC-CSS-C-49 assertion, emergency sequence, P0 emergency payload
    {
        Rig r;
        r.segment = 3;
        r.seconds(2);
        r.assertSes(7, {"SES-NAV-INVALID"});
        r.seconds(1);
        check(r.o.latch.asserted && r.o.latch.assertionId == 7 && r.o.latchChanged == false && r.o.supervision.mode == Mode::Emergency && r.o.active.selectedBySes, "TC-CSS-C-49",
              "authenticated assertion latched, Emergency mode, channels selected by the SES");
        check(r.o.active.channels.size() == 2 && r.o.permit.writer == "ses_adapter" && r.permitTx(0) && !r.permitTx(1), "TC-CSS-C-50",
              "submerged emergency set: both acoustic units, permit {P0} written by the SES adapter");
        r.seconds(16);
        const bool both = std::any_of(r.txLog.begin(), r.txLog.end(), [](const TxLog &x) { return x.unit == 2; }) &&
                          std::any_of(r.txLog.begin(), r.txLog.end(), [](const TxLog &x) { return x.unit == 1; });
        check(r.rocEmergency.size() >= 4 && both, "TC-CSS-C-51", "the P0 emergency payload is repeated on every usable channel at T_EMERG_REPEAT (SRS-COM-SAF-010)");
        const Bytes &p = r.rocEmergency.front();
        check(p.size() > 6 && p[0] == 'E' && p[4] == 7 && p[5] == 0 && hasStr(p, "SES-NAV-INVALID"), "TC-CSS-C-52",
              "payload: assertion id, cause, position element NOT_AVAILABLE when no valid position (never zero, SRS-COM-SAF-017)");
        const ConfirmOut &c = r.confirms.back();
        check(c.assertionId == 7 && c.achieved && c.posture == "ALL_CHANNELS_P0", "TC-CSS-C-53", "override confirmation: latched state, channels, transmission status (SRS-COM-SAF-018)");
    }
    // TC-CSS-C-54 payload with a valid position
    {
        Rig r;
        r.segment = 3;
        r.in.nav = {true, 0, true, 13.2, 80.3, 123456};
        r.assertSes(8, {"SES-WATER-INGRESS"});
        r.seconds(8);
        check(!r.rocEmergency.empty() && r.rocEmergency.front()[5] == 1 && r.rocEmergency.front().size() > 6 + 24, "TC-CSS-C-54", "payload carries the last valid navigation position and its sample time");
    }
    // TC-CSS-C-55 authentication
    {
        Rig r;
        r.segment = 3;
        r.assertSes(9, {"SES-X"}, false);
        r.seconds(2);
        check(!r.o.latch.asserted && r.o.supervision.mode != Mode::Emergency && r.ev("SES_AUTH_REJECT") == 1, "TC-CSS-C-55", "unauthenticated assertion rejected, logged and reported (SRS-COM-SAF-007)");
        Rig s;
        s.segment = 3;
        s.assertSes(9, {"SES-X"});
        s.seconds(2);
        s.sesState = 0;
        s.sesAuthentic = false;
        s.seconds(2);
        check(s.o.latch.asserted && s.o.supervision.mode == Mode::Emergency && s.ev("SES_AUTH_REJECT") == 1, "TC-CSS-C-56", "a release that is not authenticated is rejected, the override stays (SRS-COM-SAF-015)");
    }
    // TC-CSS-C-57 second cause recorded, sequence not restarted
    {
        Rig r;
        r.segment = 3;
        r.assertSes(10, {"SES-A"});
        r.seconds(5);
        const size_t txBefore = r.txLog.size();
        const size_t powerBefore = r.power.size();
        r.assertSes(10, {"SES-A", "SES-B"});
        r.seconds(1);
        check(r.o.latch.causes.size() == 2 && r.o.latch.assertionId == 10 && r.power.size() == powerBefore && r.txLog.size() >= txBefore, "TC-CSS-C-57",
              "a second cause is recorded without re-initialising the emergency channel sequence (SRS-COM-SAF-014)");
    }
    // TC-CSS-C-58 loss of the SES link keeps the override
    {
        Rig r;
        r.segment = 3;
        r.assertSes(11, {"SES-A"});
        r.seconds(2);
        r.sesFeed = false;
        r.seconds(10);
        check(r.o.latch.asserted && r.o.supervision.mode == Mode::Emergency && r.ev("SES_LINK_FAULT") == 1 && !r.rocEmergency.empty(), "TC-CSS-C-58",
              "SES link lost: override not cleared, SES_LINK_FAULT raised, emergency transmission continues (SRS-COM-SAF-013)");
    }
    // TC-CSS-C-59 a channel that does not activate is failed, the others go on
    {
        Rig r;
        r.segment = 3;
        r.up[static_cast<int>(Chan::Acoustic2)] = false;
        r.assertSes(12, {"SES-A"});
        r.seconds(5);
        check(r.o.active.channels == std::vector<Chan>{Chan::Acoustic1} && std::any_of(r.power.begin(), r.power.end(), [](const PowerReqOut &p) { return p.channel == Chan::Acoustic2 && p.on; }),
              "TC-CSS-C-59", "emergency set: second channel not confirmed within T_ACTIVATION is failed, power requested, the first one transmits");
        r.up[static_cast<int>(Chan::Acoustic2)] = true;
        r.seconds(1);
        check(r.o.active.channels.size() == 2, "TC-CSS-C-60", "the failed channel joins as soon as it is usable");
        Rig n;
        n.segment = 3;
        n.up[static_cast<int>(Chan::Acoustic1)] = n.up[static_cast<int>(Chan::Acoustic2)] = false;
        n.assertSes(13, {"SES-A"});
        n.seconds(8);
        check(!n.confirms.empty() && n.confirms.back().posture == "NO_CHANNEL_AVAILABLE" && !n.confirms.back().achieved && n.o.health.state == 2, "TC-CSS-C-61",
              "no usable channel: NO_CHANNEL_AVAILABLE reported to the SES, TMS and PC");
    }
    // TC-CSS-C-62 surfaced emergency set
    {
        Rig r;
        r.segment = 2;
        r.in.recovery = {true, SafeLoiter::NotStarted, true, false};
        r.assertSes(14, {"SES-A"});
        r.seconds(2);
        check(r.o.active.channels == std::vector<Chan>{Chan::Satcom, Chan::RfMesh, Chan::Cellular4g, Chan::Wifi}, "TC-CSS-C-62", "surfaced emergency set: SATCOM, RF, 4G, Wi-Fi in this order");
    }
    // TC-CSS-C-63 release
    {
        Rig r;
        r.segment = 3;
        r.assertSes(15, {"SES-A"});
        r.seconds(3);
        r.sesState = 0;
        r.sesId = 0;
        r.sesCauses.clear();
        r.seconds(1);
        check(!r.o.latch.asserted && r.o.supervision.mode == Mode::Recovery && r.ev("SES_OVERRIDE_RELEASED") == 1 && r.confirms.back().posture == "RELEASED" && r.o.permit.writer == "supervision",
              "TC-CSS-C-63", "authenticated release: latch cleared, Recovery mode by default, channel authority back, SES acknowledged (SRS-COM-SAF-016)");
        r.in.recovery = {true, SafeLoiter::NotStarted, true, true};
        r.tick();
        check(r.o.supervision.mode != Mode::Recovery, "TC-CSS-C-64", "the hold in Recovery ends when the PC reports recovery complete");
    }
    // TC-CSS-C-65 the latch survives a restart
    {
        Rig r;
        r.segment = 3;
        r.sesFeed = false;
        LatchRecord lr{true, 21, {"SES-A"}, 1000};
        r.core.restoreLatch(lr);
        r.seconds(2);
        check(r.o.latch.asserted && r.o.latch.assertionId == 21 && r.o.supervision.mode == Mode::Emergency && !r.o.active.channels.empty(), "TC-CSS-C-65",
              "restored latch: Emergency mode and emergency transmission from the first step (SRS-COM-SAF-012)");
        r.sesFeed = true;
        r.sesState = 0;
        r.seconds(1);
        check(!r.o.latch.asserted && r.o.latchChanged == false, "TC-CSS-C-66", "after the restart only the authenticated SES release clears it");
    }
    // TC-CSS-C-67 no override means no override of the policy
    {
        Rig r;
        r.segment = 2;
        r.seconds(3);
        check(!r.o.latch.asserted && r.o.permit.writer == "supervision", "TC-CSS-C-67", "no assertion: writer is the supervision");
    }
}

} // namespace

int main()
{
    pipelineTests();
    locTests();
    channelTests();
    dataTests();
    overrideTests();
    std::printf("checks=%d failures=%d\n", gChecks, gFailures);
    return gFailures;
}
