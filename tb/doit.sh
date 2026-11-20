#!/bin/bash

# This script runs the testbench
# Usage: ./doit.sh [test.cpp ...]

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

# Handle terminal arguments
if [[ $# -eq 0 ]]; then
    # If no arguments provided, run all tests
    shopt -s nullglob
    files=("${TEST_FOLDER}"/*.cpp)
else
    files=()

    for file in "$@"; do
        if [[ ! -f "$file" ]]; then
            printf 'Test file not found: %s\n' "$file" >&2
            exit 1
        fi
        test_path=$(realpath "$file") || exit 1
        files+=("$test_path")
    done
fi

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
    name=$(basename "$file" _tb.cpp | cut -f1 -d\-)

    # If verify.cpp -> we are testing the top module
    if [ "$name" == "verify.cpp" ]; then
        name="top"
    fi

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
        verilator -Wall --trace \
                  -cc "$RTL_FOLDER/$name.sv" \
                  --exe "$file" \
                  -y "$RTL_FOLDER" \
                  --Mdir "$build_dir" \
                  --prefix Vdut \
                  -o Vdut \
                  -CFLAGS "-std=c++17 ${GTEST_CFLAGS}" \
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
    if (cd "$run_dir" && "$build_dir/Vdut"); then
        ((passes++))
    else
        ((fails++))
    fi
done

# Exit as a pass or fail (for CI purposes)
if (( fails == 0 )); then
    printf '\n%sSuccess! All %d test suite(s) passed!%s\n' "$GREEN" "$passes" "$RESET"
else
    printf '\n%sFailure! Only %d test suite(s) passed out of %d.%s\n' \
        "$RED" "$passes" "$((passes + fails))" "$RESET"
fi
printf 'Artifacts: %s\n' "$batch_dir"
(( fails == 0 ))
