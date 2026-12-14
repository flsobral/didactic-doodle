<!--
SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
SPDX-License-Identifier: LGPL-2.1-only
-->

# Native mobile showcase

Install one development app and tap Quotes, Embedded Dashboard or Drawing Gallery. Release a stationary press of at least 650 ms to return to the selector. On Android, Back dismisses a sheet or menu first, then returns to the selector and finally finishes the Activity. The selector and Quotes use portrait, including menus and detail sheets. Dashboard and Gallery request landscape in either direction. Returning to the selector restores portrait. The app fits each design uniformly inside the safe view and fills the surroundings with opaque black.

The showcase owns one scene policy in `showcase.c`. It notifies each attached host only when the preferred axis changes. The Android Activity checks the retained state on recreation and resume, and uses sensor landscape for normal landscape scenes. The iOS controller advertises the current mask and requests window geometry on iOS 16 and newer. On iOS 13–15, UIKit reevaluates the mask using `attemptRotationToDeviceOrientation`. Older OS versions can require a physical turn. Large screens, multitasking, display policies and window managers may restrict or defer orientation. When a request cannot be granted the demo continues to fit the actual view, with the same inverse mapping for taps. The app leaves system gestures and controls available.

See the [full-screen orientation checks](../../artifacts/mdb-m4.6-mobile-showcase/orientation-refinement/README.md) for the new captures, navigation videos and limits of the virtual runs.

The [desktop guide](../mdb-m4.5/demos/README.md) covers the C and Java clients. The [mobile results](../../artifacts/mdb-m4.6-mobile-showcase/README.md) include the capture profiles, limitations and local comparison. The older native controls apps remain separate targets and identifiers.

## Build from the checkout root

Use Java 17, Android SDK 36 with platform-tools, NDK 28.2.13676358, CMake, the checked-in Gradle wrapper and an arm64 Android image (minimum API 24). Apple builds here use macOS arm64, Xcode 27.2 with the iOS SDK, arm64 simulator deployment target 14.0 and arm64 device target 13.0. Install the command line tools and select the appropriate Xcode first.

Reuse an absolute M2 dependency cache or populate a fresh one with the repository depot helpers below. The latter require access to the pinned dependency archives and source builds. The validation used existing caches. Android uses Skia 158dc9d7 r8. The separate Apple builds of that source match the deployment targets. Both use libpng 1.6.48 r3 and zlib-ng 2.1.6 r3. Keep simulator and device libraries separate.

```sh
export JAVA_HOME="$(/usr/libexec/java_home -v 17)"
export ANDROID_HOME="$HOME/Library/Android/sdk"
export PATH="$JAVA_HOME/bin:$ANDROID_HOME/platform-tools:$PATH"
export MDB_M46_DEPS="$PWD/.cache/mdb-luna-m2"
# Only when preparing a new cache in the default location
for t in android-arm64-v8a ios-simulator-arm64 ios-arm64; do
  bash scripts/fetch-totalcross-mobile-deps.sh "$t"
done
for t in ios-simulator-arm64 ios-arm64; do
  bash scripts/build-mdb-ios-skia.sh "$t"
done
```

```sh
for b in cpu opengl vulkan; do bash scripts/m46/build.sh android "$b"; done
for b in cpu opengl metal; do
  bash scripts/m46/build.sh ios "$b"
  bash scripts/m46/build.sh device "$b"
done
```

Override the default build directory with an absolute `MDB_M46_OUTPUT_ROOT` for isolated builds and captures. Each command verifies the display asset hashes and writes a separate `build/m46/PLATFORM-BACKEND-skia/SHA256SUMS`. Run `shasum -a 256 -c` against that file from inside the APK directory or from inside the corresponding .app. The Android target is `:showcase:assembleRelease`, signed with the local debug key and debuggable for `run-as`. The C and C++ code uses Release optimization. Keep this development build off app stores. All backends use one application ID, so installation replaces the previous variant on the selected runner.

## Install and operate

