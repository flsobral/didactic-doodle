#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
destination=${1:-"${MDB_SDL2_ROOT:-$root/.cache/mdb-luna-m2/sdl2}"}
depot_dir=${TOTALCROSS_DEPOT_TOOLS_DIR:-"$root/deps/totalcross-depot-tools"}

bash "$root/deps/fetch-depot-tools.sh" >/dev/null
"$depot_dir/sdl2/fetch.sh" \
  --platform macos \
  --arch arm64 \
  --release-tag sdl2-2.32.8-r2 \
  --dest "$destination"

artifact="$destination/macos/arm64"
[[ -f "$artifact/include/SDL2/SDL.h" ]] || { echo "Missing pinned SDL2 headers at $artifact" >&2; exit 1; }
[[ -f "$artifact/lib/libSDL2.a" ]] || { echo "Missing pinned SDL2 archive at $artifact" >&2; exit 1; }
[[ -f "$artifact/lib/cmake/SDL2/SDL2Config.cmake" ]] || { echo "Missing SDL2 CMake config at $artifact" >&2; exit 1; }
grep -qx 'version=2.32.8' "$artifact/manifest.txt"
grep -qx 'source_revision=98d1f3a45aae568ccd6ed5fec179330f47d4d356' "$artifact/manifest.txt"
echo "SDL2 2.32.8-r2 ready at $artifact"
