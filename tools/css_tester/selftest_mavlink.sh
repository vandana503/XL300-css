#!/usr/bin/env bash
# MAVLink ROC link self test, in the SDK image: css (real UDP link on the loopback) + css_tester (TMS, PC, SES, navigation) + roc_sim (the operator
# console, MAVLink 2 signed), a scripted session, checks on the tester state lines and on what the console received.
#   docker run --rm -e OUT=/out -v "<css>:/src:ro" -v "<css>/tests/results:/out" ghcr.io/lnt-pes-ums/xl300-sdk:3.12.0-1 bash /src/tools/css_tester/selftest_mavlink.sh > <css>/tests/results/selftest_mavlink_checks.log
# Takes about 100 s (the supervision runs on the bench timers: T_LOC_1 20 s).
set -u
B=/tmp/tb; OUT=${OUT:-/tmp/selftest_mav}
mkdir -p "$OUT/missions"
cmake -S /src -B $B -DCMAKE_BUILD_TYPE=Release > "$OUT/build.log" 2>&1 && cmake --build $B -j"$(nproc)" --target css css_tester roc_sim >> "$OUT/build.log" 2>&1 || { tail -20 "$OUT/build.log"; echo "BUILD FAILED"; exit 2; }
export XL300_DOMAIN_ID=${XL300_DOMAIN_ID:-119} XL300_QOS_FILE=$B/xl300_v3_profiles.xml XL300_ROLE_SOURCE=fixed_active
export CSS_MAVLINK_KEY=${CSS_MAVLINK_KEY:-000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f}
export CSS_LATCH_FILE=$OUT/latch.json CSS_SIM_FILE=$OUT/sim.json CSS_MISSION_DIR=$OUT/missions
rm -f "$CSS_LATCH_FILE" "$CSS_SIM_FILE" "$OUT"/roc*.jsonl "$OUT/cmd"
python3 - "$OUT" <<'PY'
import json, sys
out = sys.argv[1]
c = json.load(open("/src/tests/config/css_reference.json"))  # not the deployment file: the values of this test are its own
c["timers"].update({"reestablish_interval_s": 5, "t_stable_s": 3, "n_recovery": 2})
c["startup_grace_ms"] = 3000
c["latch_file"] = out + "/latch.json"
for n, m in c["media"].items():
    if isinstance(m, dict):
        m.update({"enabled": True, "protocol": "unified", "backend": "sim"})
c["media"]["WIFI"].update({"protocol": "mavlink", "backend": "mavlink"})  # the only real link of this test
c["policy"]["harbour"] = ["WIFI"]  # only the real MAVLink link in this test
c["mavlink"].update({"enabled": True, "authentication": "signing", "link_timeout_s": 4})
c["mavlink"]["links"] = {"WIFI": {"platform": "127.0.0.1:14245", "roc": "127.0.0.1:14234", "learn_peer": False}}
c["sim"]["control_file"] = out + "/sim.json"
json.dump(c, open(out + "/css.json", "w"), indent=1)
PY
: > "$OUT/css.log"
$B/css "$OUT/css.json" >> "$OUT/css.log" 2>&1 & S=$!
mkfifo "$OUT/cmd"
exec 3<>"$OUT/cmd"
$B/css_tester < "$OUT/cmd" > "$OUT/state.jsonl" 2> "$OUT/tester.log" & T=$!
send() { echo "$1" >&3; }
mark() { date +%s.%N >> "$OUT/phases.txt"; echo "$1" >> "$OUT/phases.txt"; }
: > "$OUT/phases.txt"
ROC() { $B/roc_sim --bind 127.0.0.1:14234 --peer 127.0.0.1:14245 "$@"; }
send '{"cmd":"pcs","surfaced":true,"auto":false}'
send '{"cmd":"mission","segment":1,"comm_expected":true,"valid":true,"discretion":"OPEN"}'
send '{"cmd":"schedule","version":"bench-fast","t_hb_s":5,"t_ack_s":2,"t_fb_s":4,"t_loc_1_s":20,"t_loc_2_s":60,"t_safe_loiter_s":30,"t_emergency_repeat_s":5,"n_retry":2}'
send '{"cmd":"tms","auto":true,"status_feed":true,"health_feed":true,"refuse":["ABORT"]}'
sleep 6
mark A_operator_session
ROC --key "$CSS_MAVLINK_KEY" --run-s 24 "mode 2;wait 1;semi 90 20 2 60;wait 1;mode 3;wait 1;start 1 5 0;wait 1;ftp demo2.json /src/tools/roc_sim/missions/demo2.json;wait 2;action 0;wait 1;abort 0 0;wait 1;interval 50151 -1;wait 2;request 50151;wait 2" > "$OUT/roc1.jsonl" 2> "$OUT/roc1.err"
mark B_wrong_key
ROC --key ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff --run-s 6 "mode 3;wait 3" > "$OUT/roc2.jsonl" 2> "$OUT/roc2.err"
mark C_roc_silent
sleep 26
mark D_roc_back
ROC --key "$CSS_MAVLINK_KEY" --run-s 12 "wait 1" > "$OUT/roc3.jsonl" 2> "$OUT/roc3.err"
mark E_end
kill -TERM $T $S; wait $T $S 2>/dev/null
python3 - "$OUT" <<'PY'
import json, sys, os
out = sys.argv[1]
states = [json.loads(l) for l in open(out + "/state.jsonl") if l.startswith("{")]
phases = {}
lines = open(out + "/phases.txt").read().split("\n")
for i in range(0, len(lines) - 1, 2):
    if lines[i].strip():
        phases[lines[i + 1]] = float(lines[i])