Set `ANDROID_SERIAL` to an authorized device listed by `adb devices`, or use an isolated emulator. Set `sim` to a booted iOS simulator UDID from `xcrun simctl list devices`.

```sh
pkg=com.amalgam.mdb.showcase
adb -s "$ANDROID_SERIAL" install -r build/m46/android-cpu-skia/showcase.apk
adb -s "$ANDROID_SERIAL" shell am start -W -S -n "$pkg/.ShowcaseActivity"
adb -s "$ANDROID_SERIAL" shell am start -W -S -n "$pkg/.ShowcaseActivity" \
  --es scene quotes --es state quotes-coffee-open

xcrun simctl install "$sim" build/m46/ios-cpu-skia/examples/mdb-m4.6/ios/MDBShowcase.app
xcrun simctl launch --terminate-running-process "$sim" "$pkg"
xcrun simctl launch --terminate-running-process "$sim" "$pkg" \
  -scene dashboard -state dashboard-33
```

Select `quotes`, `dashboard` or `gallery`. Omit `state` for interactive animation. The 21 frozen states are listed in `scripts/m46/smoke.py`. Leave orientation unset in normal use. For automated checks, use `--es orientation portrait` on Android or `-orientation portrait` on iOS. The other values are `landscape` and `free`. The latter lets lifecycle tests drive the device through rotations independently of the scene. Pass `benchmark` or `movie` as the string `1` with a scene for deterministic sampling. The modes are mutually exclusive. Use CPU for movies. Each new process writes runtime identity and first submission timing to the app's files directory on Android or Documents on iOS. A failed context, missing font, bad fixture or unsupported selection must fail the check.

For a physical iPhone, the device directory contains an unsigned build for inspection. Generate an Xcode project with the device options from `scripts/m46/build.sh` and `-G Xcode` in a fresh build directory. Select MDBShowcase, a trusted connected iPhone and an authorized development team and provisioning profile matching the bundle ID. Override the unsigned target settings for the local development build only.

```sh
xcodebuild -project "$project" -scheme MDBShowcase -configuration Release \
  -destination "platform=iOS,id=$udid" CODE_SIGNING_ALLOWED=YES CODE_SIGNING_REQUIRED=YES \
  CODE_SIGN_IDENTITY="Apple Development" DEVELOPMENT_TEAM="$team" \
  CODE_SIGN_STYLE=Manual PROVISIONING_PROFILE_SPECIFIER="$profile" build
codesign --verify --strict "$signed_app"
xcrun devicectl device install app --device "$udid" "$signed_app"
xcrun devicectl device process launch --device "$udid" com.amalgam.mdb.showcase
```

Here `project` is the generated .xcodeproj path and `signed_app` is the resulting signed .app. Do not install the simulator binary on a phone. The physical signing and installation steps await hardware and a matching profile.

## Reproduce the checks

Use disposable runners. The scripts reinstall the selected variant, stop the app and replace captures under `artifacts/mdb-m4.6-mobile-showcase/orientation-refinement`. Only the explicit stress tests change device orientation. Use a clean worktree to keep the recorded results. Install Python 3.11 or newer with NumPy and Pillow, FFmpeg including libx264 and ffprobe, and Ruby xcodeproj for XCTest. Run one virtual platform at a time. Set `p` to android or ios, `id` to the corresponding serial or simulator UDID, and `backend` to cpu, opengl, vulkan or metal as appropriate.

