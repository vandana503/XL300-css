# css ↔ TMS / ROC payloads (JSON schema, version 2, draft D04)

The DDS topics between the TMS and css carry an opaque byte string (`payload`, at most 4096 bytes). On the MAVLink channels (Wi-Fi, Ethernet, RF_MESH) css translates that payload to and from the MAVLink messages of the ROC, so the payload has a structure that both sides must follow. This document is that structure. Sections 1 to 7 describe what `src/core/MavlinkGateway.cpp` does today. Sections 8 (priority classes), 9 (reports that the TMS sends although the ROC XML has no message for them) and 10 (narrow channels, first version) are the agreed design for the TMS side; section 12 (draft D04, 28 Nov 2026) adds the ROC TBSS commands and the TBSS telemetry, which go between the ROC and the PCS through css without the TMS (CR-DDS-42, DEC-46); the reasoning, the assumptions and the change requests for the ROC XML and the DDS contract are in the report XL300-CSS-RPT-001.

**Status.** The schema is not part of the DDS contract: the contract says "Application data unit", nothing more. It is documented here so that the TMS and css teams work from one description until the payloads become typed topics in the contract (see section 11). Treat a change of this document like a change of the contract: both sides are rebuilt and tested.

**Scope.** Only the MAVLink channels use this structure. On the other channels (SATCOM, 4G, acoustic) css sends the TMS payload as it is, in the unified packet, and the ROC end must know its content by other means (OP-CSS-13, OP-CSS-15).

## 1. Envelope

| Direction | Topic | Type | Used fields |
|---|---|---|---|
| TMS to css (to the ROC) | `xl300/tms/comms_request` | `tms.CommsRequest` | `message_id` (key), `priority` P0..P3, `destination` (`"ROC"`), `acknowledged`, `payload` |
| css to TMS (from the ROC) | `xl300/comms/uplink` | `comms.UplinkMessage` | `message_id`, `priority`, `channel`, `authenticated`, `payload` |

- **Encoding.** The `payload` is one UTF-8 JSON object, compact (no pretty printing), at most 4096 bytes. Numbers are JSON numbers, strings are plain text. Keys not listed in this document are ignored.
- **Type key.** A TMS report has `"t"`. A ROC command has `"cmd"`.
- **Priority.** css sends a report only if the transmit permit of the moment allows its class: nominal P0 to P3, after LoC-T1 P0 and P1, after LoC-T2 or LoC-T3 and under an SES override only P0. Reception of P0 and P1 is always allowed. The class of every item is in section 8. Commands from the ROC arrive as P1 (see the warning in section 4 for ABORT, SHUTDOWN and DROP_WEIGHT).
- **Acknowledged.** css uses `CommsRequest.acknowledged`. On a unified channel an acknowledged unit is tracked: the ROC end must acknowledge it within T_ACK, css retries it N_RETRY times, then publishes `MessageDelivery` FAILED, records MSG_DELIVERY_FAILED and asks for a fallback channel (this alone does not declare LoC-T1; TC-CSS-C-41). On a MAVLink channel there is no per-message acknowledgement: the unit is DELIVERED when it is sent (TC-CSS-V-61, OP-CSS-15). A unit that cannot be sent stays queued until it is sent, expires (`window_end_us`, EXPIRED, TC-CSS-C-44) or is evicted by a higher class. An acknowledged unit is never replaced by a newer one (8.3 rule 3). Set it for events, alarms, command results; not for periodic reports.
- **Active channel.** css sends MAVLink on the active channel only. A report that arrives while the active channel is not a MAVLink channel is not translated; it is sent in the unified packet.

## 2. Reports, TMS to ROC (`"t"`)

css keeps the last value of every field. A report may carry any subset of its fields; the fields that are missing keep their last value (a field never received is `NaN` for a real number when `mavlink.unknown_as_nan` is true, otherwise 0). Every report may also carry `time_us` (UTC microseconds of the data; not used by css yet) and `"unknown": ["key", ...]`: a key listed there is not known and goes to the ROC as NaN (real numbers; 0 when `mavlink.unknown_as_nan` is false), 0 for an integer and UNKNOWN for a component state, instead of the last value (TC-CSS-V-70). Each report is sent to the ROC as the whole MAVLink message, after the message interval of the ROC (`SET_MESSAGE_INTERVAL`) has passed; the default is every report. The ROC may also ask for the latest message with `REQUEST_MESSAGE`.

| `t` | MAVLink message |
|---|---|
| `STATUS`, `ENERGY`, `PHASE`, `WAYPOINT` | `OVERVIEW_DATA` (50151) |
| `HEALTH` | `HEALTH_STATUS_DATA` (50152) |
| `PROPULSION` | `PROPULSION_STATUS` (50154) |
| `CMD_RESULT` | `COMMAND_ACK` (section 3) |
| anything else (contacts, mission results, log export, ...) | none: the unit is not sent on a MAVLink channel and css writes a record (OP-CSS-13) |

### 2.1 `STATUS`, `ENERGY`, `PHASE`, `WAYPOINT` (all fill OVERVIEW_DATA)

All four types accept every key of the table, so a TMS may send one `STATUS` with everything or several small reports. A key is applied only if it is a JSON number (a string for the text keys).