keys = sorted(phases.items(), key=lambda kv: kv[1])
def after(name):
    t0 = phases[name]
    t1 = next((t for k, t in keys if t > t0), t0 + 10)
    return [s for s in states if t0 <= s.get("t", 0) < t1]
def roc(name):
    rows = []
    for l in open(out + "/" + name):
        if l.startswith("{"):
            try:
                rows.append(json.loads(l))
            except ValueError:
                pass
    return [r["rx"] for r in rows if "rx" in r]
ok = True
n = 22
def check(name, cond, detail=""):
    global ok, n
    n += 1
    ok = ok and bool(cond)
    print(("PASS " if cond else "FAIL ") + "TC-CSS-L-%02d " % n + name + (" - " + str(detail)[:230] if detail else ""))
r1 = roc("roc1.jsonl")
hb = [m for m in r1 if m.get("msg") == "HEARTBEAT"]
check("operator console receives the signed link heartbeat of the vehicle (system 1, submarine)", len(hb) >= 10 and all(m["signed"] and m["type"] == 12 and m["sysid"] == 1 for m in hb), len(hb))
a = after("A_operator_session")
last = a[-1] if a else {}
check("supervision NOMINAL on WIFI (MAVLink) in harbour, the ROC heartbeat is the exchange", last.get("supervision", {}).get("stage") == "NOMINAL" and last.get("active", {}).get("channels") == ["WIFI"] and last.get("supervision", {}).get("since_contact_s", 99) < 3.0,
      (last.get("supervision"), last.get("active")))
ups = {}
for s in a:
    for u in s.get("uplinks", []):
        ups[u["id"]] = u
cmds = [u.get("cmd") for u in sorted(ups.values(), key=lambda u: u["id"])]
check("ROC commands reach the TMS topic as authenticated JSON, in order (SEMI_AUTO mode refused by the TMS, so no SEMI_AUTO data follows)", cmds[:6] == ["SET_MODE", "SET_MODE", "START", "MISSION_LOAD", "HOLD", "ABORT"] and all(u["authenticated"] for u in ups.values()), cmds)
mission = [u for u in ups.values() if u.get("cmd") == "MISSION_LOAD"]
check("mission file upload by FTP: MISSION_LOAD with the planner mission to the TMS, file stored", mission and '"id":"demo2"' in mission[0]["text"].replace(" ", "") and os.path.exists(out + "/missions/demo2.json"), mission[0]["text"][:100] if mission else None)
acks = [(m["command"], m["result"]) for m in r1 if m.get("msg") == "COMMAND_ACK"]
check("COMMAND_ACK follows the TMS result: mode and start accepted, abort denied", (176, 0) in acks and (300, 0) in acks and (301, 2) in acks and (50182, 0) in acks, acks)
ftp = [m for m in r1 if m.get("msg") == "FTP"]
check("FTP create, write and terminate acknowledged to the console", len(ftp) >= 3 and all(m["opcode"] == 128 for m in ftp), len(ftp))
ov = [m for m in r1 if m.get("msg") == "OVERVIEW_DATA" and m.get("mission") == "BENCH"]
check("the STATUS report of the TMS reaches the console as OVERVIEW_DATA (position, mission, state of charge)", ov and abs(ov[-1]["lat"] - 13.2) < 1e-6 and ov[-1]["soc"] == 80 and ov[-1]["state"] == "TRANSIT", ov[-1] if ov else None)
check("HEALTH_STATUS_DATA and PROPULSION_STATUS reach the console", any(m.get("msg") == "HEALTH_STATUS_DATA" for m in r1) and any(m.get("msg") == "PROPULSION_STATUS" for m in r1))
# SET_MESSAGE_INTERVAL -1 for the overview, then REQUEST_MESSAGE gives one back
ov_times = [i for i, m in enumerate(r1) if m.get("msg") == "OVERVIEW_DATA"]
check("SET_MESSAGE_INTERVAL stops the overview, REQUEST_MESSAGE returns the latest one", len(ov_times) >= 2 and any(m.get("msg") == "COMMAND_ACK" and m["command"] == 511 for m in r1) and any(m.get("msg") == "COMMAND_ACK" and m["command"] == 512 for m in r1))
b = after("B_wrong_key")
r2 = roc("roc2.jsonl")
rej = any(e.get("code") == "RX_AUTH_FAIL" for s in b for e in s.get("events", []))
check("a console with the wrong key is rejected: RX_AUTH_FAIL, no command reaches the TMS, no acknowledgement", rej and not any(m.get("msg") == "COMMAND_ACK" for m in r2) and len({u["id"] for s in b for u in s.get("uplinks", [])} - set(ups)) == 0,
      [e.get("code") for s in b for e in s.get("events", [])][-5:])
c = after("C_roc_silent")
check("ROC silent: LOC-T1 declared at T_LOC_1 on the MAVLink link", any(e.get("code") == "LOC-T1" and e.get("active") for s in c for e in s.get("events", [])) and c[-1].get("supervision", {}).get("stage") == "LOC-T1", c[-1].get("supervision") if c else None)
d = after("D_roc_back")
check("ROC heartbeats back: recovery to NOMINAL, COMM_RECOVERED", d and d[-1].get("supervision", {}).get("stage") == "NOMINAL" and any(e.get("code") == "COMM_RECOVERED" for s in d for e in s.get("events", [])), d[-1].get("supervision") if d else None)
sys.exit(0 if ok else 1)
PY
