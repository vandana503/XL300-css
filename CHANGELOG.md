# Changelog

All notable changes to css. Format: GitFlow (GIT.md), newest first.

## [Unreleased]

### Added
- ROC TBSS commands and telemetry (CR-DDS-42 / 43, DEC-46; decision of 26 Nov 2026: ROC <-> css <-> PCS -> TBSS, the TMS is not in the path). The ROC commands BALLAST, DEBALLAST (`section` 0..4), VBT_WATER_IN, VBT_WATER_OUT, VBT_NOSE_UP, VBT_NOSE_DOWN, STOP_BALLAST and RESET_TBSS become `comms.TbssRequest` on `xl300/comms/tbss_request` (command envelope with issuer COMMS and expiry, kind, section_id, channel, authenticated, priority; STOP_BALLAST class P0, the others P1) and no longer reach the TMS. The PCS answer on `xl300/pcs/command_status` goes back to the ROC as CMD_RESULT / COMMAND_ACK (IN_PROGRESS with the progress of the operation and the TBSS state in `result_param2`, kept open while the TBSS runs, then COMPLETED, REFUSED or FAILED). css sends the TBSS telemetry items TBSS_STATE (P1), TBSS_PUMPS, TBSS_VALVES, TBSS_TANKS (P2) and TBSS_EVENT from `xl300/tbss/state`, `pump_state`, `valve_state`, `tank_state` and `event` (richer on Wi-Fi / RF mesh, state changes and alerts only on the slow links). New module `src/core/TbssRoc.cpp`; schema `docs/TMS_PAYLOADS.md` section 12 (draft D04); tests TC-CSS-T-01 .. T-14 and TC-CSS-M-70 .. M-73.
- MAVLink: COMMAND_LONG with `mavlink.tbss_command_id` (50195, proposed to the ROC team, OP-CSS-26) carries the TBSS command (param2 request 1..8, param3 MBT group); COMMAND_ACK carries `result_param2` from the CMD_RESULT. The ROC dialect has no TBSS message: the TBSS items are logged once per type and not sent on a MAVLink channel until it exists.
- Configuration: section `tbss` (`enabled`, `refresh_s`, `idle_refresh_s`, `request_expiry_s`), `mavlink.tbss_command_id`; TBSS_STATE, TBSS_PUMPS, TBSS_VALVES and TBSS_TANKS in `replace_types`.
- Open points OP-CSS-26 (ROC dialect for TBSS), OP-CSS-27 (contract subscriber lists of the TBSS path), OP-CSS-28 (TBSS on slow links).

