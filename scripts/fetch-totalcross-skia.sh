#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only

set -euo pipefail

# Downloads an externally published, pinned Skia build through the pinned
# TotalCross depot. It keeps generated headers and libraries outside Git.
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
destination=${1:-"$root/.cache/mdb-luna-m2/skia-158dc9d7-r8-macos-arm64"}
target=${2:-macos-arm64}
depot_fetch="$root/deps/fetch-depot-tools.sh"
depot_dir=${TOTALCROSS_DEPOT_TOOLS_DIR:-"$root/deps/totalcross-depot-tools"}
font=https://raw.githubusercontent.com/google/skia/158dc9d7d4c/resources/fonts/Roboto-Regular.ttf

case "$target" in
  macos-arm64) platform=macos; arch=arm64; artifact=macos/arm64/libskia.a; extension=a ;;
  linux-x86_64) platform=linux; arch=x86_64; artifact=linux/x86_64/libskia.a; extension=a ;;
  linux-aarch64) platform=linux; arch=aarch64; artifact=linux/aarch64/libskia.a; extension=a ;;
  linux-armv7l) platform=linux; arch=armv7l; artifact=linux/armv7l/libskia.a; extension=a ;;
  android-arm64-v8a) platform=android; arch=arm64-v8a; artifact=android/arm64-v8a/libskia.a; extension=a ;;
  ios-arm64) platform=ios; arch=arm64; artifact=ios/arm64/libskia.a; extension=a ;;
  ios-simulator-arm64) platform=ios-simulator; arch=arm64; artifact=ios-simulator/arm64/libskia.a; extension=a ;;
  wasm32) platform=wasm; arch=wasm32; artifact=wasm/wasm32/libskia.a; extension=a ;;
  windows-x64) platform=windows; arch=x64; artifact=windows/x64/libskia.lib; extension=lib ;;
  windows-arm64) platform=windows; arch=arm64; artifact=windows/arm64/libskia.lib; extension=lib ;;
  windows-x86) platform=windows; arch=x86; artifact=windows/x86/libskia.lib; extension=lib ;;
  *) echo "Unsupported Skia artifact: $target" >&2; exit 2 ;;
esac

[[ -f "$depot_fetch" ]] || { echo "Missing depot bootstrap script: $depot_fetch" >&2; exit 1; }
bash "$depot_fetch" >/dev/null
skia="$depot_dir/skia"
"$skia/fetch.sh" --platform "$platform" --arch "$arch"

# The depot fetcher installs every platform build manifest when --install-dev
# is selected.  Its current Windows shell path retains CRLF in those manifest
# URLs, even though the target archive and shared header bundle are valid.
# Keep the official fetcher responsible for the target artifact and install
# just the declared shared development bundle here.
dev_info=$(python3 - "$skia/artifacts.json" <<'PY'
import json
import pathlib
import sys

manifest = json.loads(pathlib.Path(sys.argv[1]).read_text())
source = manifest["defaults"]["source"]
bundle = manifest["defaults"]["dev_bundle"]
print(source["repo"])
print(source["tag"])
print(bundle["artifact_name"])
PY
)
dev_repo=$(printf '%s\n' "$dev_info" | sed -n '1p')
dev_tag=$(printf '%s\n' "$dev_info" | sed -n '2p')
dev_bundle=$(printf '%s\n' "$dev_info" | sed -n '3p')
[[ -n "$dev_repo" && -n "$dev_tag" && -n "$dev_bundle" ]] || { echo "Invalid Skia development-bundle metadata" >&2; exit 1; }
dev_archive=$(mktemp "${TMPDIR:-/tmp}/skia-dev-headers.XXXXXX.zip")
dev_extract=$(mktemp -d "${TMPDIR:-/tmp}/skia-dev-headers.XXXXXX")
stage_dir=
trap 'rm -f "$dev_archive"; rm -rf "$dev_extract"; if [[ -n "$stage_dir" ]]; then rm -rf "$stage_dir"; fi' EXIT
curl -L --fail --retry 3 -o "$dev_archive" "https://github.com/$dev_repo/releases/download/$dev_tag/$dev_bundle"
python3 - "$dev_archive" "$dev_extract" "$skia/local" <<'PY'
import pathlib
import shutil
import sys
import zipfile

archive, extract_dir, destination = map(pathlib.Path, sys.argv[1:])
with zipfile.ZipFile(archive) as bundle:
    bundle.extractall(extract_dir)
source = extract_dir / "modules" / "skia"
if not source.is_dir():
    raise SystemExit("Skia development bundle does not contain modules/skia")
destination.mkdir(parents=True, exist_ok=True)
for entry in source.iterdir():
    target = destination / entry.name
    if target.exists():
        if target.is_dir():
            shutil.rmtree(target)
        else:
            target.unlink()
    shutil.move(str(entry), str(target))
PY

source_root="$skia/local"
source_library="$source_root/out/Release/$artifact"
[[ -f "$source_root/include/core/SkCanvas.h" && -f "$source_library" ]] || { echo "Incomplete Skia depot artifact for $target" >&2; exit 1; }
source_sha=$(python3 - "$source_library" <<'PY'
import hashlib
import pathlib
import sys

digest = hashlib.sha256(pathlib.Path(sys.argv[1]).read_bytes()).hexdigest()
print(digest)
PY
)
if [[ -e "$destination" ]]; then
  if [[ -f "$destination/.mdb-skia-artifact" ]] &&
     grep -qx "release=skia-158dc9d7-r8" "$destination/.mdb-skia-artifact" &&
     grep -qx "target=$target" "$destination/.mdb-skia-artifact" &&
     grep -qx "depot_ref=0fd3c98727c87a441bc9c8d2c8dd2b731ef0861a" "$destination/.mdb-skia-artifact" &&
     grep -qx "sha256=$source_sha" "$destination/.mdb-skia-artifact" &&
     [[ -f "$destination/headers/modules/skia/include/core/SkCanvas.h" ]] &&
     [[ -f "$destination/libskia-$target.$extension" ]]; then
    echo "Reusing Skia 158dc9d7-r8/$target at $destination"
    exit 0
  fi
  echo "Refusing to replace existing Skia destination: $destination" >&2
  echo "Choose a new destination or remove the incomplete M2 cache explicitly." >&2
  exit 1
fi
mkdir -p "$(dirname "$destination")"
stage_dir=$(mktemp -d "$(dirname "$destination")/.skia-mdb-luna.XXXXXX")
mkdir -p "$stage_dir/headers/modules/skia"
cp -R "$source_root/include" "$stage_dir/headers/modules/skia/include"
cp -R "$source_root/src" "$stage_dir/headers/modules/skia/src"
cp "$source_library" "$stage_dir/libskia-$target.$extension"
if [[ "$target" == wasm32 ]]; then curl -L --fail --retry 3 -o "$stage_dir/Roboto-Regular.ttf" "$font"; fi
{
  printf '%s\n' 'release=skia-158dc9d7-r8'
  printf 'target=%s\n' "$target"
  printf 'depot_ref=%s\n' '0fd3c98727c87a441bc9c8d2c8dd2b731ef0861a'
  printf 'sha256=%s\n' "$source_sha"
} > "$stage_dir/.mdb-skia-artifact"
mv "$stage_dir" "$destination"
stage_dir=
echo "Skia ready at $destination"
