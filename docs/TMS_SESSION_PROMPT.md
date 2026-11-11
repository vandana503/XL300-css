# Prompt for the TMS session: reports and commands towards the ROC through the CSS

Copy everything below the line into a new session whose working directory is `workspace-dds-v2/tms`.

---

You are working on the TMS (Task and Mission Subsystem) of the XL300 AUV, in `workspace-dds-v2/tms` (C++, DDS contract `xl300-dds-v3`, SDK image `ghcr.io/lnt-pes-ums/xl300-sdk`, GitFlow: work on a feature branch, merge into `develop`, no feature branch on the remote). Read `../tms/README.md`, `docs/CONFIG.md` and `docs/tms_algorithm.html` first to learn the layout (`src/core` has no DDS, `src/io` maps DDS to the core, tests in `tests/`).

## Background

The operator console (ROC) talks MAVLink 2. Only the **CSS** (`../css`) links the MAVLink library; the TMS must **never** link it and never build a MAVLink frame. The TMS and the CSS exchange JSON text in the opaque `payload` (at most 4096 bytes) of two topics:

- TMS to ROC: `xl300/tms/comms_request` (`tms.CommsRequest`: `message_id`, `priority` P0..P3, `destination` "ROC", `acknowledged`, `window_start_us`, `window_end_us`, `payload`);
- ROC to TMS: `xl300/comms/uplink` (`comms.UplinkMessage`: `message_id`, `priority`, `channel`, `authenticated`, `payload`).

The CSS translates the reports to MAVLink messages and the ROC commands to JSON commands. **The schema of these payloads is written in `../css/docs/TMS_PAYLOADS.md` (schema version 2 draft). It is your specification.** The reasoning, assumptions and change requests are in `../css/docs/XL300-CSS-RPT-001 R00 Draft D04.docx` (sections 5 to 9). If this prompt, the schema and the code disagree, say so and ask the user; do not guess.

## What was decided (do not re-open)

1. The vehicle picture (`STATUS`, `ENERGY`, `PHASE`, `WAYPOINT`, which become OVERVIEW_DATA) is class **P1**; `HEALTH` and `PROPULSION` are **P2**; `CMD_RESULT` is P1.
2. The ROC has four control modes: Standby, Manual (harbour / jetty), Autonomous (mission performing) and Semi-Auto (supervised). **Semi-Auto is not available at platform level: refuse `SET_MODE` with `mode` `SEMI_AUTO` (`CMD_RESULT` `REFUSED`, detail "SEMI_AUTO is not available at platform level").** Refuse `PLC` as well until the ROC defines it. You map your operation modes OM-1 to OM-13 to the ROC modes (proposal: OM-13 Standby, OM-1 Manual, OM-2 to OM-10 Autonomous, OM-11 overlay keeps the mode below it, OM-12 emergency keeps the last mode; see the report section 6.6) and send the result in `STATUS` as `control_mode` (`STANDBY`, `MANUAL`, `AUTONOMOUS`, `UNKNOWN`). If you think the mapping is wrong, say so: it is a draft.
3. The ROC commands `ABORT`, `SHUTDOWN` and `DROP_WEIGHT` arrive as **P1** (UMS-SD-003 6.5). They are safety actions and ideally belong in P0 (change request CR-CSS-01); the CSS has a switch for it. You must not rely on either class: answer them at once and at the class of the command you answer.
4. The TMS sends every item it believes should reach the ROC, with its class, also the items for which the ROC XML has no message yet (`ALARM`, `EMERGENCY`, `POS`, `EVENT`, `CONTACT`, `SUMMARY`, section 9 of the schema). The CSS forwards what the XML covers and counts the rest. Collecting what the ROC side must add is part of the project.
5. Periodic reports are **complete snapshots** of one MAVLink message each, with the data time and an `unknown` list. The TMS is the one place that knows the age of every source (NSS, PCS, EPDS, HSS, ...).
6. A first version of short reports for narrow channels (`NC_POS`, `NC_STATE`, `NC_ALARM`, section 10 of the schema) is defined and will be revised.

