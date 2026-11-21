# css tester

_Created: 29 Oct 2026 · Created By: USW_

Bench tool, **not deployable**. It stands in for everything the CSS reads, so that css can be exercised standalone and driven by hand from a
browser, before the TMS, the Platform Controller, the SES and the channel devices exist.

| Role played | How |
|---|---|
| TMS | `tms/mission_context` (segment, COMM_EXPECTED with validity, discretion), `tms/comms_request` (message of a class, with or without acknowledgement), `tms/comms_schedule` (LoC timing: bench timers, SAD timers, an invalid record) |
| Platform Controller | `pcs/recovery_status` (safe loiter, surfaced, recovery complete; a model follows LOC-T2 / T3 and completes the loiter after a delay), `pcs/comms_command` (pop-up window) |
| SES | `ses/override` and `ses/state` at 10 Hz from `ses_a`; a model decides on `comms/loc_trigger` (asserts SES-LOC-T3 after a delay and acknowledges the trigger); manual assert with a chosen cause, and release |
| Navigation | `nss/state` (position and its validity, for the emergency payload) |
| TMS reports (MAVLink gateway) | the TMS model answers every authenticated ROC command with a `CMD_RESULT` (ABORT can be refused) and, when switched on, posts STATUS (1 Hz) and HEALTH / PROPULSION reports, which the gateway translates for the console |
| Channels and ROC | the simulation file of css (`/tmp/css_sim.json`, `CSS_SIM_FILE`): per channel up / down, quality, latency, loss; the ROC answers heartbeats and acknowledgements or stays silent; uplink data from the ROC |

The page shows what css publishes: LoC stage and cause, mode, supervision clock, traffic permit, queue, health, LOC_T3_TRIGGER, the override
confirmation, the channels with availability, the active channels, the acoustic schedule and transmissions, message delivery, uplink, events and power requests.

## Run
```powershell
powershell -ExecutionPolicy Bypass -File tools\css_tester\run_tester.ps1          # css + tester in one container
powershell -ExecutionPolicy Bypass -File tools\css_tester\run_tester.ps1 -NoCss   # css runs elsewhere on the same domain
```
Browser: http://localhost:8098 (`-Port`). Domain 90 by default (bench, never the vehicle domain 10). Help: the Help button of the page (`public/guide.html`).
css and the tester must share the simulation file (same container, or the same `CSS_SIM_FILE` / `sim.control_file`).

## Typical session
1. Start. Chips: `css publishing`, `stage NOMINAL`, `CM_1_HARBOUR` (the tester starts in OM_13 standby; with the shipped `config/css.json`, Wi-Fi). For the steps 3 and 4 below choose segment OM_2 (surface transit) in the Mission card, or start with `-Segment 2`, so that SATCOM is the channel.
2. "Bench timers": T_LOC_1 20 s, T_LOC_2 60 s, T_HB 5 s. Send an acknowledged message: QUEUED, AWAITING_ACK, DELIVERED.
3. Untick "SATCOM up": RF_MESH takes over (events CHANNEL_SWITCH, SATCOM-FAIL).
4. Untick "ROC answers heartbeats": after 20 s LOC-T1 (TX {P0,P1}), after 60 s LOC-T2 (TX {P0}); the PC model completes the loiter, css enters LOC-T3 and sends
   LOC_T3_TRIGGER; the SES model asserts after 2 s: the override takes the channel selection (SATCOM, RF, 4G, Wi-Fi), permit {P0} written by the SES adapter,
   confirmation ALL_CHANNELS_P0. Tick "surfaced" in the Platform Controller card first, otherwise the submerged emergency set (acoustic) is used.
5. Tick "ROC answers heartbeats": the supervision recovers (COMM_RESTORED), the permit stays {P0}. "Release" clears the override (RELEASED).
6. Segment OM_3 (submerged): acoustic A, frames only in the messaging slot; discretion COVERT: no channel, no transmission.

