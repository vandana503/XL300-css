# platform_sim - css without css_tester

`css_tester` plays everything around css on the DDS bus (TMS, trim and ballast, SES, PC, navigation). `platform_sim` plays the same
roles **inside the css process**, so `css` alone is enough to connect a ROC (or `roc_sim`) and see telemetry, command acknowledgements and
TBSS_DATA. `css_tester` is not changed and stays the tool for the DDS bus.

## Switch it on

| How | Effect |
| --- | --- |
| `platform_sim.enabled: true` in the configuration | on |
| `CSS_PLATFORM_SIM=1` (or `0`) | overrides the file |
| from the shell / the *Run css* task | `CSS_PLATFORM_SIM=1 ./build/css config/css.hils.json` |

Default is **off** (`config/css.json`, `config/css.hils.json`). Do not run `css_tester` at the same time: both would feed the same inputs
(the simulation is applied after the bus samples of the cycle).

## What it plays

| Role | Feed (`feeds.*`) | Content |
| --- | --- | --- |
| TMS mission context | `mission` | segment 13 (OM_13 standby, harbour policy: Wi-Fi first), `comm_expected`, `discretion`, 1 Hz |
| TMS reports | `status`, `health` | `STATUS` -> OVERVIEW_DATA (control mode STANDBY), `HEALTH` -> HEALTH_STATUS_DATA, `PROPULSION` -> PROPULSION_STATUS, every `report_period_ms` |
| TMS command results | `tms.answers` | every ROC command gets a `CMD_RESULT` (ACCEPTED, or REFUSED: unauthenticated, SEMI_AUTO, command in `tms.refuse`) -> COMMAND_ACK |
| TBSS | `tbss` | `TBSS_OPERATION` moves the tanks, the state is the report `TBSS` -> TBSS_DATA (msg 181) |
| SES | `ses` | NOT_ASSERTED at 10 Hz; `ses_auto: true` answers LOC_T3_TRIGGER with an override (it latches css in Emergency) |
| PC | `recovery` | recovery status; `pcs_auto` runs the safe loiter in LOC-T2 / LOC-T3 |
| Navigation | `nav` | `position.lat / lon / valid` |

A feed set to `false` is a silent source (the core then reports it stale, as with `css_tester`).

## TBSS model

ROC command (COMMAND_LONG) -> gateway -> `{"cmd":"TBSS_OPERATION","system":"MBT"|"VBT","param1","param2","param3"}` -> TMS (simulation)
-> `CMD_RESULT` -> COMMAND_ACK, and the next `TBSS` report -> TBSS_DATA.

| Command | Effect |
| --- | --- |
| `SET_DO_MBT_OPERATION` p1 0 (sequence 1), p2 `DO_BALLAST` / `DO_HPA_BLOW` / `STOP_HPA_BLOW` | all four pairs |
| `SET_DO_MBT_OPERATION` p1 5 (pair), p2 pair 0..3, p3 `DO_BALLAST` / `CLOSE_VENT` / `DO_HPA_BLOW` / `STOP_HPA_BLOW` | one pair |
| `SET_DO_VBT_OPERATION` p1 4 buoyancy, p2 `PUMP_IN` / `PUMP_OUT` | both VBT |
| `SET_DO_VBT_OPERATION` p1 5 trim, p2 `BOW_UP` / `BOW_DOWN` | water moves aft / forward |
| `SET_DO_VBT_OPERATION` p1 6 stop, p2 6 or 0 | pump stops (the ROC console sends p2 0) |

* vent open: the pair floods at `tbss.mbt_flow_lps` up to 134 L; HPA blow closes the vent and empties the pair (the blow ends by itself when empty).
* the VBT pump moves `tbss.vbt_flow_lps` and stops at 0 / 124 L; `vbt_valve_status[0..1]` is 1 while it runs.
* draft 1.33 m (empty) to 1.60 m (every MBT full), freeboard 0.27 m to 0; `system_status` from `tbss.hpa_available`, `pump_available`, `tank_sensing_ok`, `valve_feedback_ok`.
* MBT / VBT commands are accepted in the **STANDBY** control mode only (gateway gate and simulation); otherwise COMMAND_ACK DENIED.
* TBSS_DATA is sent on every change (`tbss.moving_period_ms`, 250 ms while a tank moves) and every `report_period_ms` otherwise; the ROC can also ask for it with REQUEST_MESSAGE 181.

## Changes in the css code

* `MavlinkGateway`: report `TBSS` -> TBSS_DATA, REQUEST_MESSAGE 181, `"system"` in the TBSS_OPERATION JSON, Stop with param2 0 or 6.
* `CssCore::receive`: `tbssOperations` of the gateway are passed to the TMS (`Outputs.uplink`) like every other ROC command. Before, they were
  decoded but never forwarded, so they could not be answered (COMMAND_ACK FAILED after `command_timeout_s`).
* `replace_types` has `TBSS` (a newer TBSS report replaces an older one that was not sent yet).
* New `src/core/PlatformSim.{hpp,cpp}` (pure logic, in `css_core`), hooked in `CssApp::run` (`fill` before the step, `observe` after it).
* Tests: `tests/css_mav_test.cpp`, TC-CSS-V-80 .. TC-CSS-V-85.

With a real TMS, a `TBSS_OPERATION` command must be answered by the TMS (or refused as UNSUPPORTED); an unanswered one ends in COMMAND_ACK FAILED.


## HSS telemetry simulation

When `platform_sim.feeds.hss` is enabled, the in-process platform simulator periodically
queues four HSS reports: `FIN_ANGLE`, `HYDRAULIC_STATUS`, `SUPPLY_PRESSURE`, and
`RETURN_PRESSURE`. Their JSON fields are mapped by `MavlinkGateway` to MAVLink
messages 50155, 50156, 29, and 137 respectively. The `hss` object under
`platform_sim` supplies the simulated values (`fin_angle`, `hydraulic_status`,
`supply_pressure`, and `return_pressure`). Pressure values named `press_abs_hpa`
and `press_diff_hpa` are in hPa; 68,000 hPa represents 68 bar and 12,000 hPa
represents 12 bar. These are bench/simulation values, not live sensor readings.