| JSON key | OVERVIEW_DATA field | Unit | Note |
|---|---|---|---|
| `lat`, `lon` | `latitude`, `longitude` | deg | double |
| `depth` | `depth` | m | |
| `altitude` | `altitude` | m | above the seabed |
| `speed` | `speed` | m/s | |
| `roll`, `pitch`, `heading` | `roll_angle`, `pitch_angle`, `yaw_angle` | deg | |
| `sog`, `cog` | `sog`, `cog` | m/s, deg | |
| `vel_e`, `vel_n` | `vel_e`, `vel_n` | m/s | |
| `mission` | `mission_name` | text | up to 31 characters |
| `phase` | `mission_state` | text | up to 15 characters |
| `runtime_s` | `runtime_sec` | s | |
| `wp`, `total_wp`, `completed_wp` | `current_waypoint`, `total_waypoints`, `completed_waypoints` | index, count | in a `WAYPOINT` report `completed_wp` is set to `wp + 1` |
| `leg`, `leg_time_s` | `current_leg`, `leg_time_sec` | index, s | |
| `safety_radius_m` | `safety_radius_m` | m | |
| `endurance_total_min`, `endurance_elapsed_min` | same names | min | |
| `progress_pct` | `mission_progress_pct` | % | |
| `dist_covered`, `dist_travelled` | same names | m | |
| `battery_voltage_v` | `battery_voltage` | **mV** | css multiplies by 1000 |
| `battery_current_a` | `battery_current` | **cA** | css multiplies by 100 |
| `battery_rem_capacity_ah` | `battery_rem_capacity` | Ah | |
| `soc`, `soh` | `battery_charge`, `battery_soh` | % | |
| `battery_temp_c` | `battery_temp_c` | degC | |
| `rem_cap_kwh`, `full_cap_kwh` | same names | kWh | |
| `charging` | `charging_state` | enum | 0 unknown, 1 discharging, 2 charging, 3 idle |
| `battery_health` | `health_status` | enum | 0 unknown, 1 nominal, 2 degraded, 3 fault |
| `water_temp`, `salinity`, `sound_velocity`, `water_density`, `current_speed`, `current_direction` | same names | degC, %, m/s, -, m/s, deg | |

**Control mode of the ROC.** The ROC has four modes: Standby, Manual (harbour / jetty), Autonomous (mission performing) and Semi-Auto (supervised; not available at platform level). The TMS states the mode in `STATUS` with the key `control_mode`: `"STANDBY"`, `"MANUAL"`, `"AUTONOMOUS"` (or `"AUTO"`), `"UNKNOWN"`, or the number of the enum AUTONOMY_STATUS (3, 1, 2, 0). It maps its operation mode OM-1 to OM-13 to one of them (proposal in the report XL300-CSS-RPT-001, section 6.6: OM-13 standby, OM-1 manual, OM-2 to OM-10 autonomous). `autonomy_status` is optional with the same values; when the TMS does not send it, css repeats `control_mode`. Without any `control_mode` css uses the mode of the last `SET_MODE` that the TMS accepted. The XML has two number sets: the command `SET_MODE` carries MAV_MODE (0 standby, 1 manual, 2 semi-auto, 3 auto, 4 PLC), the report carries AUTONOMY_STATUS (0 unknown, 1 manual, 2 autonomous, 3 standby); css translates between them (TC-CSS-V-71) and the HEARTBEAT `custom_mode` carries the MAV_MODE number. Keys of the report that are not in this table (for example `nav`) are ignored.

### 2.2 `HEALTH` (HEALTH_STATUS_DATA)

Keys: `ins`, `ctd`, `svp`, `current_meter`, `oas`, `fls`, `masss`, `cameras`, `eoir`, `esm`, `tas`, `fas`. Value: the component state as an integer, or a boolean (`true` = 1, `false` = 0):

| Value | Meaning |
|---|---|
| 0 | UNKNOWN |
| 1 | OK |
| 2 | DEGRADED |
| 3 | FAULT |
| 4 | OFFLINE |
| 5 | STANDBY |

### 2.3 `PROPULSION` (PROPULSION_STATUS)

Keys: `thruster1`, `thruster2`, `fin1` .. `fin6`, `propeller`. Same values as `HEALTH`.

## 3. Command results, TMS to ROC (`"t": "CMD_RESULT"`)

The TMS answers every ROC command (section 4) with `CMD_RESULT`; css turns it into `COMMAND_ACK` (MavlinkGateway.cpp, `resultOf` and `onAdu`; tests TC-CSS-V-15, V-17, V-20, V-73).

| Key | Type | Meaning |
|---|---|---|
| `t` | `"CMD_RESULT"` | |
| `msg` | number | `message_id` of the uplink message that carried the command. **Required**: it is how css finds the command, keeps its time-out and, for `SET_MODE`, the mode. Without `msg` css answers by the command name (`cmd`) to the last ROC, with no time-out and no mode change (TC-CSS-V-20b). |
| `result` | string | the word, see the table below |
| `cmd` | string | the command name of section 4 (used only when `msg` is missing) |
| `detail` | string | free text; **not sent to the ROC** (COMMAND_ACK has no text), css writes it to its log when the result is not an acceptance |
| `progress` | number 0..100 | only with `IN_PROGRESS`; sent as the progress of COMMAND_ACK, else 255 (unknown) |

**The words** (anything else is `FAILED`; the word is case sensitive):

| `result` | COMMAND_ACK result | Final? |
|---|---|---|
| `ACCEPTED`, `DONE`, `OK`, `COMPLETED` | ACCEPTED | yes |
| `IN_PROGRESS`, `RECEIVED`, `STARTED` | IN_PROGRESS | **no**: the command stays open |
| `REFUSED`, `REJECTED`, `DENIED` | DENIED | yes |
| `UNSUPPORTED` | UNSUPPORTED | yes |
| `BUSY`, `TEMPORARILY_REJECTED` | TEMPORARILY_REJECTED | yes |
| `FAILED`, `TIMED_OUT`, any other text | FAILED | yes |

