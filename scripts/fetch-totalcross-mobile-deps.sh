#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
set -euo pipefail

usage() {
  echo "Usage: $0 {android-arm64-v8a|ios-arm64|ios-simulator-arm64} [destination]" >&2
  exit 2
}

target=${1:-}
destination=${2:-}
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
depot_dir=${TOTALCROSS_DEPOT_TOOLS_DIR:-"$root/deps/totalcross-depot-tools"}
case "$target" in
  android-arm64-v8a) platform=android; arch=arm64-v8a; skia_target=android-arm64-v8a ;;
  ios-arm64) platform=ios; arch=arm64; skia_target=ios-arm64 ;;
  ios-simulator-arm64) platform=ios-simulator; arch=arm64; skia_target=ios-simulator-arm64 ;;
  *) usage ;;
esac
destination=${destination:-"$root/.cache/mdb-luna-m2/mobile-$target"}

bash "$root/deps/fetch-depot-tools.sh" >/dev/null
skia_root="$destination/skia-158dc9d7-r8"
libpng_root="$destination/libpng-1.6.48-r3"
zlib_ng_root="$destination/zlib-ng-2.1.6-r3"
bash "$root/scripts/fetch-totalcross-skia.sh" "$skia_root" "$skia_target"
"$depot_dir/libpng/fetch.sh" --platform "$platform" --arch "$arch" \
  --release-tag libpng-1.6.48-r3 --dest "$libpng_root"
"$depot_dir/zlib-ng/fetch.sh" --platform "$platform" --arch "$arch" \
  --release-tag zlib-ng-2.1.6-r3 --dest "$zlib_ng_root"

printf 'SKIA_ROOT=%s\n' "$skia_root"
printf 'LIBPNG_ROOT=%s/%s/%s\n' "$libpng_root" "$platform" "$arch"
printf 'ZLIB_NG_ROOT=%s/%s/%s\n' "$zlib_ng_root" "$platform" "$arch"
