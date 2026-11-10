#!/usr/bin/env bash
# css + css_tester in the SDK image for an external ROC on the host (Docker Desktop host networking): the link binds 0.0.0.0:14245 and answers the ROC at
# 127.0.0.1:14234 (a socket bound to 127.0.0.1 cannot send to the Windows host). Used by roc_pymavlink.py, see README.md. Runs 45 s.
set -u
B=/tmp/tb; OUT=/out/pym
mkdir -p "$OUT/missions"
cmake -S /src -B $B -DCMAKE_BUILD_TYPE=Release > "$OUT/build.log" 2>&1 && cmake --build $B -j"$(nproc)" --target css css_tester >> "$OUT/build.log" 2>&1 || { tail -20 "$OUT/build.log"; echo "BUILD FAILED"; exit 2; }
export XL300_DOMAIN_ID=123 XL300_QOS_FILE=$B/xl300_v3_profiles.xml XL300_ROLE_SOURCE=fixed_active
export CSS_MAVLINK_KEY=000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f
export CSS_LATCH_FILE=$OUT/latch.json CSS_SIM_FILE=$OUT/sim.json CSS_MISSION_DIR=$OUT/missions
rm -f "$CSS_LATCH_FILE" "$CSS_SIM_FILE" "$OUT/cmd"
python3 - "$OUT" <<'PY'
import json, sys
out = sys.argv[1]
c = json.load(open("/src/tests/config/css_reference.json"))
c["startup_grace_ms"] = 3000
c["latch_file"] = out + "/latch.json"
for n, m in c["media"].items():
    if isinstance(m, dict):
        m.update({"enabled": True, "protocol": "unified", "backend": "sim"})
c["media"]["WIFI"].update({"protocol": "mavlink", "backend": "mavlink"})
c["policy"]["harbour"] = ["WIFI"]
c["mavlink"].update({"enabled": True, "authentication": "signing", "link_timeout_s": 4})
c["mavlink"]["links"] = {"WIFI": {"platform": "0.0.0.0:14245", "roc": "127.0.0.1:14234", "learn_peer": False}}
c["sim"]["control_file"] = out + "/sim.json"
json.dump(c, open(out + "/css.json", "w"), indent=1)
PY
: > "$OUT/css.log"
$B/css "$OUT/css.json" >> "$OUT/css.log" 2>&1 &
mkfifo "$OUT/cmd"
exec 3<>"$OUT/cmd"
$B/css_tester < "$OUT/cmd" > "$OUT/state.jsonl" 2> "$OUT/tester.log" &
send() { echo "$1" >&3; }
send '{"cmd":"pcs","surfaced":true,"auto":false}'
send '{"cmd":"mission","segment":1,"comm_expected":true,"valid":true,"discretion":"OPEN"}'
send '{"cmd":"tms","auto":true,"status_feed":true,"health_feed":true}'
sleep 45
