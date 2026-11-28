#pragma once
// CssCore - decision logic of the Communication Subsystem (UMS-SAD-003 R00 V10; SRS-COM-*). No DDS, no clock, no threads:
// one step() per control cycle takes the inputs and returns what to publish and transmit.
//   COM-F1/F2/F3  Pipeline            queue, packetization, encryption (Pipeline.hpp)
//   COM-F4        channel manager     availability, policy, make-before-break switching, power requests, acoustic schedule
//   COM-F5        LoC supervisor      clock, LOC-T1 / T2 / T3, recovery, LOC_T3_TRIGGER
//   SES adapter   override latch      emergency channel sequence, P0 emergency transmission, release
#include "MavlinkGateway.hpp"
#include "Pipeline.hpp"
#include "TbssRoc.hpp"
#include "Types.hpp"

#include <optional>
#include <set>

namespace css {

class CssCore
{
  public:
    explicit CssCore(CssConfig cfg, Cipher *cipher = nullptr);
    CssCore(const CssCore &) = delete;
    CssCore &operator=(const CssCore &) = delete;

    Outputs step(const Inputs &in);
    void restoreLatch(const LatchRecord &r); // after a restart (SRS-COM-SAF-012)
    const CssConfig &config() const { return cfg_; }
    TestCipher &testCipher() { return ownCipher_; }

  private:
    // ---- supervisor
    struct Track
    {
        Prio priority = Prio::P1;
        bool ack = false;
        Bytes payload;
        Delivery state = Delivery::Queued;
        Chan channel = Chan::Satcom;
        uint8_t retry = 0;
        uint64_t sentMs = 0, windowStartUs = 0, windowEndUs = 0;
        bool held = false; // before its allowed window
    };
    enum class Seq { Idle, Activating, Done };
    struct EmergencyChannel
    {
        bool active = false, failed = false;
        uint64_t nextTxMs = 0;
        bool known = false, stateUsable = false; // usability observed in the last cycle, and since when it has held
        uint64_t stateSinceMs = 0;
    };

    CssConfig cfg_;
    TestCipher ownCipher_;
    Cipher &cipher_;
    Pipeline pipe_;
    uint64_t replacedReports_ = 0;
    std::unique_ptr<MavlinkGateway> gw_; // the ROC link protocol of the Mavlink channels
    bool isMav(Chan c) const { return gw_ && cfg_.link[static_cast<size_t>(c)] == Link::Mavlink; }
    TbssRoc tbss_{cfg_};                  // ROC TBSS commands to the PCS and the TBSS telemetry (CR-DDS-42)
    uint32_t nextLocalId_ = 0xC0000001u;  // units of css itself (PCS answers, TBSS telemetry) in the transmit queue
    std::map<std::string, uint64_t> unmappedCount_; // per unit type without a MAVLink message, for the log

    bool started_ = false;
    uint64_t startMs_ = 0, lastMs_ = 0, cycleStartUs_ = 0;

    // supervision
    double clockMs_ = 0;
    bool prevRun_ = true;
    Stage stage_ = Stage::Nominal, highest_ = Stage::Nominal;
    Cause cause_ = Cause::None;
    uint64_t stageEnterMs_ = 0, outageStartMs_ = 0;
    int streak_ = 0;
    uint64_t streakStartMs_ = 0;
    bool timingValid_ = true;
    std::string scheduleVersion_;
    Mode mode_ = Mode::Submerged;
    bool holdRecovery_ = false;
    uint64_t popupEndMs_ = 0;
    bool popupOpen_ = false;
    // heartbeat
    uint64_t nextHbMs_ = 0, hbSentMs_ = 0;
    uint32_t hbPacketId_ = 0;
    bool hbPending_ = false;
    uint32_t nextHbId_ = 0x80000001u;
    // deliveries
    std::map<uint32_t, Track> tracks_;
    // channel manager
    std::array<Avail, kChanCount> avail_{};
    std::array<uint64_t, kChanCount> failedUntilMs_{}, lastPowerReqMs_{};
    int active_ = -1;
    uint64_t degradedSinceMs_ = 0, allDownSinceMs_ = 0;
    bool allDown_ = false;
    bool cipherFault_ = false;
    // override
    LatchRecord latch_;
    bool latched_ = false;
    uint64_t assertMs_ = 0, lastSesRxMs_ = 0;
    uint64_t seenSesRx_ = 0;
    Seq seq_ = Seq::Idle;
    size_t seqIndex_ = 0;
    uint64_t seqSinceMs_ = 0, seqRetryMs_ = 0;
    int attempts_ = 0;
    std::array<EmergencyChannel, kChanCount> em_{};
    bool sesLinkFault_ = false, sesUnresponsive_ = false;
    uint64_t lastConfirmMs_ = 0;
    std::string lastPosture_;
    uint64_t responseMs_ = 0;
    // last valid position (SRS-COM-SAF-017)
    NavIn lastNav_;
    // LOC_T3_TRIGGER
    bool t3Active_ = false, t3Acked_ = false;
    uint32_t triggerId_ = 0;
    uint64_t t3EnteredMs_ = 0, lastTriggerMs_ = 0, lastUnresponsiveMs_ = 0;

