# roc_sim

_Created: 30 Oct 2026 · Created By: USW_

Bench tool, **not deployable**: the operator console (ROC / GCS) of the MAVLink link, over UDP, to exercise css without the real ROC. It sends a heartbeat every
second like a ROC, runs a script of operator actions and prints every frame of the vehicle as one JSON line. MAVLink 2 with the XL300 dialect
(`third_party/mavlink`), signed when a key is given.

```bash
roc_sim --bind 127.0.0.1:1234 --peer 127.0.0.1:1245 --key $CSS_MAVLINK_KEY --run-s 30 "mode 3;wait 2;start;wait 3;ftp demo2.json tools/roc_sim/missions/demo2.json;wait 2;abort"
```
`--bind` is the console address (the ROC address in `drivers.mavlink.links`), `--peer` the platform address. The key defaults to `CSS_MAVLINK_KEY`; without one the console
sends unsigned frames (css with `authentication: signing` rejects them: that is the wrong-key test).

| Action | MAVLink |
|---|---|
| `mode N` | COMMAND_LONG DO_SET_MODE (0 standby, 1 manual, 2 semi-auto, 3 auto, 4 plc) |
| `start [first last on_end]` / `abort [action]` | MISSION_START / MISSION_ABORT |
| `action N [p3 .. p7]` | REQUEST_ACTION (0 hover, 1 float, 2 surface, 3 go to waypoint: radius, speed [m/s*100], lat, lon, alt) |
| `shutdown [what]` / `dropweight [action]` | SHUTDOWN / DROP_WEIGHT |
| `semi yaw depth speed time` | SEMI_AUTO_DATA |
| `interval msgid ms` / `request msgid` | SET_MESSAGE_INTERVAL (-1 disables) / REQUEST_MESSAGE |
| `ftp remote-name local-file` | mission upload: create, write in 200 byte chunks, terminate |
| `raw cmd p1 p2` / `wait S` | any command / pause |

Output: `{"tx": "mode"}` for an action, `{"rx": {...}}` for a frame of the vehicle (HEARTBEAT, COMMAND_ACK, OVERVIEW_DATA, HEALTH_STATUS_DATA, PROPULSION_STATUS, FTP).
`missions/` holds two mission files of the old CSS (planner format) as upload samples. Used by `tools/css_tester/selftest_mavlink.sh`.
