#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
set -euo pipefail
cd "$(dirname "$0")/../.."
dep=/Users/flsobral/repos/didactic-doodle-mdb-luna-m2/.cache/mdb-luna-m2
sdl=${MDB_SDL2_ROOT:-"$dep/sdl2"}/macos/arm64
skia=${MDB_SDL2_SKIA_ROOT:-"$dep/skia-158dc9d7-r8-macos-arm64"}
b="$PWD/build/m45-macos-arm64-sdl2-cpu-skia"
src=examples/mdb-m4.5/demos
case ${1:-capture} in
  capture|demos)
    extra=(-DCMAKE_PROJECT_Board_INCLUDE="$PWD/scripts/m45/input.cmake"
           -DCMAKE_PROJECT_Magic_INCLUDE="$PWD/scripts/m45/probe.cmake")
    ;;
  standard)
    b="$b-standard"
    extra=(-DCMAKE_EXPORT_COMPILE_COMMANDS=ON)
    ;;
  *) echo "usage: $0 [standard|capture|demos]" >&2; exit 2 ;;
esac
if [[ ${1:-} != demos ]]; then
  cmake -S . -B "$b/native" -DCMAKE_BUILD_TYPE=Release -DSDL2_DIR="$sdl/lib/cmake/SDL2" \
    -DPNG_LIBRARY=/opt/homebrew/lib/libpng.a -DBOARD_BACKEND=SDL2 -DMAGIC_BACKEND=CPU \
    -DDOODLE_RENDERER=SKIA -DDOODLE_SKIA_ROOT="$skia" -DMDB_BUILD_JNI=ON \
    -DMDB_JNI_GENERATED_DIR="$PWD/build/mdb-jvm/generated" -DMDB_BUILD_TESTS=ON \
    -DMDB_BUILD_EXAMPLES=OFF "${extra[@]}"
  cmake --build "$b/native" --parallel
  cmake --install "$b/native" --prefix "$b/install"
  mkdir -p "$b/resources/META-INF/mdb/display"
  cp -R bindings/java/resources/. "$b/resources/"
  cp "$src"/assets/{MDB-*.ttf,Montserrat-OFL.txt} "$b/resources/META-INF/mdb/display/"
  (cd "$src/assets" && shasum -a 256 -c display.sha256)
  python3 scripts/package-mdb-jvm-jar.py --classes build/mdb-jvm/classes \
    --resources "$b/resources" --implementation-version 0.1.0-m4.5.2-dev \
    --bridge-abi 2 --output "$b/demo.jar" --native "macos-arm64=$b/native/libmdb_jni.dylib"
  cmake -S "$src/c" -B "$b/c" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$b/install;$sdl" \
    -DSDL2_DIR="$sdl/lib/cmake/SDL2" -DDoodle_SKIA_ROOT="$skia"
fi
cmake --build "$b/c" --parallel
"$b/c/mdb_demo_c" --verify-fixture
javac --release 17 -cp "$b/demo.jar" -d "$b/classes" "$src"/java/com/totalcross/mdb/demo/*.java
java -ea -cp "$b/classes:$b/demo.jar" com.totalcross.mdb.demo.MdbDemos --verify-fixture
