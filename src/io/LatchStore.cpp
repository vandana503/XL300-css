#include "LatchStore.hpp"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace css {

bool saveLatch(const std::string &path, const LatchRecord &r)
{
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path p(path);
    if (p.has_parent_path())
        fs::create_directories(p.parent_path(), ec);
    const std::string tmp = path + ".tmp";
    {
        std::ofstream f(tmp, std::ios::trunc);
        if (!f)
            return false;
        json j;
        j["asserted"] = r.asserted;
        j["assertion_id"] = r.assertionId;
        j["causes"] = r.causes;
        j["asserted_time_us"] = r.assertedTimeUs;
        f << j.dump(1) << "\n";
        f.flush();
        if (!f)
            return false;
    }
    fs::rename(tmp, p, ec);
    return !ec;
}

bool loadLatch(const std::string &path, LatchRecord &r)
{
    std::ifstream f(path);
    if (!f)
        return false;
    const json j = json::parse(f, nullptr, false);
    if (j.is_discarded() || !j.is_object())
        return false;
    r.asserted = j.value("asserted", false);
    r.assertionId = j.value("assertion_id", 0u);
    r.assertedTimeUs = j.value("asserted_time_us", static_cast<uint64_t>(0));
    r.causes.clear();
    if (j.contains("causes") && j["causes"].is_array())
        for (const json &c : j["causes"])
            r.causes.push_back(c.get<std::string>());
    return true;
}

} // namespace css