    // ---- helpers
    static uint64_t ms(double s) { return static_cast<uint64_t>(s * 1000.0); }
    bool surfaced_ = false;
    std::set<std::string> raised_; // degraded conditions currently raised
    std::vector<Chan> emList_;     // emergency set in use
    bool latchedStarted_ = false;
    uint32_t rejectedIssuers_ = 0;
    uint64_t lastRejectMs_ = 0, nextMavHbMs_ = 0, mavSinceMs_ = 0, mavFailMs_ = 0, nextMavEmergMs_ = 0;
    int prevActive_ = -1;
    PermitOut lastPermit_;
    ActiveOut lastActive_;
    bool lastPermitValid_ = false, lastEmissionPermitted_ = true, firstSchedule_ = true;
    bool fallbackExhausted_ = false, stageChangedThisStep_ = false, reestablishedFlag_ = false;

    void assessChannels(const Inputs &in, Outputs &o);
    bool expectedEffective(const Inputs &in, bool &fault) const;
    void processSes(const Inputs &in, Outputs &o);
    void applySchedule(const Inputs &in, Outputs &o);
    void handlePostures(const Inputs &in, Outputs &o);
    Mode computeMode(const Inputs &in) const;
    std::vector<Chan> effectivePolicy(Mode m) const;
    bool physicallyInhibited(Chan c) const;
    void receive(const Inputs &in, Outputs &o, int &exchanges);
    void updateSupervision(const Inputs &in, Outputs &o, uint64_t dt, bool run, int exchanges, bool failed);
    void computePermit(Outputs &o);
    void manageChannels(const Inputs &in, Outputs &o, bool run);
    void emergencySequence(const Inputs &in, Outputs &o);
    void requestPower(Chan c, bool on, const char *reason, uint64_t nowMs, Outputs &o, uint64_t minGapMs = 5000);
    void ingestRequests(const Inputs &in, Outputs &o);
    void submitRequest(const TxRequest &r, const Inputs &in, Outputs &o);
    bool routeTbss(uint32_t messageId, bool mavlink, Chan c, bool authenticated, const Bytes &payload, const Inputs &in, Outputs &o);
    void deliveryTimers(const Inputs &in, Outputs &o, bool &failed);
    void heartbeat(const Inputs &in, Outputs &o, bool run);
    void transmit(const Inputs &in, Outputs &o);
    void trigger(const Inputs &in, Outputs &o);
    void acousticSchedule(const Inputs &in, Outputs &o);
    int slotAt(uint64_t nowUs) const; // index into the slot list, -1 none
    bool mayTransmit(Chan c, const Inputs &in) const;
    void sendRaw(Chan c, const Bytes &raw, Outputs &o);
    Bytes emergencyPayload() const;
    void finish(const Inputs &in, Outputs &o, bool ctxFault);
    void event(Outputs &o, int sev, const char *cat, const std::string &code, const std::string &text, bool active = true);
    bool mscs(const Inputs &in) const;
};

} // namespace css
