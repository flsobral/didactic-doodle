#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
destination=${1:-"${MDB_SDL2_ROOT:-$root/.cache/mdb-luna-m2/sdl2}"}
target=${2:-macos-arm64}
depot_dir=${TOTALCROSS_DEPOT_TOOLS_DIR:-"$root/deps/totalcross-depot-tools"}

case "$target" in
  macos-arm64) platform=macos; arch=arm64; artifact="$destination/macos/arm64" ;;
  linux-x86_64) platform=linux; arch=amd64; artifact="$destination/linux/x86_64" ;;
  windows-x86) platform=windows; arch=x86; artifact="$destination/windows/x86" ;;
  *) echo "Unsupported SDL2 artifact: $target" >&2; exit 2 ;;
esac

bash "$root/deps/fetch-depot-tools.sh" >/dev/null
"$depot_dir/sdl2/fetch.sh" \
  --platform "$platform" \
  --arch "$arch" \
  --release-tag sdl2-2.32.8-r2 \
  --dest "$destination"

[[ -f "$artifact/include/SDL2/SDL.h" ]] || { echo "Missing pinned SDL2 headers at $artifact" >&2; exit 1; }
if [[ "$platform" == macos || "$platform" == linux ]]; then
  [[ -f "$artifact/lib/libSDL2.a" ]] || { echo "Missing pinned SDL2 archive at $artifact" >&2; exit 1; }
else
  [[ -f "$artifact/lib/SDL2-static.lib" || -f "$artifact/lib/SDL2.lib" ]] || { echo "Missing pinned SDL2 archive at $artifact" >&2; exit 1; }
fi
[[ -f "$artifact/lib/cmake/SDL2/SDL2Config.cmake" ]] || { echo "Missing SDL2 CMake config at $artifact" >&2; exit 1; }
grep -qx 'version=2.32.8' "$artifact/manifest.txt"
grep -qx 'source_revision=98d1f3a45aae568ccd6ed5fec179330f47d4d356' "$artifact/manifest.txt"
if [[ "$target" == linux-x86_64 ]]; then
  grep -qx 'platform_arch=linux/x86_64' "$artifact/manifest.txt"
else
  grep -qx "platform_arch=$platform/$arch" "$artifact/manifest.txt"
fi
echo "SDL2 2.32.8-r2 $target ready at $artifact"
