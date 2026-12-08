#!/bin/bash

# This script runs the testbench
# Usage: [VARIANT=pipe-rv32i|cache-rv32i|single-rv32i|single] [WAIT=N] ./doit.sh [test.cpp ...]
# Defaults: cache-rv32i, WAIT=0

# this script was improved with AI assistance (OpenAI GPT-6.2 Sol)

# Constants
script_path=$(realpath "$0") || exit 1
SCRIPT_DIR=$(dirname "$script_path")
TEST_FOLDER=$(realpath "$SCRIPT_DIR/tests") || exit 1
RTL_FOLDER=$(realpath "$SCRIPT_DIR/../rtl") || exit 1
GREEN=$(tput setaf 2 2>/dev/null || true)
RED=$(tput setaf 1 2>/dev/null || true)
RESET=$(tput sgr0 2>/dev/null || true)

GTEST_CFLAGS=${GTEST_CFLAGS:-$(pkg-config --cflags gtest 2>/dev/null)}
GTEST_LIBS=${GTEST_LIBS:-$(pkg-config --libs gtest 2>/dev/null)}

# Variables
passes=0
fails=0
total_tests=0

# Select the core and its supported instructions
variant=${VARIANT:-cache-rv32i}
enable_cache=0
case "$variant" in
    single)
        pipelined=0
        full_rv32i=0
        ;;
    single-rv32i)
        pipelined=0
        full_rv32i=1
        ;;
    pipe-rv32i|cache-rv32i)
        pipelined=1
        full_rv32i=1
        if [[ "$variant" == cache-rv32i ]]; then
            enable_cache=1
        fi
        ;;
    *)
        echo "Unsupported variant: $VARIANT" >&2
        exit 1
        ;;
esac

# Limit the digit count before doing arithmetic, and interpret leading zeros as decimal
wait_cycles=${WAIT-0}
if [[ $wait_cycles =~ ^0*([0-9]{1,10})$ ]] && (( 10#${BASH_REMATCH[1]} <= 4294967295 )); then
    wait_cycles=$((10#${BASH_REMATCH[1]}))
else
    printf 'Invalid WAIT: %s (expected a decimal integer from 0 to 4294967295)\n' "$wait_cycles" >&2
    exit 1
fi

# Collect the requested testbenches
if [[ $# -eq 0 ]]; then
    shopt -s nullglob
    candidates=("${TEST_FOLDER}"/*.cpp)
else
    candidates=("$@")
fi

files=()
for file in "${candidates[@]}"; do
    if [[ ! -f "$file" ]]; then
        printf 'Test file not found: %s\n' "$file" >&2
        exit 1
    fi
    test_path=$(realpath "$file") || exit 1
    files+=("$test_path")
done

if (( ${#files[@]} == 0 )); then
    printf 'No testbench files found in %s\n' "$TEST_FOLDER" >&2
    exit 1
fi

# Each invocation owns its build and simulation outputs.
build_root="$SCRIPT_DIR/obj_dir"
mkdir -p "$build_root" || exit 1
batch_dir=$(mktemp -d "$build_root/run.XXXXXX") || exit 1

# Iterate through files
test_number=0
for file in "${files[@]}"; do
    case "${file##*/}" in
        verify.cpp|f1_tb.cpp|pdf_tb.cpp|pipe_tb.cpp) name="top" ;;
        *) name=$(basename "$file" _tb.cpp | cut -f1 -d\-) ;;
    esac

    ((test_number++))
    build_dir="$batch_dir/$test_number-$(basename "$file" .cpp)"
    run_dir="$build_dir/run"
    mkdir -p "$run_dir" || exit 1
    build_log="$build_dir/build.log"
    heading="=  Running $(basename "$file")  ="
    border=$(printf '%*s' "${#heading}" '')
    border=${border// /=}
    printf '\n%s\n%s\n%s\n' "$border" "$heading" "$border"

    # Keep the legacy Fetch ROM path alongside the local program image.
    if [[ "$name" == "fetch" ]]; then
        (
            cd "$run_dir" &&
            "$SCRIPT_DIR/compile.sh" "$SCRIPT_DIR/asm/program.S" program.hex &&
            mkdir -p ../rtl &&
            cp program.hex ../rtl/program.hex
        ) > "$build_log" 2>&1 || {
            echo "${RED}Program compilation failed. Full log: $build_log${RESET}" >&2
            tail -n 40 "$build_log" >&2
            ((fails++))
            continue
        }
    fi

    # Translate Verilog -> C++ including testbench
    (
        cd "$run_dir" || exit 1
        rtl_params=()
        if [[ "$name" == top || "$name" == decode ]]; then
            rtl_params+=("-GFULL_RV32I=1'b${full_rv32i}")
        fi
        if [[ "$name" == top ]]; then
            rtl_params+=("-GPIPELINED=1'b${pipelined}")
            rtl_params+=("-GENABLE_CACHE=1'b${enable_cache}")
            rtl_params+=("-GRAM_WAIT=${wait_cycles}")
        elif [[ "$name" == dmem ]]; then
            rtl_params+=("-GWAIT=${wait_cycles}")
        fi
        verilator -Wall --trace "${rtl_params[@]}" \
                  -cc "$RTL_FOLDER/$name.sv" \
                  --exe "$file" \
                  -y "$RTL_FOLDER" \
                  --Mdir "$build_dir" \
                  --prefix Vdut \
                  -o Vdut \
                  -CFLAGS "-std=c++17 ${GTEST_CFLAGS} -DTB_FULL_RV32I=${full_rv32i} -DTB_PIPELINED=${pipelined} -DTB_ENABLE_CACHE=${enable_cache} -DTB_WAIT=${wait_cycles}ULL" \
                  -LDFLAGS "${GTEST_LIBS:--lgtest -lgtest_main -lpthread}"
    ) >> "$build_log" 2>&1 || {
        echo "${RED}Verilator failed. Full log: $build_log${RESET}" >&2
        tail -n 40 "$build_log" >&2
        ((fails++))
        continue
    }

    # Build C++ project with automatically generated Makefile
    make -j -C "$build_dir" -f Vdut.mk >> "$build_log" 2>&1 || {
        echo "${RED}C++ build failed. Full log: $build_log${RESET}" >&2
        tail -n 40 "$build_log" >&2
        ((fails++))
        continue
    }

    # The simulation writes its fixtures and waveforms in this run directory.
    test_log="$build_dir/test.log"
    (cd "$run_dir" && "$build_dir/Vdut" --gtest_color=yes) 2>&1 | tee "$test_log"
    simulation_status=${PIPESTATUS[0]}

    if (( simulation_status == 0 )); then
        ((passes++))
    else
        ((fails++))
    fi

    # Count individual passed Google Test cases.
    test_count=$(awk '
        {
            gsub(/\033\[[0-9;]*m/, "")
        }
        /^\[  PASSED  \] [0-9]+ tests?\./ {
            n += $4
        }
        END {
            print n+0
        }
    ' "$test_log")
    ((total_tests += test_count))
done

# Exit as a pass or fail (for CI purposes)
if (( fails == 0 )); then
    printf '\n%sSuccess! All %d tests from %d test suite(s) passed!%s\n' \
        "$GREEN" "$total_tests" "$passes" "$RESET"
else
    printf '\n%sFailure! Only %d test suite(s) passed out of %d.%s\n' \
        "$RED" "$passes" "$((passes + fails))" "$RESET"
fi
printf 'Artifacts: %s\n' "$batch_dir"
(( fails == 0 ))
