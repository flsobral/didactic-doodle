#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
set -euo pipefail

usage() {
  echo "Usage: $0 {ios-arm64|ios-simulator-arm64}" >&2
  exit 2
}

target=${1:-}
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
case "$target" in
  ios-arm64) platform=ios; arch=arm64; minimum=13.0; wrapper=build-ios-arm64.sh ;;
  ios-simulator-arm64) platform=ios-simulator; arch=arm64; minimum=14.0; wrapper=build-ios-simulator-arm64.sh ;;
  *) usage ;;
esac

if [[ -n ${TOTALCROSS_DEPOT_TOOLS_DIR:-} ]]; then
  depot_dir=$TOTALCROSS_DEPOT_TOOLS_DIR
else
  bash "$root/deps/fetch-depot-tools.sh" >/dev/null
  depot_dir="$root/deps/totalcross-depot-tools"
fi

source_commit=158dc9d7d4cafb177b99b68c5dc502f8f4282092
build_root="$root/build/mdb-luna-m2/skia-$target-min$minimum-iphonedeploymenttarget"
deps_root="$root/.cache/mdb-luna-m2/mobile-$target"
destination="$deps_root/skia-158dc9d7-r8-xcode27-min$minimum"
source_dir="$depot_dir/skia/skia"
depot_revision=$(git -C "$depot_dir" rev-parse HEAD)

if [[ -f "$destination/.mdb-skia-artifact" ]]; then
  grep -qx "source_revision=$source_commit" "$destination/.mdb-skia-artifact" || { echo "Refusing to reuse Skia cache with a different source revision: $destination" >&2; exit 1; }
  grep -qx "depot_revision=$depot_revision" "$destination/.mdb-skia-artifact" || { echo "Refusing to reuse Skia cache with a different depot revision: $destination" >&2; exit 1; }
  grep -qx "target=$target" "$destination/.mdb-skia-artifact" || { echo "Refusing to reuse Skia cache with a different target: $destination" >&2; exit 1; }
  grep -qx "minimum=$minimum" "$destination/.mdb-skia-artifact" || { echo "Refusing to reuse Skia cache with a different minimum: $destination" >&2; exit 1; }
  [[ -f "$destination/libskia-$target.a" && -f "$destination/headers/modules/skia/include/core/SkCanvas.h" ]] || { echo "Incomplete locally rebuilt Skia cache: $destination" >&2; exit 1; }
  cached_sha=$(shasum -a 256 "$destination/libskia-$target.a" | awk '{print $1}')
  grep -qx "sha256=$cached_sha" "$destination/.mdb-skia-artifact" || { echo "Skia cache checksum mismatch: $destination" >&2; exit 1; }
  echo "Reusing locally rebuilt Skia $target at $destination"
  exit 0
fi

bash "$depot_dir/skia/scripts/fetch-source.sh"
actual_source_commit=$(git -C "$source_dir" rev-parse HEAD)
[[ "$actual_source_commit" == "$source_commit" ]] || { echo "Skia source is $actual_source_commit, expected pinned revision $source_commit" >&2; exit 1; }
bash "$depot_dir/skia/scripts/fetch-prebuilt-deps.sh" "$platform" "$arch"

mkdir -p "$build_root"
(
  export SKIA_DIR="$source_dir"
  export DEPOT_TOOLS_DIR="$depot_dir/skia/depot_tools"
  export DIST_DIR="$build_root/dist"
  export OUT_DIR="$build_root/out"
  export STAGING_DIR="$build_root/staging"
  export SKIA_USE_DEPOT_PREBUILTS=1
  export SKIA_USE_CCACHE=0
  bash "$depot_dir/skia/scripts/$wrapper"
)

archive="$build_root/dist/libskia-$target.a"
"$root/scripts/check-apple-static-archive-minimum.py" "$archive" "$platform" "$minimum"
sha256=$(shasum -a 256 "$archive" | awk '{print $1}')
mkdir -p "$deps_root"
stage=$(mktemp -d "$deps_root/.skia-source-m2.XXXXXX")
trap 'if [[ -n ${stage:-} ]]; then rm -rf "$stage"; fi' EXIT
mkdir -p "$stage/headers/modules/skia"
cp -R "$source_dir/include" "$stage/headers/modules/skia/include"
cp -R "$source_dir/src" "$stage/headers/modules/skia/src"
cp "$archive" "$stage/libskia-$target.a"
cp "$build_root/dist/SkiaBuildConfig-$target.cmake" "$stage/SkiaBuildConfig-$target.cmake"
{
  printf 'source_revision=%s\n' "$source_commit"
  printf 'depot_revision=%s\n' "$depot_revision"
  printf 'target=%s\n' "$target"
  printf 'minimum=%s\n' "$minimum"
  printf 'sha256=%s\n' "$sha256"
} > "$stage/.mdb-skia-artifact"
mv "$stage" "$destination"
stage=
printf 'Locally rebuilt Skia %s from %s; minimum=%s; sha256=%s\n' "$target" "$source_commit" "$minimum" "$sha256"
printf 'SKIA_ROOT=%s\n' "$destination"
