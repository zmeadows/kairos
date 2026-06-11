#!/usr/bin/env sh
set -eu

cmake --build --preset debug
ctest --preset debug
