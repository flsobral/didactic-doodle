<!--
SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
SPDX-License-Identifier: LGPL-2.1-only
-->

# Run the approved MDB scenes on native phones

Maintain this living plan under .agent/PLANS.md. All paths are relative to the checkout root. M5 remains paused. No uploads or publication.

## Purpose / Big Picture

A developer should be able to install one app, choose Quotes, Embedded Dashboard or Drawing Gallery and operate the same C application as on desktop. Keep the older native controls example independently runnable. Compare the scene area to the accepted M4.5 images and retain the entire device screen to check insets.

## Progress

- [x] (2026-12-14 00:45Z) Fetched origin/codex/mdb-m4.5-visual-fidelity. Both symmetric difference counts against dd658784e441f71e812306a38856c98b49169f82 were zero. Created and attached codex/mdb-m4.6-mobile-showcase. Left main and all existing worktrees alone.
- [x] (2026-12-14 00:47Z) Inventoried SDKs, previous caches, reference hosts, scripts and packages. Release desktop C and Java fixtures passed. Started the six reference builds.
- [x] (2026-12-14 00:52Z) fb8a641 added optional font loading. All 14 desktop CTest cases passed. Reference captures under artifacts/mdb-m4.6-mobile-showcase/reference show all six backends. Android debug metadata was API 24/36 arm64. Clean installed-package consumers linked for Android 24, simulator 14.0 and device 13.0. No signed device launch.
- [x] (2026-12-14 00:54Z) c5a013f guarded the Android callback lifetime. API 36 reference stayed live over 20 rotation requests. edef5c6 added the high-effort benchmark collector. Six synthetic tests passed.
- [x] (2026-12-14 00:56Z) 55c5d12 integrated foundation. Both fixtures passed. All 21 static C states and 21 SDL input and resize captures equaled approved desktop images. Both consumers rejected eight malformed files, cross-scene state and zero frame count. Started concurrent gpt-6-luna xhigh workers android (android/showcase and android/settings.gradle) and ios (examples/mdb-m4.6/ios) after the 21 static comparisons passed.
- [x] (2026-12-14 01:00Z) Supervisor integrated c746b2e mobile lifetime and measurement harness, 1f88d04 iOS and 4971008 Android. d663749 enforces native Release. 5772ee0 isolates builds. 56091e4 replays Java and 23c8ee3 drives mobile tests. All three Apple backends linked simulator and unsigned device applications.
- [x] (2026-12-14 01:10Z) iOS CPU ran 15 Release launches, recorded three movies plus the loop and matched all 20 Gallery pause and resume clocks. XCTest required stabilization after rotation. Check the app trace as well as XCTest outcomes.
- [x] (2026-12-14 01:13Z) Supervisor approved CPU artwork after inspecting the selector and all 21 states per platform, desktop C and three source concepts. Proceeded to Android accelerated builds. No application scene changes for acceleration.
- [x] (2026-12-14 01:16Z) 140f824 guards rotation and rejects unexpected benchmark aspect. Android CPU completed native touch, Back, 20 rotation and Home cycles and teardown. PSS grew from 82089 to 119253 KiB. Investigate with an extended run.
- [ ] Exercise accelerated paths, startup, benchmarks and available hardware.
- [ ] Reconcile evidence, portability, installation guide and Editorial Report.

## Surprises & Discoveries

The Android TextureView host has no touch forwarding. Board's iOS view already posts point coordinates. The weighted Skia layout only matches system families, which cannot select private APK assets. The simulator inventory includes iOS 27.2 and Android has arm64 API 24 and 36 images. adb devices and xctrace showed no physical phones. Available disk started at 15 GiB. Avoid accumulating uncompressed movies.

The first API 36 reference launch overlapped the simulator cold boot and exited during an Activity relaunch. The repeated isolated boot completed in 19 s versus 133 s concurrently. All six reference scenes rendered. Metal was visible at both 4 and 16 seconds. No cause was established for the earlier blank capture. Code review found an independently unsafe pending Choreographer pointer. One installed message validator accepts the platform-qualified c5a013f title and the older depot validator rejects its comma. History is immutable here. Use single scopes subsequently.

The initial Android timing series had all Quotes frames in landscape. Discard the entire pilot (local build/android-pilot). Rotation preferences can revert during force-stop and the launcher can force portrait even with a valid lock. Check both the lock and the resulting frame geometry. The first iOS input trace showed how a rotation animation can swallow an XCTest tap.

## Decision Log

- Decision: Treat the six native combinations as distinct runtime checks. Use CPU as the common primary benchmark and use additional accelerated runs for visual and startup observations. Record videos separately through an opt-in CPU readback. Rationale: both virtual runners support the same C scenes and CPU contract. Screen recording and virtual GPU scheduling would confound the measurements. Date/Author: 2026-12-13 supervisor.

- Decision: Use disjoint ownership and a single integration index. Rationale: preserve the modified original checkout and coordinate shared build targets. Date/Author: 2026-12-13 supervisor.
- Decision: Use the M2 depot logical-commits and validate-headers workflows with scripts/check_copyright.py and the repository LGPL tags. Rationale: this repository has no depot MIT validator or local message validator. Use the installed depot commit checker. Date/Author: 2026-12-13 supervisor.
- Decision: Add doodle_renderer_register_font(renderer, family, bytes, length) for weighted layouts outside frames. Append a size-gated optional callback to DoodleRendererExtensions and expose a capability bit. The provider copies the bytes and accepts only a matching intrinsic family, scoped to one renderer. Reject invalid input and return unavailable for old providers. Preserve existing field offsets, version, installed headers, bridge ABI and legacy family resolution. Old binaries remain usable with rebuilt libraries. New consumers require a rebuilt Doodle package to link the symbol. Test truncation, version mismatch, absence, success and invalid data. Rationale: Android has no app-local system font installation and no public Doodle loader. Private Skia calls in an app would break layering. Date/Author: 2026-12-13 supervisor.

