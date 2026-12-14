<!--
SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
SPDX-License-Identifier: LGPL-2.1-only
-->

# Run the approved MDB scenes on native phones

Maintain this living plan under .agent/PLANS.md. All paths are relative to the checkout root. M5 remains paused. The original implementation ended at 9e9bdb2. The orientation refinement ended at 85090ee. The current authorization covers publication of the existing review branch and evidence. Installation binaries remain local.

## Purpose / Big Picture

A developer should be able to install one app, choose Quotes, Embedded Dashboard or Drawing Gallery and operate the same C application as on desktop. Keep the older native controls example independently runnable. Compare the scene area to the accepted M4.5 images and retain the entire device screen to check insets.

## Progress

- [x] (2026-12-14 16:48Z) Prepared the authorized branch update from 7eabcd8. Checked the 21 unchanged refinement commits through 85090ee, all 134 evidence files, full video decoding, the pixel and lifecycle assertions and original archive. Added the README demonstration in 5d657b8 and indexed the refinement for [independent review](../artifacts/mdb-m4.6-mobile-showcase/independent-review.md).

- [x] (2026-12-14 15:16Z) Opened the local orientation refinement on published 7eabcd88044440aae521aa3711ddcf295e99a14f. Verified the existing clean checkout. The earlier publication authorization is closed. No push, release, device farm, M4.7 or M5 work.
- [x] (2026-12-14 15:50Z) Integrated the C policy with both hosts. Rebuilt the desktop C demo, verified its fixture and matched all 21 RGB references. Checked all five direct CPU phone states per platform. UIKit delivered 20 landscape entries and 20 portrait returns from real touches.
- [x] (2026-12-14 16:26Z) Recorded CPU navigation through both native windows. Compared 20 automated round trips on API 36, API 24 and iOS Simulator. Verified a separate 20 Home cycles on both platforms and 80 additional Android rotations. Inspected the recordings including intermediate transition frames.
- [x] (2026-12-14 16:31Z) Verified all six profiles, both directions of landscape on each platform, three APKs, three simulator apps and three unsigned iOS bundles. All 13,204,734 sampled exterior pixels in 36 PNGs were black. CPU interiors matched exactly and maximum per-image mean channel error was 0.032 on accelerated paths. The original archive validator passed. Removed the temporary test simulator.

