#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
android_home=${ANDROID_HOME:-"$HOME/Library/Android/sdk"}
deps_root=${MDB_MOBILE_DEPS_ROOT:-"$root/.cache/mdb-luna-m2/mobile-android-arm64-v8a"}
skia_root=${MDB_ANDROID_SKIA_ROOT:-"$deps_root/skia-158dc9d7-r8"}
png_root=${MDB_ANDROID_PNG_ROOT:-"$deps_root/libpng-1.6.48-r3/android/arm64-v8a"}
zlib_root=${MDB_ANDROID_ZLIB_ROOT:-"$deps_root/zlib-ng-2.1.6-r3/android/arm64-v8a"}

if [[ ! -f "$skia_root/headers/modules/skia/include/core/SkCanvas.h" ||
      ! -f "$png_root/include/png.h" || ! -f "$zlib_root/include/zlib.h" ]]; then
  bash "$root/scripts/fetch-totalcross-mobile-deps.sh" android-arm64-v8a "$deps_root"
fi
bash "$root/scripts/test-mobile-static-consumers.sh" android-arm64-v8a

[[ -x "$root/android/gradlew" ]] || { echo "Missing Android Gradle wrapper" >&2; exit 1; }
[[ -d "$android_home/platforms/android-36" ]] || { echo "Missing Android SDK platform 36 at $android_home" >&2; exit 1; }
[[ -d "$android_home/ndk/28.2.13676358" ]] || { echo "Missing Android NDK 28.2.13676358 at $android_home" >&2; exit 1; }
(
  cd "$root/android"
  ANDROID_HOME="$android_home" ./gradlew --no-daemon :app:assembleDebug \
    -PdoodleSkiaRoot="$skia_root" \
    -PdoodleAndroidPngRoot="$png_root" \
    -PdoodleAndroidZlibRoot="$zlib_root" \
    -PmdbAndroidMagicBackend=CPU
)

apk="$root/android/app/build/outputs/apk/debug/app-debug.apk"
[[ -f "$apk" ]] || { echo "Android APK was not produced: $apk" >&2; exit 1; }
aapt=$(find "$android_home/build-tools" -mindepth 2 -maxdepth 2 -type f -name aapt -print | sort -V | tail -n 1)
[[ -x "$aapt" ]] || { echo "Android aapt was not found under $android_home/build-tools" >&2; exit 1; }
badging=$("$aapt" dump badging "$apk")
printf '%s\n' "$badging" | grep -qE "^sdkVersion:'24'$" || { printf '%s\n' "$badging" >&2; echo "APK minSdk is not 24" >&2; exit 1; }
printf '%s\n' "$badging" | grep -qE "^targetSdkVersion:'36'$" || { printf '%s\n' "$badging" >&2; echo "APK targetSdk is not 36" >&2; exit 1; }
printf '%s\n' "$badging" | grep -qE "^native-code: 'arm64-v8a'$" || { printf '%s\n' "$badging" >&2; echo "APK does not contain arm64-v8a" >&2; exit 1; }
printf 'Android API 24 APK: %s\n' "$apk"
printf '%s\n' "$badging" | grep -E "^(sdkVersion|targetSdkVersion|native-code):"