**One answer or two.** A command that finishes later (START, a long recovery, release of a session): send `IN_PROGRESS` (or `RECEIVED`) at once, with `progress` if known, and one final result (`DONE`, `FAILED`, ...) with the same `msg` later. css sends a COMMAND_ACK for each. Every `IN_PROGRESS` restarts the command time-out (`mavlink.command_timeout_s`, 10 s): send one at least every 10 s while the command runs, or css answers FAILED itself and ignores the final result. After a **final** result the command is closed: a second final result (for example `ACCEPTED` first and `DONE` later) sends **no second COMMAND_ACK**; css writes a record "no open command" (TC-CSS-V-20, V-73b). So `ACCEPTED` means "done or no further news": use `IN_PROGRESS` for "received, working". A late failure after a final `ACCEPTED` can only be reported to the ROC as an `EVENT` or `ALARM` (section 9).

- A `SET_MODE` that the TMS accepts (final `ACCEPTED`) changes the mode of the HEARTBEAT and of OVERVIEW_DATA only if the STATUS report does not state it (TC-CSS-V-15, V-71b); `REFUSED` keeps the mode.
- If the TMS does not answer in `mavlink.command_timeout_s`, css sends `COMMAND_ACK FAILED` itself and records `ROC_CMD_TIMEOUT` (TC-CSS-V-19, V-64).
- Class: P1 and **acknowledged true**: css delivers an acknowledged unit on a MAVLink channel as soon as it is sent (TC-CSS-V-61), but the TMS cannot know the active channel (see 8.4) and on a unified channel the result must reach the ROC. The result of a command that css delivered as P0 (`mavlink.safety_command_class` P0) is P0.

## 4. Commands, ROC to TMS (`"cmd"`)

Delivered on `uplink` with `authenticated` set by css: with `mavlink.authentication` `signing` a frame that is not correctly signed is rejected by css and never reaches the TMS (TC-CSS-V-43, V-45, V-46), with `trusted` it is delivered with `authenticated` true, with `none` it is delivered with `authenticated` **false** (TC-CSS-V-48). **The TMS must act only on messages with `authenticated` true** and answer the others with `CMD_RESULT` `REFUSED`, detail "not authenticated", `msg` set (css does not do this itself: it forwards).

| `cmd` | From (MAVLink) | Other keys | Priority |
|---|---|---|---|
| `SET_MODE` | `MAV_CMD_DO_SET_MODE` (176), `param1` | `mode` (`STANDBY`, `MANUAL`, `SEMI_AUTO`, `AUTO`, `PLC`), `mode_id` (MAV_MODE 0..4) | P1 |
| `START` | `MAV_CMD_MISSION_START` (300) | `first_item`, `last_item`, `on_end` | P1 |
| `ABORT` | `MAV_CMD_MISSION_ABORT` | `action` (0 hovering, 1 surfacing, 2 emergency surfacing) | P1 (see warning) |
| `HOLD` | `MAV_CMD_REQUEST_ACTION`, hovering | none | P1 |
| `FLOAT` | `MAV_CMD_REQUEST_ACTION`, floating | none | P1 |
| `SURFACE` | `MAV_CMD_REQUEST_ACTION`, surfacing | none | P1 |
| `GOTO` | `MAV_CMD_REQUEST_ACTION`, go to waypoint | `radius_m`, `speed_mps`, `lat`, `lon`, `alt_m` | P1 |
| `SHUTDOWN` | `MAV_CMD_SHUTDOWN` | `what` (`param2` of the XML, labelled "Autopilot") | P1 (see warning) |
| `DROP_WEIGHT` | `MAV_CMD_DROP_WEIGHT` | `action` (1 release, 2 hang up; `dw` of the XML) | P1 (see warning) |
| `SEMI_AUTO` | `SEMI_AUTO_DATA` (50153), only while the mode is SEMI_AUTO | `heading_deg`, `speed_mps`, `depth_m`, `time_s` | P1 |
| `MISSION_LOAD` | mission file by MAVLink FTP | `file` (file name), `mission` (the JSON object of the file) | P1 |

- **Warning: class of ABORT, SHUTDOWN and DROP_WEIGHT.** UMS-SD-003 6.5 lists "abort / return commands" under P1 (C2), so css forwards these three as P1 (`mavlink.safety_command_class`, default `P1`). They are safety actions and ideally belong in P0: a P0 item is never discarded under load, is still allowed in every LoC stage and during an SES override, and pre-empts everything else. With P1 they can wait behind other P1 traffic and are not allowed in the stages in which only P0 is. Reception of P0 and P1 is always on, so the vehicle still hears them in a LoC stage, but a P1 answer (COMMAND_ACK) after LoC-T1 would not be sent. Change request CR-CSS-01 asks for P0; when the SD and SAD are changed, set `mavlink.safety_command_class` to `P0` (no code change, TC-CSS-V-69). The TMS must not assume either class and must answer these commands at once.
- **SEMI_AUTO and PLC.** Semi-Auto (supervised) is not available at platform level: the TMS answers `SET_MODE` with `mode` `SEMI_AUTO` with `CMD_RESULT` `REFUSED` (the ROC sees `COMMAND_ACK` DENIED) and does not change the mode. `PLC` has no meaning for the ROC; the TMS should refuse it too until it is defined. The CSS forwards both commands unchanged and leaves the decision to the TMS.
- A `SEMI_AUTO_DATA` received in another mode is dropped by css (record only), it never reaches the TMS.
- A command that css cannot map (unknown `MAV_CMD`, unknown action) is answered with `COMMAND_ACK` (denied or unsupported) by css; the TMS does not see it.
- `SET_MESSAGE_INTERVAL` and `REQUEST_MESSAGE` are handled in css and are not forwarded (TC-CSS-V-28 to V-34).
- **What css forwards is a command of the ROC XML and nothing else.** The TMS commands that the XML cannot generate (`RETURN_HOME`, `SKIP_WAYPOINT`, `DOCK`, `COMM_WINDOW`, `EXPORT_LOGS`, `RESUME`, `ENTER_MAINTENANCE`, `EXIT_MAINTENANCE`, `RELEASE_SESSION` with `session_id`) cannot be produced by css from a MAVLink frame and stay out of this schema. On SATCOM, 4G and the acoustic channels css delivers whatever payload arrives in the unified packet unchanged on `uplink` (with `channel` and `authenticated` = the packet passed decryption, TC-CSS-C-45), without reading it; whether a ROC will ever send such commands there is part of the undecided ROC link protocol of those channels (open point OP-02). `SET_MODE` with `mode` `STANDBY` is producible (MAV_MODE 0).
- **FLOAT, SURFACE, GOTO, SHUTDOWN, DROP_WEIGHT** are ROC commands (REQUEST_ACTION actions floating, surfacing, go to waypoint; SHUTDOWN; DROP_WEIGHT) that the TMS may not have today. css cannot answer them for the TMS: they are either new commands to implement, or the TMS answers `REFUSED` (with a reason in `detail`) or `UNSUPPORTED` where the platform has no such function. Both are accepted and shown at the ROC as DENIED or UNSUPPORTED (TC-CSS-V-17, V-73a).
- **ABORT.action** (ABORT_TYPE: 0 hovering, 1 surfacing, 2 emergency surfacing): css forwards the number only (TC-CSS-V-07, V-72d). What each one does on the platform is a decision of the TMS and systems engineering; a proposal: 0 hold position (HOLD), 1 surfacing recovery, 2 emergency surfacing request to the Platform Controller.
- **Mission file.** The planner file must be one JSON object. css does not check its content. The compact text of `{"cmd":"MISSION_LOAD","file":...,"mission":...}` must fit `mavlink.uplink_unit_bytes` (default and maximum 4096 bytes), otherwise css refuses the upload (`MISSION_TOO_LARGE`, OP-CSS-14). css also stores the file in `mavlink.mission_dir`.

