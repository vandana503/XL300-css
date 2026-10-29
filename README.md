# css

> Assumptions, open actions and items to be discussed: the table below (AS-CSS-nn) and [OPEN_POINTS.md](OPEN_POINTS.md) (OP-CSS-nn, contract findings).

_Created: 29 Oct 2026 · Created By: USW_

XL300 Communication Subsystem (CSS, contract owner `comms`) on contract xl300-dds-v3 3.6.0 (contract model `model/20_comms.yaml`), SDK image `ghcr.io/lnt-pes-ums/xl300-sdk:3.9.4-1`. Sources: SAD UMS-SAD-003 R00 V10, SD UMS-SD-003 R00V04, BLD XL300-BLD-001 (Comms LoC / SES behaviour logic), SIA XL300-COMMS-SIA-001, SRS-COM-* of XL300-SRS-001 (70 requirements). Tier A replicated application (css_a / css_b / css_c; only the ACTIVE replica writes). It carries the information between the vehicle and the ROC: it accepts data and priority only from the TMS, packetises, encrypts, selects and supervises the channels, detects loss of communication in three stages, requests the SES override at LOC-T3 and, under an SES override, becomes the emergency transmitter. It never interprets or modifies the data it carries.

## What it does
| Function (SAD) | Behaviour |
|---|---|
| COM-F1 Data transfer | `xl300/tms/comms_request` -> one priority queue with strict pre-emption, bounded in bytes. A class outside P0..P3 or a request from a party other than the TMS is rejected and logged. When full, P3 then P2 then P1 are evicted (oldest first, each eviction logged); P0 is never discarded. Received data go to `xl300/comms/uplink` only after integrity validation |
| COM-F2 Packetization | One unified packet for all channels: source, destination, packet id, sequence, priority, QoS (ack), message id, byte range, length, CRC-16. Fragmentation by byte range, so a channel change in the middle of a unit re-fragments the rest with the new packet size. Reassembly with timeout, duplicate and CRC rejection |
| COM-F3 Encryption | Payload encrypted on every wireless channel, header in the clear. Cipher behind an abstraction (the algorithm is TBD, SRS-COM-SEC-005; the shipped `TestCipher` is a placeholder with an authentication tag, **not a security mechanism**). Bypass only on the Ethernet port and only when the configuration authorises it. Cipher fault: nothing is sent in plaintext on a wireless channel, `CIPHER_FAULT` is raised |
| COM-F4 Channel manager | Classifies each channel AVAILABLE / DEGRADED / UNAVAILABLE / UNKNOWN (stale metrics are UNKNOWN, an unpowered channel is UNAVAILABLE). Policy per mode (SAD Table 2): harbour Wi-Fi, Mesh, Ethernet; surface transit SATCOM, Mesh; submerged acoustic A, B; covert none; pop-up SATCOM; recovery SATCOM, Mesh, Wi-Fi, 4G. One active channel in normal operation. A lost active channel is replaced by the next permitted one that is confirmed usable (make-before-break); a degraded one is kept for T_FB. Power requests to the PC for the channel to be used (never for a channel inhibited by the mission state or by the mast). Acoustic time sharing per unit (positioning, messaging, idle) published on `xl300/comms/acoustic_schedule`; acoustic frames only in messaging slots |
| COM-F5 LoC supervision | Clock from the later of the last end-to-end exchange (heartbeat answer or required acknowledgement) and the opening of the communication window, on the monotonic tick. Held while COMM_EXPECTED is false; an invalid or stale context counts as TRUE. LOC-T1 at T_LOC_1 (TX {P0,P1}), LOC-T2 at T_LOC_2 or when every permitted channel was UNAVAILABLE for T_FB (TX {P0}, P0 / P1 reception kept), LOC-T3 only when the PC reports the safe loiter COMPLETED, then `LOC_T3_TRIGGER` to the SES as a request, re-asserted at 1 Hz. Recovery after N_RECOVERY consecutive exchanges and T_STABLE. Messages: T_ACK, N_RETRY, FAILED raises `MSG_DELIVERY_FAILED` and a fallback request, but never LOC-T1 by itself |
| SES adapter | Authenticated assertion of `xl300/ses/override` latches the override (non-volatile store, restored after a restart), Emergency mode, permit {P0} written by `ses_adapter`. Emergency set in order (submerged acoustic A then B; surfaced SATCOM, RF, 4G, Wi-Fi), a channel not confirmed within T_ACTIVATION is failed and the next is tried; the P0 emergency payload (assertion id, causes, last valid position or NOT_AVAILABLE, never zero) repeats every T_EMERG_REPEAT on every usable channel. A second cause is recorded without restarting the sequence. SES link loss never clears the override. Only an authenticated release clears it; Recovery mode by default. Confirmation on `xl300/comms/ses_confirmation` |

