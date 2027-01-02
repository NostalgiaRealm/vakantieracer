#!/usr/bin/env bash
# Builds the game program for the browser: build/engine/vakantieracer.{js,wasm}. NAMES=ON keeps function names.
# MEMORY_CHECK=ON: build/engine-check/, which stops at every access outside a table.
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
if ! command -v emcmake >/dev/null; then
    # shellcheck disable=SC1091
    source "${EMSDK_DIR:-$root/toolchain/emsdk}/emsdk_env.sh" >/dev/null 2>&1
fi
mkdir -p "$root/build"
out="$root/build/engine"; [ "${MEMORY_CHECK:-OFF}" = ON ] && out="$root/build/engine-check"
emcmake cmake -S "$root/port" -B "$out" -G Ninja -DCMAKE_BUILD_TYPE="${BUILD_TYPE:-Release}" \
    -DNAMES="${NAMES:-OFF}" -DMEMORY_CHECK="${MEMORY_CHECK:-OFF}" >"$root/build/cmake.log" 2>&1 || { tail -30 "$root/build/cmake.log"; exit 1; }
cmake --build "$out" -j "${JOBS:-12}" -- -k 0 --quiet