## What to do

First **inventory what the TMS sends today.** `src/core/TmsCore.cpp` already posts reports through `comms_.post(Prio, json)` (for example `STATUS`, `ENERGY`, `PHASE`, `WAYPOINT`, `CMD_RESULT`, `MISSION_*`, `RECOVERY`, `NO_ROUTE`, `LOG_EXPORT`, `SES_RELEASED`) and `CommsPlan.cpp` queues, retries and acknowledges them. Write down, for each type, its current class, fields, rate and trigger, and compare with the schema. Report the differences to the user before changing code.

Then implement, in small steps with tests after each:

1. **STATUS / ENERGY / PHASE / WAYPOINT as complete snapshots.** One `STATUS` per cycle (about 1 Hz) with every key of schema section 2.1 that the TMS can fill (control mode, position, attitude, speed, mission, waypoint progress, battery, ocean values), `time_us` (UTC microseconds of the data) and `"unknown": [...]` listing the keys without a valid value. Never send a stale value as if it were fresh; never leave a key out silently. Class P1. Keep the units of the schema (SI; the CSS converts to mV and cA). Take position, attitude and speed from the NSS state, energy from the EPDS topics, mission data from the TMS own state, ocean values from the NSS environment topic; confirm the sources with the user where unsure.
2. **HEALTH and PROPULSION** (P2): every key of schema sections 2.2 and 2.3 each period (0.2 Hz) and on change, values 0 UNKNOWN, 1 OK, 2 DEGRADED, 3 FAULT, 4 OFFLINE, 5 STANDBY (a boolean is accepted); `unknown` for a component without data.
3. **Expiry and replacement.** Set `window_end_us` on the periodic reports to the data time plus twice the period. Do not set it on events, alarms or command results. The CSS replaces a queued older snapshot of the same type by the newer one (it does this itself now, configuration `replace_types`); your own planner should not queue several snapshots either.
4. **Commands from the ROC** (`uplink`, schema section 4): `SET_MODE`, `START`, `ABORT`, `HOLD`, `FLOAT`, `SURFACE`, `GOTO`, `SHUTDOWN`, `DROP_WEIGHT`, `SEMI_AUTO`, `MISSION_LOAD`. **Act only on messages with `authenticated` true**; answer an unauthenticated command with `CMD_RESULT` result `REFUSED`, detail "not authenticated", and do nothing else. Answer every command with `{"t":"CMD_RESULT","msg":<message_id of the uplink>,"cmd":"...","result":"..."}`, `msg` is required. Words: `ACCEPTED`/`DONE`/`OK`/`COMPLETED` (final success), `IN_PROGRESS`/`RECEIVED`/`STARTED` (not final; send the final result later with the same `msg`, and an `IN_PROGRESS` at least every 10 s meanwhile), `REFUSED`/`REJECTED`/`DENIED`, `UNSUPPORTED`, `BUSY`, `FAILED`/`TIMED_OUT` (css maps anything else to FAILED). A second final result for the same `msg` is ignored by the CSS. Answer within 10 s (the CSS then answers FAILED itself). `CMD_RESULT` is P1 and acknowledged. `SET_MODE` with `SEMI_AUTO` or `PLC`: `REFUSED`. Use the key names of the schema (`first_item`, `last_item`, `on_end`, `action`, `what`, `radius_m`, `speed_mps`, `lat`, `lon`, `alt_m`, `heading_deg`, `depth_m`, `time_s`). `ABORT.action`: 0 hovering, 1 surfacing, 2 emergency surfacing. `DROP_WEIGHT.action`: 1 release, 2 hang up.
5. **Items without a MAVLink message** (schema section 9): `ALARM` (P0, acknowledged, on event and on clear), `EMERGENCY` (P0, repeated under an SES override), `POS` (P0, every 30 to 60 s), `EVENT` (P1, acknowledged: state change, waypoint reached, mission loaded or ended), `CONTACT` and `SUMMARY` (P2). Send them even though the ROC cannot show them yet. Keep the keys of the schema.
6. **Narrow-channel reports** (schema section 10): `NC_POS` (P0, every 60 s), `NC_STATE` (P1, every 5 min), `NC_ALARM` (P0, on event). Short keys, one packet each (about 100 bytes).
7. **Configuration.** Periods, maximum ages and the on/off of every report go into `config/` and `docs/CONFIG.md` (every key described, with `_comment` keys in the JSON like the other repos).
8. **Tests and bench.** Add unit tests (test IDs like the existing ones) for: every report type (keys, units, class), `unknown`, `window_end_us`, command handling with `authenticated` false and true, the answer time, replacement of queued snapshots. Run the whole suite on the SDK image. For a closed-loop check run `css` and the TMS on one DDS domain with a real or simulated ROC (`../css/tools/roc_sim`, or the real ROC with `../css/config/css.hils.json`); the `css_tester` can replace the TMS for a CSS-only check and shows what the TMS must send in its "TMS report to the MAVLink gateway" card.
9. **Documents.** Update `docs/CONFIG.md`, `docs/TEST_CASES.md`, `README.md`, `CHANGELOG.md`, `OPEN_POINTS.md` and `docs/tms_algorithm.html` for the changes (regenerate the PDF the way the repo does it). Controlled documents follow `.claude/skills/xl300-doc-authoring` (revision and draft in the file name, keep the previous revision, a row "Change in Rxx (from Ryy)" in the change history).