## Topics
| Topic | Direction | Rate |
|---|---|---|
| `xl300/tms/mission_context` (segment, COMM_EXPECTED with validity, discretion), `xl300/tms/comms_request`, `xl300/tms/comms_schedule` | in | 1 Hz, on demand, on mission load |
| `xl300/pcs/recovery_status` (safe loiter, surfaced), `xl300/pcs/comms_command` (pop-up window) | in | on change, on demand |
| `xl300/ses/override`, `xl300/ses/state` (acknowledgement of LOC_T3_TRIGGER through `SES-LOC-T3`) | in | 10 Hz |
| `xl300/nss/state` (last valid position for the emergency payload) | in | 20 Hz |
| `xl300/usbl/modem_rx`, `xl300/usbl/health` (acoustic adaptor) | in | on reception, 1 Hz |
| `xl300/comms/supervision_state`, `traffic_permit`, `active_channels` | out | 1 Hz and on change, on change |
| `xl300/comms/channel_state` (keyed by channel), `pipeline_status`, `acoustic_schedule` (keyed by unit) | out | 1 Hz and on change |
| `xl300/comms/message_delivery` (keyed by message id), `uplink`, `event` | out | on event |
| `xl300/comms/loc_trigger` | out | on LOC-T3 entry, 1 Hz while active, clear on recovery |
| `xl300/comms/acoustic_tx`, `power_request`, `ses_confirmation` | out | on demand, on demand, on change and 1 Hz while latched |
| `xl300/comms/health` | out | 1 Hz |

The non-acoustic channels have no device interface in the contract or the SAD yet. The driver layer is `sim` (SATCOM, RF, Wi-Fi, 4G, Mesh and Ethernet simulated, with a ROC that answers heartbeats and acknowledgements, controlled by a file, see the tester) or `none` (those channels stay UNKNOWN). The acoustic channels use the acoustic adaptor (`acoustic_loopback: false`) or are simulated too (`true`, default, bench).

## Requirement status (SRS-COM-*, 70)
**51 Met, 17 Partly, 2 Pending.** Met means implemented and tested in unit / SIL scenarios (`tests/`, 87 + 40 + 22 checks); the hardware-in-the-loop verification of the SRS (T/HIL) is not done.

| Status | Requirements |
|---|---|
| Met (51) | FUN-001..005, 007..018, 020..023, SAF-001..006, 008, 009, 011..014, 016..018, IF-001, 005, 006, 008, 009, SEC-003, 005, FDIR-001..006, 008, 010 |
| Partly (17) | FUN-006 (P3 outside harbour / recovery only by configuration, no TMS authorisation topic), SEC-001 / 002 (cipher is a placeholder, algorithm TBD), SEC-004 (SES is not a subscriber of `comms/event`, only of the health), IF-002 (packet size limit only; rate and latency class not in the contract), IF-003 and IF-004 (device drivers pending, simulated), IF-011 (acoustic path not integration-tested with the acoustic adaptor), FDIR-007 (no restore / backlog policy), FDIR-009 (the set is monitored and reported, fault tolerance not proven), SAF-007 / 015 (authentication is the writer source on the safety partition), SAF-010 (energy and exposure limits not modelled), CFG-001 / 002 (version only, no content hash), LOG-001 (events carry the sample time and the writer; the configuration version is on the heartbeat), IF-007 (the contract types have no per-sample validity) |
| Pending (2) | IF-010 (ROC gateway and the link protocol, e.g. MAVLink translation), FUN-019 (channel drivers as separate tasks / processes) |

