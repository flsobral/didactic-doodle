<!--
SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
SPDX-License-Identifier: LGPL-2.1-only
-->

# M2 Local Cross-Compilation Record

This record reconstructs the M2 local build, clean-consumer, and runtime
checks from the repository scripts, CMake caches, retained result notes, and
the existing target artifacts. It is a procedure record, not an offline build
tool. Commands marked reconstructed were recovered from build state; the
original shell invocation was not retained.

## Pinned source and dependencies

- MDB work branch: codex/mdb-luna-m2, with M2 checkpoints 63038ff and
  abbaa4c.
- TotalCross integration source: bdd93f07fa1d59ede729d3d4db674215a045ea21.
  It selects depot base 0fd3c98727c87a441bc9c8d2c8dd2b731ef0861a.
- The M2 iOS Skia rebuild used the local depot policy descendant
  9281e6b1c252959b708707296b8ce3babf8a3f5c. It preserves the SDK-selected
  dependency source pins and carries the API/deployment policies. No release
  tag or published archive was changed.
- SDL2 is release sdl2-2.32.8-r2, upstream tag release-2.32.8, source commit
  98d1f3a45aae568ccd6ed5fec179330f47d4d356.
- Skia is release skia-158dc9d7-r8, upstream source commit
  158dc9d7d4cafb177b99b68c5dc502f8f4282092. The release manifest pins
  depot_tools e868546ad82d7d25eb0a925825d033c355e28152. The release commit
  is babd51140af6927f2222bf68ee5e747112be756f.
- libpng is libpng-1.6.48-r3 from tag v1.6.48. zlib-ng is zlib-ng-2.1.6-r3
  from tag 2.1.6. These manifests retain source tags, not resolved source
  commit hashes. Per-target extracted library checksums are listed below.
- The SDK depot base records SDL2 release commit
  e9ce760e3a4ba23f3af926a0c0260f4b175009a8. Its SDL2 and Skia commits are
  ancestors of the pinned depot base.

## Download and cache boundaries

The cross-build phase consumed the local cache roots listed per target below.
The check scripts fetch dependencies only when their expected files are
missing, except the iOS Skia build script, which explicitly runs the pinned
Skia source and prebuilt-dependency fetchers before building. The local
archives, source revision markers, and CMake caches survive, but most original
fetch logs do not. Therefore the exact network-download-versus-cache-hit state
for each release archive in the first M2 run cannot be proven.

For a fresh setup, the recorded fetch entry points are:

    bash scripts/fetch-totalcross-mobile-deps.sh android-arm64-v8a
    bash scripts/fetch-totalcross-sdl2.sh <sdl2-cache-root>
    bash scripts/fetch-totalcross-skia.sh <skia-cache-root> <target>
    <depot>/libpng/fetch.sh --platform <platform> --arch <arch> \
      --release-tag libpng-1.6.48-r3 --dest <cache-root>
    <depot>/zlib-ng/fetch.sh --platform <platform> --arch <arch> \
      --release-tag zlib-ng-2.1.6-r3 --dest <cache-root>

The Android, desktop, and Win32 scripts call the matching fetchers when their
cache files are absent. The local M2 build and final consumer reruns used the
cache paths and package markers listed below. The iOS device and simulator
Skia archives were rebuilt locally from the pinned Skia source; those resulting
archives are not downloaded r8 binaries. Their libpng and zlib-ng inputs came
from the untracked depot worktree caches at
../totalcross-depot-tools-mdb-luna-m2/libpng/local and
../totalcross-depot-tools-mdb-luna-m2/zlib-ng/local. Those caches remain
untracked and were not copied into this documentation commit.

The Linux v1.0.7 container tags and their present Lima image-cache digests are:

| Image | Platform | Lima cached image digest |
|---|---|---|
| totalcross/linux-amd64:v1.0.7 | linux/amd64 | sha256:d8917b7e05abd410dcf5ba640d686312ae6015af9b70076a2ed82007d11b766e |
| totalcross/linux-arm64:v1.0.7 | linux/arm64 | sha256:ac89acf3f3ea02e0d22c96cb4a1828fb020669cbe7bd3dcead22d4bd21a4b251 |
| totalcross/linux-arm32v7:v1.0.7 | linux/arm/v7 | sha256:57452f99ea6f94e404bd4f2a095acc56ea8036b440a632b462976006d95e0979 |