## 5. Examples

TMS to ROC, `priority` 2, `acknowledged` false:

```json
{"t":"STATUS","mission":"BENCH","phase":"TRANSIT","wp":2,"total_wp":6,"lat":13.2,"lon":74.8,"depth":12.5,"soc":80,"battery_voltage_v":52.4}
{"t":"HEALTH","ins":1,"ctd":1,"svp":1,"fls":0}
{"t":"PROPULSION","thruster1":1,"thruster2":1,"fin1":1,"propeller":1}
```

ROC to TMS (`uplink`, `authenticated` true) and the answer:

```json
{"cmd":"SET_MODE","mode":"AUTO","mode_id":3}
{"t":"CMD_RESULT","msg":17,"result":"ACCEPTED"}
```

(`msg` 17 is the `message_id` of the uplink message above.)

## 6. Rules for changing the schema

- Adding an optional key is compatible: a receiver ignores keys it does not know.
- Renaming or removing a key, changing a unit or a value, or a new meaning for a type is a break. Both sides change together, this document and `css_core_test` / `css_mav_test` with it.
- The mapping is covered by `tests/css_mav_test.cpp` (`TC-CSS-V-nn`) and by the bus self test `selftest_mavlink.sh`; the bench page of `css_tester` ("TMS report to the MAVLink gateway") sends any of these reports.

## 7. What css does not do with the payload

On a unified channel (SATCOM, 4G, acoustic) css neither reads nor changes the payload. On a MAVLink channel it reads only the keys of this document and does not validate ranges: a value is cast to the MAVLink field type (a negative `soc` or `depth` outside the range of the type is not rejected). Range checks belong to the TMS.

## 8. Priority classes (design decision, version 2)

The class of an item is set by what happens at the ROC when the item is missing, not by the subsystem that produced it. The class is carried by `CommsRequest.priority` (TMS to ROC) and `UplinkMessage.priority` (ROC to TMS). The classes are those of UMS-SD-003 6.5; the table is the first agreed assignment and will be refined.

### 8.1 TMS to ROC

| Item (`t`) | Class | Acknowledged | Rate or trigger | Newer replaces older | ROC XML message today |
|---|---|---|---|---|---|
| `EMERGENCY` distress / emergency message | P0 | no, repeated by css under an override | on event, repeat period | yes | none |
| `ALARM` critical fault (flooding, power-critical, recovery cue) | P0 | yes | on event | no | none |
| `POS` last known position (minimal) | P0 | no | every 30 to 60 s | yes | none (a slice of OVERVIEW_DATA) |
| link heartbeat (css) | P0 | no | 1 s | n/a | HEARTBEAT |
| `CMD_RESULT` of a P0 command | P0 | yes | on event | no | COMMAND_ACK |
| `CMD_RESULT` of any other command | P1 | yes | on event | no | COMMAND_ACK |
| `EVENT` state change, waypoint reached, mission loaded or ended | P1 | yes | on event | no | none |
| `STATUS`, `ENERGY`, `PHASE`, `WAYPOINT` (the vehicle picture) | **P1** | no | about 1 Hz | yes | OVERVIEW_DATA |
| `HEALTH` sensor and payload health | P2 | no | 0.2 Hz and on change | yes | HEALTH_STATUS_DATA |
| `PROPULSION` | P2 | no | 0.2 Hz and on change | yes | PROPULSION_STATUS |
| `CONTACT`, `SUMMARY` contact reports, situation summaries | P2 | optional | on event | no | none |
| `FILE` / `LOG` bulk data, software, configuration | P3 | yes | on demand | no | FTP (MAVLink) |

### 8.2 ROC to TMS

| Item (`cmd`) | Class |
|---|---|
| `SET_MODE`, `START`, `HOLD`, `FLOAT`, `SURFACE`, `GOTO`, `SEMI_AUTO` | P1 |
| `ABORT`, `SHUTDOWN`, `DROP_WEIGHT` | P1 today (UMS-SD-003 6.5), ideally P0: see the warning in section 4 |
| `MISSION_LOAD` (mission file, FTP) | P3 |

