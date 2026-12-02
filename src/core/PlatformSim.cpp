
#include "PlatformSim.hpp"

#include <nlohmann/json.hpp>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

using json = nlohmann::json;

namespace css {

namespace {

bool isComment(const std::string &key) { return !key.empty() && key[0] == '_'; } // "_comment" keys describe the file and are ignored

double clampd(double v, double lo, double hi) { return v < lo ? lo : v > hi ? hi : v; }

uint8_t litres(double v, double cap) { return static_cast<uint8_t>(std::lround(clampd(v, 0.0, cap))); }

// text of a JSON object of the file as JSON text (empty = none): the report fields it replaces
std::string objectText(const json &j, const char *key)
{
    if (!j.contains(key))
        return std::string();
    if (!j[key].is_object())
        throw std::runtime_error(std::string("platform_sim.") + key + " must be a JSON object");
    return j[key].dump();
}

json defaultsMerged(json base, const std::string &overrideText)
{
    if (overrideText.empty())
        return base;
    const json o = json::parse(overrideText, nullptr, false);
    if (o.is_object())
        for (auto it = o.begin(); it != o.end(); ++it)
            if (!isComment(it.key()))
                base[it.key()] = it.value();
    return base;
}

} // namespace

PlatformSimConfig PlatformSimConfig::fromJson(const json &j)
{
    PlatformSimConfig c;
    if (!j.is_object())
        throw std::runtime_error("platform_sim must be a JSON object");
    c.enabled = j.value("enabled", c.enabled);
    c.segment = j.value("segment", c.segment);
    if (c.segment < 0 || c.segment > 13)
        throw std::runtime_error("platform_sim.segment must be 0 .. 13 (OM_1 .. OM_13)");
    c.commExpected = j.value("comm_expected", c.commExpected);
    c.discretion = j.value("discretion", c.discretion);
    if (c.discretion != "OPEN" && c.discretion != "REDUCED" && c.discretion != "COVERT")
        throw std::runtime_error("platform_sim.discretion must be OPEN, REDUCED or COVERT");
    if (j.contains("position"))
    {
        c.lat = j["position"].value("lat", c.lat);
        c.lon = j["position"].value("lon", c.lon);
        c.navValid = j["position"].value("valid", c.navValid);
    }
    c.controlMode = j.value("control_mode", c.controlMode);
    if (c.controlMode != "STANDBY" && c.controlMode != "MANUAL" && c.controlMode != "AUTONOMOUS")
        throw std::runtime_error("platform_sim.control_mode must be STANDBY, MANUAL or AUTONOMOUS");
    if (j.contains("feeds"))
    {
        const json &f = j["feeds"];
        c.feedMission = f.value("mission", c.feedMission);
        c.feedRecovery = f.value("recovery", c.feedRecovery);
        c.feedSes = f.value("ses", c.feedSes);
        c.feedNav = f.value("nav", c.feedNav);
        c.feedStatus = f.value("status", c.feedStatus);
        c.feedHealth = f.value("health", c.feedHealth);
        c.feedTbss = f.value("tbss", c.feedTbss);
        c.feedHSS = f.value("hss", c.feedHSS);
    }
    c.reportPeriodMs = j.value("report_period_ms", c.reportPeriodMs);
    if (c.reportPeriodMs < 100 || c.reportPeriodMs > 60000)
        throw std::runtime_error("platform_sim.report_period_ms must be 100 .. 60000");
    if (j.contains("tms"))
    {
        c.tmsAnswers = j["tms"].value("answers", c.tmsAnswers);
        if (j["tms"].contains("refuse"))
            for (const json &r : j["tms"]["refuse"])
                c.refuse.push_back(r.get<std::string>());
    }
    c.sesAuto = j.value("ses_auto", c.sesAuto);
    c.sesDelayS = j.value("ses_delay_s", c.sesDelayS);
    c.pcsAuto = j.value("pcs_auto", c.pcsAuto);
    c.loiterS = j.value("loiter_s", c.loiterS);
    c.statusJson = objectText(j, "status");
    c.healthJson = objectText(j, "health");
    c.propulsionJson = objectText(j, "propulsion");
    if (j.contains("hss")) {
        if (!j["hss"].is_object()) throw std::runtime_error("platform_sim.hss must be a JSON object");
        const auto &h = j["hss"];
       c.finAngleJson = objectText(h, "fin_angle");
        c.hydraulicJson = objectText(h, "hydraulic_status");
        c.supplyPressureJson = objectText(h, "supply_pressure");
        c.returnPressureJson = objectText(h, "return_pressure");
    }
    if (j.contains("tbss"))
    {
        const json &t = j["tbss"];
        c.mbtFlowLps = t.value("mbt_flow_lps", c.mbtFlowLps);
        c.vbtFlowLps = t.value("vbt_flow_lps", c.vbtFlowLps);
        c.initialMbtL = t.value("initial_mbt_l", c.initialMbtL);
        if (t.contains("initial_vbt_l"))
        {
            if (!t["initial_vbt_l"].is_array() || t["initial_vbt_l"].size() != 2)
                throw std::runtime_error("platform_sim.tbss.initial_vbt_l must be [forward, aft] in litres");
            c.initialVbtL = {{t["initial_vbt_l"][0].get<double>(), t["initial_vbt_l"][1].get<double>()}};
        }
        c.hpaAvailable = t.value("hpa_available", c.hpaAvailable);
        c.pumpAvailable = t.value("pump_available", c.pumpAvailable);
        c.tankSensingOk = t.value("tank_sensing_ok", c.tankSensingOk);
        c.valveFeedbackOk = t.value("valve_feedback_ok", c.valveFeedbackOk);
        c.tbssMovingPeriodMs = t.value("moving_period_ms", c.tbssMovingPeriodMs);
        if (c.mbtFlowLps <= 0 || c.vbtFlowLps <= 0 || c.initialMbtL < 0 || c.initialMbtL > kMbtCapacityL || c.tbssMovingPeriodMs < 50 || c.tbssMovingPeriodMs > 5000)
            throw std::runtime_error("platform_sim.tbss: flows > 0, initial_mbt_l 0 .. 134, moving_period_ms 50 .. 5000");
        for (double v : c.initialVbtL)
            if (v < 0 || v > kVbtCapacityL)
                throw std::runtime_error("platform_sim.tbss.initial_vbt_l must be 0 .. 124 litres");
    }
    return c;
}
PlatformSim::PlatformSim(PlatformSimConfig cfg)
    : cfg_(std::move(cfg)), controlMode_(cfg_.controlMode)
{
    tbss_.mbtL.fill(cfg_.initialMbtL);
    tbss_.vbtL = cfg_.initialVbtL;
    updateSeaLevel();
}


void PlatformSim::updateSeaLevel()
{
    double sum = 0;
    for (double v : tbss_.mbtL)
        sum += v;
    const double f = sum / (8.0 * kMbtCapacityL);
    tbss_.draftM = 1.33 + 0.27 * f; // 1.33 m empty, 1.60 m with every MBT full (the ROC board shows draft + freeboard = 1.60 m)
    tbss_.freeboardM = 0.27 * (1.0 - f);
}

std::string PlatformSim::tbssReport() const
{
    json r = {{"t", "TBSS"}, {"draft", tbss_.draftM}, {"freeboard", tbss_.freeboardM}};
    json vent = json::array(), cap = json::array(), vbt = json::array();
    for (bool v : tbss_.vent)
        vent.push_back(v ? 1 : 0);
    for (double l : tbss_.mbtL)
        cap.push_back(litres(l, kMbtCapacityL));
    for (double l : tbss_.vbtL)
        vbt.push_back(litres(l, kVbtCapacityL));
    const int open = tbss_.vbt != TbssState::Vbt::Idle ? 1 : 0; // the VBT valves are open while the pump moves water
    r["mbt_vent"] = vent;
    r["vbt_valve"] = json::array({open, open, 0, 0});
    r["mbt_cap"] = cap;
    r["vbt_cap"] = vbt;
    r["system"] = json::array({cfg_.tankSensingOk ? 1 : 0, cfg_.valveFeedbackOk ? 1 : 0, cfg_.pumpAvailable ? 1 : 0, cfg_.hpaAvailable ? 1 : 0});
    return r.dump();
}

void PlatformSim::advanceTbss(double dtS)
{
    bool changed = false, moving = false;
    const double mbtStep = cfg_.mbtFlowLps * dtS;
    for (size_t p = 0; p < 4; ++p)
    {
        bool any = false;
        for (size_t k = 2 * p; k < 2 * p + 2; ++k)
        {
            double &l = tbss_.mbtL[k];
            if (tbss_.hpa[p] && l > 0.0)
            {
                l = std::max(0.0, l - mbtStep); // HPA blow: the pair is emptied
                any = changed = true;
            }
            else if (tbss_.vent[p] && !tbss_.hpa[p] && l < kMbtCapacityL)
            {
                l = std::min(kMbtCapacityL, l + mbtStep); // vent open: the pair floods
                any = changed = true;
            }
        }
        if (tbss_.hpa[p] && !any)
        {
            tbss_.hpa[p] = false; // the pair is empty: the blow is complete
            changed = true;
        }
        moving = moving || any;
    }
    if (tbss_.vbt != TbssState::Vbt::Idle)
    {
        const double step = cfg_.vbtFlowLps * dtS;
        double &fwd = tbss_.vbtL[0], &aft = tbss_.vbtL[1];
        double moved = 0;
        switch (tbss_.vbt)
        {
        case TbssState::Vbt::PumpIn:
        {
            const double a = std::min(step, kVbtCapacityL - fwd), b = std::min(step, kVbtCapacityL - aft);
            fwd += a;
            aft += b;
            moved = std::max(a, b);
            break;
        }
        case TbssState::Vbt::PumpOut:
        {
            const double a = std::min(step, fwd), b = std::min(step, aft);
            fwd -= a;
            aft -= b;
            moved = std::max(a, b);
            break;
        }
        case TbssState::Vbt::BowUp: // water goes aft: the bow rises
            moved = std::max(0.0, std::min({step, fwd, kVbtCapacityL - aft}));
            fwd -= moved;
            aft += moved;
            break;
        case TbssState::Vbt::BowDown: // water goes forward: the bow sinks
            moved = std::max(0.0, std::min({step, aft, kVbtCapacityL - fwd}));
            aft -= moved;
            fwd += moved;
            break;
        case TbssState::Vbt::Idle: break;
        }
        if (moved > 0.0)
        {
            changed = moving = true;
        }
        else if (dtS > 0.0)
        {
            tbss_.vbt = TbssState::Vbt::Idle; // limit reached: the pump stops
            changed = true;
        }
    }
    if (changed)
    {
        tbssDirty_ = true;
        updateSeaLevel();
    }
    if (moving_ && !moving)
        tbssDirty_ = true; // the last report of a move is sent at once
    moving_ = moving;
}

std::string PlatformSim::applyTbss(const json &cmd, std::string &detail)
{
    const int p1 = cmd.value("param1", -1), p2 = cmd.value("param2", -1), p3 = cmd.value("param3", -1);
    const std::string system = cmd.value("system", std::string());
    auto refuse = [&](const std::string &why) {
        detail = why;
        return std::string("REFUSED");
    };
    const auto allPairs = [&](auto fn) {
        for (size_t p = 0; p < 4; ++p)
            fn(p);
    };
    const auto ballast = [&](size_t p) { tbss_.vent[p] = true; tbss_.hpa[p] = false; };
    const auto blow = [&](size_t p) { tbss_.vent[p] = false; tbss_.hpa[p] = true; };
    const auto stopBlow = [&](size_t p) { tbss_.hpa[p] = false; };
    const auto closeVent = [&](size_t p) { tbss_.vent[p] = false; };
    if (system == "MBT")
    {
        const bool hpa = (p1 == 0 && p2 == 2) || (p1 == 5 && p3 == 2);
        if (hpa && !cfg_.hpaAvailable)
            return refuse("HPA supply not available");
        if (p1 == 0) // sequence 1: every pair
        {
            if (p2 == 0)
                allPairs(ballast);
            else if (p2 == 2)
                allPairs(blow);
            else if (p2 == 3)
                allPairs(stopBlow);
            else
                return refuse("MBT sequence action not supported");
            detail = std::string("MBT sequence 1 ") + (p2 == 0 ? "ballast" : p2 == 2 ? "HPA blow" : "stop HPA blow");
        }
        else if (p1 == 5) // one pair
        {
            if (p2 < 0 || p2 > 3)
                return refuse("MBT pair must be 0 .. 3");
            const size_t p = static_cast<size_t>(p2);
            if (p3 == 0)
                ballast(p);
            else if (p3 == 1)
                closeVent(p);
            else if (p3 == 2)
                blow(p);
            else if (p3 == 3)
                stopBlow(p);
            else
                return refuse("MBT pair action must be 0 .. 3");
            detail = "MBT pair " + std::to_string(p2 + 1) + (p3 == 0 ? " vent open (ballast)" : p3 == 1 ? " vent closed" : p3 == 2 ? " HPA blow" : " stop HPA blow");
        }
        else
            return refuse("MBT operation not supported");
    }
    else if (system == "VBT")
    {
        if (p1 == 6)
        {
            tbss_.vbt = TbssState::Vbt::Idle; // STOP_ADJUSTMENT (param2 6, or 0 from the ROC console)
            detail = "VBT stopped";
        }
        else if (p1 == 4 || p1 == 5)
        {
            if (!cfg_.pumpAvailable)
                return refuse("VBT pump not available");
            if (p1 == 4 && (p2 == 0 || p2 == 1))
                tbss_.vbt = p2 == 0 ? TbssState::Vbt::PumpIn : TbssState::Vbt::PumpOut;
            else if (p1 == 5 && (p2 == 2 || p2 == 3))
                tbss_.vbt = p2 == 2 ? TbssState::Vbt::BowUp : TbssState::Vbt::BowDown;
            else
                return refuse("VBT action not valid for this adjustment");
            detail = std::string("VBT ") + (p1 == 4 ? (p2 == 0 ? "pump in" : "pump out") : (p2 == 2 ? "bow up" : "bow down"));
        }
        else
            return refuse("VBT operation not supported");
    }
    else
        return refuse("TBSS_OPERATION needs system MBT or VBT");
    tbssDirty_ = true;
    nextTbssMs_ = 0; // the new state goes out with the next cycle
    return "ACCEPTED";
}

void PlatformSim::answer(const UplinkOut &u)
{
    const json cmd = json::parse(u.payload.begin(), u.payload.end(), nullptr, false);
    if (!cmd.is_object())
        return;
    const std::string name = cmd.value("cmd", std::string());
    if (name.empty())
        return;
    std::string result = "ACCEPTED", detail;
    const std::string mode = cmd.value("mode", std::string());
    if (std::find(cfg_.refuse.begin(), cfg_.refuse.end(), name) != cfg_.refuse.end())
    {
        result = "REFUSED";
        detail = "refused by the simulated TMS (platform_sim.tms.refuse)";
    }
    else if (!u.authenticated)
    {
        result = "REFUSED"; // like the TMS: an unauthenticated command is not acted on
        detail = "not authenticated";
    }
    else if (name == "SET_MODE" && mode == "SEMI_AUTO")
    {
        result = "REFUSED";
        detail = "SEMI_AUTO is not available at platform level";
    }
    else if (name == "SET_MODE")
    {
        controlMode_ = mode == "AUTO" ? "AUTONOMOUS" : mode == "MANUAL" ? "MANUAL" : mode == "STANDBY" ? "STANDBY" : controlMode_;
        detail = "control mode " + controlMode_;
    }
    else if (name == "TBSS_OPERATION")
    {
        if (controlMode_ != "STANDBY")
        {
            result = "REFUSED";
            detail = "TBSS operations need the STANDBY mode";
        }
        else
            result = applyTbss(cmd, detail);
    }
    json r = {{"t", "CMD_RESULT"}, {"cmd", name}, {"result", result}, {"detail", detail}, {"msg", u.messageId}};
    results_.push_back(r.dump());
    records_.push_back("SIM TMS: " + name + " (message " + std::to_string(u.messageId) + ") " + result + (detail.empty() ? "" : ": " + detail));
}

void PlatformSim::observe(const Outputs &o, uint64_t nowMs)
{
    if (!cfg_.enabled)
        return;
    nowMs_ = nowMs;
    stage_ = o.supervision.stage;
    const double tS = static_cast<double>(nowMs) / 1000.0;
    if (cfg_.tmsAnswers)
        for (const UplinkOut &u : o.uplink)
            answer(u);
    // PC model: the safe loiter runs while css is in LOC-T2 / LOC-T3
    if (cfg_.pcsAuto)
    {
        if (stage_ == Stage::T2 || stage_ == Stage::T3)
        {
            if (stageT2SinceS_ < 0)
                stageT2SinceS_ = tS;
            safeLoiter_ = tS - stageT2SinceS_ >= cfg_.loiterS ? "COMPLETED" : "ACTIVE";
        }
        else if (stage_ == Stage::Nominal)
        {
            stageT2SinceS_ = -1;
            safeLoiter_ = "NOT_STARTED";
        }
    }
    // SES model: LOC_T3_TRIGGER is taken into account (acknowledged), the override is asserted after the delay
    if (cfg_.sesAuto)
    {
        if (stage_ == Stage::T3)
        {
            if (triggerSinceS_ < 0)
                triggerSinceS_ = tS;
            if (tS - triggerSinceS_ >= cfg_.sesDelayS && !sesLatched_)
            {
                sesLatched_ = true;
                sesId_ = nextSesId_++;
                sesCauses_ = {"SES-LOC-T3"};
                records_.push_back("SIM SES: override " + std::to_string(sesId_) + " asserted (SES-LOC-T3)");
            }
            locT3_ = true;
        }
        else
        {
            triggerSinceS_ = -1;
            locT3_ = false;
        }
    }
}

void PlatformSim::queueReport(const json &j, int priority, Inputs &in)
{
    TxRequest r;
    r.messageId = nextReport_++;
    r.priority = priority;
    r.ackRequired = false;
    const std::string s = j.dump();
    r.payload.assign(s.begin(), s.end());
    in.requests.push_back(std::move(r));
}

void PlatformSim::fill(Inputs &in, uint64_t nowMs, uint64_t nowUs)
{
    if (!cfg_.enabled)
        return;
    const double dtS = lastFillMs_ && nowMs > lastFillMs_ ? std::min(1.0, static_cast<double>(nowMs - lastFillMs_) / 1000.0) : 0.0;
    lastFillMs_ = nowMs;
    nowMs_ = nowMs;
    advanceTbss(dtS);

    // the answers of the TMS first: a COMMAND_ACK goes out before the new state
    for (const std::string &text : results_)
    {
        TxRequest r;
        r.messageId = nextReport_++;
        r.priority = 1;
        r.payload.assign(text.begin(), text.end());
        in.requests.push_back(std::move(r));
    }
    results_.clear();

    if (nowMs >= nextFastMs_) // 10 Hz: the SES
    {
        nextFastMs_ = nowMs + 100;
        if (cfg_.feedSes)
        {
            SesIn &s = in.ses;
            s.overridePresent = s.statePresent = true;
            s.overrideRxTick = s.stateRxTick = nowMs;
            s.authentic = true;
            s.overrideState = sesLatched_ ? 1 : 0;
            s.assertionId = sesLatched_ ? sesId_ : 0;
            s.causes = sesLatched_ ? sesCauses_ : std::vector<std::string>();
            s.commsDirective = sesLatched_;
            s.locT3Active = locT3_;
            s.assertedTimeUs = 0;
        }
    }
    if (nowMs >= nextSlowMs_) // 1 Hz: mission context, recovery status, position
    {
        nextSlowMs_ = nowMs + 1000;
        if (cfg_.feedMission)
        {
            MissionIn &m = in.mission;
            m.present = true;
            m.rxTick = nowMs;
            m.segment = cfg_.segment;
            m.commExpected = cfg_.commExpected;
            m.expectedValid = true;
            m.discretion = cfg_.discretion == "COVERT" ? Discretion::Covert : cfg_.discretion == "REDUCED" ? Discretion::Reduced : Discretion::Open;
        }
        if (cfg_.feedRecovery)
        {
            RecoveryIn &r = in.recovery;
            r.present = true;
            r.safeLoiter = safeLoiter_ == "COMPLETED" ? SafeLoiter::Completed : safeLoiter_ == "ACTIVE" ? SafeLoiter::Active : SafeLoiter::NotStarted;
            r.surfaced = false;
            r.recoveryComplete = false;
        }
        if (cfg_.feedNav)
        {
            NavIn &n = in.nav;
            n.present = true;
            n.rxTick = nowMs;
            n.positionValid = cfg_.navValid;
            n.lat = cfg_.lat;
            n.lon = cfg_.lon;
            n.sampleTimeUs = nowUs;
        }
    }
    if (nowMs >= nextReportMs_) // the periodic reports of the TMS
    {
        nextReportMs_ = nowMs + static_cast<uint64_t>(cfg_.reportPeriodMs);
        if (cfg_.feedStatus)
        {
            json status = {{"t", "STATUS"},        {"control_mode", controlMode_}, {"time_us", static_cast<long long>(nowUs)}, {"mission", "BENCH"}, {"phase", "STANDBY"},
                           {"wp", 0},              {"lat", cfg_.lat},              {"lon", cfg_.lon},                           {"depth", 0.0},       {"soc", 80.0},
                           {"nav", "NORMAL"}};
            queueReport(defaultsMerged(status, cfg_.statusJson), 2, in);
        }
        if (cfg_.feedHealth)
        {
            queueReport(defaultsMerged({{"t", "HEALTH"}, {"ins", 1}, {"ctd", 1}, {"svp", 1}, {"fls", 0}}, cfg_.healthJson), 2, in);
            queueReport(defaultsMerged({{"t", "PROPULSION"}, {"thruster1", 1}, {"thruster2", 1}, {"fin1", 1}, {"propeller", 1}}, cfg_.propulsionJson), 2, in);
        }
        if (cfg_.feedHSS) {
            queueReport(defaultsMerged({{"t", "FIN_ANGLE"}, {"fin_commanded_cdeg", {0, 0, 0, 0, 0, 0}}, {"fin_feedback_cdeg", {0, 0, 0, 0, 0, 0}}}, cfg_.finAngleJson), 2, in);
            queueReport(defaultsMerged({{"t", "HYDRAULIC_STATUS"}, {"vp2_valve_open", 0}, {"vp1_valve_open", 0}, {"hpu_state", {1, 2}}, {"mast_state", {1, 2, 1}}, {"sump_level_pct", 78}, {"water_ingress", 1}}, cfg_.hydraulicJson), 2, in);
           queueReport(defaultsMerged({{"t", "SUPPLY_PRESSURE"}, {"press_abs_hpa", 76000.0}, {"press_diff_hpa", 0.0}, {"temperature_cdeg", 2000}}, cfg_.supplyPressureJson), 2, in);
            queueReport(defaultsMerged({{"t", "RETURN_PRESSURE"}, {"press_abs_hpa", 12000.0}, {"press_diff_hpa", 0.0}, {"temperature_cdeg", 2000}}, cfg_.returnPressureJson), 2, in);
        }
    }
    if (cfg_.feedTbss && (nowMs >= nextTbssMs_ || (tbssDirty_ && !moving_)))
    {
        nextTbssMs_ = nowMs + static_cast<uint64_t>(moving_ ? cfg_.tbssMovingPeriodMs : cfg_.reportPeriodMs);
        tbssDirty_ = false;
        queueReport(json::parse(tbssReport()), 2, in);
    }
}

std::vector<std::string> PlatformSim::takeRecords()
{
    std::vector<std::string> out;
    out.swap(records_);
    return out;
}

} // namespace css
