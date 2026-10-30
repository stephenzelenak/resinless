#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

builds=(
    unix-gcc-release
    unix-clang-release
    linux-gcc-profile
    linux-clang-profile
)

commands=()

for build in "${builds[@]}"; do
    binary="$repo_root/build/$build/resinless"

    if [[ -x "$binary" ]]; then
        echo "Found: $build"

        commands+=(
            -n "$build"
            "$binary keqing aggravate 10000000 --seed 10"
        )
    fi
done

if (( ${#commands[@]} == 0 )); then
    echo "No benchmark binaries found." >&2
    exit 1
fi

hyperfine \
    --warmup 3 \
    --runs 15 \
    "${commands[@]}"
