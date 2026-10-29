// css entry point.  Usage: css [config.json]   (default: $CSS_CONFIG, else /opt/xl300/etc/css.json)
// Foreground process (SR-15). Exit 0 after SIGTERM, 1 on a configuration error (SR-19).
#include "CssApp.hpp"
#include "xl300/Banner.hpp"
#include "xl300/Log.hpp"
#include "xl300/Shutdown.hpp"

#include <exception>

#ifndef CSS_VERSION
#define CSS_VERSION "0.0.0"
#endif
#ifndef XL300_BUILD_HASH
#define XL300_BUILD_HASH "dev"
#endif

int main(int argc, char **argv)
{
    namespace common = xl300::common;
    common::installShutdownHandler();
    const std::string path = argc > 1 ? argv[1] : common::envOr("CSS_CONFIG", "/opt/xl300/etc/css.json");
    try
    {
        const css::AppConfig config = css::loadConfig(path);
        common::log::setLevel(common::log::levelFromString(config.core.logLevel));
        common::printBanner({"css", CSS_VERSION, XL300_BUILD_HASH},
                            {{"Node", config.core.node}, {"Role", config.core.roleSource}, {"Drivers", config.drivers.backend}, {"Config", path}});
        css::CssApp app(config);
        app.run();
    }
    catch (const std::exception &e)
    {
        common::log::error("MAIN", "fatal: %s", e.what());
        return 1;
    }
    return 0;
}