## Outcomes & Retrospective

The structure retained exact approved C pixels, including the SDL interaction cases. The shared demo uses memory-backed asset descriptions and leaves hosting to each client. The reference matrix is separate. Run one virtual device at a time to avoid memory pressure.

## Context and Orientation

The implementation starts from plans/MDB-M45-Visual-Fidelity.md and plans/MDB-Demo-Specification.md. The three scene files in examples/mdb-m4.5/demos/c draw in 432 by 768, 800 by 480 and 960 by 600 design units. Board delivers events and frames. Application code acquires a Magic frame, borrows a Doodle canvas, draws, ends the borrow and presents once through Magic. On draw failure discard the acquired frame. The previous examples/common/magic_doodle_board_scene.h is an independent reference.

## Plan of Work

M4.6.1 extracts application.c and keeps main.c as the desktop owner. The model catalog and explicit spawn settings select gpt-6-luna xhigh for foundation (only the C example directory), Android and iOS hosts after desktop validation. Measure uses gpt-6-luna high for scripts/m46/benchmark.py and its tests. The supervisor owns integration, shared mobile callbacks, fonts, review, qualification and commits. Compare the same fixture ticks at 2x backing size.

M4.6.2 and M4.6.3 add separate native application targets using android/ and examples/mdb-m4.6. The hosts acquire immutable resources and place a Board view inside system insets. Direct launch bypasses the selector for testing. Touch a card, dismiss it and hold to return. Landscape and portrait must preserve all artwork.

M4.6.4 compares mockups and desktop with normalized CPU crops, preserving whole screenshots. Inspect menu, sheet reversal, pressure history, reset, clipped bands and two animation periods. Repeat lifecycle operations twenty times and distinguish actual platform input from scripted application actions. M4.6.5 repeats the checks on Android OpenGL ES and Vulkan and iOS OpenGL ES and Metal after CPU review. Match the requested Magic backend and time first submission separately from visible pixels.

M4.6.6 measures independent Release processes with 60 warmup and 300 measured callbacks, five runs per primary state without readback. Inspect the desktop Java conversion path separately. M4.6.7 checks authorized devices or documents installation and a separate cloud proposal. Finish the sharing count, offline comparison, silent movies, hashes and factual Editorial Report.

## Concrete Steps

Use macOS arm64, Java 17, Xcode 27.2, NDK 28.2.13676358 and Android SDK 36. Set dependency roots per README.md and examples/mdb-m4.5/demos/README.md. Run from this worktree.

    git log --oneline dd65878..HEAD
    bash scripts/build-mdb-jvm-macos-arm64.sh
    bash scripts/m45/build.sh
    build/m45-macos-arm64-sdl2-cpu-skia/c/mdb_demo_c --verify-fixture
    python3 scripts/m45/capture.py build/trial
    for p in android-cpu android-opengl android-vulkan ios-cpu ios-opengl ios-metal
    do
      MDB_BUILD_ONLY=1 bash scripts/test-$p-skia.sh
    done

For new builds set MDB_M46_DEPS to the absolute M2 cache directory. Use the following from the repository root with disposable runner identifiers. Run one virtual device at a time.

    for b in cpu opengl vulkan; do bash scripts/m46/build.sh android "$b"; done
    for b in cpu opengl metal; do
      bash scripts/m46/build.sh ios "$b"
      bash scripts/m46/build.sh device "$b"
    done
    python3 scripts/m46/test_benchmark.py
    python3 scripts/m46/smoke.py android "$ANDROID_SERIAL" cpu
    python3 scripts/m46/android_input.py "$ANDROID_SERIAL"
    python3 scripts/m46/smoke.py ios "$sim" cpu
    bash scripts/m46/ui.sh "$sim" test
    python3 scripts/m46/report.py

The reference artifacts remain under build/android/native-<backend>-skia and build/ios/native-<backend>-skia. Install separately with adb install -r and xcrun simctl install. Launch com.amalgam.magicdoodleboard.demo on a disposable runner. Confirm the native controls and colored canvas. Keep new builds under build/m46/<platform>-<backend>-skia and evidence under artifacts/mdb-m4.6-mobile-showcase.

## Validation and Acceptance

Require equivalent desktop captures, passing C and C++ header and provider tests, packaged fonts with no fallback, visible mobile controls and accurate hits after rotation. Classify measured results independently. A missing device is an open qualification item.

## Idempotence and Recovery

Resume on this branch in ~/.codex/worktrees/mdb-m4.6-mobile-showcase/didactic-doodle. Read Progress, git status and git log above. Local build/env sets the cache roots and runner identifiers for this host. Recreate a temporary simulator if needed. Use an emulator with -read-only -no-snapshot. Preserve the original evidence directories. Repeat the affected build and launch after each correction.

## Artifacts and Notes

build/*.log holds verbose compiler logs. Evidence paths and reviews are appended at each checkpoint. git log --reverse --stat dd65878..HEAD is the durable chronological commit and ownership ledger.

## Interfaces and Dependencies

Use BoardApp callbacks, BoardSurfaceMetrics, MagicContext and DoodleRenderer public headers. Hosts provide resource bytes, native surfaces and launch options. Draw in one fitted viewport and invert its transform for input. Renderer resources are released before destroying their renderer.
