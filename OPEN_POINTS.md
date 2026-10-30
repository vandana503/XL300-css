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
| OP-CSS-13 | The MAVLink dialect has no message for events, contacts, mission results, phase changes or log export (no STATUSTEXT) | Those TMS reports are not sent on a MAVLink channel (counted, logged); the phase is in OVERVIEW_DATA.mission_state. A message is needed, or the ROC reads them elsewhere | ROC software owner |
| OP-CSS-14 | A mission file above the uplink unit (4096 bytes compact JSON, `UplinkMessage.payload`) cannot reach the TMS; TMS A-02 | The FTP upload is refused (NAK) and logged; the samples of the old CSS are 1.2 .. 1.8 KB compact | TMS owner / DDS contract owner |
| OP-CSS-15 | There is no per-message acknowledgement on the MAVLink link (UDP, telemetry) | A unit that asks for an acknowledgement is DELIVERED when it is sent on a MAVLink channel; the TMS cannot tell that the ROC received it | Systems Engineering / ROC software owner |
| OP-CSS-16 | MAVLink signing authenticates, it does not encrypt (SRS-COM-SEC-001 asks for encryption on wireless channels, SEC-005 the policy of the Programme Security Authority). The ROC must sign (key management, rotation) | Authentication `signing` (default), `trusted` for a controlled cable, `none` never authenticates; no encryption on the MAVLink channels | Programme Security Authority / ROC software owner |
| OP-CSS-17 | TMS interface: the TMS does not yet send HEALTH and PROPULSION reports or the richer STATUS fields (attitude, speed, battery, water data) that fill OVERVIEW_DATA; it does not accept SET_MODE, SEMI_AUTO, FLOAT, SURFACE, GOTO, SHUTDOWN, DROP_WEIGHT (it answers UPLINK-REJECTED). MANUAL_CONTROL (joystick) has no path at all. The old CSS read the navigation, battery and MNSS data from the bus itself | The gateway maps those reports / commands when they come (keys in `MavlinkGateway.cpp`); until then the console shows NaN and the commands are refused; DROP_WEIGHT and SHUTDOWN must be decided with the SES / Safety Controller before any executor accepts them | TMS owner / SES owner |
| OP-CSS-18 | ROC compatibility of the first telemetry: vehicle type 12 (the old CSS sent 0), unknown values NaN (the old sent 0), `COMMAND_ACK` target system, the signing key and its provisioning | Configurable (`vehicle_type`, `unknown_as_nan`) | ROC software owner |

## Not done in the code
- Restore / backlog policy after recovery (SRS-COM-FDIR-007), configuration content hash (CFG-001 / 002).
- `comms/command_status` for the PC pop-up command (OP-CSS-09).
- Replica failover on the bus; the standby keeps the supervision clock and the latch from the same inputs but this is not yet tested across nodes.
- Run with the real TMS, PC, SES and the acoustic adaptor (the tester plays them), and with the real ROC over Wi-Fi, direct Ethernet and RF.
- ROC link of SATCOM, 4G/5G and Mesh (decision open): unified packet and simulation until then.
- Several ROCs / address learning on one link, MAVLink 1 frames, COMMAND_INT, PARAM and MANUAL_CONTROL messages.
