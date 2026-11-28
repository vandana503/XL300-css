# css tester (bench / test tool, not deployable): builds css and the tester in the SDK image and serves the page on
# http://localhost:<Port>. DDS stays inside Docker (host networking); only HTTP reaches the Windows browser.
#   powershell -ExecutionPolicy Bypass -File tools\css_tester\run_tester.ps1 [-Domain 90] [-Port 8098] [-NoCss] [-Segment 2]
# The tester plays the TMS (mission context, requests, LoC schedule), the Platform Controller (recovery status, pop-up), the SES
# (override and state, with a model that decides on LOC_T3_TRIGGER) and the navigation; the channels and the ROC are simulated inside css
# (drivers backend sim, controlled through /tmp/css_sim.json). -NoCss leaves css to another process on the same domain. Stop with Ctrl+C.
param(
  [int]$Domain = 90,
  [int]$Port = 8098,
  [switch]$NoCss,
  [int]$Segment = 13,
  [string]$Image = "ghcr.io/lnt-pes-ums/xl300-sdk:3.12.0-1"
)
$root = (Resolve-Path (Join-Path (Split-Path -Parent $MyInvocation.MyCommand.Path) "..\..")).Path
$build = "set -o pipefail; cmake -S /src -B /b -DCMAKE_BUILD_TYPE=Release >/dev/null && cmake --build /b -j`$(nproc) --target css css_tester 2>&1 | grep -E 'error|Error'; [ `${PIPESTATUS[0]} -eq 0 ] || { echo 'build failed'; exit 1; };"
$procs = ""
if (-not $NoCss) { $procs = "XL300_QOS_FILE=/b/xl300_v3_profiles.xml XL300_ROLE_SOURCE=fixed_active CSS_LATCH_FILE=/tmp/css_latch.json /b/css /src/config/css.json > /tmp/css.log 2>&1 &" }
$serve = "export XL300_QOS_FILE=/b/xl300_v3_profiles.xml; exec python3 /src/tools/css_tester/server.py --tester /b/css_tester --port $Port"
docker run --rm -it --name "css-tester-$Port" -v "${root}:/src:ro" -v "csstester-build:/b" --network=host `
  -e XL300_DOMAIN_ID=$Domain -e CSS_TESTER_SEGMENT=$Segment -e FASTDDS_BUILTIN_TRANSPORTS=UDPv4 -e CSS_MAVLINK_KEY=000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f $Image bash -c "$build $procs $serve"
exit $LASTEXITCODE
