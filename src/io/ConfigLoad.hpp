#pragma once
#include "core/Types.hpp"

#include <string>

namespace css {

// Channel driver layer settings. Backend "sim": the non-acoustic channels and the ROC are simulated in process (bench, SIL, tests);
// backend "none": no non-acoustic driver, those channels stay UNKNOWN. The acoustic channels use xl300/usbl/* of the acoustic_adaptor unless acoustic_loopback simulates them too.
struct DriverConfig
{
    std::string backend = "sim";
    std::string controlFile = "/tmp/css_sim.json"; // re-read once a second: channel states and ROC behaviour (tools/css_tester)
    bool rocAnswers = true, rocAck = true, acousticLoopback = true;
    struct Sim { bool up = true; double quality = 0.9, latencyMs = 200, lossPct = 0; };
    std::map<Chan, Sim> channels;
};

struct AppConfig
{
    CssConfig core;
    DriverConfig drivers;
};

AppConfig loadConfig(const std::string &path);
AppConfig parseConfig(const std::string &text);

} // namespace css
