# css - open points

_Created: 29 Oct 2026 · Created By: USW_

Assumptions, open actions and items to be discussed for the CSS component. The assumptions of the code are in the README table (AS-CSS-01..10).

## Open with other owners (OP-CSS-nn)
| ID | Item | Effect on this code | Owner |
|---|---|---|---|
| OP-CSS-01 | No device interface (ICD) for SATCOM (Iridium Certus, Inmarsat), RF, Wi-Fi, 4G, Mesh, Ethernet port and the emergency beacon: no adaptors exist for them | Driver layer is a simulation (`drivers.backend: sim`) or `none`; channel metrics, power and registration are simulated; SRS-COM-IF-004 and FUN-019 open | Comms / device owners |
| OP-CSS-02 | `xl300/usbl/health` is one heartbeat for both acoustic units; there is no per-unit link metric | Both acoustic channels share one availability; quality from the last frame integrity (AS-CSS-09) | Acoustic adaptor owner |
| OP-CSS-03 | ROC link protocol and gateway (MAVLink for telemetry and commands, SRS-COM-IF-010) and the packet CRC / cipher algorithms (SRS-COM-FUN-009, SEC-005) are TBD | Packets are opaque to the ROC side; `TestCipher` placeholder; the ROC is simulated | Systems Engineering / Programme Security Authority |
| OP-CSS-04 | **Contract finding**: `CommMode` has CM_1..CM_6 (CM_6 = Emergency); the SRS and SAD need Recovery (CM-6) and Emergency (CM-7) | Recovery is published as CM_2_SURFACE_TRANSIT; needs a contract change request (new value) | DDS contract owner |
| OP-CSS-05 | **Contract finding**: `comms/event` has no SES subscriber (tms, pcs, dls), SRS-COM-SEC-004 and LOG-001 report to SES | SES sees the faults only through `comms/health` | DDS contract owner |
| OP-CSS-06 | **Contract finding**: the contract types carry no per-sample validity (SRS-COM-IF-007) and `ActiveChannelSelection` has no data rate or latency class (SRS-COM-IF-002) | Packet size limit only | DDS contract owner |
| OP-CSS-07 | **Contract finding**: no release message of the SES (SRS-COM-SAF-015 "SES_OVERRIDE_RELEASE") and no authentication field on `ses/override` | Release is `NOT_ASSERTED` from an ses node (AS-CSS-07); authentication is the source of the sample on the safety partition | SES owner |
| OP-CSS-08 | **Contract finding**: no TMS authorisation of P3 outside harbour / recovery (SRS-COM-FUN-006) and no mission-state `COMM_EXPECTED` source other than `mission_context` | `p3_any_segment` in the configuration | TMS owner |
| OP-CSS-09 | `xl300/comms/command_status` is not published: `pcs/comms_command` is executed but not answered | PC cannot see the result of a pop-up command | CSS owner (next step) |
| OP-CSS-10 | SAD 5.3.2 (LOC-T2: P0 and P1) against SRS-COM-FUN-005 (P0) and SAD 6.2 "T_LOC_3" naming | AS-CSS-03; the SAD needs one wording | SAD owner |
| OP-CSS-11 | Emergency payload format (P0 message to recovery assets) and the energy / exposure limits of the emergency transmission are not defined | Placeholder payload: assertion id, causes, position, time | Systems Engineering / Safety |
| OP-CSS-12 | LoC timing is "to be defined channel wise" (SAD Table 4) | One set of timers for all channels | Systems Engineering |

## Not done in the code
- Restore / backlog policy after recovery (SRS-COM-FDIR-007), configuration content hash (CFG-001 / 002).
- `comms/command_status` for the PC pop-up command (OP-CSS-09).
- Replica failover on the bus; the standby keeps the supervision clock and the latch from the same inputs but this is not yet tested across nodes.
- Run with the real TMS, PC, SES and the acoustic adaptor (the tester plays them).