### Changed
- Contract xl300-dds-v3 3.12.0, SDK `ghcr.io/lnt-pes-ums/xl300-sdk:3.12.0-1` (devcontainer, `tests/run_tests.sh`, the self tests, `run_tester.ps1`, `run_e2e_roc.ps1`, `tools/mavlink_golden`); `find_package(xl300_dds_v3 3.12)`.
- A unit without a MAVLink message is logged for the first unit of its type and then every 100th, with the count, instead of every unit.
- Tester webui `css_tester`: no browser storage, no-store headers on every response, `autocomplete="off"` on every form field, page reloads when restored from the back/forward cache; numeric headings aligned like their values (`th.num`, `td.num` right).
- The start banner shows the driver of every channel grouped by backend (`Drivers  disabled: ... | mavlink: WIFI | sim: ACOUSTIC_1, ACOUSTIC_2`), not the global default `sim`, which only applies to a channel without its own backend.
- Backend `none` (no driver, the channel stays UNKNOWN) and `sim` fit every channel, the acoustic channels included (before, an acoustic channel refused `none`); `usbl` only an acoustic channel, `mavlink` only a channel with the protocol `mavlink`. A channel that is not on `usbl` does not use the acoustic adaptor (TC-CSS-M-59, M-59b).
- CMD_RESULT words of the TMS: COMPLETED is ACCEPTED, RECEIVED / STARTED / IN_PROGRESS are IN_PROGRESS (the command stays open, `progress` 0..100, every one restarts the time-out), UNSUPPORTED, BUSY map; a second final result for a closed command sends no second COMMAND_ACK (record); `detail` of a refusal goes to the log (TC-CSS-V-20, V-73). The sequence of every MAVLink channel starts at 0 in each gateway.
- Payload schema draft D03 (`docs/TMS_PAYLOADS.md`): answers to the TMS questions, rates by channel (8.4), DDS sources of the report fields (8.5), narrow-channel reports version 1 frozen.
- Control mode of the ROC: OVERVIEW_DATA `control_mode` / `autonomy_status` (enum AUTONOMY_STATUS) come from the `control_mode` of the TMS STATUS report (`STANDBY`, `MANUAL`, `AUTONOMOUS`, `UNKNOWN`), else from the last accepted SET_MODE; MAV_MODE (command, heartbeat) and AUTONOMY_STATUS are translated (TC-CSS-V-71). Semi-Auto is refused by the TMS.
- Periodic TMS reports (`replace_types`, default STATUS, ENERGY, HEALTH, PROPULSION, POS, NC_POS, NC_STATE): a newer unit replaces an older one of the same type and class that is still queued (TC-CSS-P-21, TC-CSS-C-76, TC-CSS-M-69).
- `tools/mavlink_golden`: independent check of the MAVLink wire format with pymavlink (byte-for-byte frames TC-CSS-V-72a to f; signing against a pymavlink ROC). css_tester: the TMS model refuses unauthenticated commands and SET_MODE SEMI_AUTO, STATUS carries control_mode and time_us, the report card has time_us / unknown.
- ROC commands ABORT, SHUTDOWN and DROP_WEIGHT go to the TMS as class P1 (UMS-SD-003 6.5); `mavlink.safety_command_class` (`P1` default, `P0`) switches them, with the warning that they ideally belong in P0 (TC-CSS-V-69, TC-CSS-M-68).
- A key listed in `"unknown"` of a TMS report goes to the ROC as NaN / 0 / UNKNOWN instead of the last value (TC-CSS-V-70). New MAVLink library of the ROC team (build 10 Nov 2026).
- Documents: `docs/TMS_PAYLOADS.md` (css to TMS payload schema, priority classes, reports without MAVLink message, narrow-channel reports), `docs/TMS_SESSION_PROMPT.md`, report `docs/XL300-CSS-RPT-001 R00 Draft D01`.
- One name for the RF medium (contract 3.10.0, CR-DDS-34, DEC-40): `Chan::RfLos` and `Chan::Mesh` become `Chan::RfMesh` ("RF_MESH"; the enum follows the contract `ChannelId` order). The names RF_LOS and MESH are accepted as aliases in the configuration (renamed at load; both in one file is refused). Built on SDK 3.10.0-1, not wire compatible with 3.9.x components. `config/css.json` has the media / sim / mavlink layout: every channel is a `media` entry (`enabled`, `protocol`, `backend`), `sim` and `mavlink` hold the settings of all simulated and all MAVLink media; a disabled medium has no driver and leaves the policies and the emergency set; the older `drivers` layout is still read (TC-CSS-M-62..67). The tests read `tests/config/css_reference.json`. The self tests set their own driver, emergency hold and signing values and no longer depend on the deployment `config/css.json`.

### Added
- `POS` (last known position, P0) updates the position fields of OVERVIEW_DATA, so the ROC shows it although the XML has no position message (TC-CSS-V-74). ALARM, EVENT, EMERGENCY, CONTACT, SUMMARY and FILE still have no message (OP-CSS-13).
- css_tester: the TMS message card takes its types from the files of `tools/css_tester/messages/` (19 types: STATUS, ENERGY, PHASE, WAYPOINT, HEALTH, PROPULSION, CMD_RESULT, EVENT, ALARM, EMERGENCY, POS, CONTACT, SUMMARY, FILE, NC_*); class and acknowledged come from the file, the file is read at every send, placeholders for the time and the newest uplink id. No class drop-down.
- `log_level` `debug`: one RX / TX line per item received from the TMS (mission context changes, comms_request with the payload text, schedule) and the ROC (every MAVLink frame described), and per item sent (frames to the ROC, uplink to the TMS, supervision, active channels, permit, deliveries, power requests, events). css_tester: the mode chip shows the mission segment css reads. `tools/e2e_roc` has `-LogLevel debug`.
- `tools/e2e_roc`: one command for the whole chain with a real ROC: simulators (nss, epds, pcs), the real tms and the real css; the telemetry comes from the TMS, not from typed JSON.
- MAVLink ROC link (SRS-COM-IF-010, from the old CSS `CommSubSystem`): `MavlinkGateway` (MAVLink 2, XL300 dialect in `third_party/mavlink`) translates between the
  MAVLink frames of the operator console and the JSON reports / commands of the TMS (OVERVIEW_DATA, HEALTH_STATUS_DATA, PROPULSION_STATUS, COMMAND_ACK; DO_SET_MODE,
  MISSION_START, MISSION_ABORT, REQUEST_ACTION, SHUTDOWN, DROP_WEIGHT, SEMI_AUTO_DATA, mission upload by FTP; SET_MESSAGE_INTERVAL, REQUEST_MESSAGE), with MAVLink 2
  signing as the authentication (`CSS_MAVLINK_KEY`), the ROC heartbeat as the exchange of the supervision, link heartbeat and emergency frames. Per channel link protocol
  (`mavlink.channels`), UDP links (`MavlinkLinks`), simulated console for the simulated links (`RocPeer`), bench console `tools/roc_sim`, TMS model in `css_tester`.
