# CSS HSS MAVLink integration – changed source package

## Scope
This update adds HSS telemetry to the existing CSS application. It does not add a separate HSS test executable and does not change the existing ROC UDP transport, heartbeat path, ROC command/ACK path, or TBSS operation simulator flow.

## Existing CSS files changed
- `CMakeLists.txt`: compiles `src/core/PlatformSim.cpp` into `css_core`; does not define `hss_mavlink_test`.
- `src/CssApp.cpp`, `src/CssApp.hpp`: run the existing in-process `PlatformSim` from the CSS application when enabled.
- `src/core/CssCore.cpp`: passes the TBSS operation uplinks through the existing core uplink queue.
- `src/core/Types.hpp`: includes TBSS among replaceable periodic reports.
- `src/core/MavlinkGateway.cpp`, `src/core/MavlinkGateway.hpp`: encode/decode HSS telemetry using the XL300 MAVLink dialect.
- `src/core/PlatformSim.cpp`, `src/core/PlatformSim.hpp`: in-process platform/HSS simulation; no separate simulator executable.
- `src/io/ConfigLoad.cpp`, `src/io/ConfigLoad.hpp`: load `platform_sim` configuration.
- `config/css.json`, `config/css.hils.json`: HSS feed and simulation defaults.
- `third_party/mavlink/XL300/*`: generated XL300 custom message headers already present in the supplied source, including FIN_ANGLE and HYDRAULIC_STATUS.

## HSS output mapping
- `FIN_ANGLE` → MAVLink message 50155.
- `HYDRAULIC_STATUS` → MAVLink message 50156.
- `SUPPLY_PRESSURE` → `SCALED_PRESSURE` (29).
- `RETURN_PRESSURE` → `SCALED_PRESSURE2` (137).

The default simulated HSS values are 68 bar supply, 12 bar return, sump 78%, water ingress clear, HPU-1 online, HPU-2 standby, and mast states lowered/raised/lowered. Fin angles default to zero; valve masks default to zero because the supplied screenshot does not identify individual valve states.

## MAVLink dialect integration fix
`third_party/mavlink/XL300/XL300.h` includes `../common/common.h` as its base dialect rather than only `../minimal/minimal.h`. This makes standard common-dialect command, ACK, FTP, and enum declarations available alongside the XL300 custom messages. The generated XL300 CRC table already contains the standard IDs used by this gateway (0, 29, 76, 77, 110, 137) and custom HSS IDs 50155/50156.

## Build status
The combined MAVLink header was checked with a standalone C++ compile using COMMAND_LONG, COMMAND_ACK, FILE_TRANSFER_PROTOCOL, SCALED_PRESSURE, SCALED_PRESSURE2 and MAV_CMD/MAV_RESULT symbols. A complete CSS build was not run here because the L&T SDK packages and configured dev-container toolchain are not installed in this execution environment. Please build inside the configured L&T dev container before using this on HILS/vehicle hardware.