- [x] (2026-12-14 00:45Z) Fetched origin/codex/mdb-m4.5-visual-fidelity. Both symmetric difference counts against dd658784e441f71e812306a38856c98b49169f82 were zero. Created and attached codex/mdb-m4.6-mobile-showcase. Left main and all existing worktrees alone.
- [x] (2026-12-14 00:47Z) Inventoried SDKs, previous caches, reference hosts, scripts and packages. Release desktop C and Java fixtures passed. Started the six reference builds.
- [x] (2026-12-14 00:52Z) fb8a641 added optional font loading. All 14 desktop CTest cases passed. Reference captures under artifacts/mdb-m4.6-mobile-showcase/reference show all six backends. Android debug metadata was API 24/36 arm64. Clean installed-package consumers linked for Android 24, simulator 14.0 and device 13.0. No signed device launch.
- [x] (2026-12-14 00:54Z) c5a013f guarded the Android callback lifetime. API 36 reference stayed live over 20 rotation requests. edef5c6 added the high-effort benchmark collector. Six synthetic tests passed.
- [x] (2026-12-14 00:56Z) 55c5d12 integrated foundation. Both fixtures passed. All 21 static C states and 21 SDL input and resize captures equaled approved desktop images. Both consumers rejected eight malformed files, cross-scene state and zero frame count. Started concurrent gpt-6-luna xhigh workers android (android/showcase and android/settings.gradle) and ios (examples/mdb-m4.6/ios) after the 21 static comparisons passed.
- [x] (2026-12-14 01:00Z) Supervisor integrated c746b2e mobile lifetime and measurement harness, 1f88d04 iOS and 4971008 Android. d663749 enforces native Release. 5772ee0 isolates builds. 56091e4 replays Java and 23c8ee3 drives mobile tests. All three Apple backends linked simulator and unsigned device applications.
- [x] (2026-12-14 01:10Z) iOS CPU ran 15 Release launches, recorded three movies plus the loop and matched all 20 Gallery pause and resume clocks. XCTest required stabilization after rotation. Check the app trace as well as XCTest outcomes.
- [x] (2026-12-14 01:13Z) Supervisor approved CPU artwork after inspecting the selector and all 21 states per platform, desktop C and three source concepts. Proceeded to Android accelerated builds. No application scene changes for acceleration.
- [x] (2026-12-14 01:16Z) 140f824 guards rotation and rejects unexpected benchmark aspect. Android CPU completed native touch, Back, 20 rotation and Home cycles and teardown. PSS grew from 82089 to 119253 KiB. Investigate with an extended run.
- [x] (2026-12-14 01:22Z) a20fcf4 reused live byte-identical Android font faces. a037fb4 added measured crops and the line ledger. Android worker returned for a targeted optional launch orientation fix in d9582ae. Rebuilt three APKs. Ordinary interactive launches retain free rotation.
- [x] (2026-12-14 01:24Z) Completed the replacement Android timing series in the expected orientations. Both platforms produced five launches of each scene. 0eb051d preserves timings and Java controls. All eight silent videos decoded with the expected counts.
- [x] (2026-12-14 01:28Z) Approved Android GL and Vulkan screens. Rechecked all three scenes on final CPU APK and tested Android 7 API 24 on the older emulator. Original controls, touch, Back and exit passed there too.
- [x] (2026-12-14 01:33Z) Approved iOS GL and Metal. fdf8158 added independent visual startup checks. bd46d0e preserves screens, metrics, videos and package hashes. 1a64f6e separates Metal launch background from first recognizable content.
- [x] (2026-12-14 01:35Z) 24fb981 checked touch outcomes, 21 scene round trips on both platforms, 20 Home cycles each and 80 extra Android recreations. Repeated the final Android interaction series from a clean boot after an interrupted harness run. Stopped disposable runners and removed the temporary simulator.
- [x] (2026-12-14 01:36Z) d91febe documents installation, sharing, platform scope and the unexecuted cloud proposal. Verified package hashes, API metadata, test logs, HTML controls and artifact links. Reconciled the Editorial Report.
- [x] (2026-12-14 02:28Z) Verified the unmodified 25-commit series from dd65878 through 9e9bdb2. c428a57 preserves the original 312-frame Metal observation. Added the independent review index under artifacts/mdb-m4.6-mobile-showcase with source, trace, measurement and compatibility links.
- [ ] Independent architectural, visual and performance review remains pending after branch publication.
- [ ] External qualification remains open. Run on authorized physical hardware and sign the iOS app with a matching profile when available. M5 remains paused.

## Surprises & Discoveries

- API 36 drew a short gray backdrop behind its rotation screenshot, even when the app delayed the request one frame. Android samples outgoing border luminance for its own transition. The delayed variant could first show a landscape scene in a portrait surface, so the final implementation dispatches immediately.
- Some overloaded emulator attempts reported ANRs in system processes and the app. The accepted isolated CPU run and host-accelerated GLES and Vulkan sessions completed. Initial attempts to record and reinstall the simulator app also failed under memory pressure. Keep the successful traces distinct from incomplete attempts.
- The Xcode storyboard daemon inherited both ends of the Make jobserver pipe and held up the completed link. Run the independent launch resource target serially on Makefile generators before the parallel app build.

- The non-Xcode resource copy rule produced an empty launch directory and a storyboard without an initial controller contained no view. The bundle now contains the storyboard manifest and two compiled nibs. Explicitly guard an absent Objective-C orientation argument before case-insensitive comparisons.
- Load on the virtual Android host exposed a short tap delivered as a long hold. Use MotionEvent uptime for gesture duration. The stress harness also needs to wait for the replacement Activity's first frame after a display change.
- The virtual runners competed for memory with other host processes. Discard incomplete videos, use one runner at a time, and validate completed recordings, extracted full-screen images and trace effects separately.