The retained build logs record image tags, not the digest printed at image
launch. The digests above were read from the existing Lima cache during this
recording; they are not presented as contemporaneously logged build metadata.
The xwin CRT/SDK splat was already staged at
.cache/mdb-luna-m2/xwin/splat. Its original download log and archive checksum
were not retained.

The macOS arm64 CMake cache selected Homebrew libpng 1.6.58 and the Xcode macOS
SDK libz.tbd 1.2.12, rather than the pinned static libpng/zlib-ng packages.
Their dynamic/framework link inputs have no extracted static-archive checksums
in the record.

## Host and target matrix

| Target | Host and tools | Target ABI, minimum, and sysroot | Staged inputs and output |
|---|---|---|---|
| macOS arm64 desktop | Apple M1 Pro arm64, macOS 27.2; Xcode 27.2 (27B52), macOS SDK 27.2, CMake 4.3.0, Unix Makefiles, AppleClang 17.0.0.17000013 | arm64 macOS; the MDB CMake cache has no explicit deployment target | SDL2 and Skia under .cache/mdb-luna-m2; package and clean consumer under build/mdb-macos-arm64-sdl2-cpu-skia |
| Android arm64-v8a | Same macOS host; Android SDK/platform 36, NDK 28.2.13676358, Gradle wrapper 8.13, CMake 4.3.0; Android Emulator 36.3.10 | arm64-v8a, minSdk/API 24, compileSdk/targetSdk 36, CMake platform android-24; Android 7.0 API 24 arm64 image revision 9 for runtime | Dependencies under .cache/mdb-luna-m2/mobile-android-arm64-v8a; CMake package and consumer under build/mdb-android-arm64-v8a-android-native-cpu-skia; APK under android/app/build/outputs/apk/debug |
| iOS arm64 device | Same macOS host; Xcode 27.2, iPhoneOS SDK 27.2, CMake 4.3.0, Unix Makefiles | arm64 iphoneos, deployment minimum 13.0 | Rebuilt Skia under .cache/mdb-luna-m2/mobile-ios-arm64/skia-158dc9d7-r8-xcode27-min13.0; consumer under build/mdb-ios-arm64-ios-native-cpu-skia |
| iOS arm64 simulator | Same macOS host; Xcode 27.2, iPhoneSimulator SDK 27.2, CMake 4.3.0, Unix Makefiles | arm64 iphonesimulator, emitted minimum 14.0 | Rebuilt Skia under .cache/mdb-luna-m2/mobile-ios-simulator-arm64/skia-158dc9d7-r8-xcode27-min14.0; consumer under build/mdb-ios-simulator-arm64-ios-native-cpu-skia |
| Windows Win32 x86 | macOS arm64 cross-host; clang-cl and LLD 23.1.7, CMake 4.3.0, xwin 0.10.0, Windows SDK 10.0.26100, CRT 14.44.35220 | i686-pc-windows-msvc, PE32/I386, Release static runtime /MT; toolchain CMake system version 10.0.26100.0 | Dependencies under .cache/mdb-luna-m2/win32-x86 and xwin at .cache/mdb-luna-m2/xwin/splat; output under build/mdb-win32-x86-sdl2-cpu-skia-clang-release |
| Linux x86_64 | Lima VM MDB-M2-Linux-ARM64, Ubuntu 22.04.5 arm64 host; linux/amd64 v1.0.7 image; GCC/G++ 7.5.0, CMake 3.25.2, Unix Makefiles; Lima/QEMU user emulation | ELF x86-64, maximum required GLIBC 2.27; image rootfs; CMake build type was empty | Skia cache .cache/mdb-luna-m2/linux-x86_64; build and consumer under build/mdb-linux-x86_64-totalcross-v1.0.7-headless-cpu-skia |
| Linux aarch64 | Same Lima host; linux/arm64 v1.0.7 image; GCC/G++ 7.5.0, CMake 3.25.2, Unix Makefiles | ELF AArch64, maximum required GLIBC 2.27; image rootfs; CMake build type Release | Skia/libpng/zlib-ng caches under .cache/mdb-luna-m2/linux-aarch64; build and consumer under build/mdb-linux-aarch64-totalcross-v1.0.7-headless-cpu-skia |
| Linux armv7l | Lima Ubuntu 22.04.5 arm64 host; GCC 11.4.0 hard-float cross tools; CMake 3.22.1, GNU Make; QEMU user 6.2.0; GCC 7.5.0 from the v1.0.7 image was separately used for the C++17 renderer compile | ARM EABI5, VFP-register hard-float ABI, maximum required GLIBC 2.27; sysroot extracted from linux/arm/v7 v1.0.7; CMake build type was empty | Cached r8/libpng/zlib-ng under .cache/mdb-luna-m2/linux-armv7l; consumer and test binaries under build/mdb-linux-armv7l-totalcross-v1.0.7-headless-cpu-skia |

