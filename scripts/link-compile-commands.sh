#!/usr/bin/env sh
set -eu

if [ ! -f build/debug/compile_commands.json ]; then
    echo "build/debug/compile_commands.json does not exist; run: cmake --preset debug" >&2
    exit 1
fi

ln -sfn build/debug/compile_commands.json compile_commands.json
