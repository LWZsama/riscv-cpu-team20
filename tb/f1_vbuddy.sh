#!/usr/bin/env bash

# Usage: [VARIANT=pipe-rv32i|cache-rv32i|cache-rv32im|single-rv32i|single] ./f1_vbuddy.sh
# Defaults: cache-rv32im

set -euo pipefail

tb_dir=$(cd "$(dirname "$0")" && pwd)

source "$tb_dir/variant.sh"
echo "Running variant: $variant"

run_dir="$tb_dir/obj_dir/f1_vbuddy"

mkdir -p "$run_dir"
cd "$run_dir"

"$tb_dir/compile.sh" "$tb_dir/asm/f1.S" program.hex
: > data.hex
cp "$tb_dir/tests/vbuddy/vbuddy.cfg" .

rtl_dir="$tb_dir/../rtl"

verilator --cc --exe --build -j 4 --trace \
    "${top_variant_args[@]}" \
    --top-module top --prefix Vdut --Mdir build \
    -y "$rtl_dir" "$rtl_dir/top.sv" "$tb_dir/tests/vbuddy/f1_vbuddy.cpp" \
    -CFLAGS "-std=c++17 -I$tb_dir/tests $(pkg-config --cflags gtest)" \
    -LDFLAGS "$(pkg-config --libs gtest)" \
    -o f1_vbuddy

./build/f1_vbuddy