The iOS and Android SDK versions above came from the actual local tool installs
and build configuration. No remote runner or CI job was used.

## Build and clean-consumer commands

### macOS SDL2 desktop

The complete build, install, CTest, clean-consumer link/run, and three-frame
desktop smoke are driven by:

    bash scripts/test-sdl2-cpu-skia.sh

The script configures BOARD_BACKEND=SDL2, MAGIC_BACKEND=CPU,
DOODLE_RENDERER=SKIA, enables tests/examples, builds and installs the three
packages, configures tests/integration/consumer against the install prefix,
then runs the consumer and
examples/sdl2/magic_doodle_board_sdl2_demo --frames 3.

### Android

The complete API 24 package and APK checks are driven by:

    bash scripts/test-android-api24.sh

It first invokes:

    bash scripts/test-mobile-static-consumers.sh android-arm64-v8a

That CMake package/consumer uses the NDK CMake toolchain, ANDROID_ABI=arm64-v8a,
ANDROID_PLATFORM=android-24, ANDROID_USE_LEGACY_TOOLCHAIN_FILE=OFF,
BOARD_BACKEND=ANDROID_NATIVE, MAGIC_BACKEND=CPU, DOODLE_RENDERER=SKIA,
MDB_BUILD_TESTS=OFF, and MDB_BUILD_EXAMPLES=OFF. It builds and installs the
profile, then configures a fresh consumer with MDB_CONSUMER_BOARD=Android and
MDB_CONSUMER_LINK_SKIA=ON against that install. The Gradle/APK step recorded by
test-android-api24.sh is:

    cd android
    ANDROID_HOME="$ANDROID_HOME" ./gradlew --no-daemon :app:assembleDebug \
      -PdoodleSkiaRoot="$skia_root" \
      -PdoodleAndroidPngRoot="$png_root" \
      -PdoodleAndroidZlibRoot="$zlib_root" \
      -PmdbAndroidMagicBackend=CPU

The verifier runs aapt dump badging and requires minSdk 24, targetSdk 36, and
arm64-v8a. The runtime installation/launch was performed separately on the
MDB_M2_API24_ARM64 AVD; that emulator command transcript is retained only in
build/mdb-luna-m2/android-api24-runtime/.

### iOS device and simulator

The Skia archive builds were run per destination with the depot checkout at
policy revision 9281e6b1c252959b708707296b8ce3babf8a3f5c:

    bash scripts/build-mdb-ios-skia.sh ios-arm64
    bash scripts/build-mdb-ios-skia.sh ios-simulator-arm64

After the source rebuilds, post-compatibility-fix clean-consumer commands used
the qualified archives and the existing depot local libpng/zlib-ng caches. The
exact original shell assignment line is not retained; these paths are
reconstructed from the consumer CMake caches:

    MDB_IOS_DEVICE_SKIA_ROOT="$root/.cache/mdb-luna-m2/mobile-ios-arm64/skia-158dc9d7-r8-xcode27-min13.0" \
    MDB_IOS_DEVICE_PNG_ROOT="$depot/libpng/local/ios/arm64" \
    MDB_IOS_DEVICE_ZLIB_ROOT="$depot/zlib-ng/local/ios/arm64" \
      bash scripts/test-mobile-static-consumers.sh ios-arm64
    MDB_IOS_SIMULATOR_SKIA_ROOT="$root/.cache/mdb-luna-m2/mobile-ios-simulator-arm64/skia-158dc9d7-r8-xcode27-min14.0" \
    MDB_IOS_SIMULATOR_PNG_ROOT="$depot/libpng/local/ios-simulator/arm64" \
    MDB_IOS_SIMULATOR_ZLIB_ROOT="$depot/zlib-ng/local/ios-simulator/arm64" \
      bash scripts/test-mobile-static-consumers.sh ios-simulator-arm64