### 8.3 Rules for the TMS

1. **Complete snapshots.** A `STATUS`, `HEALTH` or `PROPULSION` report carries every field of its group, each cycle, with the time of the data (`time_us`, UTC microseconds). A value that is not known is listed in `"unknown": ["key", ...]` and is sent to the ROC as NaN (or 0 when `mavlink.unknown_as_nan` is false); it is never left out silently and never an old value presented as new. The TMS is the only place that knows the age of each source (NSS, PCS, ...).
2. **Expiry.** Set `window_end_us` on periodic reports to the data time plus a maximum age (suggested: twice the period). css enforces it for every unit that has one: a unit whose window is over on arrival is dropped, and a queued one is removed when its window ends (CssCore.cpp request intake and `deliveryTimers`; TC-CSS-C-44). css does not derive or check any period. Events, command results and alarms get no `window_end_us`.
3. **Replace.** A newer periodic report of the same type replaces an older one of the same class that has not been sent yet (`STATUS`, `ENERGY`, `HEALTH`, `PROPULSION`, `POS`, `NC_POS`, `NC_STATE`; the list is `replace_types` in the css configuration). Events, command results, alarms and acknowledged units are never replaced, and a unit that is already being sent in fragments is kept. So the TMS may publish at its own rate; a slow or absent channel does not build a queue of old snapshots. A replaced `STATUS` is lost completely, which is why a `STATUS` is a complete snapshot (rule 1).
4. **Rates.** The TMS publishes each report at its own period; css reduces the rate to the interval that the ROC asked for with `SET_MESSAGE_INTERVAL` and never sends faster than the TMS publishes (TC-CSS-V-28 to V-32). css expects no particular period; a STATUS every 300 s works but is useless for an operator console, see 8.4.
5. **Units.** SI units as in the tables of section 2. The conversion to the units of the XML (mV, cA) is done by css.
6. **Names.** The keys follow the field names of the ROC XML where they exist (see the report XL300-CSS-RPT-001, section on the XML to DDS relation).
7. **Send what should reach the ROC.** The TMS sends every item that it considers useful for the ROC, with its class, also the items of section 9 for which the XML has no message yet. css forwards what the XML covers and counts the rest as "no MAVLink message" (OP-CSS-13); the list of these items becomes the change request to the ROC side.

### 8.4 Rates by channel

The TMS can know the active channel: `xl300/comms/active_channels` (`comms.ActiveChannelSelection.channels`, state topic, subscribers tms and pcs in the contract). Suggested families:

| Active channel | Send | Period |
|---|---|---|
| WIFI, ETHERNET, RF_MESH (MAVLink) | `STATUS` (and `ENERGY`, `PHASE`, `WAYPOINT` as they change), `HEALTH`, `PROPULSION` | STATUS 1 s, HEALTH and PROPULSION 5 s and on change |
| SATCOM, CELLULAR_4G | `NC_POS`, `NC_STATE`, `NC_ALARM` (section 10); no `STATUS` (about 250 bytes of JSON do not fit a 256-byte packet at 2.4 kbit/s) | NC_POS 60 s, NC_STATE 300 s |
| ACOUSTIC_1, ACOUSTIC_2 | `NC_POS`, `NC_ALARM`; `NC_STATE` at a long period | NC_POS 60 s or longer (slot length), NC_STATE 600 s |
| none | nothing periodic (units would only queue; css keeps only the newest of each type) | |

**P2 reports in harbour.** The TMS holds P2 items (HEALTH, PROPULSION, CONTACT, SUMMARY) back unless a communication window is open (existing TMS traffic policy; UMS-SD-003 6.5: P2 is throttled or deferred under the discretion policy). The window is open today only when the PC reports surfaced and a mast deployed (`tms` CommsPlan), but the antennas of Wi-Fi, RF, cellular and SATCOM are on a fixed mast that nobody operates (contract DEC-43), so no mast state exists for them and the window never opens by that rule: in harbour these reports do not leave. The window for the fixed mast needs the vehicle surfaced only. css permits P2 in nominal operation. Proposal: in harbour and standby (OM-1, OM-13) on a MAVLink channel the TMS treats the channel as a sustained, high-rate link (UMS-SD-003 6.4, CM-1) and does not hold P2 back; open point OP-CSS-22.

Events, alarms, command results and the emergency payload are sent on every channel. css never changes a rate by channel itself (a per-channel minimum interval in css is backlog item CSS-B6); the ROC can only slow the MAVLink telemetry with `SET_MESSAGE_INTERVAL`, which css applies and the TMS does not see.

### 8.5 Suggested DDS sources for the TMS reports

Topic names are `xl300/<owner>/<object>` (contract xl300-dds-v3 3.10.x). Fields with no source go into `"unknown"`. The TMS confirms or corrects this table; it is a proposal from the contract model, not a tested mapping.

