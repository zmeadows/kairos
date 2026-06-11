#!/usr/bin/env sh
set -eu

cmake --build --preset release
./build/release/src/bench/kairos_bench "$@"