## Constraints

- Do not change `../css`. If the CSS must change, write the request in `OPEN_POINTS.md` and tell the user.
- Do not change the DDS contract (`../platform/xl300-dds-v3`) in this task. Typed topics are a later change request (CR-DDS-01).
- No MAVLink in the TMS, in code or in the build.
- The TMS core stays free of DDS (`src/core`); mapping is in `src/io`.
- Python text files on Windows: write LF, keep the line endings of the file you edit.
- Do not commit or push without being told. When told, follow GitFlow (feature branch from `develop`, merge to `develop`, `main` only for released versions).

## What to report back

1. The inventory of today's reports against the schema and the differences you found.
2. For every report: the DDS topic it takes each field from, and the fields you cannot fill yet (these go into `unknown`).
3. The rates and maximum ages you chose.
4. Anything in the schema that you think is wrong or missing (the schema and the priority table are drafts: your findings become change requests).
5. Test results (suite counts) and what you could not verify.

## Follow-up: the communication mast is fixed (contract DEC-43)

The antennas of Wi-Fi, RF, cellular 4G / 5G and SATCOM are on **one fixed mast that nobody operates**: the PC, TMS, EPDS and HSS have no deploy, retract or hold action for it, and the HSS mast topics are about other masts. For the TMS this means:

- The communication window (`CommsPlan.windowOpen`, `TmsCore.cpp` `cp.windowOpen = windowActive_ || (pcFresh_ && in.pc.surfaced && in.pc.mastDeployed)`) must need the vehicle **surfaced only**, not `mastDeployed`. With the HSS mast state in the rule the window never opens on the fixed mast, and the P2 reports (HEALTH, PROPULSION, CONTACT, SUMMARY) never leave in harbour (OPEN_POINTS A-18).
- `mastUnavailable` (hydraulic degradation: "no pop-up / mast") must not block a communication window request (`CommsPlan.cpp` `!in.mastUnavailable`): it can still block a pop-up that needs the vehicle to surface, if surfacing depends on the hydraulics, but not a mast action that does not exist.
- A pop-up window (OM-9) means: surface and use the channels of the fixed mast. A channel marked `mast_dependent` in `xl300/comms/channel_state` is usable only while the vehicle is surfaced.
- In harbour and standby (OM-1, OM-13) on a MAVLink channel send HEALTH and PROPULSION without a window (sustained high-rate link, UMS-SD-003 6.4 CM-1).
