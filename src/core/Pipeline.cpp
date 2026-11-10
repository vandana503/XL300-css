#include "Pipeline.hpp"

#include <algorithm>

namespace css {

namespace {

constexpr uint8_t kMagic = 0xC5, kVersion = 1;
constexpr size_t kTagBytes = 4;

void put16(Bytes &b, uint16_t v) { b.push_back(static_cast<uint8_t>(v >> 8)); b.push_back(static_cast<uint8_t>(v)); }
void put32(Bytes &b, uint32_t v) { put16(b, static_cast<uint16_t>(v >> 16)); put16(b, static_cast<uint16_t>(v)); }
uint16_t get16(const uint8_t *p) { return static_cast<uint16_t>((p[0] << 8) | p[1]); }
uint32_t get32(const uint8_t *p) { return (static_cast<uint32_t>(get16(p)) << 16) | get16(p + 2); }

uint32_t keystream(uint32_t &s)
{
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
}

uint32_t tagOf(const Bytes &plain, uint32_t nonce)
{
    uint32_t h = 2166136261u ^ (nonce * 16777619u);
    for (uint8_t c : plain)
        h = (h ^ c) * 16777619u;
    return h;
}

} // namespace

bool TestCipher::encrypt(const Bytes &plain, uint32_t nonce, Bytes &out)
{
    if (fault)
        return false;
    uint32_t s = nonce * 2654435761u + 0x9E3779B9u;
    out.clear();
    for (uint8_t c : plain)
        out.push_back(static_cast<uint8_t>(c ^ (keystream(s) & 0xFF)));
    put32(out, tagOf(plain, nonce));
    return true;
}

bool TestCipher::decrypt(const Bytes &in, uint32_t nonce, Bytes &plain)
{
    if (fault || in.size() < kTagBytes)
        return false;
    uint32_t s = nonce * 2654435761u + 0x9E3779B9u;
    plain.clear();
    for (size_t i = 0; i + kTagBytes < in.size(); ++i)
        plain.push_back(static_cast<uint8_t>(in[i] ^ (keystream(s) & 0xFF)));
    return get32(in.data() + in.size() - kTagBytes) == tagOf(plain, nonce);
}

uint16_t crc16(const uint8_t *data, size_t n)
{
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < n; ++i)
    {
        crc ^= static_cast<uint16_t>(data[i] << 8);
        for (int b = 0; b < 8; ++b)
            crc = (crc & 0x8000) ? static_cast<uint16_t>((crc << 1) ^ 0x1021) : static_cast<uint16_t>(crc << 1);
    }
    return crc;
}

Bytes encode(const Packet &p, const Bytes &encryptedPayload)
{
    Bytes b;
    b.reserve(kOverheadBytes + encryptedPayload.size());
    b.push_back(kMagic);
    b.push_back(kVersion);
    b.push_back(static_cast<uint8_t>(p.type));
    b.push_back(static_cast<uint8_t>((static_cast<uint8_t>(p.priority) & 0x03) | (p.qos << 2)));
    b.push_back(p.src);
    b.push_back(p.dst);
    put32(b, p.packetId);
    put16(b, p.seq);
    put32(b, p.messageId);
    put32(b, p.offset);
    put32(b, p.total);
    put16(b, static_cast<uint16_t>(encryptedPayload.size()));
    b.insert(b.end(), encryptedPayload.begin(), encryptedPayload.end());
    put16(b, crc16(b.data(), b.size()));
    return b;
}

