#!/bin/sh
set -eu

repo_root="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"
build_dir="$repo_root/build/linux-gcc-profile"
binary="$build_dir/resinless"
perf_data="$build_dir/perf.data"

cmake --preset linux-gcc-profile -S "$repo_root"
cmake --build "$build_dir" -j

perf record \
    -o "$perf_data" \
    --call-graph dwarf,16384 \
    -- "$binary" keqing aggravate 10000000 --seed 1

perf report -i "$perf_data"