```sh
# Run the CPU checks on both platforms first. Repeat the capture and
# navigation commands for opengl, then Android vulkan and iOS metal.
python3 scripts/m46/smoke.py "$p" "$id" "$backend" selector quotes-list quotes-coffee-open dashboard-33 gallery-0
# Android API 36, 1080 x 2400
python3 scripts/m46/android_navigation.py "$ANDROID_SERIAL" "$backend"
# iPhone 17 Simulator
MDB_M46_BACKEND="$backend" python3 scripts/m46/ios_input.py "$sim" Scenes

# Additional CPU regressions on the corresponding disposable runners
python3 scripts/m46/android_input.py "$ANDROID_SERIAL"
python3 scripts/m46/repeat.py "$ANDROID_SERIAL"
# After repeat.py on the API 36 emulator, test the physical sensor directions.
out=artifacts/mdb-m4.6-mobile-showcase/orientation-refinement/lifecycle/directions
mkdir -p "$out"
pkg=com.amalgam.mdb.showcase
adb -s "$ANDROID_SERIAL" shell am force-stop "$pkg"
adb -s "$ANDROID_SERIAL" shell run-as "$pkg" rm -f files/showcase.log
adb -s "$ANDROID_SERIAL" shell am start -W -n "$pkg/.ShowcaseActivity" --es scene dashboard
for side in left right; do
  x=9.8
  if [ "$side" = right ]; then x=-9.8; fi
  adb -s "$ANDROID_SERIAL" emu sensor set acceleration "$x:0:0.2"
  sleep 2
  adb -s "$ANDROID_SERIAL" exec-out screencap -p > "$out/landscape-$side-cutout.png"
done
adb -s "$ANDROID_SERIAL" shell input keyevent BACK
sleep 1
adb -s "$ANDROID_SERIAL" exec-out screencap -p > "$out/return.png"
adb -s "$ANDROID_SERIAL" emu sensor set acceleration 0:9.77631:0.812349
adb -s "$ANDROID_SERIAL" exec-out run-as "$pkg" cat files/showcase.log > "$out/events.log"
python3 scripts/m46/android_compat.py "$api24_serial"
python3 scripts/m46/ios_input.py "$sim" Transitions Lifecycle Directions
python3 scripts/m46/check_orientation.py
python3 scripts/m46/check_navigation.py
```

The Android compatibility script expects the 1080 x 1920 API 24 profile. XCTest normally builds the runner. To reuse a matching test binary, set `MDB_M46_XCTESTRUN` to its absolute .xctestrun path. The navigation recordings use Android screenrecord and Simulator recordVideo with real input. They include the native window, system chrome and orientation changes. Landscape XCTest attachments use PNG orientation metadata.

The original visual suite, timing and deterministic movies have separate commands. `verify.py` checks the published archive. The optional capture commands write under the new evidence directory. Run timing separately from any recording.

```sh
python3 scripts/m46/verify.py
python3 scripts/m46/test_benchmark.py
python3 scripts/m46/smoke.py "$p" "$id" cpu
python3 scripts/m46/benchmark.py --platform "$p" --backend cpu --device "$id" \
  --out "build/m46/new-$p-cpu-results"
python3 scripts/m46/video.py "$p" "$id" cpu
python3 scripts/m46/startup.py "$p" "$id" cpu
```

Check actual app trace outcomes alongside XCTest results. Report generation assumes the measured safe areas for these profiles. Calibrate `VIEWS` and the test points for other screen sizes. Physical phones require separate device-side collection. On both devices, check selector entry and return, dismissal during opening, Dashboard pause, Test and reset, Gallery navigation and clipping, both orientations and cutouts, then 20 Home and return cycles. Record the runtime identity, driver, safe view, memory, callback log and full screen. Repeat a cold launch and a low-memory recovery on each backend. Run timing separately from recording.

## Ownership

The C files in `../mdb-m4.5/demos/c` own the scenes, selector, state, hit testing and fitted viewport. `main.c` hosts SDL2 only. `showcase.c` coordinates the public Board callback, Magic acquisition, Doodle binding and drawing, Doodle end and Magic presentation. It also owns the optional timing and movie modes. No blocking event loop is part of this app.

The Android Activity, BoardView adapter and JNI code under `android/showcase` provide insets, pointer delivery, assets, Back and configuration lifetime. The iOS scene delegate and controller in `ios/MDBShowcase.mm` place the native Board view in the safe area and read NSBundle resources. Both provide bytes for three renamed Montserrat faces, the price fixture and the pixel landscape. The font license ships beside them. The renderer copies and validates font data, the app releases each temporary buffer and releases the image and layouts before renderer teardown. Output goes to writable app storage.
