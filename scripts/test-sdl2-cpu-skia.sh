#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
build="$root/build/mdb-macos-arm64-sdl2-cpu-skia"
sdl2_root=${MDB_SDL2_ROOT:-"$root/.cache/mdb-luna-m2/sdl2"}
skia_root=${MDB_SDL2_SKIA_ROOT:-"$root/.cache/mdb-luna-m2/skia-158dc9d7-r8-macos-arm64"}

if [[ ! -f "$sdl2_root/macos/arm64/lib/libSDL2.a" ]]; then
  bash "$root/scripts/fetch-totalcross-sdl2.sh" "$sdl2_root"
fi
if [[ ! -f "$skia_root/libskia-macos-arm64.a" ]]; then
  bash "$root/scripts/fetch-totalcross-skia.sh" "$skia_root" macos-arm64
fi
[[ -f "$sdl2_root/macos/arm64/lib/cmake/SDL2/SDL2Config.cmake" ]] || { echo "Missing SDL2 2.32.8-r2 CMake package" >&2; exit 1; }
[[ -f "$skia_root/headers/modules/skia/include/core/SkCanvas.h" ]] || { echo "Missing Skia r8 headers" >&2; exit 1; }

cmake -S "$root" -B "$build" \
  -DSDL2_DIR="$sdl2_root/macos/arm64/lib/cmake/SDL2" \
  -DBOARD_BACKEND=SDL2 \
  -DMAGIC_BACKEND=CPU \
  -DDOODLE_RENDERER=SKIA \
  -DDOODLE_SKIA_ROOT="$skia_root" \
  -DMDB_BUILD_EXAMPLES=ON \
  -DMDB_BUILD_TESTS=ON
cmake --build "$build" --parallel
ctest --test-dir "$build" --output-on-failure

stage="$build/install"
consumer="$build/clean-consumer"
cmake --install "$build" --prefix "$stage"
cmake -S "$root/tests/integration/consumer" -B "$consumer" \
  -DCMAKE_PREFIX_PATH="$stage" \
  -DSDL2_DIR="$sdl2_root/macos/arm64/lib/cmake/SDL2" \
  -DDoodle_SKIA_ROOT="$skia_root" \
  -DMDB_CONSUMER_BOARD=Sdl2 \
  -DMDB_CONSUMER_LINK_SKIA=ON
cmake --build "$consumer" --parallel
"$consumer/mdb_consumer"

runtime_log="$build/sdl2-runtime.log"
SDL_VIDEODRIVER=${MDB_SDL2_VIDEO_DRIVER:-cocoa} \
  "$build/examples/sdl2/magic_doodle_board_sdl2_demo" --frames 3 >"$runtime_log" 2>&1
rg -q '^Board: SDL2 2\.32\.8 \| Magic: CPU ' "$runtime_log" || { cat "$runtime_log" >&2; echo "SDL2 runtime identity did not match" >&2; exit 1; }
rg -q '\| Doodle: Skia 158dc9d7-r8' "$runtime_log" || { cat "$runtime_log" >&2; echo "Skia r8 runtime identity did not match" >&2; exit 1; }
cat "$runtime_log"