The Android TextureView host has no touch forwarding. Board's iOS view already posts point coordinates. The weighted Skia layout only matches system families, which cannot select private APK assets. The simulator inventory includes iOS 27.2 and Android has arm64 API 24 and 36 images. adb devices and xctrace showed no physical phones. Available disk started at 15 GiB. Avoid accumulating uncompressed movies.

The first API 36 reference launch overlapped the simulator cold boot and exited during an Activity relaunch. The repeated isolated boot completed in 19 s versus 133 s concurrently. All six reference scenes rendered. Metal was visible at both 4 and 16 seconds. No cause was established for the earlier blank capture. Code review found an independently unsafe pending Choreographer pointer. One installed message validator accepts the platform-qualified c5a013f title and the older depot validator rejects its comma. History is immutable here. Use single scopes subsequently.

The initial Android timing series had all Quotes frames in landscape. Discard the entire pilot (local build/android-pilot). Rotation preferences can revert during force-stop and the launcher can force portrait even with a valid lock. Check both the lock and the resulting frame geometry. The first iOS input trace showed how a rotation animation can swallow an XCTest tap.

The emulator could override a confirmed user rotation at app launch. Explicit test orientation solved that. Conversely an Activity locked for capture prevents rotating it in place. Launch each frozen state with its own orientation and keep interactive tests unlocked. Early scripts that requested both behaviors were corrected.

The Android native heap grew to 98,712 KiB and then fluctuated during the original 80 rotations. The same pattern with byte-identical font reuse stayed under 38,000 KiB. The final 20-cycle run ended at 66,982 KiB total PSS. The Skia identity change is consistent with glyph cache pressure. No allocation-by-allocation proof of causation is available.

A status line from the simulator launcher does not certify visible pixels. A secondary video found a white Quotes launch area at 1.386 s, visible rows at 1.399 s and a close match at 1.448 s. No persistent failure was reproduced.

## Decision Log

- 2026-12-14, supervisor. The new publication authorization supersedes the earlier local-only stopping point. Publish the existing branch by fast-forward with documentation changes only after 85090ee. Keep presentation clips and full-display recordings separate. Verify the remote ref, tree and public media against the local checkout. No release, PR, benchmark rerun or physical qualification is part of this step.

- 2026-12-14, supervisor. Preserve the simulator H.264 stream when moving it into MP4. Keep system animations and margins visible. Use a separate XCTest direction test so the normal navigation proof has no device orientation commands. Keep physical qualification open, including the libc++ deployment warning from Xcode 27.2.

- 2026-12-14, supervisor. Keep scene state over Android configuration changes and UIKit reconnections within the same running process. The attached Activity or controller owns callbacks only for its own surface. Explicit Android landscape stays fixed for reproducibility. The normal landscape policy supports both directions. The test-only free mode permits the original manual rotation regressions.
- 2026-12-14, supervisor. Apply the mobile surround before the existing fitted scene clip. Keep all original logical backgrounds and desktop clears. Sample the safe margins plus native surround strips, exclude system controls and a two-pixel edge fringe, and compare unchanged device pixels inside the design against the published profile.

- Decision: Derive orientation in the example from the current scene, with a startup query and a change-only host callback. Keep Apple and Android requests native. Preserve portrait and landscape launch arguments and reserve free for the older manual-rotation harness. Use black as the mobile outer clear while each existing scene paints its own clipped background. Rationale: retain shared layout, desktop output and rendering-layer independence. Date/Author: 2026-12-14 supervisor.
- Decision: Use gpt-6-luna xhigh for android_rotation (android/showcase) and ios_rotation (examples/mdb-m4.6/ios). The supervisor owns shared files, review, integration, commands and acceptance. Preserve the old local packages and use a separate output root for the refinement. Date/Author: 2026-12-14 supervisor.

