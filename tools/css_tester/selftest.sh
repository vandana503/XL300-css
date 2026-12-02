#!/usr/bin/env bash
# css_tester self test, in the SDK image: css + tester, a scripted session through the JSON protocol, checks on the state lines.
#   docker run --rm -e OUT=/out -v "<css>:/src:ro" -v "<css>/tests/results:/out" ghcr.io/lnt-pes-ums/xl300-sdk:3.10.0-1 bash /src/tools/css_tester/selftest.sh > <css>/tests/results/selftest_checks.log
# Takes about 3 minutes (the LoC stages run on the bench timers: T_LOC_1 20 s, T_LOC_2 60 s, T_HB 5 s).
set -u
B=/tmp/tb; OUT=${OUT:-/tmp/selftest}
mkdir -p "$OUT"
cmake -S /src -B $B -DCMAKE_BUILD_TYPE=Release > "$OUT/build.log" 2>&1 && cmake --build $B -j"$(nproc)" --target css css_tester >> "$OUT/build.log" 2>&1 || { tail -20 "$OUT/build.log"; echo "BUILD FAILED"; exit 2; }
export XL300_DOMAIN_ID=${XL300_DOMAIN_ID:-118} XL300_QOS_FILE=$B/xl300_v3_profiles.xml XL300_ROLE_SOURCE=fixed_active
export CSS_MAVLINK_KEY=${CSS_MAVLINK_KEY:-000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f} # bench key (the simulated ROC signs with it)
export CSS_LATCH_FILE=$OUT/latch.json CSS_SIM_FILE=$OUT/sim.json
rm -f "$CSS_LATCH_FILE" "$CSS_SIM_FILE"
# bench configuration: re-establishment probes every 5 s, 2 exchanges over 3 s recover, short start-up window, own simulation file
python3 - "$OUT" <<'PY'
import json, sys
out = sys.argv[1]
c = json.load(open("/src/tests/config/css_reference.json"))  # not the deployment file: the values of this test are its own
c["timers"].update({"reestablish_interval_s": 5, "t_stable_s": 3, "n_recovery": 2, "t_emergency_repeat_s": 5, "t_activation_s": 3, "t_ses_response_s": 4})
c["startup_grace_ms"] = 3000
c["latch_file"] = out + "/latch.json"
c["emergency_hold_s"] = {n: 3 for n in ("SATCOM", "WIFI", "CELLULAR_4G", "RF_MESH", "ETHERNET")}  # bench: a channel is confirmed for 3 s under the override
for n, m in c["media"].items():
    if isinstance(m, dict):
        m.update({"enabled": True, "protocol": "unified", "backend": "sim"})  # every medium simulated
c["mavlink"]["enabled"] = False
c["sim"]["control_file"] = out + "/sim.json"
json.dump(c, open(out + "/css.json", "w"), indent=1)
PY
start_css() { $B/css "$OUT/css.json" >> "$OUT/css.log" 2>&1 & S=$!; }
: > "$OUT/css.log"
start_css
rm -f "$OUT/cmd"; mkfifo "$OUT/cmd"
exec 3<>"$OUT/cmd"
$B/css_tester < "$OUT/cmd" > "$OUT/state.jsonl" 2> "$OUT/tester.log" & T=$!
send() { echo "$1" >&3; }
mark() { date +%s.%N >> "$OUT/phases.txt"; echo "$1" >> "$OUT/phases.txt"; }
: > "$OUT/phases.txt"
send '{"cmd":"pcs","surfaced":true,"auto":true,"loiter_s":5}'
send '{"cmd":"mission","segment":2,"comm_expected":true,"valid":true,"discretion":"OPEN"}'
send '{"cmd":"schedule","version":"bench-fast","t_hb_s":5,"t_ack_s":2,"t_fb_s":4,"t_loc_1_s":20,"t_loc_2_s":60,"t_safe_loiter_s":30,"t_emergency_repeat_s":5,"n_retry":2}'
sleep 14
mark A_nominal
sleep 2
mark B_ack_message
send '{"cmd":"send","id":11,"priority":1,"size":60,"ack":true}'
sleep 3
mark C_uplink
send '{"cmd":"sim","uplink":{"text":"abort","priority":1,"channel":"SATCOM","ack":true}}'
sleep 3
mark D_satcom_down
send '{"cmd":"sim","channel":"SATCOM","up":false}'
sleep 5
mark E_roc_silent
send '{"cmd":"sim","channel":"SATCOM","up":true}'
send '{"cmd":"sim","roc_answers":false}'
sleep 26
mark F_loc_t2
sleep 40
mark G_loc_t3_and_override
sleep 16
mark H_recovery_under_override
send '{"cmd":"sim","roc_answers":true}'
sleep 16
mark I_restart_keeps_latch
kill -TERM $S; wait $S 2>/dev/null
start_css
sleep 6
mark J_release
send '{"cmd":"ses","auto":false,"state":"NOT_ASSERTED"}'
sleep 6
mark K_end
kill -TERM $T $S; wait $T $S 2>/dev/null
python3 - "$OUT" <<'PY'
import json, sys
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
ok = True
n = 0
def check(name, cond, detail=""):
    global ok, n
    n += 1
    ok = ok and bool(cond)
    print(("PASS " if cond else "FAIL ") + "TC-CSS-L-%02d " % n + name + (" - " + str(detail) if detail else ""))
