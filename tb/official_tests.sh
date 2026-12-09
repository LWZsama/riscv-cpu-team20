#!/usr/bin/env bash

# This script runs the 5 official programs
# Usage: [VARIANT=pipe-rv32i|cache-rv32i|cache-rv32im|single-rv32i|single] [WAIT=N] ./tb/official_tests.sh
# Defaults: cache-rv32im, WAIT=0

set -euo pipefail

tb_dir=$(cd "$(dirname "$0")" && pwd)
source "$tb_dir/variant.sh"

log=$(mktemp)
trap 'rm "$log"' EXIT
status=0
REPORT_A0=1 TRACE=0 GTEST_FILTER='Official*' "$tb_dir/doit.sh" \
    "$tb_dir/tests/verify.cpp" "$tb_dir/tests/pdf_tb.cpp" | tee "$log" || status=$?
batch=$(sed -n 's/^Artifacts: //p' "$log" | tail -n 1)
[[ -n "$batch" && -d "$batch" ]] || exit 1

report="$batch/official-results.txt"
printf 'Results of running the specified test programs | VARIANT=%s WAIT=%s\n' "$variant" "${WAIT-0}" > "$report"
printf '%-16s %8s %8s   %s\n' Program Expected Actual Result >> "$report"
while read -r program test expected; do
    LC_ALL=C awk -v program="$program" -v test="$test" -v expected="$expected" '
        { gsub(/\033\[[0-9;]*m/, "") }
        $1 == "[" && $2 == "RUN" { active = ($4 == test) }
        active && $1 == "FINAL_A0" { actual = $2 }
        active && $1 == "[" && $4 == test && ($2 == "OK" || $2 == "FAILED" || $2 == "SKIPPED") {
            passed = ($2 == "OK")
            active = 0
        }
        END {
            ok = (passed && actual ~ /^[0-9]+$/ && actual + 0 == expected + 0)
            printf "%-16s %8s %8s   %s\n", program, expected, (actual == "" ? "n/a" : actual), (ok ? "PASS" : "FAIL")
            exit !ok
        }
    ' "$log" >> "$report" || status=1
done <<'CASES'
1_addi_bne.s OfficialAddiBneTestbench.FinalResult 254
2_li_add.s OfficialLiAddTestbench.FinalResult 1000
3_lbu_sb.s OfficialLbuSbTestbench.ByteStoresAndLoads 300
4_jal_ret.s OfficialJalRetTestbench.FinalResult 53
5_pdf.s OfficialPdfTestbench.ReturnsFinalTotal 15363
CASES

cat "$report"
echo "Saved: $report"
exit "$status"