- Decision: Publish only codex/mdb-m4.6-mobile-showcase to origin, preserving all 25 implementation commits. Rationale: the owner explicitly authorized a branch for independent review after provisional acceptance. Keep the raw Metal movie with diagnostic observations, separate from the eight presentations. No runtime, qualification, package distribution or release changes are authorized. Date/Author: 2026-12-13 supervisor.

- Decision: Reuse up to four weak typeface references per Android render thread when the complete supplied bytes match the live face stream. Rationale: reduce strike duplication across surface generations without a global purge, changing other renderers' family mappings or introducing a public cache ABI. Date/Author: 2026-12-13 supervisor.
- Decision: Leave the device builds unsigned and keep the hosted-device plan offline. Rationale: no attached physical phones and no applicable development profile among 34 local profiles. Date/Author: 2026-12-13 supervisor.

- Decision: Treat the six native combinations as distinct runtime checks. Use CPU as the common primary benchmark and use additional accelerated runs for visual and startup observations. Record videos separately through an opt-in CPU readback. Rationale: both virtual runners support the same C scenes and CPU contract. Screen recording and virtual GPU scheduling would confound the measurements. Date/Author: 2026-12-13 supervisor.

- Decision: Use disjoint ownership and a single integration index. Rationale: preserve the modified original checkout and coordinate shared build targets. Date/Author: 2026-12-13 supervisor.
- Decision: Use the M2 depot logical-commits and validate-headers workflows with scripts/check_copyright.py and the repository LGPL tags. Rationale: this repository has no depot MIT validator or local message validator. Use the installed depot commit checker. Date/Author: 2026-12-13 supervisor.
- Decision: Add doodle_renderer_register_font(renderer, family, bytes, length) for weighted layouts outside frames. Append a size-gated optional callback to DoodleRendererExtensions and expose a capability bit. The provider copies the bytes and accepts only a matching intrinsic family, scoped to one renderer. Reject invalid input and return unavailable for old providers. Preserve existing field offsets, version, installed headers, bridge ABI and legacy family resolution. Old binaries remain usable with rebuilt libraries. New consumers require a rebuilt Doodle package to link the symbol. Test truncation, version mismatch, absence, success and invalid data. Rationale: Android has no app-local system font installation and no public Doodle loader. Private Skia calls in an app would break layering. Date/Author: 2026-12-13 supervisor.

## Outcomes & Retrospective

The 2026-12-14 local refinement uses a single preference in the example and one callback per change of axis. Native hosts determine actual geometry. The fitted demo and its inverse transform stayed in the same coordinate system. All 21 desktop C states still match their approved images and no Java sources changed. A dedicated [orientation report](../artifacts/mdb-m4.6-mobile-showcase/orientation-refinement/README.md) records the full display, mobile comparisons, regression counts and limits. The earlier milestone results below describe the published baseline.

The structure retained exact approved C pixels, including the SDL interaction cases. The shared demo uses memory-backed asset descriptions and leaves hosting to each client. The reference matrix is separate. Run one virtual device at a time to avoid memory pressure.

Virtual qualification passed the scoped matrix. In particular, GL, Metal and Vulkan selected their own Magic paths. Use CPU for full interaction and timing evidence. No physical ranking, signing, paid run or publication is implied. The remaining framework work includes real device-loss reporting, first-visible presentation timing and reducing host-specific native glue.

## Context and Orientation

The implementation starts from plans/MDB-M45-Visual-Fidelity.md and plans/MDB-Demo-Specification.md. The three scene files in examples/mdb-m4.5/demos/c draw in 432 by 768, 800 by 480 and 960 by 600 design units. Board delivers events and frames. Application code acquires a Magic frame, borrows a Doodle canvas, draws, ends the borrow and presents once through Magic. On draw failure discard the acquired frame. The previous examples/common/magic_doodle_board_scene.h is an independent reference.

