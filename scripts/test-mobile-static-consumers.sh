#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
set -euo pipefail

usage() {
  echo "Usage: $0 {android-arm64-v8a|ios-arm64|ios-simulator-arm64}" >&2
  exit 2
}

target=${1:-}
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
deps_root=${MDB_MOBILE_DEPS_ROOT:-"$root/.cache/mdb-luna-m2/mobile-$target"}
case "$target" in
  android-arm64-v8a)
    platform=android
    arch=arm64-v8a
    board=ANDROID_NATIVE
    build="$root/build/mdb-android-arm64-v8a-android-native-cpu-skia"
    consumer_build="$build/clean-consumer-api24"
    skia_root=${MDB_ANDROID_SKIA_ROOT:-"$deps_root/skia-158dc9d7-r8"}
    png_root=${MDB_ANDROID_PNG_ROOT:-"$deps_root/libpng-1.6.48-r3/android/arm64-v8a"}
    zlib_root=${MDB_ANDROID_ZLIB_ROOT:-"$deps_root/zlib-ng-2.1.6-r3/android/arm64-v8a"}
    ;;
  ios-arm64)
    platform=ios
    arch=arm64
    board=IOS_NATIVE
    sysroot=iphoneos
    expected_minos=13.0
    build="$root/build/mdb-ios-arm64-ios-native-cpu-skia"
    consumer_build="$build/clean-consumer-ios13-device"
    skia_root=${MDB_IOS_DEVICE_SKIA_ROOT:-"$deps_root/skia-158dc9d7-r8-xcode27-min13.0"}
    png_root=${MDB_IOS_DEVICE_PNG_ROOT:-"$deps_root/libpng-1.6.48-r3/ios/arm64"}
    zlib_root=${MDB_IOS_DEVICE_ZLIB_ROOT:-"$deps_root/zlib-ng-2.1.6-r3/ios/arm64"}
    ;;
  ios-simulator-arm64)
    platform=ios-simulator
    arch=arm64
    board=IOS_NATIVE
    sysroot=iphonesimulator
    expected_minos=14.0
    build="$root/build/mdb-ios-simulator-arm64-ios-native-cpu-skia"
    consumer_build="$build/clean-consumer-ios13-simulator"
    skia_root=${MDB_IOS_SIMULATOR_SKIA_ROOT:-"$deps_root/skia-158dc9d7-r8-xcode27-min14.0"}
    png_root=${MDB_IOS_SIMULATOR_PNG_ROOT:-"$deps_root/libpng-1.6.48-r3/ios-simulator/arm64"}
    zlib_root=${MDB_IOS_SIMULATOR_ZLIB_ROOT:-"$deps_root/zlib-ng-2.1.6-r3/ios-simulator/arm64"}
    ;;
  *) usage ;;
esac

if [[ ! -f "$skia_root/headers/modules/skia/include/core/SkCanvas.h" ||
      ! -f "$png_root/include/png.h" ||
      ! -f "$zlib_root/include/zlib.h" ]]; then
  bash "$root/scripts/fetch-totalcross-mobile-deps.sh" "$target" "$deps_root"
fi
[[ -f "$skia_root/headers/modules/skia/include/core/SkCanvas.h" ]] || { echo "Missing pinned Skia r8 headers at $skia_root" >&2; exit 1; }
[[ -f "$png_root/include/png.h" && -f "$png_root/lib/libpng16.a" ]] || { echo "Missing pinned libpng r3 archive at $png_root" >&2; exit 1; }
[[ -f "$zlib_root/include/zlib.h" && -f "$zlib_root/lib/libz.a" ]] || { echo "Missing pinned zlib-ng r3 archive at $zlib_root" >&2; exit 1; }