| Report keys | Topic and field | Remarks |
|---|---|---|
| `lat`, `lon`, `depth`, `altitude`, `speed`, `heading`, `roll`, `pitch` | `xl300/nss/state` (`nss.NavState`): `position`, `depth`, `altitude`, `body_speed_mps` or `speed_over_ground`, `heading`, `roll`, `pitch`; validity in `position_validity`, `depth_validity`, `altitude_validity`, `attitude_validity` | invalid value: key in `unknown` |
| `sog`, `cog` | `nss.NavState.speed_over_ground`, `course_over_ground` | |
| `vel_e`, `vel_n` | `nss.NavState.velocity_ned` (`Vector3`: north, east, down), `velocity_validity` | |
| `water_temp`, `salinity`, `sound_velocity`, `water_density` | `xl300/nss/environment` (`nss.NavEnvironment`): `water_temperature`, `salinity` (PSU), `sound_velocity`, `density`; `validity` | the XML unit of salinity is '%': to be agreed (CR-ROC-06) |
| `current_speed`, `current_direction` | `xl300/currentmeter/measurement` (`currentmeter.WaterCurrent`): speed of `flow_body`, `flow_bearing`; `validity` | no value in nss/environment; confirm the meaning of `speed_through_water` against the current speed |
| `soc`, `soh`, `rem_cap_kwh`, `endurance_total_min` | `xl300/epds/energy` (`epds.EnergyState`): `soc`, `soh`, `available_energy` (Wh, divide by 1000), `endurance` (h, times 60 for the remaining minutes) | `full_cap_kwh` and `battery_rem_capacity_ah` have no source: `unknown` |
| `battery_voltage_v`, `battery_current_a`, `battery_temp_c`, `charging` | `xl300/epds/battery` (`epds.BatteryBank`, one per `bank_id`): `pack_voltage`, `current`, `temperature_max`, `state` (DISCHARGING 1, CHARGING 2, IDLE 3, other 0) | aggregate the banks (voltage mean, current sum, temperature maximum); also `xl300/pss/status` has `battery_voltage`, `battery_current` |
| `battery_health` | `epds.EnergyState.band` and `validity`, `BatteryBank.fault_flags` | mapping to HEALTH_STATUS (1 nominal, 2 degraded, 3 fault) is the TMS decision |
| `ins`, `ctd`, `svp`, `current_meter` (HEALTH) | `xl300/nss/source_health` (`nss.NavSourceHealth`, key `source`): `INS`, `CTD`, `SVP`, `CURRENT_METER`; `status` | SourceStatus to COMPONENT_HEALTH: OK 1, DEGRADED 2, FAULT 3, TIMEOUT 4, NO_DATA 0, DISABLED 5 |
| `fls` | `xl300/mps/payload_status` (forward-looking sonar), else `nss.NavSourceHealth` `SBES_FWD` | |
| `masss`, `eoir`, `esm`, `tas`, `fas` | `xl300/mps/payload_status` (mission payload status, one sample per payload; confirmed by the TMS session) | state to COMPONENT_HEALTH by the TMS |
| `cameras`, `oas` | no source | `unknown` |
| `thruster1`, `thruster2` | `xl300/thruster/feedback` (`thruster.ThrusterFeedback`, `thruster` THR_FORE, THR_AFT): `validity`, `link_ok`, `overload`, `stall`, `over_temperature`; or `xl300/mnss/effector_health` | OK 1, DEGRADED 2 (overload, over-temperature), FAULT 3 (stall), OFFLINE 4 (no link) |
| `fin1` .. `fin6` | `xl300/hss/plane_position` (`hss.PlanePosition`, key `plane`: FIN_PU, FIN_SU, FIN_PL, FIN_SL, BOWFIN_P, BOWFIN_S): `stalled`, `mode`, `validity`; or `xl300/mnss/effector_health` | the order fin1 to fin6 against the six planes is to be fixed with the ROC team |
| `propeller` | `xl300/pss/status` (`pss.PropulsionStatus`): `health` (OK, DERATED, LIMITED, FAILED), `enabled` | OK 1, DERATED or LIMITED 2, FAILED 3 |
| `mission`, `phase`, `wp`, `total_wp`, `completed_wp`, `leg`, `progress_pct`, `runtime_s`, `control_mode` | the TMS own state (`xl300/tms/mission_context`, `waypoint_request`); the platform operation mode from `xl300/pcs/vehicle_state` | |

## 9. Reports without a MAVLink message (draft v1)

css does not send these on a MAVLink channel today (the XML has no message); it sends them in the unified packet on the other channels. The keys are the proposal for the future messages.

| `t` | Class | Keys |
|---|---|---|
| `ALARM` | P0 | `id` (number), `code` (text, up to 24 characters), `severity` (`WARNING`, `CRITICAL`), `text` (up to 80 characters), `active` (true raised, false cleared), `time_us` |
| `EMERGENCY` | P0 | `cause` (text), `lat`, `lon`, `depth`, `soc`, `text`, `time_us` |
| `POS` (css updates the position fields of OVERVIEW_DATA from it: `lat`, `lon`, `depth`, `mode_id` as `control_mode`; TC-CSS-V-74) | P0 | `lat`, `lon`, `depth`, `mode_id` (control mode as the AUTONOMY_STATUS number: 0 unknown, 1 manual, 2 autonomous, 3 standby), `time_us` |
| `EVENT` | P1 | `code` (text, up to 24 characters), `text` (up to 80), `wp` (optional), `time_us` |
| `CONTACT` | P2 | `id`, `class` (text), `lat`, `lon`, `bearing`, `range_m`, `confidence_pct`, `time_us` |
| `SUMMARY` | P2 | `text` (up to 200 characters), `time_us` |
| `FILE` | P3 | `name`, `size`, `offset`, `data_b64` (a chunk) |

## 10. Narrow channels, first version (draft v1)

**Version 1 is frozen for the TMS implementation** (keys, types and sizes below). It carries `"v":1` so that a later version can be told apart; a change that is not additive is a new `v`.

SATCOM (MTU 256 bytes, 2.4 kbit/s) and the acoustic channels carry the unified packet, not MAVLink, and OVERVIEW_DATA (186 bytes) is too large for them. The TMS therefore also sends short reports whose full JSON text fits about 100 bytes, so that one packet carries one report and the ROC side can decode them without the MAVLink XML. The same `t` and class rules apply; css sends them on the narrow channels only (on a MAVLink channel they have no message and are not sent).