The first destination uses iphoneos, arm64, and minimum 13.0; the second uses
iphonesimulator, arm64, and minimum 14.0. The consumer configurations use
BOARD_BACKEND=IOS_NATIVE, MAGIC_BACKEND=CPU, DOODLE_RENDERER=SKIA,
MDB_CONSUMER_BOARD=Ios, MDB_CONSUMER_LINK_SKIA=ON, and the corresponding
public package install prefix. The iOS runtime smoke used:

    bash scripts/test-ios-cpu-skia.sh

It ran on the available iPhone 18 Pro / iOS 27.2 simulator. This is not iOS 13
runtime evidence.

### Windows Win32 x86

The full Release package, install, and clean static consumer cross-link were
run with:

    bash scripts/test-win32-x86-static-consumer.sh

The script configures the checked-in
cmake/toolchains/mdb-win32-x86-clang.cmake with SDL2, CPU Magic, Skia, pinned
package include/library roots, and Release. It then installs the package and
builds a timestamped consumer against the exported packages. llvm-readobj
checks PE32/I386, system-DLL imports, and the libcmt.lib directive. The
procedure deliberately does not run the Windows executable.

### Linux consumers

No tracked Linux cross-build driver exists. The x86_64 and aarch64 builds were
configured inside the tagged v1.0.7 images with Unix Makefiles. Their CMake
caches retain HEADLESS/CPU/SKIA, the Skia root, compilers, package selection,
and build directories. The original Lima/nerdctl launch and full shell
invocation were not retained. The following is the recovered CMake sequence,
not a verbatim shell transcript:

    cmake -S /sources -B "$build" \
      -DBOARD_BACKEND=HEADLESS -DMAGIC_BACKEND=CPU \
      -DDOODLE_RENDERER=SKIA -DDOODLE_SKIA_ROOT="$skia_root" \
      -DMDB_BUILD_TESTS=OFF -DMDB_BUILD_EXAMPLES=OFF
    cmake --build "$build" --parallel
    cmake --install "$build" --prefix "$build/install"
    cmake -S /sources/tests/integration/consumer -B "$build/clean-consumer" \
      -DCMAKE_PREFIX_PATH="$build/install" \
      -DDoodle_SKIA_ROOT="$skia_root" \
      -DMDB_CONSUMER_BOARD=Core -DMDB_CONSUMER_LINK_SKIA=ON
    cmake --build "$build/clean-consumer" --parallel
    "$build/clean-consumer/mdb_consumer"

For x86_64, CMake selected the image's shared
/usr/lib/x86_64-linux-gnu/libpng.so v1.6.34 and libz.so rather than the
available static libpng/zlib-ng cache. The exact selected zlib version and
system-library checksums were not retained. For aarch64, the cache proves that
the static libpng and zlib-ng archives below were selected.

The ARMv7 build used the same HEADLESS/CPU/SKIA package and clean-consumer
sequence, plus test targets. CMakeCache.txt retains
CMAKE_TOOLCHAIN_FILE=/tmp/mdb-armhf-toolchain.cmake and dependency paths. The
temporary toolchain file and extracted /tmp/mdb-arm32-rootfs are now absent
from the VM, so the exact toolchain contents, rootfs extraction command, and
outer configure/build shell commands cannot be reconstructed. The retained
binary evidence shows QEMU execution with:

    qemu-arm-static -cpu cortex-a7 -L /tmp/mdb-arm32-rootfs <armv7-binary>

Both mdb_headless_skia and mdb_skia_resources passed in that environment.

## Input archive checksums

These SHA-256 values are for the extracted libraries actually present in the
documented cache paths, not for their downloadable release tarballs.