common_args=(
  -DBOARD_BACKEND="$board"
  -DMAGIC_BACKEND=CPU
  -DDOODLE_RENDERER=SKIA
  -DDOODLE_SKIA_ROOT="$skia_root"
  -DMDB_BUILD_TESTS=OFF
  -DMDB_BUILD_EXAMPLES=OFF
)
consumer_args=(
  -DCMAKE_PREFIX_PATH="$build/install"
  -DCMAKE_FIND_ROOT_PATH_MODE_PACKAGE=NEVER
  -DDoodle_SKIA_ROOT="$skia_root"
  -DMDB_CONSUMER_BOARD="$([[ "$board" == ANDROID_NATIVE ]] && echo Android || echo Ios)"
  -DMDB_CONSUMER_LINK_SKIA=ON
)
if [[ "$platform" == android ]]; then
  android_home=${ANDROID_HOME:-"$HOME/Library/Android/sdk"}
  ndk=${ANDROID_NDK_HOME:-"$android_home/ndk/28.2.13676358"}
  toolchain="$ndk/build/cmake/android.toolchain.cmake"
  [[ -f "$toolchain" ]] || { echo "Missing NDK 28.2.13676358 toolchain at $toolchain" >&2; exit 1; }
  system_args=(
    -DCMAKE_TOOLCHAIN_FILE="$toolchain"
    -DANDROID_ABI=arm64-v8a
    -DANDROID_PLATFORM=android-24
    -DANDROID_USE_LEGACY_TOOLCHAIN_FILE=OFF
  )
  common_args+=("-DDOODLE_ANDROID_PNG_ROOT=$png_root" "-DDOODLE_ANDROID_ZLIB_ROOT=$zlib_root")
  consumer_args+=("-DDoodle_ANDROID_PNG_ROOT=$png_root" "-DDoodle_ANDROID_ZLIB_ROOT=$zlib_root")
else
  skia_archive="$skia_root/libskia-$target.a"
  "$root/scripts/check-apple-static-archive-minimum.py" "$skia_archive" "$platform" "$expected_minos"
  system_args=(
    -DCMAKE_SYSTEM_NAME=iOS
    -DCMAKE_OSX_SYSROOT="$sysroot"
    -DCMAKE_OSX_ARCHITECTURES=arm64
    -DCMAKE_OSX_DEPLOYMENT_TARGET="$expected_minos"
  )
  common_args+=("-DDOODLE_IOS_PNG_ROOT=$png_root" "-DDOODLE_IOS_ZLIB_ROOT=$zlib_root")
  consumer_args+=("-DDoodle_IOS_PNG_ROOT=$png_root" "-DDoodle_IOS_ZLIB_ROOT=$zlib_root")
fi

cmake -S "$root" -B "$build" "${system_args[@]}" "${common_args[@]}"
cmake --build "$build" --parallel
cmake --install "$build" --prefix "$build/install"
cmake -S "$root/tests/integration/consumer" -B "$consumer_build" \
  "${system_args[@]}" "${consumer_args[@]}"
cmake --build "$consumer_build" --parallel

consumer_binary="$consumer_build/mdb_consumer"
if [[ "$platform" != android && -f "$consumer_build/mdb_consumer.app/mdb_consumer" ]]; then
  consumer_binary="$consumer_build/mdb_consumer.app/mdb_consumer"
fi
file "$consumer_binary"
if [[ "$platform" == android ]]; then
  case "$(uname -s)" in
    Darwin) ndk_host=darwin-x86_64 ;;
    Linux) ndk_host=linux-x86_64 ;;
    *) echo "Unsupported NDK host: $(uname -s)" >&2; exit 1 ;;
  esac
  "$ndk/toolchains/llvm/prebuilt/$ndk_host/bin/llvm-readelf" -h "$consumer_binary" | grep -E 'Machine:.*AArch64'
else
  build_metadata=$(xcrun vtool -show-build "$consumer_binary")
  printf '%s\n' "$build_metadata"
  if [[ "$platform" == ios ]]; then
    printf '%s\n' "$build_metadata" | grep -qE 'platform IOS$'
  else
    printf '%s\n' "$build_metadata" | grep -qE 'platform IOSSIMULATOR$'
  fi
  printf '%s\n' "$build_metadata" | grep -qE "minos ${expected_minos}"
fi
echo "Clean $target static consumer built and linked: $consumer_binary"
