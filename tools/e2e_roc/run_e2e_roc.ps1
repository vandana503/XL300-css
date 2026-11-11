# The whole chain for a real ROC on this PC: vehicle simulators (nss, epds, pcs), the real tms and the real css, in one container (host networking).
# The telemetry is built by the TMS from the simulated vehicle and goes to the ROC at 127.0.0.1:1234; nothing is typed by hand.
#   powershell -ExecutionPolicy Bypass -File tools\e2e_roc\run_e2e_roc.ps1 [-Domain 90] [-Auth trusted] [-Roc 127.0.0.1:1234] [-Sims "nss epds pcs"] [-NoSim] [-Mission config/mission_example.json]
# Do not run it beside another css, tms or simulator on the same domain (use -Domain 91, or stop the others). -NoSim: the real nss and adaptors run elsewhere.
# -Auth: trusted = unsigned frames accepted and the ROC commands are acted on (bench, controlled cable); signing = the ROC must sign (key in CSS_MAVLINK_KEY);
#        none = telemetry flows but the TMS ignores every ROC command (authenticated false).
# The vehicle starts without a mode: tell the ROC to set the mode STANDBY (SET_MODE), then the TMS reports the standby segment, css uses Wi-Fi and the telemetry flows.
param(
  [int]$Domain = 90,
  [string]$Auth = "trusted",
  [string]$Roc = "127.0.0.1:1234",
  [string]$Platform = "0.0.0.0:1245",
  [string]$Sims = "nss epds pcs",
  [switch]$NoSim,
  [string]$Mission = "",
  [string]$LogLevel = "",
  [string]$Key = "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f",
  [string]$Image = "ghcr.io/lnt-pes-ums/xl300-sdk:3.10.1-1"
)
$css = (Resolve-Path (Join-Path (Split-Path -Parent $MyInvocation.MyCommand.Path) "..\..")).Path
$ws = (Resolve-Path (Join-Path $css "..")).Path
$tms = Join-Path $ws "tms"
$sim = Join-Path $ws "support\xl300-simulators"
$out = Join-Path $css "tests\results"
New-Item -ItemType Directory -Force $out | Out-Null
$noSimFlag = if ($NoSim) { "1" } else { "0" }
docker run --rm --init --name "e2e-roc-$Domain" --network=host `
  -v "${css}:/css:ro" -v "${tms}:/tms:ro" -v "${sim}:/sim:ro" -v "${out}:/out" `
  -e XL300_DOMAIN_ID=$Domain -e FASTDDS_BUILTIN_TRANSPORTS=UDPv4 -e E2E_AUTH=$Auth -e E2E_ROC=$Roc -e E2E_PLATFORM=$Platform -e E2E_SIMS="$Sims" -e E2E_NO_SIM=$noSimFlag `
  -e E2E_MISSION=$Mission -e E2E_LOG=$LogLevel -e CSS_MAVLINK_KEY=$Key $Image bash /css/tools/e2e_roc/e2e_roc.sh
exit $LASTEXITCODE

