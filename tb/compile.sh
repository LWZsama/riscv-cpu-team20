#!/bin/bash

# Usage: ./compile.sh <source> [output.hex]

# this script was improved with AI assistance (OpenAI GPT-6.2 Sol)

set -euo pipefail

if [[ $# -lt 1 || $# -gt 2 ]]; then
    printf 'Usage: %s <source> [output.hex]\n' "$0" >&2
    exit 1
fi

input_file="$1"
output_file="${2:-../rtl/program.hex}"
source_name="${input_file##*/}"
disassembly="${source_name%.*}.dis"
work_dir=$(mktemp -d)
trap 'rm -rf -- "$work_dir"' EXIT

# Compile the C code if necessary.
if [[ "$input_file" == *.c ]]; then
    # Keep the generated instructions for the reference tests.
    riscv64-unknown-elf-gcc -S -g -O0 -fno-builtin -static \
                            -march=rv32im -mabi=ilp32 \
                            -o "$work_dir/program.s" "$input_file" \
                            -Wno-unused-result
    input_file="$work_dir/program.s"
fi

riscv64-unknown-elf-as -R -march=rv32im -mabi=ilp32 \
                        -o "$work_dir/program.o" "$input_file"

riscv64-unknown-elf-ld -melf32lriscv \
                        -e 0xBFC00000 \
                        -Ttext 0xBFC00000 \
                        -o "$work_dir/program.elf" "$work_dir/program.o"

riscv64-unknown-elf-objcopy -O binary \
                            -j .text "$work_dir/program.elf" "$work_dir/program.bin"

# Generate the disassembly and byte-oriented HEX before writing either output.
riscv64-unknown-elf-objdump -f -d --source -m riscv \
                            "$work_dir/program.elf" > "$work_dir/program.dis"
od -v -An -t x1 "$work_dir/program.bin" | tr -s '\n' | awk '{$1=$1};1' > "$work_dir/program.hex"

cat "$work_dir/program.dis" > "$disassembly"
cat "$work_dir/program.hex" > "$output_file"
cp "$work_dir/program.elf" program.elf
