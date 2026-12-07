#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
set -euo pipefail

# Compile/link-only Win32 x86 check for macOS hosts with clang-cl, LLD, xwin,
# and the pinned TotalCross static packages. A PE32 executable is not run here.
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
cache=${MDB_WIN32_DEPS_ROOT:-"$root/.cache/mdb-luna-m2/win32-x86"}
depot_dir=${TOTALCROSS_DEPOT_TOOLS_DIR:-"$root/deps/totalcross-depot-tools"}
depot_ref=${MDB_WIN32_DEPOT_REF:-0fd3c98727c87a441bc9c8d2c8dd2b731ef0861a}
xwin_root=${MDB_WIN32_XWIN_ROOT:-"$root/.cache/mdb-luna-m2/xwin/splat"}
build=${MDB_WIN32_BUILD_DIR:-"$root/build/mdb-win32-x86-sdl2-cpu-skia-clang-release"}
sdl2_root="$cache/sdl2"
sdl2="$sdl2_root/windows/x86"
png_root="$cache/libpng/windows/x86"
zlib_root="$cache/zlib-ng/windows/x86"
skia_root=${MDB_WIN32_SKIA_ROOT:-"$cache/skia-158dc9d7-r8"}

if [[ ! -d "$xwin_root/crt" || ! -d "$xwin_root/sdk" ]]; then
  echo "Set MDB_WIN32_XWIN_ROOT to the xwin splat containing crt/ and sdk/." >&2
  exit 1
fi

validate_depot_checkout() {
  [[ -x "$depot_dir/sdl2/fetch.sh" && -x "$depot_dir/skia/fetch.sh" &&
     -x "$depot_dir/libpng/fetch.sh" && -x "$depot_dir/zlib-ng/fetch.sh" ]] || {
    echo "Missing TotalCross depot fetchers under $depot_dir" >&2
    exit 1
  }
  actual_ref=$(git -C "$depot_dir" rev-parse HEAD)
  [[ "$actual_ref" == "$depot_ref" ]] || {
    echo "Expected TotalCross depot $depot_ref, found $actual_ref at $depot_dir" >&2
    exit 1
  }
}

if [[ ! -f "$sdl2/include/SDL2/SDL.h" || ! -f "$sdl2/lib/SDL2-static.lib" ||
      ! -f "$sdl2/lib/cmake/SDL2/SDL2Config.cmake" ]]; then
  validate_depot_checkout
  TOTALCROSS_DEPOT_TOOLS_DIR="$depot_dir" TOTALCROSS_DEPOT_TOOLS_REF="$depot_ref" \
    bash "$root/scripts/fetch-totalcross-sdl2.sh" "$sdl2_root" windows-x86
fi
if [[ ! -f "$png_root/include/png.h" || ! -f "$png_root/lib/libpng16_static.lib" ]]; then
  validate_depot_checkout
  "$depot_dir/libpng/fetch.sh" --platform windows --arch x86 \
    --release-tag libpng-1.6.48-r3 --dest "$cache/libpng"
fi
if [[ ! -f "$zlib_root/include/zlib.h" || ! -f "$zlib_root/lib/zlibstatic.lib" ]]; then
  validate_depot_checkout
  "$depot_dir/zlib-ng/fetch.sh" --platform windows --arch x86 \
    --release-tag zlib-ng-2.1.6-r3 --dest "$cache/zlib-ng"
fi
if [[ ! -f "$skia_root/headers/modules/skia/include/core/SkCanvas.h" ||
      ! -f "$skia_root/libskia-windows-x86.lib" ]]; then
  validate_depot_checkout
  TOTALCROSS_DEPOT_TOOLS_DIR="$depot_dir" TOTALCROSS_DEPOT_TOOLS_REF="$depot_ref" \
    bash "$root/scripts/fetch-totalcross-skia.sh" "$skia_root" windows-x86
fi

[[ -f "$sdl2/manifest.txt" ]] && grep -qx 'platform_arch=windows/x86' "$sdl2/manifest.txt"
grep -qx 'version=2.32.8' "$sdl2/manifest.txt"
grep -qx 'source_revision=98d1f3a45aae568ccd6ed5fec179330f47d4d356' "$sdl2/manifest.txt"
grep -qx 'msvc_runtime=MultiThreaded' "$sdl2/manifest.txt"
[[ -f "$png_root/manifest.txt" ]] && grep -qx 'platform_arch=windows/x86' "$png_root/manifest.txt"
grep -qx 'libpng_version=1.6.48' "$png_root/manifest.txt"
[[ -f "$zlib_root/manifest.txt" ]] && grep -qx 'platform_arch=windows/x86' "$zlib_root/manifest.txt"
grep -qx 'zlib_ng_version=2.1.6' "$zlib_root/manifest.txt"
grep -qx 'release=skia-158dc9d7-r8' "$skia_root/.mdb-skia-artifact"
grep -qx 'target=windows-x86' "$skia_root/.mdb-skia-artifact"