## Assumptions of the code
| ID | Assumption | Needed from |
|---|---|---|
| AS-CSS-01 | Timers default to SAD Table 4 (T_HB 5 min, T_ACK 30 s, N_RETRY 3, T_FB 2 min, T_LOC_1 30 min, T_LOC_2 2 h, T_SAFE_LOITER 30 min); the TMS replaces them from `comms_schedule`. T_EMERG_REPEAT 30 s, T_ACTIVATION 30 s, T_SES_RESPONSE 10 s, T_STABLE 60 s, N_RECOVERY 3, re-establishment interval 60 s are placeholders | Systems Engineering (baselining, SRS-COM-CFG-001) |
| AS-CSS-02 | LOC-T3 follows the PC `recovery_status.safe_loiter == COMPLETED` only (SRS-COM-IF-009); css does not run T_SAFE_LOITER itself. An absent or unknown status is "not complete" with a health fault | PC owner |
| AS-CSS-03 | The TX permit of LOC-T2 is {P0} (SRS-COM-FUN-005, SAD Table 4 text); SAD 5.3.2 says "P0 & P1". RX permit in T2 / T3 / override is P0 and P1 | SAD owner |
| AS-CSS-04 | A heartbeat is a P0 control packet and is sent on the active channel(s) in every stage (also under LOC-T2 / T3, at the re-establishment interval) because it is the probe of FDIR-005; it is not user data | CSS owner |
| AS-CSS-05 | An exchange that proves the link is a heartbeat answer or the acknowledgement of a message that asked for one (SRS-COM-FUN-021). A received data unit alone does not reset the clock | SRS owner |
| AS-CSS-06 | The surfaced / submerged emergency set is chosen from `recovery_status.surfaced` (false when no status was received) | PC owner |
| AS-CSS-07 | A release is the authenticated `override.state == NOT_ASSERTED` after an assertion; the contract has no separate release message. `RELEASING` keeps the latch | SES owner |
| AS-CSS-08 | A pop-up window opens on `pcs/comms_command` with posture POP_UP or SURFACE_WINDOW and a duration, and closes at the end or on SUBMERGED_ACOUSTIC / NONE. A new window restarts the supervision clock | PC / TMS owner |
| AS-CSS-09 | The acoustic channels share the health of the acoustic adaptor (one heartbeat for both units); quality is the integrity of the last received frame, 0.6 when no frame came within 60 s | Acoustic adaptor owner |
| AS-CSS-10 | Acoustic frames, heartbeats and emergency payloads wait for a messaging slot, also under override (never during USBL positioning) | CSS owner |

## Build and test
```bash
docker run --rm -v "<css>:/src:ro" -v "<css>/tests/results:/out" ghcr.io/lnt-pes-ums/xl300-sdk:3.9.4-1 bash /src/tests/run_tests.sh
```
| Suite | Checks | Content |
|---|---|---|
| `css_core_test` | 87 | TC-CSS-P-01..20 packet pipeline (header, encryption, CRC, pre-emption, fragmentation across a channel change, duplicates, timeout, eviction, cipher fault, bypass) and TC-CSS-C-01..67 (LoC stages and permits, safe-loiter gate, trigger and SES acknowledgement, COMM_EXPECTED hold and fail-safe, fallback exhausted, recovery, channel classification, make-before-break, policy per mode, pop-up, covert, acoustic slots, power requests, acknowledged delivery, retries, windows, uplink, override assertion, authentication, emergency sequence and payload, second cause, SES link loss, release, latch restore) |
| `css_io_test` | 40 | TC-CSS-M-01..40 configuration (valid and refused), ingest of every contract sample, publish to the contract enums, latch store, simulated drivers and ROC, one simulated minute of the core with the ROC |
| `tools/css_tester/selftest.sh` (closed loop) | 22 | TC-CSS-L-01..22 css and css_tester on the bus (domain 118): nominal, acknowledged message, uplink, channel loss, LOC-T1 / T2 / T3, trigger, SES decision, override on the surfaced set, recovery under override, restart with the latch restored, release |

Last run (29 Oct 2026, SDK 3.9.4-1, no warnings): core 87/87, io 40/40, closed-loop self test 22/22. Not yet done: hardware-in-the-loop with real channel devices, integration with the acoustic adaptor and the real TMS / PC / SES, replica failover on the bus, the cipher and ROC link protocol.

## Bench tester and viewer
`tools/css_tester` (page on port 8098, `run_tester.ps1`, README there): plays the TMS, the PC, the SES (with a decision model), the navigation, and controls the simulated channels and ROC. `support/xl300-viewers/viewers/css` (port 8116): passive monitor of everything css publishes and reads.