| Target | Consumed dependency archive SHA-256 |
|---|---|
| macOS arm64 | SDL2 2.32.8 libSDL2.a: e9d2f2ccae01a2063aab88e58e579a57cbb343daa1d8ef1be1b45beccbd2c24d; Skia r8 libskia-macos-arm64.a: f2a6158c3df3eb00fc115a14d727f9000b2bd738f031ed06b6c62179a6135238 |
| Android arm64-v8a | Skia: 06be713f925efd86a0c34b189ea2c291f245e43fd38c4a047286c95be35a568d; libpng: 6268258775357262111d5bf9a31bb05258c41bd5baba5d38d2be3577ff076872; zlib-ng: 3270c8e019ba1364a7c4484d506cba68d6ff1ebe9d8d39d9a10303b085453f89 |
| iOS arm64 device | Locally rebuilt Skia: 9a19db58e000dc66e079ba3ea785702e6ec21df71a13558af693fd18cb232264; depot-cache libpng: 4aaeab187d9c7542693060ae8d0567321e7740504253a43acdf941f27994c074; depot-cache zlib-ng: fbd8f689e20742cb7e81c4645dbc491fc7c4b506ca0aff0697617b64b929f6d8 |
| iOS arm64 simulator | Locally rebuilt Skia: 6f5a4986d55c7472b73289a745f13358d25b1b7a0af6b7ed25cfe531cb7be9c5; depot-cache libpng: 9d08d1643d0410c48509ed53be3e1bd1f23a5bce5882519ca37e6142ca3ab1f8; depot-cache zlib-ng: 1e9c8a7e0794a53786142ab5d32653b98381a1aeb013980c655cb4900bba17a4 |
| Windows Win32 x86 | SDL2: 764aed2ee3b8dde0339b458fe716fc8d1ca2ff8293b68be0aac22072d122f0a1; Skia: 27d9a34f721340d5bf45181fc087568022433683830cd8526ceb38b857f27d3a; libpng: 79964d1c1b595489cdc56a12fcc54b64303d777e1c86af104f26945d9cbd9811; zlib-ng: 23a7460da4789fd9aed22f5b945ad0fa8ee2d109408b2116de2ecb336b62be30 |
| Linux x86_64 | Skia: cf91ad98d7f20365245cb2aa84dce825402b2838c05dee8d6d2b9cdbf076f8c3; CMake selected image system libpng/zlib, so the cached static package hashes do not represent this link |
| Linux aarch64 | Skia: 9c034d320313f3ce83868391fde6d01b1e8834fe97f42743727b72b2d0f66b26; libpng: eb11e740727422288a4e49ef97ecfaeb0be0a20d119337689daaed66df5a1d40; zlib-ng: 9f23e750994e5197705455c637771a044c0653d3e0f6660ee0533913dfdeac78 |
| Linux armv7l | Skia: 630ce8030425e9b91a88a8dc55e13020f36c438a68853433f2e5046e270d0e98; libpng: bf1e6d31f5e1c0c76dc38193e56e0bb59f3d80843f8ad58d45e49acaa8437b54; zlib-ng: 0788a4ae0ec6f146d6b228a1a2dcdd06456113816d923988724763dd0f0ec4df |

## Results and artifact locations

Build, link, and runtime outcomes are listed separately. Binary checksums
refer to the post-compatibility-fix M2 outputs where that run was recorded.

