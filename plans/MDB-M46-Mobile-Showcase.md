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
- [ ] Verify extraction against the approved desktop pixels and events before platform work.
- [ ] Integrate both CPU hosts, review visuals, lifecycle, touch and resource recovery.
- [ ] Exercise accelerated paths, startup, benchmarks and available hardware.
- [ ] Reconcile evidence, portability, installation guide and Editorial Report.

## Surprises & Discoveries

The Android TextureView host has no touch forwarding. Board's iOS view already posts point coordinates. The weighted Skia layout only matches system families, which cannot select private APK assets. The simulator inventory includes iOS 27.2 and Android has arm64 API 24 and 36 images. adb devices and xctrace showed no physical phones. Available disk started at 15 GiB. Avoid accumulating uncompressed movies.

## Decision Log

- Decision: Use disjoint ownership and a single integration index. Rationale: preserve the modified original checkout and coordinate shared build targets. Date/Author: 2026-12-13 supervisor.
- Decision: Use the M2 depot logical-commits and validate-headers workflows with scripts/check_copyright.py and the repository LGPL tags. Rationale: this repository has no depot MIT validator or local message validator. Use the installed depot commit checker. Date/Author: 2026-12-13 supervisor.
- Decision: Add doodle_renderer_register_font(renderer, family, bytes, length) for weighted layouts outside frames. Append a size-gated optional callback to DoodleRendererExtensions and expose a capability bit. The provider copies the bytes and accepts only a matching intrinsic family, scoped to one renderer. Reject invalid input and return unavailable for old providers. Preserve existing field offsets, version, installed headers, bridge ABI and legacy family resolution. Old binaries remain usable with rebuilt libraries. New consumers require a rebuilt Doodle package to link the symbol. Test truncation, version mismatch, absence, success and invalid data. Rationale: Android has no app-local system font installation and no public Doodle loader. Private Skia calls in an app would break layering. Date/Author: 2026-12-13 supervisor.

## Outcomes & Retrospective

Preparation established a clean dependency point. No mobile acceptance has been inferred from a build.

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

The reference artifacts remain under build/android/native-<backend>-skia and build/ios/native-<backend>-skia. Install separately with adb install -r and xcrun simctl install. Launch com.amalgam.magicdoodleboard.demo on a disposable runner. Confirm the native controls and colored canvas. Keep new builds under build/m46/<platform>-<backend>-skia and evidence under artifacts/mdb-m4.6-mobile-showcase.

## Validation and Acceptance

Require equivalent desktop captures, passing C and C++ header and provider tests, packaged fonts with no fallback, visible mobile controls and accurate hits after rotation. Classify measured results independently. A missing device is an open qualification item.

## Idempotence and Recovery

Resume on this branch in ~/.codex/worktrees/mdb-m4.6-mobile-showcase/didactic-doodle. Read Progress, git status and git log above. Local build/env sets the cache roots and runner identifiers for this host. Recreate a temporary simulator if needed. Use an emulator with -read-only -no-snapshot. Preserve the original evidence directories. Repeat the affected build and launch after each correction.

## Artifacts and Notes

build/*.log holds verbose compiler logs. Evidence paths and reviews are appended at each checkpoint. git log --reverse --stat dd65878..HEAD is the durable chronological commit and ownership ledger.

## Interfaces and Dependencies

Use BoardApp callbacks, BoardSurfaceMetrics, MagicContext and DoodleRenderer public headers. Hosts provide resource bytes, native surfaces and launch options. Draw in one fitted viewport and invert its transform for input. Renderer resources are released before destroying their renderer.
