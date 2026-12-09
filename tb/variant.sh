#!/usr/bin/env bash

# Select the core and its supported instructions
variant=${VARIANT:-cache-rv32im}
enable_cache=0
enable_m=0
case "$variant" in
    single)
        pipelined=0
        full_rv32i=0
        ;;
    single-rv32i)
        pipelined=0
        full_rv32i=1
        ;;
    pipe-rv32i)
        pipelined=1
        full_rv32i=1
        ;;
    cache-rv32i|cache-rv32im)
        pipelined=1
        full_rv32i=1
        enable_cache=1
        if [[ "$variant" == cache-rv32im ]]; then
            enable_m=1
        fi
        ;;
    *)
        echo "Unsupported variant: $VARIANT" >&2
        exit 1
        ;;
esac

top_variant_args=(
    "-GFULL_RV32I=1'b${full_rv32i}"
    "-GPIPELINED=1'b${pipelined}"
    "-GENABLE_CACHE=1'b${enable_cache}"
    "-GENABLE_M=1'b${enable_m}"
)