def last(ph):
    a = after(ph)
    return a[-1] if a else {}
check("tester produced state lines", len(states) > 300, len(states))
check("css seen on the bus", len([s for s in states if s.get("css_alive")]) > 200)
# a window X is the time from the mark X to the next mark (what the script does in that period)
a = last("A_nominal")
check("nominal: stage NOMINAL on SATCOM in surface transit", a.get("supervision", {}).get("stage") == "NOMINAL" and a.get("active", {}).get("channels") == ["SATCOM"] and a.get("supervision", {}).get("mode") == "CM_2_SURFACE_TRANSIT",
      (a.get("supervision"), a.get("active")))
check("nominal: TX permit P0 P1 P2, no P3", a.get("permit", {}).get("tx") == [True, True, True, False], a.get("permit"))
check("nominal: heartbeat answered, supervision clock below T_HB", a.get("supervision", {}).get("since_contact_s", 99) < 6.5, a.get("supervision", {}).get("since_contact_s"))
check("bench schedule applied (no TIMING_CONFIG_INVALID)", a.get("health", {}).get("faults", 9) == 0, a.get("health"))
b = last("B_ack_message")
d = [x for x in b.get("deliveries", []) if x["id"] == 11]
check("acknowledged message: QUEUED, AWAITING_ACK, DELIVERED", {x["state"] for x in d} >= {"QUEUED", "AWAITING_ACK", "DELIVERED"}, [x["state"] for x in d])
c = last("C_uplink")
check("uplink from the ROC delivered to the TMS topic, authenticated", any(u["id"] >= 1000 and u["authenticated"] and u["bytes"] == 5 for u in c.get("uplinks", [])), c.get("uplinks"))
dd = last("D_satcom_down")
check("SATCOM down: make-before-break switch to RF_MESH", dd.get("active", {}).get("channels") == ["RF_MESH"], dd.get("active"))
e = last("E_roc_silent")
check("ROC silent for T_LOC_1: LOC-T1 with TX permit {P0,P1}", e.get("supervision", {}).get("stage") == "LOC-T1" and e.get("permit", {}).get("tx") == [True, True, False, False], (e.get("supervision"), e.get("permit")))
check("LOC-T1: event LOC-T1 raised, retry exhaustion alone did not declare it earlier", any(ev["code"] == "LOC-T1" and ev["active"] for ev in e.get("events", [])), [ev["code"] for ev in e.get("events", [])][-6:])
f = last("F_loc_t2")
check("LOC-T2 on T_LOC_2: event LOC-T2 for the PC raised", any(ev["code"] == "LOC-T2" and ev["active"] for ev in f.get("events", [])), [ev["code"] for ev in f.get("events", [])][-6:])
g = after("G_loc_t3_and_override")
check("PC safe loiter completed: LOC-T3 and LOC_T3_TRIGGER sent", any(s.get("supervision", {}).get("stage") == "LOC-T3" for s in after("F_loc_t2") + g) and any(s.get("trigger", {}).get("active") for s in after("F_loc_t2") + g))
ov = [s for s in g if s.get("active", {}).get("by_ses")]
check("SES model decided on the trigger: override, channels selected by the SES", ov, g[-1].get("active") if g else None)
if ov:
    o = ov[-1]
    check("override: permit {P0} written by the SES adapter", o["permit"].get("tx") == [True, False, False, False] and o["permit"].get("writer") == "ses_adapter", o["permit"])
    check("override: surfaced emergency set SATCOM, RF, 4G, Wi-Fi active", o["active"]["channels"] == ["SATCOM", "RF_MESH", "CELLULAR_4G", "WIFI"], o["active"])
    check("override: confirmation ALL_CHANNELS_P0 achieved", o["confirm"].get("posture") == "ALL_CHANNELS_P0" and o["confirm"].get("achieved"), o["confirm"])
    check("override: mode CM_6_EMERGENCY while LoC is still evaluated (LOC-T3)", o["supervision"]["mode"] == "CM_6_EMERGENCY" and o["supervision"]["stage"] == "LOC-T3", o["supervision"])
h = after("H_recovery_under_override")
rec = [s for s in h if s.get("supervision", {}).get("stage") == "NOMINAL"]
check("ROC back under the override: recovery declared, COMM_RESTORED reported, permit stays {P0}", rec and any(ev["code"] == "COMM_RESTORED" for ev in rec[-1].get("events", [])) and rec[-1]["permit"]["tx"] == [True, False, False, False],
      rec[-1].get("supervision") if rec else (h[-1].get("supervision") if h else None))
i = last("I_restart_keeps_latch")
check("css restarted: the latched override is restored from the store (Emergency mode, channels by the SES)", i.get("supervision", {}).get("mode") == "CM_6_EMERGENCY" and i.get("active", {}).get("by_ses"), i.get("supervision"))
rel = last("J_release")
check("authenticated release: override cleared, permit by the supervision again", rel.get("permit", {}).get("writer") == "supervision" and not rel.get("active", {}).get("by_ses"), rel.get("permit"))
check("release acknowledged to the SES, mode Recovery shown as CM_2", rel.get("confirm", {}).get("posture") == "RELEASED" and rel.get("supervision", {}).get("mode") == "CM_2_SURFACE_TRANSIT", rel.get("confirm"))
sys.exit(0 if ok else 1)
PY