Decode decodeHeader(const Bytes &raw, Packet &p, Bytes &encryptedPayload)
{
    if (raw.size() < kOverheadBytes)
        return Decode::Short;
    if (raw[0] != kMagic || raw[1] != kVersion)
        return Decode::BadMagic;
    const size_t len = get16(raw.data() + kHeaderBytes - 2);
    if (raw.size() != kOverheadBytes + len)
        return Decode::Short;
    if (crc16(raw.data(), raw.size() - 2) != get16(raw.data() + raw.size() - 2))
        return Decode::BadCrc;
    p.type = static_cast<PType>(raw[2]);
    p.priority = static_cast<Prio>(raw[3] & 0x03);
    p.qos = static_cast<uint8_t>(raw[3] >> 2);
    p.src = raw[4];
    p.dst = raw[5];
    p.packetId = get32(raw.data() + 6);
    p.seq = get16(raw.data() + 10);
    p.messageId = get32(raw.data() + 12);
    p.offset = get32(raw.data() + 16);
    p.total = get32(raw.data() + 20);
    encryptedPayload.assign(raw.begin() + kHeaderBytes, raw.begin() + kHeaderBytes + len);
    return Decode::Ok;
}

// ---------------------------------------------------------------- transmit
size_t Pipeline::queuedBytes() const
{
    size_t n = 0;
    for (const auto &q : q_)
        for (const Unit &u : q)
            n += u.payload.size() - u.offset;
    return n;
}

std::array<uint32_t, kPrioCount> Pipeline::depth() const
{
    std::array<uint32_t, kPrioCount> d{};
    for (int i = 0; i < kPrioCount; ++i)
        d[i] = static_cast<uint32_t>(q_[i].size());
    return d;
}

std::array<uint32_t, kPrioCount> Pipeline::bytes() const
{
    std::array<uint32_t, kPrioCount> d{};
    for (int i = 0; i < kPrioCount; ++i)
        for (const Unit &u : q_[i])
            d[i] += static_cast<uint32_t>(u.payload.size() - u.offset);
    return d;
}

bool Pipeline::submit(uint32_t messageId, int priority, bool ackRequired, const Bytes &payload, std::vector<std::string> &records)
{
    if (priority < 0 || priority > 3)
    {
        ++rejectedTx_;
        records.push_back("TX rejected: message " + std::to_string(messageId) + " priority class " + std::to_string(priority) +
                          " is not P0..P3 (SRS-COM-FUN-002)");
        return false;
    }
    const Prio prio = static_cast<Prio>(priority);
    // evict strictly lower classes than the arriving unit, lowest class first, oldest first (SRS-COM-SAF-001)
    while (queuedBytes() + payload.size() > cfg_.queueCapacityBytes)
    {
        int victim = -1;
        for (int c = kPrioCount - 1; c > priority; --c)
            if (!q_[c].empty())
            {
                victim = c;
                break;
            }
        if (victim < 0)
            break;
        const Unit &u = q_[victim].front();
        ++evictions_;
        records.push_back("EVICT: message " + std::to_string(u.messageId) + " class P" + std::to_string(victim) + " (" +
                          std::to_string(u.payload.size()) + " bytes) evicted for a P" + std::to_string(priority) + " unit");
        q_[victim].pop_front();
    }
    if (queuedBytes() + payload.size() > cfg_.queueCapacityBytes && prio != Prio::P0)
    {
        ++evictions_;
        ++rejectedTx_;
        records.push_back("EVICT: message " + std::to_string(messageId) + " class P" + std::to_string(priority) +
                          " not admitted, queue full of equal or higher classes");
        return false;
    }
    // P0 is never discarded: admitted above the capacity if need be
    q_[priority].push_back({messageId, prio, ackRequired, payload, 0, std::string()});
    return true;
}

std::vector<uint32_t> Pipeline::dropByKey(const std::string &key, Prio p)
{
    std::vector<uint32_t> dropped;
    auto &q = q_[static_cast<int>(p)];
    for (auto it = q.begin(); it != q.end();)
    {
        if (!key.empty() && it->key == key && it->offset == 0)
        {
            dropped.push_back(it->messageId);
            it = q.erase(it);
            ++replaced_;
        }
        else
            ++it;
    }
    return dropped;
}