| `t` | Class | Keys (short) | Example |
|---|---|---|---|
| `NC_POS` | P0 | `v` (1), `la`, `lo` (deg, 5 decimals), `d` (depth, m, 1 decimal), `m` (control mode: AUTONOMY_STATUS number 0 to 3), `ts` (UTC s) | `{"t":"NC_POS","v":1,"la":13.20000,"lo":74.80000,"d":12.5,"m":2,"ts":1794325084}` |
| `NC_STATE` | P1 | `v` (1), `ph` (phase **name as text**, up to 15 characters, same text and cut as `phase` of STATUS), `wp`, `soc` (%, integer), `h` (health summary 0 unknown, 1 nominal, 2 degraded, 3 fault), `ts` | `{"t":"NC_STATE","v":1,"ph":"TRANSIT","wp":2,"soc":80,"h":1,"ts":1794325084}` |
| `NC_ALARM` | P0 | `v` (1), `c` (code, up to 16 characters), `s` (severity 1 warning, 2 critical), `a` (1 raised, 0 cleared), `ts` | `{"t":"NC_ALARM","v":1,"c":"FLOOD_1","s":2,"a":1,"ts":1794325084}` |

Each report is under 110 bytes. The field choice, the rates (section 8.4) and an encoding more compact than JSON are open points that will be revised with the ROC side as version 2; version 1 is what the TMS implements now.

## 11. Next step: typed topics

JSON in a byte string is hard to track: no field is visible in the IDL, a typo only shows at run time, and the units are in prose. The planned replacement is typed contract topics for the same content: a report topic per type (`overview`, `health`, `propulsion`) and a command topic with a typed command and a typed result, with units and bounds in the model like every other topic of `xl300-dds-v3`. css would map the typed fields to MAVLink exactly as above, and the TMS would stay free of MAVLink. The key names and units in this document are chosen so that they can become the field names of that contract. The decision and the contract change (CR-DDS) are open.

## 12. ROC TBSS commands and TBSS telemetry (draft D04, CR-DDS-42 / 43, DEC-46)

Decision of 26 Nov 2026: the ROC TBSS commands go **ROC <-> css <-> PCS -> TBSS**, the TMS is not in the path. The ROC uses Wi-Fi and the RF mesh for them; the slow links (SATCOM, cellular, acoustic) are a css / TMS / PCS matter. css translates the command into the typed request `comms.TbssRequest` on `xl300/comms/tbss_request` (contract 3.12.0); the PCS gates it (only in its mode OM-13, or DEBALLAST and STOP in emergency mode) and answers on `xl300/pcs/command_status`; css returns that answer to the ROC. css itself sends the TBSS telemetry items below (they do not come from the TMS). Code: `src/core/TbssRoc.cpp`; tests TC-CSS-T-01 .. T-14, M-70 .. M-73.

### 12.1 Commands, ROC to PCS (`"cmd"`)

| `cmd` | Class | Keys | TbssRequestKind | MAVLink (proposal, OP-CSS-26) |
|---|---|---|---|---|
| `BALLAST` | P1 | - | BALLAST | COMMAND_LONG 50195, param2 = 1 |
| `DEBALLAST` | P1 | `section` 0 .. 4 (MBT group, 0 = all; default 0) | DEBALLAST, `section_id` | param2 = 2, param3 = MBT group |
| `VBT_WATER_IN` | P1 | - | VBT_WATER_IN | param2 = 3 |
| `VBT_WATER_OUT` | P1 | - | VBT_WATER_OUT | param2 = 4 |
| `VBT_NOSE_UP` | P1 | - | VBT_NOSE_UP | param2 = 5 |
| `VBT_NOSE_DOWN` | P1 | - | VBT_NOSE_DOWN | param2 = 6 |
| `STOP_BALLAST` (alias `STOP_TBSS`) | **P0** | - | STOP | param2 = 7 |
| `RESET_TBSS` (alias `RESET_BALLAST`) | P1 | - | RESET | param2 = 8 |

- Class: STOP_BALLAST is P0 like the stop of a safety action (CR-CSS-01 / OP-CSS-19 context): never discarded, allowed in every LoC stage and under an SES override; the others are P1.
- `TbssRequest` fields: `command.command_id` = the uplink message id (a unified packet gets its own id from 0xA0000001), `command.issuer` = COMMS, `command.expiry_time_us` = reception + `tbss.request_expiry_s` (10 s), `kind`, `section_id` (DEBALLAST only, else 0), `channel` (receiving channel), `authenticated` (as for the TMS commands: the PCS rejects an unauthenticated request with NOT_AUTHENTICATED), `priority`.
- css refuses before the PCS (CMD_RESULT REFUSED, COMMAND_ACK DENIED): a DEBALLAST `section` outside 0 .. 4, a MAVLink request outside 1 .. 8. With `tbss.enabled` false every TBSS command is answered UNSUPPORTED.
- A TBSS command is never delivered to the TMS on `xl300/comms/uplink`. The same JSON in a unified packet (SATCOM, cellular, acoustic) is translated the same way.
- MAVLink: the ROC dialect has no TBSS command. css takes `COMMAND_LONG` with the command id `mavlink.tbss_command_id` (50195 proposed; param1 time_unix_usec as the other XL300 commands, param2 the request, param3 the MBT group) until the ROC team adds it to `common.xml` (OP-CSS-26).

### 12.2 Answer of the PCS, to the ROC (`CMD_RESULT`, section 3)

| `xl300/pcs/command_status.state` | `result` | MAVLink COMMAND_ACK | Open |
|---|---|---|---|
| RECEIVED, ACCEPTED, EXECUTING | `IN_PROGRESS` (+ `progress`) | IN_PROGRESS, progress 0 .. 100 or 255 | yes |
| COMPLETED | `COMPLETED` | ACCEPTED | no |
| REJECTED | `REFUSED`, `detail` = PCS reason (NOT_PERMITTED, EXPIRED, NOT_AUTHENTICATED, INVALID, TBSS_REJECTED ...) | DENIED | no |
| TIMED_OUT | `TIMED_OUT` | FAILED | no |
| FAILED, CANCELLED, SUPERSEDED, OVERRIDDEN_BY_SES | `FAILED`, `detail` = state and reason | FAILED | no |

