# tools/e2e_roc: the whole chain for a real ROC

Vehicle simulators (nss, epds, pcs from `support/xl300-simulators`), the **real tms** and the **real css** in one container with host networking. The TMS builds the
telemetry from the simulated vehicle (position and attitude from `xl300/nss/state`, battery from `xl300/epds/*`, state from `xl300/pcs/*`) and css sends it to the ROC.
Nothing is typed by hand, unlike the `css_tester` report card.

```powershell
powershell -ExecutionPolicy Bypass -File tools\e2e_roc\run_e2e_roc.ps1 [-Domain 90] [-Auth trusted] [-Roc 127.0.0.1:1234] [-Sims "nss epds pcs"] [-NoSim] [-Mission config/mission_example.json]
```

| Parameter | Meaning |
|---|---|
| `-Domain` | DDS domain. Do not run it beside another css, tms or simulator on the same domain (stop them, or use another domain). |
| `-Auth` | `trusted`: unsigned frames accepted and the ROC commands are acted on (bench, controlled cable). `signing`: the ROC must sign (key `-Key` or `CSS_MAVLINK_KEY`). `none`: telemetry flows but the TMS ignores every ROC command. |
| `-Roc`, `-Platform` | ROC address and the address css binds (`0.0.0.0:1245`: a socket bound to `127.0.0.1` cannot send to the Windows host, see `docs/CONFIG.md` 8.2). |
| `-Sims` | simulators to start; `-NoSim`: the real nss and adaptors run elsewhere on the domain. |
| `-Mission` | a mission file inside the tms folder; without it the TMS has no mission. |

**Start the vehicle from the ROC.** The TMS starts with no mode (segment NONE), so css treats the vehicle as submerged and does not use Wi-Fi. Set the mode STANDBY on the ROC
(`SET_MODE`): the TMS accepts it (no mission running), reports the standby segment (OM-13), css selects Wi-Fi and the telemetry flows (OVERVIEW_DATA about once a second).
This needs `-Auth trusted` or `signing`; with `none` the TMS refuses the command ("not authenticated").

Logs: `tests/results/e2e/` (`css.log`, `tms.log`, `sim_*.log`). Result on 11 Nov 2026 with an independent ROC (pymavlink): 34 OVERVIEW_DATA and 34 HEARTBEAT in 40 s, position
13.303718 N 80.348019 E (the nss simulator), state of charge 85 %, battery 52 V, `control_mode` 3 (standby), `COMMAND_ACK` for the SET_MODE. HEALTH_STATUS_DATA and PROPULSION_STATUS
did not arrive: the TMS holds P2 reports back unless a communication window is open (TMS A-18, css OP-CSS-22).