void Pipeline::setKey(uint32_t messageId, const std::string &key)
{
    for (auto &q : q_)
        for (Unit &u : q)
            if (u.messageId == messageId)
                u.key = key;
}

void Pipeline::resubmit(uint32_t messageId, Prio p, bool ackRequired, const Bytes &payload)
{
    q_[static_cast<int>(p)].push_front({messageId, p, ackRequired, payload, 0, std::string()}); // a retry goes first in its class
}

void Pipeline::dropMessage(uint32_t messageId)
{
    for (auto &q : q_)
        q.erase(std::remove_if(q.begin(), q.end(), [&](const Unit &u) { return u.messageId == messageId; }), q.end());
}

bool Pipeline::nextUnit(const std::array<bool, kPrioCount> &txPermit, uint32_t &messageId, Prio &priority, bool &ackRequired, Bytes &payload)
{
    for (int k = 0; k < kPrioCount; ++k)
    {
        if (q_[k].empty() || !txPermit[k])
            continue;
        Unit &u = q_[k].front();
        messageId = u.messageId;
        priority = u.priority;
        ackRequired = u.ackRequired;
        payload.assign(u.payload.begin() + static_cast<long>(u.offset), u.payload.end());
        q_[k].pop_front();
        return true;
    }
    return false;
}

bool Pipeline::control(PType type, Prio prio, uint32_t packetId, uint32_t messageId, const Bytes &payload, Chan channel, Bytes &raw,
                       bool &cipherFault)
{
    Packet p;
    p.type = type;
    p.priority = prio;
    p.src = cfg_.nodeId;
    p.dst = cfg_.rocId;
    p.packetId = packetId ? packetId : nextPacketId_++;
    p.seq = seq_++;
    p.messageId = messageId;
    p.total = static_cast<uint32_t>(payload.size());
    Bytes enc = payload;
    if (wireless(channel))
        if (!cipher_.encrypt(payload, p.packetId, enc))
        {
            cipherFault = true; // never fall back to plaintext on a wireless channel (SRS-COM-SEC-004)
            return false;
        }
    raw = encode(p, enc);
    return true;
}

bool Pipeline::next(Chan channel, size_t mtu, const std::array<bool, kPrioCount> &txPermit, Bytes &raw, uint32_t &messageId, bool &lastFragment,
                    Prio &priority, bool &cipherFault)
{
    const size_t tag = wireless(channel) ? kTagBytes : 0;
    if (mtu <= kOverheadBytes + tag)
        return false;
    const size_t room = mtu - kOverheadBytes - tag;
    for (int c = 0; c < kPrioCount; ++c)
    {
        if (q_[c].empty() || !txPermit[c])
            continue;
        Unit &u = q_[c].front();
        const size_t chunk = std::min(room, u.payload.size() - u.offset);
        Packet p;
        p.type = PType::Data;
        p.priority = u.priority;
        p.qos = u.ackRequired ? 1 : 0;
        p.src = cfg_.nodeId;
        p.dst = cfg_.rocId;
        p.packetId = nextPacketId_++;
        p.seq = seq_++;
        p.messageId = u.messageId;
        p.offset = static_cast<uint32_t>(u.offset);
        p.total = static_cast<uint32_t>(u.payload.size());
        const Bytes plain(u.payload.begin() + static_cast<long>(u.offset), u.payload.begin() + static_cast<long>(u.offset + chunk));
        Bytes enc = plain;
        if (tag && !cipher_.encrypt(plain, p.packetId, enc))
        {
            cipherFault = true;
            return false;
        }
        raw = encode(p, enc);
        messageId = u.messageId;
        priority = u.priority;
        u.offset += chunk;
        lastFragment = u.offset >= u.payload.size();
        if (lastFragment)
            q_[c].pop_front();
        return true;
    }
    return false;
}

