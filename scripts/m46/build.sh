#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
set -euo pipefail
cd "$(dirname "$0")/../.."
platform=${1:?android, ios or device}
backend=${2:?cpu, opengl, vulkan or metal}
case "$platform-$backend" in
  android-cpu|android-opengl|android-vulkan|ios-cpu|ios-opengl|ios-metal|device-cpu|device-opengl|device-metal) ;;
  *) echo "Unsupported showcase combination $platform + $backend" >&2; exit 2 ;;
esac
upper=$(echo "$backend" | tr '[:lower:]' '[:upper:]')
out="${MDB_M46_OUTPUT_ROOT:-$PWD/build/m46}/$platform-$backend-skia"
mkdir -p "$out"
deps=${MDB_M46_DEPS:-"$PWD/.cache/mdb-luna-m2"}
(cd examples/mdb-m4.5/demos/assets && shasum -a 256 -c display.sha256)
if [[ $platform == android ]]; then
  base="$deps/mobile-android-arm64-v8a"
  export ANDROID_HOME=${ANDROID_HOME:-"$HOME/Library/Android/sdk"}
  (cd android && ./gradlew --max-workers 3 :showcase:assembleRelease \
    -PdoodleSkiaRoot="${M46_ANDROID_SKIA:-$base/skia-158dc9d7-r8}" \
    -PdoodleAndroidPngRoot="$base/libpng-1.6.48-r3/android/arm64-v8a" \
    -PdoodleAndroidZlibRoot="$base/zlib-ng-2.1.6-r3/android/arm64-v8a" \
    -PmdbAndroidMagicBackend="$upper")
  cp android/showcase/build/outputs/apk/release/showcase-release.apk "$out/showcase.apk"
  (cd "$out" && shasum -a 256 showcase.apk > SHA256SUMS)
else
  system=ios-simulator; sdk=iphonesimulator; minimum=14.0
  if [[ $platform == device ]]; then system=ios; sdk=iphoneos; minimum=13.0; fi
  base="$deps/mobile-$system-arm64"
  cmake -S . -B "$out" -DCMAKE_BUILD_TYPE=Release -DCMAKE_SYSTEM_NAME=iOS \
    -DCMAKE_OSX_SYSROOT="$sdk" -DCMAKE_OSX_ARCHITECTURES=arm64 \
    -DCMAKE_OSX_DEPLOYMENT_TARGET="$minimum" -DBOARD_BACKEND=IOS_NATIVE \
    -DMAGIC_BACKEND="$upper" -DDOODLE_RENDERER=SKIA -DMDB_BUILD_TESTS=OFF \
    -DMDB_BUILD_EXAMPLES=ON -DMDB_IOS_SHOWCASE=ON \
    -DDOODLE_SKIA_ROOT="${M46_IOS_SKIA:-$base/skia-158dc9d7-r8-xcode27-min$minimum}" \
    -DDOODLE_IOS_PNG_ROOT="${M46_IOS_PNG:-$base/libpng-1.6.48-r3/$system/arm64}" \
    -DDOODLE_IOS_ZLIB_ROOT="${M46_IOS_ZLIB:-$base/zlib-ng-2.1.6-r3/$system/arm64}"
  # ibtoold can inherit the parallel Make jobserver pipe and hold the build
  # open until the daemon exits. Compile the launch screen before starting it.
  if grep -q '^CMAKE_GENERATOR:INTERNAL=Unix Makefiles$' "$out/CMakeCache.txt"; then
    cmake --build "$out" --target mdb_showcase_launch --parallel 1
  fi
  cmake --build "$out" --target MDBShowcase --parallel 3
  app="$out/examples/mdb-m4.6/ios/MDBShowcase.app"
  (cd "$app" && find . -type f | LC_ALL=C sort | while read -r f; do shasum -a 256 "$f"; done) > "$out/SHA256SUMS"
fi
echo "Built $out"
