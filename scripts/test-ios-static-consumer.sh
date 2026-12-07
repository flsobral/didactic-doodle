#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
set -euo pipefail

target=${1:-}
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
if [[ -n ${TOTALCROSS_DEPOT_TOOLS_DIR:-} ]]; then
  depot_dir=$TOTALCROSS_DEPOT_TOOLS_DIR
else
  bash "$root/deps/fetch-depot-tools.sh" >/dev/null
  depot_dir="$root/deps/totalcross-depot-tools"
  export TOTALCROSS_DEPOT_TOOLS_DIR="$depot_dir"
fi

case "$target" in
  ios-arm64)
    export MDB_IOS_DEVICE_SKIA_ROOT="$root/.cache/mdb-luna-m2/mobile-ios-arm64/skia-158dc9d7-r8-xcode27-min13.0"
    export MDB_IOS_DEVICE_PNG_ROOT="$depot_dir/libpng/local/ios/arm64"
    export MDB_IOS_DEVICE_ZLIB_ROOT="$depot_dir/zlib-ng/local/ios/arm64"
    ;;
  ios-simulator-arm64)
    export MDB_IOS_SIMULATOR_SKIA_ROOT="$root/.cache/mdb-luna-m2/mobile-ios-simulator-arm64/skia-158dc9d7-r8-xcode27-min14.0"
    export MDB_IOS_SIMULATOR_PNG_ROOT="$depot_dir/libpng/local/ios-simulator/arm64"
    export MDB_IOS_SIMULATOR_ZLIB_ROOT="$depot_dir/zlib-ng/local/ios-simulator/arm64"
    ;;
  *) echo "Usage: $0 {ios-arm64|ios-simulator-arm64}" >&2; exit 2 ;;
esac

bash "$root/scripts/build-mdb-ios-skia.sh" "$target"
bash "$root/scripts/test-mobile-static-consumers.sh" "$target"
