#!/usr/bin/env bash
# Whole chain for a real ROC, in the SDK image (host networking): simulators of the vehicle (nss, epds, pcs, ...), the real tms and the real css.
# The ROC (on the Windows host) receives the telemetry that the TMS builds from the nss, epds and pcs topics: nothing is typed by hand.
#   run through run_e2e_roc.ps1. Environment: E2E_SIMS (default "nss epds pcs"), E2E_AUTH (trusted|signing|none), E2E_ROC (ip:port), E2E_PLATFORM (ip:port),
#   E2E_LOG (css log_level, default the file value; debug logs every item from the TMS and the ROC), E2E_MISSION (mission file inside tms, default none), E2E_NO_SIM (1: the real nss and adaptors run elsewhere on the domain), CSS_MAVLINK_KEY.
set -u
OUT=/out/e2e; mkdir -p "$OUT"
export FASTDDS_BUILTIN_TRANSPORTS=UDPv4
build() { cmake -S "$2" -B "$1" -DCMAKE_BUILD_TYPE=Release >/dev/null && cmake --build "$1" -j"$(nproc)" ${3:+--target $3} 2>&1 | grep -E "error"; }
build /b/css /css css > "$OUT/build_css.log" 2>&1 &
build /b/tms /tms tms > "$OUT/build_tms.log" 2>&1 &
[ "${E2E_NO_SIM:-0}" = "1" ] || build /b/sim /sim/bridge > "$OUT/build_sim.log" 2>&1 &
wait
ls /b/css/css /b/tms/tms >/dev/null || { echo "BUILD FAILED"; cat "$OUT"/build_*.log; exit 2; }
if [ "${E2E_NO_SIM:-0}" != "1" ]; then
  for n in ${E2E_SIMS:-nss epds pcs}; do
    port=$(python3 -c "import json;print(json.load(open('/sim/simulators/$n/simulator.json'))['port'])")
    python3 /sim/server/server.py --simulator "/sim/simulators/$n" --bridge /b/sim/sim_bridge --port "$port" > "$OUT/sim_$n.log" 2>&1 &
    echo "simulator $n on http://localhost:$port"
  done
  sleep 4
fi
python3 - <<'PY'
import json, os
c = json.load(open("/css/config/css.hils.json"))
c["latch_file"] = "/tmp/e2e_latch.json"
c["mavlink"]["authentication"] = os.environ.get("E2E_AUTH", "trusted")
c["log_level"] = os.environ.get("E2E_LOG") or c.get("log_level", "info")
c["mavlink"]["links"]["WIFI"] = {"platform": os.environ.get("E2E_PLATFORM", "0.0.0.0:1245"), "roc": os.environ.get("E2E_ROC", "127.0.0.1:1234"), "learn_peer": False}
json.dump(c, open("/tmp/e2e_css.json", "w"), indent=1)
PY
XL300_QOS_FILE=/b/css/xl300_v3_profiles.xml XL300_ROLE_SOURCE=fixed_active /b/css/css /tmp/e2e_css.json > "$OUT/css.log" 2>&1 &
mission=""; [ -n "${E2E_MISSION:-}" ] && mission="/tms/${E2E_MISSION}"
XL300_QOS_FILE=/b/tms/xl300_v3_profiles.xml XL300_ROLE_SOURCE=fixed_active TMS_MISSION_FILE="$mission" TMS_LOG_DIR=/tmp/tmslog /b/tms/tms /tms/config/tms.json > "$OUT/tms.log" 2>&1 &
echo "css, tms and the simulators run; logs in tests/results/e2e (css.log, tms.log). Stop with Ctrl+C."
wait