| Target | Build | Clean consumer link | Runtime | Output / checksum |
|---|---|---|---|---|
| macOS arm64 | SDL2/CPU/Skia built; CTest 12/12 | Installed-package consumer built and ran | Three-frame SDL2 demo reported SDL2 2.32.8, CPU, Skia r8 | build/mdb-macos-arm64-sdl2-cpu-skia; consumer SHA-256 75ac7f4f4f70a437f3c1be0b8d4648245a50f628871371760b6887519e1ecd88 |
| Android arm64-v8a | APK built with minSdk 24, target 36, NDK 28.2.13676358 | Installed-package consumer linked at API 24 | Android 7/API 24 arm64 AVD launched the activity; native overlay attached and no fatal exception was observed | android/app/build/outputs/apk/debug/app-debug.apk, SHA-256 87a4eabd781942968a345cfde03712d3eae036d2bb7e8b92d1333a43d39893b3; consumer SHA-256 7f4912538060c62d6ba79e6c5788a1f66af47a24deef9e7d59f81c38d43ef366 |
| iOS arm64 device | Skia r8 source rebuild produced 723 objects, maximum minimum OS 13.0 | Consumer reports iOS device platform, minimum 13.0 | No physical iOS 13 runtime/device test | Archive build/mdb-luna-m2/skia-ios-arm64-min13.0-iphonedeploymenttarget/dist/libskia-ios-arm64.a; consumer SHA-256 ad68093fc3bf8de5ee4c4a48e1305536e0ac387432f87ecff422e9a2054b7748 |
| iOS arm64 simulator | Skia r8 source rebuild produced 723 objects, minimum 14.0 | Consumer reports iOS Simulator platform, minimum 14.0 | CPU/Skia demo launched on iPhone 18 Pro / iOS 27.2 simulator; screenshot artifacts/final/ios-cpu-simulator.png | Archive build/mdb-luna-m2/skia-ios-simulator-arm64-min14.0-iphonedeploymenttarget/dist/libskia-ios-simulator-arm64.a; consumer SHA-256 c2677257afc4e598b46b275efb2acb37bdeab9d5a835228072b54cdbf08b8c92 |
| Windows Win32 x86 | SDL2/CPU/Skia Release package built and installed with static /MT | PE32/I386 consumer linked; import and libcmt directives checked | Not run on macOS; canonical Visual Studio runtime not exercised | build/mdb-win32-x86-sdl2-cpu-skia-clang-release/clean-consumer-20261207215654/mdb_consumer.exe; SHA-256 7485e81e249dde7de222bfdfb9dd8614853e590e201dff6d834ead6c4b8679b7 |
| Linux x86_64 | HEADLESS/CPU/Skia package built and installed in v1.0.7 image | Clean installed-package consumer linked | Consumer ran in the image under QEMU x86_64 | build/mdb-linux-x86_64-totalcross-v1.0.7-headless-cpu-skia; consumer SHA-256 176678f5e731d7ada76c5d3002a94f23255d7393e820c94b4fb245e0ec1975d4 |
| Linux aarch64 | HEADLESS/CPU/Skia package built and installed in v1.0.7 image | Clean installed-package consumer linked | Consumer ran in the v1.0.7 arm64 image | build/mdb-linux-aarch64-totalcross-v1.0.7-headless-cpu-skia; consumer SHA-256 937c7303021cda20721db441eba28dc410b777d47f8dc352fae101cd1ae4f513 |
| Linux armv7l | Hard-float HEADLESS/CPU/Skia package built and installed against the v1.0.7 sysroot; Skia renderer also compiled with GCC 7.5 in C++17 mode | Clean installed-package consumer linked as ARM EABI5 | Consumer and mdb_headless_skia/mdb_skia_resources passed under QEMU Cortex-A7; pixel hash b4a6c6d43e590ffe | build/mdb-linux-armv7l-totalcross-v1.0.7-headless-cpu-skia; consumer SHA-256 75eac80d42a6d1f8f11752ac6555fbd9259ea7cd4d08b97a76ac3e00150c442b |

The ARMv7 merged ELF advertises CPU architecture v8 because zlib-ng contains
two runtime-dispatched ARMv8 objects. All MDB, Skia, and libpng objects are
ARMv7; Tag_ABI_VFP_args is VFP registers, maximum required GLIBC is 2.27, and
the exercised binaries passed under the Cortex-A7 QEMU CPU model. This pass
does not erase the ELF attribute caveat.

## Limits and unreconstructed evidence

- There is no physical Android device result. The API 24 result is emulator
  runtime coverage.
- There is no iOS 13 runtime result. The device slice links at 13.0; runtime
  coverage is only the modern iOS 27.2 simulator.
- Win32 was cross-linked with clang-cl/LLD and /MT Release. It was not run on
  Windows; the canonical Windows Server 2022 / Visual Studio 17 2022 build and
  Debug /MTd were not exercised.
- No remote CI was dispatched and no artifact was published.
- Linux image digests were recovered from the Lima cache after the builds; the
  original logs do not bind each execution to a digest.
- The original Linux container launch lines, complete ARMv7 toolchain file,
  extracted ARMv7 rootfs, and exact archive fetch hit/miss logs are absent.
- For Linux x86_64, CMake selected image-provided dynamic libpng 1.6.34 and
  libz.so. Their exact zlib version and checksums were not retained. The
  available static cache hashes must not be mistaken for those linked inputs.
- The full raw build logs remain in ignored local build directories. This
  record stores concise results and checksums only; no binaries, caches,
  credentials, or raw logs are committed.
