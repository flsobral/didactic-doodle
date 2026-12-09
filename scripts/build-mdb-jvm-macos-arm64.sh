#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
build="$root/build/mdb-jvm"
sdl2_root=${MDB_SDL2_ROOT:-"/Users/flsobral/repos/didactic-doodle-mdb-luna-m2/.cache/mdb-luna-m2/sdl2"}
skia_root=${MDB_SDL2_SKIA_ROOT:-"/Users/flsobral/repos/didactic-doodle-mdb-luna-m2/.cache/mdb-luna-m2/skia-158dc9d7-r8-macos-arm64"}

mkdir -p "$build/classes" "$build/generated" "$build/portable" "$build/test-classes"
find "$build/classes" -type f -delete
find "$build/generated" -type f -delete
find "$build/portable" -type f -delete
javac --release 17 -h "$build/generated" -d "$build/classes" \
  $(rg --files "$root/bindings/java/api" "$root/bindings/java/jvm" -g '*.java')
python3 "$root/scripts/project-mdb-portable-classes.py" "$build/classes" "$build/portable"
cmake -S "$root" -B "$root/build/mdb-jni-macos-arm64" \
  -DSDL2_DIR="$sdl2_root/macos/arm64/lib/cmake/SDL2" \
  -DPNG_LIBRARY=/opt/homebrew/lib/libpng.a \
  -DBOARD_BACKEND=SDL2 -DMAGIC_BACKEND=CPU -DDOODLE_RENDERER=SKIA \
  -DDOODLE_SKIA_ROOT="$skia_root" -DMDB_BUILD_JNI=ON \
  -DMDB_JNI_GENERATED_DIR="$build/generated" -DMDB_BUILD_TESTS=ON \
  -DMDB_BUILD_EXAMPLES=OFF
cmake --build "$root/build/mdb-jni-macos-arm64" --parallel
python3 "$root/scripts/check-mdb-jni-dependencies.py" \
  "$root/build/mdb-jni-macos-arm64/libmdb_jni.dylib"
python3 "$root/scripts/package-mdb-jvm-jar.py" \
  --classes "$build/classes" \
  --resources "$root/bindings/java/resources" \
  --implementation-version 0.1.0-m4.5.2-dev --bridge-abi 2 \
  --output "$build/mdb-desktop.jar" \
  --native "macos-arm64=$root/build/mdb-jni-macos-arm64/libmdb_jni.dylib"
mkdir -p "$build/test-classes"
find "$build/test-classes" -type f -delete
javac --release 17 -cp "$build/classes" -d "$build/test-classes" \
  $(rg --files "$root/bindings/java/tests" -g '*.java')
jar --create --file "$build/mdb-portable.jar" -C "$build/portable" .
python3 "$root/scripts/verify-mdb-portable-projection.py" \
  "$build/mdb-portable.jar" "$build/mdb-desktop.jar"