mkdir -p "$build"
common_args=(
  -DCMAKE_TOOLCHAIN_FILE="$root/cmake/toolchains/mdb-win32-x86-clang.cmake"
  -DCMAKE_BUILD_TYPE=Release
  -DCMAKE_FIND_ROOT_PATH_MODE_PACKAGE=NEVER
  -DCMAKE_PREFIX_PATH="$sdl2_root"
  -DSDL2_DIR="$sdl2/lib/cmake/SDL2"
  -DBOARD_BACKEND=SDL2 -DMAGIC_BACKEND=CPU -DDOODLE_RENDERER=SKIA
  -DDOODLE_SKIA_ROOT="$skia_root"
  -DPNG_PNG_INCLUDE_DIR="$png_root/include"
  -DPNG_LIBRARY_RELEASE="$png_root/lib/libpng16_static.lib"
  -DZLIB_INCLUDE_DIR="$zlib_root/include"
  -DZLIB_LIBRARY_RELEASE="$zlib_root/lib/zlibstatic.lib"
  -DMDB_BUILD_EXAMPLES=OFF -DMDB_BUILD_TESTS=OFF
)
export MDB_WIN32_XWIN_ROOT="$xwin_root"
cmake -S "$root" -B "$build" "${common_args[@]}" \
  -DCMAKE_INSTALL_PREFIX="$build/install" > "$build/configure.log" 2>&1 || {
  tail -n 120 "$build/configure.log" >&2
  exit 1
}
cmake --build "$build" --parallel > "$build/build.log" 2>&1 || {
  tail -n 160 "$build/build.log" >&2
  exit 1
}
cmake --install "$build" --prefix "$build/install" > "$build/install.log" 2>&1

consumer="$build/clean-consumer-$(date -u +%Y%m%d%H%M%S)"
cmake -S "$root/tests/integration/consumer" -B "$consumer" \
  -DCMAKE_TOOLCHAIN_FILE="$root/cmake/toolchains/mdb-win32-x86-clang.cmake" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$build/install;$sdl2_root" \
  -DCMAKE_FIND_ROOT_PATH_MODE_PACKAGE=NEVER \
  -DSDL2_DIR="$sdl2/lib/cmake/SDL2" \
  -DPNG_PNG_INCLUDE_DIR="$png_root/include" \
  -DPNG_LIBRARY_RELEASE="$png_root/lib/libpng16_static.lib" \
  -DZLIB_INCLUDE_DIR="$zlib_root/include" \
  -DZLIB_LIBRARY_RELEASE="$zlib_root/lib/zlibstatic.lib" \
  -DDoodle_SKIA_ROOT="$skia_root" \
  -DMDB_CONSUMER_BOARD=Sdl2 -DMDB_CONSUMER_LINK_SKIA=ON \
  > "$build/consumer-configure.log" 2>&1 || {
  tail -n 120 "$build/consumer-configure.log" >&2
  exit 1
}
cmake --build "$consumer" --parallel > "$build/consumer-build.log" 2>&1 || {
  tail -n 160 "$build/consumer-build.log" >&2
  exit 1
}

binary="$consumer/mdb_consumer.exe"
file "$binary" | tee "$build/consumer-file.log"
rg -q 'PE32 executable.*Intel 80386' "$build/consumer-file.log"
llvm-readobj --file-headers --coff-imports "$binary" > "$build/consumer-readobj.log"
rg -q 'Machine: IMAGE_FILE_MACHINE_I386' "$build/consumer-readobj.log"
rg -q 'Name: KERNEL32\.dll' "$build/consumer-readobj.log"
llvm-readobj --coff-directives "$consumer/CMakeFiles/mdb_consumer.dir/main.c.obj" \
  > "$build/consumer-runtime-directives.log"
rg -q 'DEFAULTLIB:libcmt\.lib' "$build/consumer-runtime-directives.log"
echo "Win32 x86 Release static consumer linked: $binary"
echo "Cross-link evidence only; this script does not run PE32 binaries."