## Plan of Work

M4.6.1 extracts application.c and keeps main.c as the desktop owner. The model catalog and explicit spawn settings select gpt-6-luna xhigh for foundation (only the C example directory), Android and iOS hosts after desktop validation. Measure uses gpt-6-luna high for scripts/m46/benchmark.py and its tests. The supervisor owns integration, shared mobile callbacks, fonts, review, qualification and commits. Compare the same fixture ticks at 2x backing size.

M4.6.2 and M4.6.3 add separate native application targets using android/ and examples/mdb-m4.6. The hosts acquire immutable resources and place a Board view inside system insets. Direct launch bypasses the selector for testing. Touch a card, dismiss it and hold to return. Landscape and portrait must preserve all artwork.

M4.6.4 compares mockups and desktop with normalized CPU crops, preserving whole screenshots. Inspect menu, sheet reversal, pressure history, reset, clipped bands and two animation periods. Repeat lifecycle operations twenty times and distinguish actual platform input from scripted application actions. M4.6.5 repeats the checks on Android OpenGL ES and Vulkan and iOS OpenGL ES and Metal after CPU review. Match the requested Magic backend and time first submission separately from visible pixels.

M4.6.6 measures independent Release processes with 60 warmup and 300 measured callbacks, five runs per primary state without readback. Inspect the desktop Java conversion path separately. M4.6.7 checks authorized devices or documents installation and a separate cloud proposal. Finish the sharing count, offline comparison, silent movies, hashes and factual Editorial Report.

## Concrete Steps

