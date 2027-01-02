#!/usr/bin/env bash
# Builds the game program for the browser: build/engine/vakantieracer.{js,wasm}. NAMES=ON keeps function names.
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
if ! command -v emcmake >/dev/null; then
    # shellcheck disable=SC1091
    source "${EMSDK_DIR:-$root/toolchain/emsdk}/emsdk_env.sh" >/dev/null 2>&1
fi
mkdir -p "$root/build"
emcmake cmake -S "$root/port" -B "$root/build/engine" -G Ninja -DCMAKE_BUILD_TYPE="${BUILD_TYPE:-Release}" \
    -DNAMES="${NAMES:-OFF}" >"$root/build/cmake.log" 2>&1 || { tail -30 "$root/build/cmake.log"; exit 1; }
cmake --build "$root/build/engine" -j "${JOBS:-12}" -- -k 0 --quiet