## Protocol (JSON lines on the tester's stdin; the page posts the same objects to `POST /api/cmd`)
| `cmd` | Fields |
|---|---|
| `mission` | `segment` 0..13 (OM_n); `comm_expected`; `valid` (validity of the expectation); `discretion` OPEN, REDUCED, COVERT; `feed` |
| `pcs` | `safe_loiter` NOT_STARTED, ACTIVE, COMPLETED, ABORTED; `surfaced`; `recovery_complete`; `auto` (loiter model); `loiter_s`; `feed` |
| `ses` | `state` ASSERTED (with `cause`) or NOT_ASSERTED; `auto` (decision model); `delay_s`; `feed` |
| `nav` | `lat`, `lon`, `valid` |
| `schedule` | `t_hb_s`, `t_ack_s`, `t_fb_s`, `t_loc_1_s`, `t_loc_2_s`, `t_safe_loiter_s`, `t_emergency_repeat_s`, `n_retry`, `version`, `valid` |
| `send` | `id`, `priority` 0..3, `size` bytes, `ack`, `window_start_us`, `window_end_us` |
| `tms` | `auto` (answer ROC commands); `refuse` (list of commands answered REFUSED, e.g. ["ABORT"]); `status_feed`; `health_feed`; `report` {JSON} with `priority`, `ack` (one report of the TMS) |
| `popup` | `duration_s`; `close` |
| `sim` | `channel` + `up`, `quality`, `latency_ms`, `loss_pct`; `roc_answers`; `roc_ack`; `uplink` {`text`, `priority`, `channel`, `ack`} |

Output on stdout: `{"type":"state", "t", "css_alive", "supervision", "permit", "channels", "active", "pipeline", "trigger", "schedules", "confirm", "health", "deliveries", "uplinks", "events", "powers", "acoustic_tx", "inputs", "commands"}` at 5 Hz.
`selftest.sh` runs a scripted session and checks the state lines (TC-CSS-L-01..22, see docs/TEST_CASES.md). `selftest_mavlink.sh` runs css on a real UDP link with `tools/roc_sim` as the signed operator console (TC-CSS-L-23..34); both need `CSS_MAVLINK_KEY` (the scripts set a bench key).

The tester publishes mission segment 13 (OM_13, standby: harbour policy, so Wi-Fi is usable) at every start, so a Wi-Fi bench keeps its channel when the tester is restarted. `run_tester.ps1 -Segment <n>` (env `CSS_TESTER_SEGMENT`) starts it in another segment, for example `-Segment 2` for surface transit.

The mode chip shows the css mode and the mission segment that css reads, from whoever publishes `xl300/tms/mission_context` (this tester, the TMS or a simulator): `CM_1_HARBOUR  (segment OM_13 standby)`. OM_1 and OM_13 both give HARBOUR (policy Wi-Fi, RF_MESH, Ethernet); the contract has no separate mode for standby. Set `log_level` to `debug` in the css configuration to see every item received and sent (docs/CONFIG.md, Debug log).

The TMS model answers like the real TMS: an unauthenticated command is refused ("not authenticated"), `SET_MODE` `SEMI_AUTO` is refused ("not available at platform level"), an accepted `SET_MODE` changes the `control_mode` that the STATUS feed reports (STANDBY, MANUAL, AUTONOMOUS), and the STATUS carries `time_us`.

**TMS message to the ROC** (card on the page): choose a message type from the list and press *Send once* or *Start* (repeats every N s; "vary" moves position and depth and lowers the state of charge). Each type is one file in `tools/css_tester/messages/` (`STATUS.json`, `HEALTH.json`, `CMD_RESULT.json`, `ALARM.json`, `NC_POS.json`, ...) with `class` (P0..P3), `acknowledged` and the `report` (the JSON payload), so the class follows the message type and nothing is typed. The file is read again at every send: edit it on disk (or in the text area for a single change) and send. Placeholders in a file: `$NOW_US` and `$NOW_S` (the time of sending), `$UPLINK_ID` (the id of the newest ROC command, for a `CMD_RESULT`). To add a message type, add a file. The report goes on `xl300/tms/comms_request` like a real TMS report; css sends it to the ROC only on the active channel and only if the permit allows its class (P2/P3 are not sent under an override or after LoC-T1). Command: `{"cmd":"tms","report":{...},"priority":2,"ack":false}`.

## Web page

- Nothing is kept in the browser: no localStorage, sessionStorage, cookies or IndexedDB. Every control follows the state the tester reports.
- Every response (page, script, API and event stream) is sent with `Cache-Control: no-store, no-cache, must-revalidate, max-age=0`, `Pragma: no-cache` and `Expires: 0`. A page restored from the back/forward cache reloads.
- Form fields have `autocomplete="off"`. Numeric headings are right-aligned like their values.
- Event and command lists show the local receipt time as `hh:mm:ss.mmm`. This is when the tester received the message, not when the sub-system raised it.

## Limits
- One stimulus source per topic: do not run the tester next to another TMS, PC or SES emulation on the same domain.
- An unauthenticated assertion cannot be sent from the tester (the writer is always `ses_a`); it is covered by the unit tests.
- The channels, the ROC and the SES decision are stimuli with the documented behaviour, not vehicle data.
