# css configuration: `config/css.json`

This document describes every key of `config/css.json`: what it does, the values it accepts, and what the loader does with a value it does not accept. The file is read once at start-up by `src/io/ConfigLoad.cpp` (`fromJson`), so a change needs a restart of `css`. The common keys follow [CONFIG_STANDARD.md](../../CONFIG_STANDARD.md).

- **Format.** JSON, with comments allowed (`//` and `/* */`). The loader parses with comments enabled. Keys that start with `_` (for example `_comment`) and any other unknown key are ignored.
- **Environment overrides.** `XL300_NODE`, `XL300_NODE_AGENT` and `XL300_ROLE_SOURCE` replace the values of `node`, `node_agent` and `role_source` at start-up. `CSS_LATCH_FILE`, `CSS_MISSION_DIR` and `CSS_MAVLINK_KEY` replace `latch_file`, `mavlink.mission_dir` and `mavlink.signing_key_hex`.
- **Errors.** A value outside its range, an unknown channel or mode name, or a broken reference (for example a MAVLink medium with no link entry) makes the loader throw, and `css` does not start. The message names the key.
- **Files.** `config/css.json` is the configuration. `config/override_latch.json` is not a configuration: it is the non-volatile store of the SES override latch (SRS-COM-SAF-012), written by `css` itself. Do not edit it by hand.
- **Placeholders.** Timers, thresholds and sizes are assumptions until Systems Engineering confirms them. The `AS-CSS-nn` IDs refer to [README.md](../README.md#assumptions) and open items are in [OPEN_POINTS.md](../OPEN_POINTS.md).

- **Channel names.** `SATCOM`, `WIFI`, `CELLULAR_4G`, `RF_MESH`, `ETHERNET`, `ACOUSTIC_1`, `ACOUSTIC_2`. The old names `RF_LOS` and `MESH` (contract before 3.10.0) are read as `RF_MESH`; giving both for one entry is an error. Keys and values that start with `_` are comments and are ignored.
- **Layout.** This document describes the layout with the `media`, `sim` and `mavlink` blocks (sections 5 to 8). A file without `media` is read in the older layout (`drivers`, `mavlink.channels`); new files should use `media`.

## 1. Structure

```json
{
 "_comment": "css configuration. ...",
 "config_version": "0.1.0",
 "node": "css_a",
 "node_agent": "node_agent_a",
 "role_source": "node_agent",
 "log_level": "info",
 "latch_file": "config/override_latch.json",
 "control_period_ms": 100,
 "context_stale_ms": 3500, "channel_stale_ms": 3500, "ses_stale_ms": 2000, "startup_grace_ms": 10000,
 "reassembly_timeout_ms": 30000, "queue_capacity_bytes": 262144,
 "p3_any_segment": false, "initial_mode": "submerged", "ethernet_bypass": false,
 "node_id": 1, "roc_id": 100, "acoustic_address": 0,
 "timers":     { "t_hb_s": 300, "t_ack_s": 30, "...": "..." },
 "thresholds": { "degraded_quality": 0.4, "...": "..." },
 "policy":     { "harbour": ["WIFI", "RF_MESH", "ETHERNET"], "...": "..." },
 "emergency_set":    { "surfaced": ["SATCOM", "..."], "submerged": ["ACOUSTIC_1", "ACOUSTIC_2"] },
 "emergency_hold_s": { "SATCOM": 30, "...": "..." },
 "mtu":              { "SATCOM": 256, "...": "..." },
 "acoustic_slots":   [ { "use": "POSITIONING", "duration_ms": 2000 }, "..." ],
 "media":   { "SATCOM": { "enabled": true, "protocol": "unified", "backend": "sim" }, "...": "..." },
 "sim":     { "enabled": true, "control_file": "/tmp/css_sim.json", "...": "..." },
 "mavlink": { "enabled": true, "system_id": 1, "...": "...", "links": { "WIFI": { "platform": "192.168.0.10:1245", "roc": "192.168.0.30:1234", "learn_peer": false } } }
}
```

## 2. Top-level keys

| Key | Delivered value | Code default | Value options | Function |
|---|---|---|---|---|
| `config_version` | `"0.1.0"` | `"0.1.0"` | any string | Version of this configuration. It is reported in the heartbeat. Change it with every change of values. |
| `node` | `"css_a"` | `"css_a"` | a node instance name (for example `css_a`, `css_b`, `css_c`) | Name of this replica. Every sample names it as its source. Overridden by `XL300_NODE`. |
| `node_agent` | `"node_agent_a"` | `"node_agent_a"` | a node agent instance name | The node agent that supplies the replica role. Used when `role_source` is `node_agent`. Overridden by `XL300_NODE_AGENT`. |
| `role_source` | `"node_agent"` | `"node_agent"` | `node_agent` · `fixed_active` · `fixed_standby` | Where the replica role comes from. `node_agent` is the replicated deployment. `fixed_active` and `fixed_standby` are for the bench, with one instance and no node agent. Overridden by `XL300_ROLE_SOURCE`. |
| `log_level` | `"info"` | `"info"` | `debug` · `info` · `warn` · `error` | Log verbosity. `debug` writes one line for every item received from the TMS and the ROC and every item sent (see below), for testing; use `info` on the vehicle. |
| `latch_file` | `"config/override_latch.json"` | `"/var/lib/xl300/css/override_latch.json"` | file path | Non-volatile store of the SES override latch. Overridden by `CSS_LATCH_FILE`. The delivered path is relative, for the bench; on the vehicle use a persistent directory. |
| `control_period_ms` | `100` | `100` | integer, 20 to 500 | Control cycle of the core, in ms (one step per cycle). Other values: the loader throws. |
| `context_stale_ms` | `3500` | `3500` | integer, 2000 or more | The mission context (1 Hz) older than this is stale. Less than 2000: the loader throws. |
| `channel_stale_ms` | `3500` | `3500` | integer, 2000 or more | Channel metrics (1 Hz) older than this make the channel UNKNOWN (SRS-COM-FUN-014). Less than 2000: the loader throws. |
| `ses_stale_ms` | `2000` | `2000` | integer, 500 or more | The SES override and state (10 Hz) older than this are stale. Less than 500: the loader throws. |
| `startup_grace_ms` | `10000` | `10000` | integer, 0 to 60000 | After start, a source not yet heard is not a fault during this time. |
| `reassembly_timeout_ms` | `30000` | `30000` | integer, ms | Unified packet pipeline: an incomplete message is dropped after this time. |
| `queue_capacity_bytes` | `262144` | `262144` | integer, 4096 or more | Unified packet pipeline: size of the send queue. |
| `p3_any_segment` | `false` | `false` | `true` or `false` | `true` lets priority 3 traffic go outside harbour and recovery (TMS authorisation, SRS-COM-FUN-006). |
| `replace_types` | `["STATUS", "ENERGY", "HEALTH", "PROPULSION", "POS", "NC_POS", "NC_STATE", "TBSS_STATE", "TBSS_PUMPS", "TBSS_VALVES", "TBSS_TANKS"]` | list of report types (text, 1 to 24 characters) | Periodic report types of the TMS (payload `{"t": ...}`). A newer unit of one of these types replaces an older one of the same type and class that has not been sent yet, so no stale telemetry waits behind a slow or absent channel. Events, command results and acknowledged units are never replaced. An empty list switches the replacement off. |
| `initial_mode` | `"submerged"` | `"submerged"` | `harbour` · `surface_transit` · `submerged` · `covert` · `popup` · `recovery` | Mode until a TMS mission context or a PCS recovery status says otherwise. After a start no state is kept. Any other value: the loader throws. |
| `ethernet_bypass` | `false` | `false` | `true` or `false` | `true` sends the physical Ethernet port in plaintext. Only for a controlled interface (SRS-COM-SEC-003). |
| `node_id` | `1` | `1` | integer, 0 to 255 | Source address of the unified packet. |
| `roc_id` | `100` | `100` | integer, 0 to 255 | Destination address of the unified packet (the ROC). |
| `acoustic_address` | `0` | `0` | integer, 0 to 65535 | Remote modem address of the acoustic frames. |
| `channel_thresholds` | not written | none | object, section 4 | Per channel overrides of `thresholds`. |
| `bitrate` | not written | see below | object, channel name to bit/s | Nominal data rate reported to the pipeline as a constraint. |
| `timers`, `thresholds`, `policy`, `emergency_set`, `emergency_hold_s`, `mtu`, `acoustic_slots`, `media`, `sim`, `mavlink` | see sections 3 to 8 | | | |

Code default `bitrate`, bit/s: `SATCOM` 2400, `WIFI` 5e7, `CELLULAR_4G` 1e7, `RF_MESH` 1e6, `ETHERNET` 1e8, `ACOUSTIC_1` and `ACOUSTIC_2` 1000.

## 3. `timers`

Loss of communication (LoC) timing, in seconds (SAD Table 4, SRS-COM-CFG-001). The TMS replaces the first group when it loads a mission (`xl300/tms/comms_schedule`). The loader throws unless every timer is more than 0 (`t_stable_s` may be 0), `t_loc_2_s > t_loc_1_s`, `n_retry` is 0 to 10 and `n_recovery` is 1 to 20.

| Key | Delivered value | Function |
|---|---|---|
| `t_hb_s` | `300` | Period of the heartbeat. |
| `t_ack_s` | `30` | Wait for the acknowledgement, per attempt. |
| `n_retry` | `3` | Retries per message. |
| `t_fb_s` | `120` | Fallback time-out. |
| `t_loc_1_s` | `1800` | `LOC-T1`: time without a successful exchange before the first loss level. |
| `t_loc_2_s` | `7200` | `LOC-T2`: time before the second loss level. |
| `t_safe_loiter_s` | `1800` | Safe loiter after `LOC-T2`. The PCS reports its end. |
| `t_emergency_repeat_s` | `30` | Repeat period of the emergency message. |
| `t_activation_s` | `30` | A channel not confirmed within this time has failed. |
| `t_ses_response_s` | `10` | `LOC_T3_TRIGGER` not acknowledged within this time. |
| `t_stable_s` | `60` | Time over which the recovery exchanges must run. |
| `n_recovery` | `3` | Consecutive bidirectional exchanges for a recovery. |
| `reestablish_interval_s` | `60` | Probe interval in `LOC-T2` and `LOC-T3`. |

## 4. `thresholds` and `channel_thresholds`

Classification of a channel from its metrics. A quality below `unavailable_quality`, or a loss above `unavailable_loss_pct`, is UNAVAILABLE. A quality below `degraded_quality`, a latency above `max_latency_ms`, or a loss above `degraded_loss_pct`, is DEGRADED. `channel_thresholds` is an object with a channel name as key and the same five keys as value; a key that is left out takes the value from `thresholds`.

The loader throws unless `0 <= unavailable_quality <= degraded_quality <= 1`, `max_latency_ms > 0` and `0 <= degraded_loss_pct <= unavailable_loss_pct <= 100`.

| Key | Delivered value | Unit | Function |
|---|---|---|---|
| `degraded_quality` | `0.4` | 0 to 1 | Quality below this is DEGRADED. |
| `unavailable_quality` | `0.1` | 0 to 1 | Quality below this is UNAVAILABLE. |
| `max_latency_ms` | `5000` | ms | Latency above this is DEGRADED. |
| `degraded_loss_pct` | `20` | % | Loss above this is DEGRADED. |
| `unavailable_loss_pct` | `80` | % | Loss above this is UNAVAILABLE. |

## 5. Channel policy

### 5.1 `policy`

Channel usage per mission mode (SAD Table 2). The value is a list of channel names, in order of preference. A channel that is disabled in `media` is skipped. An unknown mode or channel name makes the loader throw.

| Mode | Delivered list | When |
|---|---|---|
| `harbour` | `WIFI`, `RF_MESH`, `ETHERNET` | Segments OM_1 and OM_13. |
| `surface_transit` | `SATCOM`, `RF_MESH` | Segment OM_2. |
| `submerged` | `ACOUSTIC_1`, `ACOUSTIC_2` | All other segments. |
| `covert` | empty | Discretion COVERT (silent). |
| `popup` | `SATCOM` | Segment OM_9, or a window from the PCS. |
| `recovery` | `SATCOM`, `RF_MESH`, `WIFI`, `CELLULAR_4G` | Segment OM_10, and after an override release. |

### 5.2 `emergency_set`

The channels used under an SES override (SAD 6.3), checked and activated in this order. A disabled channel is skipped. `surfaced` is chosen when the PCS reports that the vehicle is surfaced. The loader throws if a list is empty, also after the disabled channels are removed.

| Key | Delivered list |
|---|---|
| `surfaced` | `SATCOM`, `RF_MESH`, `CELLULAR_4G`, `WIFI` |
| `submerged` | `ACOUSTIC_1`, `ACOUSTIC_2` |

### 5.3 `emergency_hold_s`

Per channel, in seconds, 0 to 3600 (other values: the loader throws). Under an SES override a channel is activated only after it has been usable for this long, and lost only after it has been unusable for this long. The delivered file gives 30 s to each of the seven channels; a channel that is not listed uses 30 s.

### 5.4 `mtu`

Largest packet per channel, in bytes, at least 64. An acoustic channel must not exceed 1024 (`AcousticTxFrame` payload). It is not used on a MAVLink channel.

| Channel | `SATCOM` | `WIFI` | `CELLULAR_4G` | `RF_MESH` | `ETHERNET` | `ACOUSTIC_1` | `ACOUSTIC_2` |
|---|---|---|---|---|---|---|---|
| Delivered | 256 | 1400 | 1400 | 1400 | 1400 | 900 | 900 |

### 5.5 `acoustic_slots`

One cycle of the acoustic schedule (DEC-29), a list in time order. Each entry has `use` (`POSITIONING`, `MESSAGING` or `IDLE`) and `duration_ms`. At least one `MESSAGING` slot with a duration is required; any other `use` makes the loader throw.

| Delivered slot | `use` | `duration_ms` |
|---|---|---|
| 1 | `POSITIONING` | `2000` |
| 2 | `MESSAGING` | `2000` |
| 3 | `IDLE` | `1000` |

## 6. `media`

One entry per communication channel, with the channel name as the key. `_comment` is ignored.

| Key | Options | Function |
|---|---|---|
| `enabled` | `true` or `false` | `false` switches the channel off completely: no driver, no metrics, no power request, no transmission, no link, and it is taken out of every policy. A `mavlink` medium is also off when `mavlink.enabled` is `false`. Code default `true`. |
| `protocol` | `unified` · `mavlink` | `unified`: the CSS packet format. `mavlink`: MAVLink 2 to the ROC. A `mavlink` channel needs `mavlink.enabled`. Any other value: the loader throws. Code default `unified`. |
| `backend` | `sim` · `mavlink` · `usbl` · `none` | `sim`: simulated (needs `sim.enabled`). `mavlink`: the real UDP link (needs `mavlink.enabled` and an entry in `mavlink.links`). `usbl`: the acoustic adaptor (acoustic channels only). `none`: no driver, the channel is UNKNOWN. Any other value: the loader throws. |

`none` and `sim` fit **every** channel (SATCOM, Wi-Fi, RF_MESH, cellular, Ethernet and the acoustic channels): `none` is a channel without a driver (it stays UNKNOWN and is never selected), `sim` is the simulation. `usbl` fits only an acoustic channel and `mavlink` only a channel whose `protocol` is `mavlink`; anything else makes the loader throw (TC-CSS-M-59, M-59b).

| Channel | `enabled` | `protocol` | `backend` |
|---|---|---|---|
| `SATCOM` | `true` | `unified` | `sim` |
| `RF_MESH` | `false` | `mavlink` | `mavlink` |
| `WIFI` | `true` | `mavlink` | `mavlink` |
| `ETHERNET` | `false` | `mavlink` | `mavlink` |
| `CELLULAR_4G` | `true` | `unified` | `sim` |
| `ACOUSTIC_1` | `true` | `unified` | `sim` |
| `ACOUSTIC_2` | `true` | `unified` | `sim` |

## 7. `sim`

Simulated media (backend `sim`).

| Key | Delivered value | Options | Function |
|---|---|---|---|
| `enabled` | `true` | `true` or `false` | `false` turns every simulated medium off. No medium may then use backend `sim` (the loader throws). |
| `control_file` | `"/tmp/css_sim.json"` | file path | Re-read every second. It lets `css_tester` switch media and the simulated ROC. |
| `roc_answers` | `true` | `true` or `false` | The simulated ROC answers heartbeats. |
| `roc_ack` | `true` | `true` or `false` | The simulated ROC acknowledges messages. |
| `media_settings` | `SATCOM`, `CELLULAR_4G` | object, channel name to settings | Initial state of each simulated medium. A medium that is not listed is up. |

Keys of a `media_settings` entry: `up` (`true`), `quality` (0.9), `latency_ms` (200), `loss_pct` (0), and optional `roc_answers` and `roc_ack` that override the two keys above for this medium. The delivered file sets `SATCOM` `up` `true` with `quality` 0.9, and `CELLULAR_4G` `up` `true`.

## 8. `mavlink`

The MAVLink link to the ROC (SRS-COM-IF-010).

| Key | Delivered value | Code default | Options | Function |
|---|---|---|---|---|
| `enabled` | `true` | `false` | `true` or `false` | `false` turns every MAVLink medium off: no socket and no MAVLink traffic. |
| `system_id` | `1` | `1` | integer, 0 to 255 | MAVLink system id of the vehicle. |
| `component_id` | `1` | `1` | integer, 0 to 255 | MAVLink component id of the vehicle. |
| `roc_system_id` | `0` | `0` | integer, 0 to 255 | System id of the ROC. `0` accepts any sender. |
| `vehicle_type` | `12` | `12` | integer | MAVLink vehicle type. 12 is submarine. |
| `heartbeat_period_s` | `1` | `1.0` | number, more than 0 | Link heartbeat period. |
| `link_timeout_s` | `5` | `5.0` | number, more than `heartbeat_period_s` | No ROC heartbeat for this long is a failed exchange. |
| `command_timeout_s` | `10` | `10.0` | number, more than 0 | No TMS answer to a ROC command for this long gives `COMMAND_ACK` FAILED. |
| `authentication` | `"none"` | `"signing"` | `signing` · `trusted` · `none` | `signing`: MAVLink 2 signature with the shared key is required, and unsigned frames are rejected. `trusted`: unsigned frames are accepted on a controlled cable and marked authenticated, and a signature that is present must be valid. `none`: frames are never marked authenticated, so the TMS ignores the commands (telemetry still flows). The mode and the key are checked at load when a MAVLink channel is on. |
| `signing_key_hex` | a bench value | `""` | 64 hex characters (32 bytes) | The shared signing key. Normally empty in the file and given in `CSS_MAVLINK_KEY`. The delivered value is for the bench only; replace it for the vehicle. |
| `roc_heartbeat_is_exchange` | `true` | `true` | `true` or `false` | A ROC heartbeat counts as the end-to-end exchange of the supervision clock. |
| `unknown_as_nan` | `true` | `true` | `true` or `false` | Telemetry without a value is NaN (MAVLink convention). `false` sends 0. |
| `mission_dir` | `"/var/lib/xl300/css/missions"` | `""` | directory path | Mission files received by FTP are stored here. Empty: not stored. Overridden by `CSS_MISSION_DIR`. |
| `max_mission_bytes` | `8388608` | `8388608` | integer, bytes | Largest mission file. |
| `uplink_unit_bytes` | `4096` | `4096` | integer, 256 to 4096 | Largest command or mission unit passed to the TMS (contract bound 4096). Other values: the loader throws. |
| `safety_command_class` | `"P1"` | `"P0"`, `"P1"` | Class of the ROC commands `ABORT`, `SHUTDOWN` and `DROP_WEIGHT` towards the TMS. `P1` follows UMS-SD-003 6.5 (abort / return commands are C2). **Warning:** these are safety actions and ideally `P0` (never discarded, allowed in every LoC stage and under an SES override); set `P0` when the SD and SAD allow it (change request CR-CSS-01). Code default `P1`. |
| `tbss_command_id` | `50195` | `50195` | integer, 1 to 65535, not a MAV_CMD the gateway already handles (176, 300, 301, 511, 512, 50182, 50190, 50193) | MAV_CMD of the ROC TBSS command (`COMMAND_LONG`: param2 = request 1 BALLAST, 2 DEBALLAST, 3 VBT_WATER_IN, 4 VBT_WATER_OUT, 5 VBT_NOSE_UP, 6 VBT_NOSE_DOWN, 7 STOP_BALLAST, 8 RESET_TBSS; param3 = MBT group 0..4 for DEBALLAST). The ROC dialect has no TBSS command yet; 50195 is the value proposed to the ROC team (OP-CSS-26). |
| `links` | see below | none | object | One entry per MAVLink medium with backend `mavlink`. |

### 8.1 `links`

One entry per `mavlink` medium with backend `mavlink`, with the channel name as the key. A missing entry makes the loader throw. A link that cannot bind is logged and retried every 5 s.

| Key | Delivered value (`WIFI`) | Options | Function |
|---|---|---|---|
| `platform` | `"192.168.0.10:1245"` | `ip:port` | Address that this node binds: an address of this node, or `0.0.0.0`. The IP must be a dotted IPv4 address. Code default `0.0.0.0:1245`. |
| `roc` | `"192.168.0.30:1234"` | `ip:port`, or `auto` | Address of the ROC on this path. `auto` needs `learn_peer`. Code default `127.0.0.1:1234`. |
| `learn_peer` | `false` | `true` or `false` | `true` answers the source of the last datagram received, instead of the fixed `roc` address. Keep `false` with a fixed ROC. |
| `enabled` | not written | `true` or `false` | `false` leaves this link off. Code default `true`. |

Delivered links: `WIFI` on `192.168.0.10:1245` to `192.168.0.30:1234`, `ETHERNET` on `192.168.1.10:1245` to `192.168.1.30:1234`, and `RF_MESH` on `192.168.2.10:1245` to `192.168.2.30:1234`. Only `WIFI` is enabled in `media`.

### 8.2 Bench: css in Docker Desktop and the ROC on the same Windows PC

`config/css.hils.json` is the configuration for this set-up: css in a container (`--network=host`, Docker Desktop with host networking enabled), the ROC on the Windows host, WIFI as the only MAVLink link, `initial_mode` `harbour`.

| Setting | Value | Why |
|---|---|---|
| `links.WIFI.platform` | `"0.0.0.0:1245"` | **Not `127.0.0.1`.** With Docker Desktop host networking a socket bound to `127.0.0.1` cannot send to the Windows host: `sendto` fails with `Invalid argument`. css then sees every send fail, marks the link as failing (quality 0.05, UNAVAILABLE), drops the channel (`WIFI -> none`) and sends nothing at all. A socket bound to `0.0.0.0` sends and receives. |
| `links.WIFI.roc` | `"127.0.0.1:1234"` | Reaches the ROC on the Windows host from the container. The ROC (`comm.config.json`, `roc_ip` / `roc_port`) must be listening on `1234` (`netstat -ano -p udp \| findstr ":1234"` shows a line). |
| ROC `platform_ip` / `platform_port` | `127.0.0.1` / `1245` | The ROC sends to `127.0.0.1:1245` on the host; Docker Desktop forwards it to the container, where css receives it on `0.0.0.0:1245`. |

The same rule applies to every link on this set-up: bind `0.0.0.0` (or the address of the container), never `127.0.0.1`, as soon as the peer is on the Windows host. On a real vehicle, with css on the compute node and the ROC on the LAN, bind the node's own address as in section 8.1.

Further checks on this bench:

- Wi-Fi is in the `harbour` and `recovery` policies only. The tester must open a harbour segment (OM_1 or OM_13); a context with another mode (for example `CM_2_SURFACE_TRANSIT`) leaves Wi-Fi out of the policy and css has no active channel.
- css sends MAVLink only on the active channel, so the link heartbeat starts only after Wi-Fi is active. Telemetry follows when the tester (or the TMS) publishes status.
- Start the tester with `-NoCss`; the tester's own css (`config/css.json`) would otherwise run on the same DDS domain as a second ACTIVE css.
- A latched SES override (`config/override_latch.json`, `"asserted": true`) is restored at start and limits the permit to P0: release it in the tester or delete the file before a bench run.
- The start-up log must say `WIFI bound 0.0.0.0:1245 ROC 127.0.0.1:1234`, and a UDP tool in listen mode on port 1234 shows a frame about once a second.

### Debug log (`log_level` `debug`)

One line per item, prefixed `RX` (css received it) or `TX` (css sent it):

| Line | Content |
|---|---|
| `RX tms/mission_context` | the mission segment that css reads (only when it changes), for example `OM_13 standby`; the css mode follows it (OM_1 and OM_13 give HARBOUR). **Logged at `info` level too**, not only at `debug` |
| `RX tms/comms_request` | message id, class, acknowledged, window, size and the payload text (the JSON report or command result) |
| `RX tms/comms_schedule` | LoC timers received |
| `RX roc <channel>` | every MAVLink frame from the ROC: message name, sequence, system, and for COMMAND_LONG the command and parameters |
| `TX roc <channel>` | every MAVLink frame to the ROC (HEARTBEAT, OVERVIEW_DATA with position and state of charge, COMMAND_ACK with command and result, ...) |
| `TX comms/uplink` | a ROC command delivered to the TMS: id, class, channel, authenticated, payload text |
| `TX comms/supervision_state`, `active_channels`, `traffic_permit` | stage, mode and cause; the active channels; the permit with its writer (on change) |
| `TX comms/message_delivery`, `power_request`, `event` | delivery states, channel power requests, events |

The frames of the unified channels are logged as `unified packet, N bytes`.

## 8a. `tbss`

ROC TBSS commands and TBSS telemetry (CR-DDS-42, DEC-46; `docs/TMS_PAYLOADS.md` section 12). The ROC commands go to the PCS on `xl300/comms/tbss_request`, not to the TMS; the PCS answer on `xl300/pcs/command_status` goes back to the ROC.

| Key | Delivered value | Code default | Options | Function |
|---|---|---|---|---|
| `enabled` | `true` | `true` | `true` or `false` | `false`: every ROC TBSS command is answered UNSUPPORTED and no TBSS telemetry is sent. |
| `refresh_s` | `5` | `5.0` | number, 0 or more (0 = only on change) | TBSS_STATE (and pumps, valves, tanks) again after this while the TBSS runs an operation, on a MAVLink channel. |
| `idle_refresh_s` | `30` | `30.0` | number, 0 or more (0 = only on change) | The same while the TBSS is not running an operation. |
| `request_expiry_s` | `10` | `10.0` | number, 0 to 600 (0 = no expiry) | `TbssRequest.command.expiry_time_us` = reception + this; the PCS rejects a later request as EXPIRED. |

The class of the commands is fixed: STOP_BALLAST P0, the others P1. On a slow channel (SATCOM, cellular, acoustic) only state changes and alerts from DEGRADED are sent (OP-CSS-28).

## 9. Quick check

After an edit, check the file parses and the start-up messages show no error:

```bash
python -c "import json; json.load(open('config/css.json'))"
```

Note that `python` ignores the `//` comment syntax, so a file with `//` comments fails that check. Keep `_comment`-style keys if you need the check.