- MAVLink links: per-link `enabled` flag (a disabled link is not opened, its channel is UNAVAILABLE); a link that cannot bind is logged, retried every 5 s and reported as `LINK-DOWN` in the health, css keeps running; addresses are validated at load; `_comment` keys are allowed in every section of `css.json` and `css.json` documents each section.
- Driver per communication channel: `drivers.channels.<NAME>.backend` (`sim`, `none`, `mavlink` real UDP link, `usbl` acoustic adaptor) replaces the one driver for the whole node; `roc_answers` / `roc_ack` per channel; `drivers.backend`, `roc_answers`, `roc_ack` and `acoustic_loopback` are the defaults. A backend that does not fit its channel is refused at load. Control file: top-level `roc_answers` / `roc_ack` apply to every channel, a channel's own keys override them. Unit checks TC-CSS-M-58..61.
- Start-up log of the communication media: one line per channel with its carrier (MAVLink over UDP, simulated, acoustic modem), enabled or disabled, and for the UDP links the platform and ROC ip:port and whether the link is opened.
- Tests: `css_mav_test` (68 checks, TC-CSS-V-01..68), `css_io_test` now 61 checks (TC-CSS-M-41..61), `tools/css_tester/selftest_mavlink.sh` (12 checks, TC-CSS-L-23..34).
- Initial CSS component on contract xl300-dds-v3 3.6.0 (SAD UMS-SAD-003 R00 V10, SRS-COM-*, SDK image 3.9.4-1): `css_core` (packet pipeline with
  priority queue, fragmentation, CRC, cipher abstraction; LoC supervision LOC-T1 / T2 / T3 with recovery and LOC_T3_TRIGGER; channel manager with
  policy, make-before-break, power requests and acoustic time sharing; SES adapter with override latch, emergency channel sequence and P0 emergency
  payload; acknowledged delivery), `css_io` (contract mapping, JSON configuration, override latch store, simulated channel drivers and ROC),
  `css` (replicated DDS application, css_a / css_b / css_c).
- Tests: `css_core_test` (87 checks, TC-CSS-P-01..20 and TC-CSS-C-01..67), `css_io_test` (40 checks, TC-CSS-M-01..40), `tests/run_tests.sh` for the SDK image.
- Bench tool `tools/css_tester` (browser page on port 8098, `run_tester.ps1`, protocol in its README) and the scripted closed-loop self test
  `tools/css_tester/selftest.sh` (22 checks, TC-CSS-L-01..22, on domain 118).
- Viewer `support/xl300-viewers/viewers/css` (port 8116).
- Deploy registration: `css` in the component list of `tools/deploy/deploy_build_all.sh`, `tools/deploy/fetch_release_bundles.py` and the repository
  mapping of `tools/git_push_all.sh` (xl300-css).
- Development environment: `.devcontainer/devcontainer.json`, `.vscode/` (launch, settings, tasks), `docs/VSCODE_TASKS.md`.
- Documentation: `docs/css_algorithm.html` (how the CSS works), `docs/TEST_CASES.md` (generated by `STANDALONE_TEST/build_css_test_cases.py` from
  `tests/results/`), `OPEN_POINTS.md` (OP-CSS-01..12, five contract findings), README with the requirement status (51 Met, 17 Partly, 2 Pending of 70)
  and the assumptions AS-CSS-01..10.