// ---------------------------------------------------------------- receive
Pipeline::Rx Pipeline::receive(Chan channel, const Bytes &raw, uint64_t nowMs)
{
    Rx r;
    Packet p;
    Bytes enc;
    const Decode d = decodeHeader(raw, p, enc);
    if (d != Decode::Ok)
    {
        ++discardedRx_;
        r.kind = Rx::Kind::Discarded;
        r.why = d == Decode::BadCrc ? "CRC failure (SRS-COM-FUN-009)" : "malformed packet";
        return r;
    }
    Bytes plain = enc;
    if (wireless(channel))
        if (!cipher_.decrypt(enc, p.packetId, plain))
        {
            ++discardedRx_;
            r.kind = Rx::Kind::Discarded;
            r.securityFault = true;
            r.why = "decryption / authentication failure (SRS-COM-SEC-002)";
            return r;
        }
    r.messageId = p.messageId;
    r.packetId = p.packetId;
    r.priority = p.priority;
    r.ackRequired = (p.qos & 1) != 0;
    switch (p.type)
    {
    case PType::Ack: r.kind = Rx::Kind::Ack; return r;
    case PType::Heartbeat: r.kind = Rx::Kind::Heartbeat; return r;
    case PType::HeartbeatResponse: r.kind = Rx::Kind::HeartbeatResponse; return r;
    case PType::Emergency: r.kind = Rx::Kind::Emergency; r.payload = plain; return r;
    case PType::Data: break;
    default: ++discardedRx_; r.kind = Rx::Kind::Discarded; r.why = "unknown packet type"; return r;
    }
    if (completed_.count(p.messageId))
    {
        ++discardedRx_;
        r.kind = Rx::Kind::Discarded;
        r.why = "duplicate fragment of a completed message (SRS-COM-FUN-010)";
        return r;
    }
    if (p.offset + plain.size() > p.total)
    {
        ++discardedRx_;
        r.kind = Rx::Kind::Discarded;
        r.why = "fragment outside the data unit";
        return r;
    }
    Assembly &a = assembly_[p.messageId];
    if (a.chunks.empty())
    {
        a.total = p.total;
        a.firstMs = nowMs;
        a.priority = p.priority;
        a.ackRequired = r.ackRequired;
    }
    if (a.chunks.count(p.offset))
    {
        ++discardedRx_;
        r.kind = Rx::Kind::Discarded;
        r.why = "duplicate fragment (SRS-COM-FUN-010)";
        return r;
    }
    a.chunks[p.offset] = plain;
    size_t have = 0;
    for (const auto &[off, c] : a.chunks)
        have += c.size();
    if (have < a.total)
    {
        r.kind = Rx::Kind::None; // waiting for more fragments
        return r;
    }
    Bytes whole;
    uint32_t expect = 0;
    bool contiguous = true;
    for (const auto &[off, c] : a.chunks)
    {
        if (off != expect)
        {
            contiguous = false;
            break;
        }
        whole.insert(whole.end(), c.begin(), c.end());
        expect += static_cast<uint32_t>(c.size());
    }
    if (!contiguous)
    {
        r.kind = Rx::Kind::None;
        return r;
    }
    r.kind = Rx::Kind::Data;
    r.payload = std::move(whole);
    r.priority = a.priority;
    r.ackRequired = a.ackRequired;
    assembly_.erase(p.messageId);
    completed_[p.messageId] = nowMs;
    return r;
}

void Pipeline::expire(uint64_t nowMs)
{
    const uint64_t limit = static_cast<uint64_t>(cfg_.reassemblyTimeoutMs);
    for (auto it = assembly_.begin(); it != assembly_.end();)
    {
        if (nowMs >= it->second.firstMs && nowMs - it->second.firstMs > limit)
        {
            ++discardedRx_;
            it = assembly_.erase(it);
        }
        else
            ++it;
    }
    for (auto it = completed_.begin(); it != completed_.end();)
        it = (nowMs >= it->second && nowMs - it->second > limit) ? completed_.erase(it) : std::next(it);
}

} // namespace css
