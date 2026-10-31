#include "SimChannels.hpp"

#include <fstream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace css {

namespace {
constexpr uint64_t kPowerDelayMs = 2000;
}

SimChannels::SimChannels(const CssConfig &cfg, const DriverConfig &drv)
    : cfg_(cfg), drv_(drv), peer_(cfg_, cipher_), rocPeer_(cfg.mav.authentication == "signing" ? cfg.mav.signingKeyHex : std::string(), 255, 190, cfg.mav.systemId)
{
    for (const auto &[c, s] : drv_.channels)
    {
        State &t = st_[static_cast<size_t>(c)];
        t.up = s.up;
        t.quality = s.quality;
        t.latencyMs = s.latencyMs;
        t.lossPct = s.lossPct;
    }
    for (int i = 0; i < kChanCount; ++i)
    {
        rocAnswers_[static_cast<size_t>(i)] = channelRocAnswers(drv_, static_cast<Chan>(i));
        rocAck_[static_cast<size_t>(i)] = channelRocAck(drv_, static_cast<Chan>(i));
    }
}

bool SimChannels::anySimulated() const
{
    for (int i = 0; i < kChanCount; ++i)
        if (simulated(static_cast<Chan>(i)))
            return true;
    return false;
}

void SimChannels::poll(uint64_t nowMs)
{
    settlePower(nowMs);
    if (nowMs >= nextRocHbMs_) // a ROC heartbeat each second on every simulated MAVLink channel whose ROC answers
    {
        nextRocHbMs_ = nowMs + 1000;
        for (int i = 0; i < kChanCount; ++i)
            if (cfg_.link[static_cast<size_t>(i)] == Link::Mavlink && simulated(static_cast<Chan>(i)) && rocAnswers_[static_cast<size_t>(i)] && st_[static_cast<size_t>(i)].up)
                replies_.push_back({static_cast<Chan>(i), rocPeer_.heartbeat()});
    }
    if (!anySimulated() || drv_.controlFile.empty() || (lastPollMs_ && nowMs - lastPollMs_ < 1000))
        return;
    lastPollMs_ = nowMs ? nowMs : 1;
    std::ifstream f(drv_.controlFile);
    if (!f)
        return;
    const json j = json::parse(f, nullptr, false, true);
    if (j.is_discarded() || !j.is_object())
        return; // a half-written file is ignored, the next poll reads it again
    // top-level roc_answers / roc_ack apply to every channel, a channel's own keys override them for that channel
    for (size_t i = 0; i < kChanCount; ++i)
    {
        rocAnswers_[i] = j.value("roc_answers", rocAnswers_[i]);
        rocAck_[i] = j.value("roc_ack", rocAck_[i]);
    }
    if (j.contains("channels") && j["channels"].is_object())
        for (auto it = j["channels"].begin(); it != j["channels"].end(); ++it)
        {
            Chan c;
            if (!chanFromName(it.key(), c) || !it.value().is_object())
                continue;
            rocAnswers_[static_cast<size_t>(c)] = it.value().value("roc_answers", rocAnswers_[static_cast<size_t>(c)]);
            rocAck_[static_cast<size_t>(c)] = it.value().value("roc_ack", rocAck_[static_cast<size_t>(c)]);
            State &s = st_[static_cast<size_t>(c)];
            s.up = it.value().value("up", s.up);
            s.quality = it.value().value("quality", s.quality);
            s.latencyMs = it.value().value("latency_ms", s.latencyMs);
            s.lossPct = it.value().value("loss_pct", s.lossPct);
        }
    if (j.contains("uplink") && j["uplink"].is_object())
    {
        const json &u = j["uplink"];
        const int seq = u.value("seq", 0);
        if (seq != lastUplinkSeq_)
        {
            lastUplinkSeq_ = seq;
            Chan c = Chan::Satcom;
            chanFromName(u.value("channel", std::string("SATCOM")), c);
            const std::string text = u.value("text", std::string());
            Pipeline roc(cfg_, cipher_);
            std::vector<std::string> rec;
            roc.submit(u.value("id", 1000u + static_cast<uint32_t>(seq)), u.value("priority", 1), u.value("ack", false), Bytes(text.begin(), text.end()), rec);
            Bytes raw;
            uint32_t id;
            bool last, fault = false;
            Prio pr;
            while (roc.next(c, cfg_.mtu[static_cast<size_t>(c)], {true, true, true, true}, raw, id, last, pr, fault))
                replies_.push_back({c, raw});
        }
    }
}

void SimChannels::settlePower(uint64_t nowMs)
{
    for (State &s : st_)
        if (s.powerPending && nowMs >= s.powerAtMs)
        {
            s.powered = s.powerTarget;
            s.powerPending = false;
        }
}

void SimChannels::applyPower(const PowerReqOut &p, uint64_t nowMs)
{
    State &s = st_[static_cast<size_t>(p.channel)];
    if (s.powered == p.on || (s.powerPending && s.powerTarget == p.on))
        return;
    s.powerPending = true;
    s.powerTarget = p.on;
    s.powerAtMs = nowMs + kPowerDelayMs;
}

void SimChannels::fill(Inputs &in, uint64_t nowMs) const
{
    for (int i = 0; i < kChanCount; ++i)
    {
        const Chan c = static_cast<Chan>(i);
        if (!simulated(c))
            continue;
        const State &s = st_[static_cast<size_t>(i)];
        ChannelIn &m = in.channels[static_cast<size_t>(i)];
        m.present = true;
        m.rxTick = nowMs;
        m.powered = s.powered;
        m.registered = s.up && s.powered;
        m.quality = s.up ? static_cast<float>(s.quality) : 0.0f;
        m.latencyMs = static_cast<float>(s.latencyMs);
        m.lossPct = static_cast<float>(s.lossPct);
        m.rssi = -90.0f + 40.0f * m.quality;
        m.snr = 30.0f * m.quality;
        m.throughput = static_cast<float>(cfg_.bitrate[static_cast<size_t>(i)]) * m.quality;
    }
}

void SimChannels::onTransmit(const TxOut &t, uint64_t nowMs)
{
    if (!simulated(t.channel) || !rocAnswers_[static_cast<size_t>(t.channel)] || cfg_.link[static_cast<size_t>(t.channel)] == Link::Mavlink)
        return;
    const Pipeline::Rx r = peer_.receive(t.channel, t.bytes, nowMs);
    using K = Pipeline::Rx::Kind;
    Bytes raw;
    bool fault = false;
    if (r.kind == K::Heartbeat)
    {
        if (peer_.control(PType::HeartbeatResponse, Prio::P0, 0, r.packetId, {}, t.channel, raw, fault))
            replies_.push_back({t.channel, raw});
    }
    else if (r.kind == K::Data && r.ackRequired && rocAck_[static_cast<size_t>(t.channel)])
    {
        if (peer_.control(PType::Ack, Prio::P0, 0, r.messageId, {}, t.channel, raw, fault))
            replies_.push_back({t.channel, raw});
    }
}

std::vector<RxPacket> SimChannels::takeReplies()
{
    std::vector<RxPacket> r;
    r.swap(replies_);
    return r;
}

} // namespace css