Example: `{"t":"CMD_RESULT","msg":12,"cmd":"BALLAST","result":"IN_PROGRESS","tbss_state":"MBT_BALLAST","result_param2":5,"progress":25}`

- `progress`: MBT_BALLAST `100 * (stage - 1) / stage_count`; a VBT operation `100 * run_time_s / run_time_limit_s` (at most 99); left out when not known.
- `result_param2` (COMMAND_ACK.result_param2): the TBSS state `TbssStateKind + 1` (1 POWER_ON_RESET, 3 IDLE, 4 FAULT, 5 MBT_BALLAST .. 12 SES_OVERRIDE; 0 unknown). This is the only TBSS state the ROC can show with the dialect of today (proposal, OP-CSS-26).
- While the TBSS runs the operation css repeats `IN_PROGRESS` on every change of state, sub-state or stage and every half `mavlink.command_timeout_s`, so a ballast or a VBT run longer than the command time-out stays open; COMPLETED / REFUSED / FAILED closes it. Without a final answer, and once the TBSS no longer runs the operation, the gateway answers FAILED after the time-out.
- Class of the answer: that of the command (P0 for STOP_BALLAST, else P1).

### 12.3 TBSS telemetry, css to ROC (`"t"`)

| `t` | Class | Source | Keys |
|---|---|---|---|
| `TBSS_STATE` | P1 | `xl300/tbss/state` | `time_us`, `state` (TbssStateKind name), `sub_state` (NONE, STAGE, HELD, VENTS_OPEN, VALVES_MOVING, PUMPING), `stage`, `stage_count`, `reason`, `run_time_s`, `run_time_limit_s` (0.1 s), `ballast_complete`, `ses_dominant`, `outputs_held`, `command_id`, `progress_pct` (when known) |
| `TBSS_PUMPS` | P2 | `xl300/tbss/pump_state` | `time_us`, `pumps`: [{`id` (1 VBT_Bow_Pump, 2 VBT_Aft_Pump), `state` (STOPPED, RUNNING_IN, RUNNING_OUT, FAULT, UNKNOWN), `flow` (l/min), `current` (A), `power_requested`, `powered`, `valid`}] |
| `TBSS_VALVES` | P2 | `xl300/tbss/valve_state` | `time_us`, `valves`: [{`id`, `kind` (ValveKind number, 6 VBT_TWO_POSITION), `position`, `commanded` (CLOSED, OPEN, TRANSIT, FAULT, UNKNOWN, WATER_IN, WATER_OUT), `commanded_open`, `valid`}] |
| `TBSS_TANKS` | P2 | `xl300/tbss/tank_state` | `time_us`, `tanks`: [{`id`, `kind` (MBT, VBT), `level` (%, 0.1), `isolation` (NORMAL, ISOLATED, ISOLATION_FAILED), `valid`}] |
| `TBSS_EVENT` | P1 from DEGRADED, else P2 | `xl300/tbss/event` | `time_us`, `id`, `severity` (INFO, ADVISORY, DEGRADED, CRITICAL), `category`, `code`, `text`, `active` |

Example: `{"t":"TBSS_STATE","time_us":1795000000000000,"state":"VBT_WATER_IN","sub_state":"PUMPING","stage":0,"stage_count":0,"reason":"","run_time_s":12.3,"run_time_limit_s":60.0,"ballast_complete":false,"ses_dominant":false,"outputs_held":false,"command_id":9,"progress_pct":20}`

Rates:
- **MAVLink channel active (Wi-Fi, RF mesh):** TBSS_STATE on every change (state, sub-state, stage, reason, flags) and again every `tbss.refresh_s` (5 s) while an operation runs, every `tbss.idle_refresh_s` (30 s) otherwise; TBSS_PUMPS and TBSS_VALVES on a change and with TBSS_STATE; TBSS_TANKS with TBSS_STATE and on an isolation change (the levels move all the time); every TBSS_EVENT.
- **Slow channel active (SATCOM, cellular, acoustic):** TBSS_STATE only on a change of `state`, `ballast_complete` or `ses_dominant`; TBSS_EVENT from DEGRADED; no pumps, valves, tanks, no refresh (OP-CSS-28).
- TBSS_STATE, TBSS_PUMPS, TBSS_VALVES and TBSS_TANKS are in `replace_types`: a newer one replaces one that is still waiting. TBSS_EVENT is never replaced. No TBSS_STATE while `xl300/tbss/state` is older than 3.5 s.
- **MAVLink:** the dialect has no TBSS message, so on Wi-Fi and the RF mesh these items are not sent (logged once per type, then every 100th, "OP-CSS-26"); the ROC sees the TBSS state only in COMMAND_ACK (12.2). Proposed message for the ROC XML: `TBSS_STATUS` (state, sub_state, stage, stage_count, progress, run_time, run_time_limit, ballast_complete, ses_dominant, outputs_held, pump states and power, VBT valve positions, tank levels, reason[64]) and a general alert message for TBSS_EVENT (with ALARM / EVENT of OP-CSS-13). On a unified channel the JSON goes as it is.

### 12.4 Contract notes

- `xl300/tbss/state` lists comms as subscriber (3.12.0). CR-DDS-42 also names `xl300/tbss/event` and the answer on `xl300/pcs/command_status`; the model of 3.12.0 does not list comms as subscriber of `xl300/tbss/event`, `pump_state`, `valve_state`, `tank_state` and `xl300/pcs/command_status`. css reads them all; the subscriber lists are a contract follow-up (OP-CSS-27).