For the local refinement, follow [the current device commands](../examples/mdb-m4.6/README.md#reproduce-the-checks) with MDB_M46_OUTPUT_ROOT pointing at build/rotation. Use the normal selector, launch each comparison state with no orientation argument, then rerun the manual lifecycle checks with the explicit free setting. Check the saved runs with the following commands.

    python3 scripts/m46/check_orientation.py
    python3 scripts/m46/check_navigation.py
    python3 scripts/m46/verify.py
    git diff --check 7eabcd8

The original M4.6 procedure follows for historical context. Do not regenerate the published report when verifying this refinement.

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
    python3 scripts/m46/ios_input.py "$sim"
    python3 scripts/m46/repeat.py "$ANDROID_SERIAL"
    python3 scripts/m46/report.py

The reference artifacts remain under build/android/native-<backend>-skia and build/ios/native-<backend>-skia. Install separately with adb install -r and xcrun simctl install. Launch com.amalgam.magicdoodleboard.demo on a disposable runner. Confirm the native controls and colored canvas. Keep new builds under build/m46/<platform>-<backend>-skia and evidence under artifacts/mdb-m4.6-mobile-showcase.

For each runner set p to android or ios and id to its serial or simulator UDID. Use the CPU build first. Repeat the two smoke and startup commands with opengl, then vulkan on Android or metal on iOS. Run analysis only after the desktop controls and both CPU series exist. The commands below create fresh results under build. The checked-in analysis script reads the archived samples in artifacts/mdb-m4.6-mobile-showcase/performance. Use a disposable checkout for regenerating committed evidence.

    python3 scripts/m46/smoke.py "$p" "$id" cpu
    python3 scripts/m46/benchmark.py --platform "$p" --device "$id" --backend cpu --out "build/bench-$p"
    python3 scripts/m46/video.py "$p" "$id" cpu
    python3 scripts/m46/startup.py "$p" "$id" cpu
    python3 scripts/m46/metal_video.py "$sim"
    python3 scripts/m46/desktop.py
    python3 scripts/m46/probe.py
    python3 scripts/m46/desktop.py --probe
    python3 scripts/m46/analysis.py
    python3 scripts/m46/verify.py
    python3 scripts/m46/sharing.py
    shasum -a 256 -c artifacts/mdb-m4.6-mobile-showcase/packages.sha256

The platform commands and dependency layout are in examples/mdb-m4.6/README.md. The physical checklist there remains unexecuted. Keep signing material private and never send these packages to hosted devices without explicit authorization.

## Validation and Acceptance

For the local refinement, require native portrait for the selector and Quotes, native landscape for Dashboard and Gallery and portrait after return. Confirm both axes using window geometry and full-screen captures. Check original artwork inside the fit, zero RGB values outside it, one first submission per attachment, matching scene time and controls on resume, and 20 additional automated round trips per CPU runner. Preserve the previous evidence. Review the actual OS recordings as well as PNGs.

Require equivalent desktop captures, passing C and C++ header and provider tests, packaged fonts with no fallback, visible mobile controls and accurate hits after rotation. Classify measured results independently. A missing device is an open qualification item.

## Idempotence and Recovery

Resume on this branch in ~/.codex/worktrees/mdb-m4.6-mobile-showcase/didactic-doodle. Read Progress, git status and git log above. Local build/env sets the cache roots and runner identifiers for this host. The saved simulator ID was retired after testing. Recreate a temporary iPhone 17 with iOS 27.2 and export its new UDID as sim after sourcing build/env. Use an emulator with -read-only -no-snapshot. Preserve the original evidence directories. Repeat the affected build and launch after each correction.

## Artifacts and Notes

build/*.log holds verbose compiler logs. Evidence paths and reviews are appended at each checkpoint. git log --reverse --stat dd65878..HEAD is the durable chronological commit and ownership ledger.

## Interfaces and Dependencies

Use BoardApp callbacks, BoardSurfaceMetrics, MagicContext and DoodleRenderer public headers. Hosts provide resource bytes, native surfaces and launch options. Draw in one fitted viewport and invert its transform for input. Renderer resources are released before destroying their renderer.

## Editorial Report

### Local orientation refinement

The original fitted comparisons did not show the phone edges. The [new evidence](../artifacts/mdb-m4.6-mobile-showcase/orientation-refinement/README.md) pairs the approved interiors with full-screen images of black borders and live recordings. The recordings show the system rotation animation and the time before the new drawable settles. Android can expose a gray system backdrop. The iOS simulator briefly presents the new content at the outgoing size while UIKit changes geometry. Confirm transition appearance, multitasking restrictions, older UIKit behavior and memory use on physical hardware before drawing device-level conclusions. Historical data and publication decisions below remain unchanged.

### Editorial Summary

Could the approved desktop C demos run on a phone without rewriting scene behavior? The same source now draws Quotes, Embedded Dashboard and Drawing Gallery inside two native apps. A selector, stationary hold to return, direct launch options and input through Board make the examples usable on virtual devices. The application owns the explicit frame sequence. Neither mobile app depends on SDL2, a JVM bridge or TCVM.

### Original Plan versus Actual Outcome

The shared extraction, native hosts, visual comparisons, six virtual backend checks and two primary CPU series were delivered. Mobile resource handling required a small optional Doodle API addition. Actual Android 7 execution supplemented the static compatibility checks. The physical phase yielded unsigned Apple builds, install guidance and a separate proposal. Physical execution and physical GPU performance remain unknown.

### What Changed

The reusable application lives in examples/mdb-m4.5/demos/c/application.c and its scene files. The common mobile frame host is examples/mdb-m4.6/showcase.c. Android uses android/showcase and the Gradle :showcase:assembleRelease task. Apple uses the MDBShowcase target under examples/mdb-m4.6/ios. Native workflows gained build coverage. Board's Android callback lifetime and Doodle's renderer-local font registration were the two framework concerns. scripts/m46 provides reproducible collection and replay.

### Decisions and Trade-offs

A public, size-gated optional callback lets the app supply font bytes without reaching into Skia. The renderer must be rebuilt to link the new symbol. The Java ABI stays at 2. A design rectangle preserves visual geometry and can leave generous space on the short side of a rotated phone. Capture uses pre-presentation CPU readback to eliminate system chrome and preserve deterministic timing. Complete screenshots and platform tests independently establish onscreen behavior.

### Unexpected Problems and Discoveries

An Android callback could run after surface teardown. Repeatedly creating typefaces also raised native memory use. The extended test made the impact visible. A confirmed orientation preference did not guarantee a portrait launch. XCTest itself could pass while the scene missed a tap. A blank Metal launch sample was reproducible during the OS transition and cleared without input. That observation does not identify the historical cause.

### Validation and Measurable Results

The 21 static desktop C captures and 21 SDL interaction captures retained the approved pixels. The final headless and SDL2 standard builds passed 14 of 14 CTest checks apiece. The desktop SDL3 CPU, GL, Metal and Vulkan scripts ran. The Web build passed without a browser runtime claim. The original reference example rendered separately on the six virtual combinations. scripts/test-mobile-static-consumers.sh linked Android, iOS simulator and iOS device consumers with the relevant cached dependencies.

Run `python3 scripts/m46/verify.py` to check six identities, 68 full showcase screens including selectors, 18 visible starts and the native lifecycle traces. The 66 fitted comparisons had mean absolute RGB errors of 0.743 to 2.662 out of 255. `python3 scripts/m46/sharing.py` yields 2,192 shared lines of 3,939 across runtime and packaging. The Android 80-rotation endpoint fell from 90,540 to 37,248 KiB of native heap PSS. This is a sampled result on one emulator.

Each primary CPU state used five fresh Release processes and 300 measured samples per process after warm-up. Gallery median draw times were 2.682 ms on Android and 3.082 ms on iOS in their respective virtual environments. Frame gaps were material. Android Quotes had 572 intervals over 25 ms. The iOS Dashboard worst interval reached 417.496 ms. The Java control reproduced the Gallery median change and did not confirm a consistent Dashboard increase. Isolated diagnostic time for downstream Gallery polygon submission was larger than the measured JNI copy and temporary preparation costs. No production JNI change followed.

### Useful Evidence and Examples

Start from artifacts/mdb-m4.6-mobile-showcase/index.html in a checkout. Select Coffee and move the divider across the label and chart. Compare gallery-2 with gallery-clip-off. The neighboring startup/ios-metal/transition.jpg and video.json show why readiness should depend on content. lifecycle/stress-original/memory.tsv and lifecycle/stress/memory.tsv preserve the two resource traces. performance/runs.csv and desktop/analysis.json allow the aggregate claims to be checked. Use presentations for the eight movies and reference for the native controls regression.

### Limitations, Remaining Work, and Open Questions

The installed-package-only workflow still needs a complete mobile application build in isolation. No physical phone, real driver reset, exhaustive leak test, verified iOS process destructor or device GPU throughput qualification was available. A long suspension may differ from a Home/activate cycle. Check the actual driver, thermal behavior, refresh and system interruptions on phones. Do not advance M5 on this evidence alone.

### Possible Article Angles

For framework developers, document the cost of keeping rendering portable while delegating view lifetime to the host. For graphics engineers, show how font identities can change native memory use across 80 rotations. For test authors, explain why UI action success, frame submission and visible artwork need independent checks.

### Suggested Narrative

Begin with the approved desktop frame. Trace one input from a native view through the fitted coordinates to the same C scene. Show how an APK font lookup exposed a public API gap, then illustrate the effect of repeated surface creation on memory. End with matched pixels, measured pacing and the need for physical evidence.

### Claims Requiring Human Review

Before any external communication, confirm rights and attribution for distributed fonts, imagery and branding, authorization to disclose any device or account metadata and terms for hosted devices. Avoid product-wide portability percentages, hardware comparisons, precise scan-out claims, an asserted historical Metal root cause or promises of full device support.

Revision note, 2026-12-13 local time. The supervisor reconciled the execution ledger, corrections, measurements, reproduction steps and outstanding physical validation after final checks. The implementation closed at 9e9bdb241bfc54b4184acdfa2a518fb0c09d6213. The subsequent publication checkpoint records the authorization and review materials separately.
