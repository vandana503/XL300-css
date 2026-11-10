#pragma once
// CSS data pipeline (COM-F1 data transfer, COM-F2 packetization, COM-F3 encryption): single priority queue with strict pre-emption,
// eviction P3 -> P2 -> P1 (never P0), unified packet format with CRC-16, byte-range fragmentation (re-fragments on a channel change),
// reassembly with timeout and duplicate rejection. The cipher is behind an abstraction (SRS-COM-SEC-005: algorithm is TBD).
#include "Types.hpp"

#include <deque>
#include <map>
#include <memory>

namespace css {

// Cipher abstraction. The shipped TestCipher is a placeholder with an authentication tag, NOT a security mechanism.
class Cipher
{
  public:
    virtual ~Cipher() = default;
    virtual bool encrypt(const Bytes &plain, uint32_t nonce, Bytes &out) = 0; // false = cipher fault
    virtual bool decrypt(const Bytes &in, uint32_t nonce, Bytes &plain) = 0;  // false = authentication / decryption failure
};
class TestCipher : public Cipher
{
  public:
    bool fault = false; // test hook: simulate an encryption / decryption fault
    bool encrypt(const Bytes &plain, uint32_t nonce, Bytes &out) override;
    bool decrypt(const Bytes &in, uint32_t nonce, Bytes &plain) override;
};

uint16_t crc16(const uint8_t *data, size_t n); // CRC-16/CCITT-FALSE (algorithm TBD in the ICD, SRS-COM-FUN-009)

// Unified packet (SRS-COM-FUN-007 / 011). Header is never encrypted.
struct Packet
{
    PType type = PType::Data;
    Prio priority = Prio::P1;
    uint8_t qos = 0; // bit0 ack required
    uint8_t src = 0, dst = 0;
    uint32_t packetId = 0;
    uint16_t seq = 0;      // per-source sequence number
    uint32_t messageId = 0;
    uint32_t offset = 0, total = 0; // byte range of this fragment in the data unit
    Bytes payload;                  // plain text after decode
};
constexpr size_t kHeaderBytes = 26; // magic ver type prio+qos src dst packetId seq messageId offset total len; a 2 byte CRC follows the payload
constexpr size_t kOverheadBytes = kHeaderBytes + 2;
Bytes encode(const Packet &p, const Bytes &encryptedPayload);
enum class Decode { Ok, Short, BadMagic, BadCrc };
Decode decodeHeader(const Bytes &raw, Packet &p, Bytes &encryptedPayload);

class Pipeline
{
  public:
    Pipeline(const CssConfig &cfg, Cipher &cipher) : cfg_(cfg), cipher_(cipher) {}

    // COM-F1: accept an outgoing unit. false = rejected (bad priority, SRS-COM-FUN-002) - reason in `why`.
    // `key` (optional): a queued unit with the same key and class that has not been started is dropped first (dropByKey)
    bool submit(uint32_t messageId, int priority, bool ackRequired, const Bytes &payload, std::vector<std::string> &records);
    // drop the queued units of this key and class that have not been started; returns their message ids
    std::vector<uint32_t> dropByKey(const std::string &key, Prio p);
    void setKey(uint32_t messageId, const std::string &key); // marks the queued unit with this id (after submit)
    uint32_t replaced() const { return replaced_; }
    // re-queue a unit for a retransmission
    void resubmit(uint32_t messageId, Prio p, bool ackRequired, const Bytes &payload);
    // COM-F2/F3: the next packet for `channel` honouring the transmit permit and the channel MTU. Strict priority: a queued higher class is
    // always sent first, between fragments too. Returns false when nothing may be sent. `fault` is set on a cipher fault (SEC-004).
    bool next(Chan channel, size_t mtu, const std::array<bool, kPrioCount> &txPermit, Bytes &raw, uint32_t &messageId, bool &lastFragment,
              Prio &priority, bool &cipherFault);
    // the next whole data unit for a message-oriented link protocol (MAVLink): strict priority, permit honoured
    bool nextUnit(const std::array<bool, kPrioCount> &txPermit, uint32_t &messageId, Prio &priority, bool &ackRequired, Bytes &payload);
    // control packets (heartbeat, acknowledgement) bypass the data queue; they are encoded here.
    bool control(PType type, Prio prio, uint32_t packetId, uint32_t messageId, const Bytes &payload, Chan channel, Bytes &raw, bool &cipherFault);
    // receive: decode, validate, decrypt, reassemble. Data units complete when every byte range is present.
    struct Rx
    {
        enum class Kind { None, Data, Ack, Heartbeat, HeartbeatResponse, Emergency, Discarded } kind = Kind::None;
        uint32_t messageId = 0, packetId = 0;
        Prio priority = Prio::P1;
        bool ackRequired = false;
        Bytes payload;
        std::string why;
        bool securityFault = false; // decrypt / authentication failure (SRS-COM-SEC-002)
    };
    Rx receive(Chan channel, const Bytes &raw, uint64_t nowMs);
    void expire(uint64_t nowMs); // discard incomplete reassemblies

    size_t queuedBytes() const;
    std::array<uint32_t, kPrioCount> depth() const;
    std::array<uint32_t, kPrioCount> bytes() const;
    bool hasQueued(Prio p) const { return !q_[static_cast<int>(p)].empty(); }
    uint32_t evictions() const { return evictions_; }
    uint32_t discardedRx() const { return discardedRx_; }
    uint32_t rejectedTx() const { return rejectedTx_; }
    void dropMessage(uint32_t messageId);

  private:
    struct Unit
    {
        uint32_t messageId = 0;
        Prio priority = Prio::P1;
        bool ackRequired = false;
        Bytes payload;
        size_t offset = 0;
        std::string key;
    };
    struct Assembly
    {
        uint32_t total = 0;
        uint64_t firstMs = 0;
        std::map<uint32_t, Bytes> chunks;
        Prio priority = Prio::P1;
        bool ackRequired = false;
    };
    const CssConfig &cfg_;
    Cipher &cipher_;
    std::array<std::deque<Unit>, kPrioCount> q_;
    std::map<uint32_t, Assembly> assembly_;
    std::map<uint32_t, uint64_t> completed_; // messages already delivered (late duplicate fragments are dropped)
    uint32_t nextPacketId_ = 1;
    uint16_t seq_ = 0;
    uint32_t replaced_ = 0;
    uint32_t evictions_ = 0, discardedRx_ = 0, rejectedTx_ = 0;
    bool wireless(Chan c) const { return isWireless(c) || (c == Chan::Ethernet && !cfg_.ethernetBypass); }
};

} // namespace css
