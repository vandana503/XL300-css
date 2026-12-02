#!/usr/bin/env bash
# css tests in the SDK image:
#   docker run --rm -v "<css>:/src:ro" -v "<css>/tests/results:/out" ghcr.io/lnt-pes-ums/xl300-sdk:3.10.0-1 bash /src/tests/run_tests.sh
# 1. css_core_test (pipeline TC-CSS-P-nn and scenarios TC-CSS-C-nn)  2. css_mav_test (MAVLink ROC link TC-CSS-V-nn)  3. css_io_test (configuration, mapping, drivers TC-CSS-M-nn)
set -u
export CSS_MAVLINK_KEY=${CSS_MAVLINK_KEY:-000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f} # bench key of the tests
SRC=${SRC:-$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)}; OUT=${OUT:-/out}; B=${BUILD_DIR:-/tmp/css_build}
mkdir -p "$OUT"
cmake -S "$SRC" -B "$B" -DCMAKE_BUILD_TYPE=Release > "$OUT/build.log" 2>&1 && cmake --build "$B" -j"$(nproc)" >> "$OUT/build.log" 2>&1
if [ $? -ne 0 ]; then grep -E "error" "$OUT/build.log" | head -40; echo "BUILD FAILED"; exit 2; fi
echo "build ok ($(grep -c 'warning:' "$OUT/build.log") warnings)"
RC=0
"$B/css_core_test" > "$OUT/css_core_test.log" 2>&1; RC=$((RC + $?)); grep -E "FAIL|checks=" "$OUT/css_core_test.log" | tail -40
"$B/css_mav_test" > "$OUT/css_mav_test.log" 2>&1; RC=$((RC + $?)); grep -E "FAIL|checks=" "$OUT/css_mav_test.log" | tail -40
"$B/css_io_test" > "$OUT/css_io_test.log" 2>&1; RC=$((RC + $?)); grep -E "FAIL|checks=" "$OUT/css_io_test.log" | tail -40
echo "css tests: failures=$RC"
exit $RC
