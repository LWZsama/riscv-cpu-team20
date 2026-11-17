#!/bin/bash

# This script runs the testbench
# Usage: ./doit.sh <file1.cpp> <file2.cpp>

# Constants
SCRIPT_DIR=$(dirname "$(realpath "$0")")
TEST_FOLDER=$(realpath "$SCRIPT_DIR/tests")
RTL_FOLDER=$(realpath "$SCRIPT_DIR/../rtl")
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
    files=("${TEST_FOLDER}"/*.cpp)
else
    # If arguments provided, use them as input files
    files=("$@")
fi

cd "$SCRIPT_DIR" || exit 1

# Cleanup
rm -rf "$SCRIPT_DIR/obj_dir"

# Iterate through files
for file in "${files[@]}"; do
    name=$(basename "$file" _tb.cpp | cut -f1 -d\-)
    
    # If verify.cpp -> we are testing the top module
    if [ "$name" == "verify.cpp" ]; then
        name="top"
    fi

    build_dir="$SCRIPT_DIR/obj_dir/$(basename "$file" .cpp)"
    mkdir -p "$build_dir" || exit 1
    build_log="$build_dir/build.log"
    heading="=  Running $(basename "$file")  ="
    border=$(printf '%*s' "${#heading}" '')
    border=${border// /=}
    printf '\n%s\n%s\n%s\n' "$border" "$heading" "$border"

    # Fetch and CPU tests need the ROM before any model is evaluated.
    if [[ "$name" == "fetch" || "$name" == "top" ]]; then
        ./compile.sh asm/program.S > "$build_log" 2>&1 || {
            echo "${RED}Program compilation failed. Full log: $build_log${RESET}" >&2
            tail -n 40 "$build_log" >&2
            ((fails++))
            continue
        }
    fi

    # Translate Verilog -> C++ including testbench
    verilator   -Wall --trace \
                -cc "${RTL_FOLDER}/${name}.sv" \
                --exe "$file" \
                -y "$RTL_FOLDER" \
                --Mdir "$build_dir" \
                --prefix "Vdut" \
                -o Vdut \
                -CFLAGS "-std=c++17 ${GTEST_CFLAGS}" \
                -LDFLAGS "${GTEST_LIBS:--lgtest -lgtest_main -lpthread}" >> "$build_log" 2>&1 || {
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
    
    # Run executable simulation file
    "$build_dir/Vdut"
    
    # Check if the test succeeded or not
    if [ $? -eq 0 ]; then
        ((passes++))
    else
        ((fails++))
    fi
    
done

# Exit as a pass or fail (for CI purposes)
if [ $fails -eq 0 ]; then
    printf "\n${GREEN}Success! All ${passes} test(s) passed!${RESET}"
    exit 0
else
    total=$((passes + fails))
    printf "\n${RED}Failure! Only ${passes} test(s) passed out of ${total}.${RESET}"
    exit 1
fi
