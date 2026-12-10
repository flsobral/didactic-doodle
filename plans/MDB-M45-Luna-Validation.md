<!--
SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
SPDX-License-Identifier: LGPL-2.1-only
-->

# Validate the M4.5 refinement

Work on `codex/mdb-luna-m4.5-refinement` in `flsobral/didactic-doodle`.
Confirm that it descends directly from the expansion baseline
`6b26ea4831da05c8dd4bcd1c2342d7e479a5378b` before editing. Read
`AGENTS.md`, inspect the status and history of the worktree, and preserve
unrelated changes. Read [the architectural review](MDB-M45-Architecture-and-Visual-Handoff.md),
especially sections 2–5 and 7. Keep M5 paused. Use the original M4 packages
only for the old profile and later JVM/TCVM proof.

1. **Qualify the current static changes locally on macOS arm64 with JDK 17.**
   Use the dependency roots in the demo README for the C installed-package
   consumer. Build the new ABI-2 Java profile with
   `scripts/build-mdb-jvm-macos-arm64.sh` and run `scripts/test-mdb-jvm.sh`.
   Run the documented C and Java fixture commands and the real-window
   `BridgeSurfaceSmoke`. Use only the built JAR and test/demo classes on
   the runtime classpath. Confirm that the projection has the eight
   allowlisted classes with byte-identical contents. Record actual results
   and hashes. Keep the macOS worktree and the original M4 outputs separate.
2. **Qualify failure behavior before visual work.** Exercise the Magic
   CPU test, wrong-thread present followed by owner discard and acquisition,
   close from callbacks, invalid and stale handles, parent-before-child
   close and Java callback exception identity. Build a deliberately mixed
   fixture with valid resource checksums so it reaches the ABI probe.
   Refinement classes with a loaded ABI-1 native and ABI-1 clients calling
   ABI-2 open must fail with -2 before opening a session. Keep architecture
   or dependency failures separate. Use the ownership table in the review
   for injected draw, stale generation, present and discard failures.
3. **Review Quotes in both languages first.** Use the current Roboto
   Regular and stroked chart to capture comparable list, midpoint, settled
   Coffee and settled Cocoa states. Review the 432×768 design, sheet at
   y=115.2, progressive backdrop, focus restoration and dismiss gestures.
   Capture the current Dashboard at the same simulated time for both
   implementations and the Gallery at the same morph phase. Fix verified
   regressions before adding drawing primitives.
4. **Finish the bounded native implementation.** Implement the first-error
   Canvas latch and the two extensions in section 4 of the architectural
   review. Use the specified optional provider table and capability bits,
   preserve the ABI-2 C provider prefixes and regenerate JNI declarations
   with `javac -h`. Use real Roboto Regular and Bold assets with their license
   and checksums. Use polygon fill for the chart areas and Gallery triangle.
   Keep the widget and animation state in the demos. Finish the composition
   targets in section 5 for Dashboard and Gallery. Rebuild and run both C and
   Java against the same development core and compare the screenshot states
   and geometry in section 7.
5. **Commit reproducible evidence.** Locate and follow the installed
   `logical-commits` skill, if present. Make focused English Conventional
   Commits. Inspect staged changes and run `git diff --cached --check` before
   each commit. Capture real PNGs and three web-ready MP4s as specified in the
   review. Record hashes, view state, timing, scale, toolchain and test results
   in a sibling evidence directory. Keep evidence separate from fixes.
   Update the ExecPlan and report the commit hashes, actual validation results
   and pending platforms. Stop at the M4.5 review checkpoint. Push, merge,
   open PRs or run remote CI only with separate authorization.

## Progress

- [x] Confirmed the branch descends from expansion baseline
  `6b26ea4831da05c8dd4bcd1c2342d7e479a5378b`; work stayed in the isolated
  refinement worktree, leaving the dirty root checkout untouched.
- [x] Revalidated the preserved M4 inputs: the before/after archive checksum
  lists match, the original desktop and portable JAR hashes match their
  package manifest, and all 56 path/hash entries in the M4.5 refinement
  evidence manifest match the files on disk.
- [x] Implemented and committed first-error Canvas cleanup, the optional
  weighted-text / solid-polygon provider extension, capability reporting, and
  the private ABI-2 Java/JNI operations.
- [x] Built the ABI-2 macOS arm64 Java profile and installed-package C demo
  against the same development Board/Magic/Doodle core. Recompiled the current
  Java demo after reviewing its Gallery outline at the real window size.
- [x] Captured 24 app-only PNGs: twelve named states for each language. The
  state, backing dimensions, toolchain, and SHA-256 values are in
  `artifacts/mdb-m4.5-refinement/manifest.json`.
- [x] Recorded and reviewed three paired live H.264 videos: Dashboard pause,
  resume, and reset; Quotes backdrop dismissal and product selection; and two
  aligned Gallery morph cycles. The videos are 1920×1080, 30 fps, yuv420p, and
  their hashes and capture provenance are in the evidence manifest.
- [x] Exercised a focused subset of the failure and ABI cases: Magic and Doodle
  begin-failure output clearing, terminal-operation single-shot behavior,
  Java argument and UTF-16 title validation, callback-close and request/close
  race, wrong-thread frame recovery, stale generation, and mixed ABI rejection
  in both directions. Details and observed outputs are recorded in the
  evidence manifest.
- [x] Finished the remaining local ownership/failure cases from the handoff:
  injected finish-metrics and JNI array write-back failures, consumed-frame
  recovery, Doodle image retention/destruction counts, malformed C UTF-8,
  provider draw/end failures observed through Magic discard, and rejection of
  foreign or closed Java images.
- [x] Ran the available platform smokes: macOS SDL2/CPU/Skia installed consumer
  plus a three-frame demo; Android API 36 arm64 CPU/Skia; iOS 27.2 arm64
  simulator CPU/Skia; Web/Wasm32 Skia with Safari smoke and WebGL2 browser
  rendering; Linux Ubuntu 22.04 arm64 HEADLESS/CPU/Skia with a deterministic
  pixel hash and CTest 14/14. Commands, artifacts, and hashes are in
  `artifacts/mdb-m4.5-refinement/platform-smokes/` and its manifest.
- [x] Extended both C and Java `--verify-fixture` commands with deterministic
  model-level Quotes, Dashboard, Gallery, and resized hit-geometry assertions.
  Both passed; stdout logs are in
  `artifacts/mdb-m4.5-refinement/fixture-interactions/`. These assertions call
  the demo's actual state and target-selection functions, while OS-driven
  pointer sequences remain separate visual/runtime evidence.
- [x] Extended the Java bridge smoke with empty and supplementary text
  measurement, malformed UTF-16 measurement, too-few-point and 4097-point
  polygon rejection. Rebuilt the macOS arm64 JAR and reran `scripts/test-mdb-jvm.sh`;
  portable projection 8/8, CTest 14/14, BridgeSmoke, and the three-frame
  reference-scene smoke passed. Logs are in the fixture-interactions evidence
  directory.
- [x] Added a headless Skia pixel test for nested clip/translate/restore,
  restore underflow, retained output after a subsequent clean frame, and
  verified pixels on macOS and Linux arm64. The macOS installed-package smoke
  and the Linux HEADLESS/CPU/Skia matrix both passed CTest 14/14; the original
  Linux deterministic hash remains `b4a6c6d43e590ffe`.
- [x] Added a concurrent Java bridge stress case with eight workers performing
  2048 native token-slot allocation, lookup, release, and stale-token checks
  each. Also injected a frame-cleanup error after a Java callback exception
  and verified exception identity, one-shot cleanup failure, and next-frame
  recovery. The macOS arm64 JAR build and CTest 14/14 plus BridgeSmoke passed;
  detailed logs and hashes are in the evidence manifest.
- [x] Compared direct C Doodle text layouts with Java measurement for regular
  and bold Roboto at 1× and 2×. All eight C/Java advance deltas were 0.0000,
  within the 0.5-unit limit. Rendered one asymmetric concave polygon through
  the Java bridge and direct C API in the same SDL2/CPU/Skia frame; their
  100×100 backing-pixel regions were byte-identical at 2×. Exact values and
  logs are in the evidence manifest.
- [x] Qualified Windows Server 2025 x64 through the user-authorized Actions
  run `48291059132` at commit `0998e6f3fbd7f378f305be0647d0b9c26729dcff`.
  MSVC 19.52 built the SDL3/CPU/Skia configuration; CTest passed 15/15,
  including `mdb_desktop_cpu` for three frames; the Windows release package was
  uploaded and its downloaded SHA-256 is recorded in the evidence manifest.
- [x] The authorized Actions platform matrix passed on commit
  `22c44d6b96b883674d195c1ad5dc670faef3593b`: Android API 24 arm64 static
  consumer and API 36 target APK; iOS device and arm64 simulator static
  consumers; Linux SDL3/CPU/Skia CTest 15/15 under Xvfb including
  `mdb_desktop_cpu`; and macOS, Web, and Windows builds. Linux and Windows
  release artifacts were uploaded. Run links and artifact digests are in the
  evidence manifest.
- [ ] Paired C/Java showcase qualification outside macOS remains pending.
  Android, iOS, Web, Linux, and Windows checks qualify framework consumers and
  runtime smokes, not the paired M4.5 showcase. M5 remains paused.
- [x] Live macOS pointer checks completed in C and Java through an assisted
  run. Fabio reported Quotes reversal and resized hit targets, Dashboard
  Pause/Resume/Mode/Reset, and resized Gallery Pause/Resume all responded.
  Gallery Clip toggled its label, but Fabio noticed no visible art difference;
  leave the visual clipping adjustment for a separate task. The operator
  report and window measurements are in
  `artifacts/mdb-m4.5-refinement/live-pointer-validation/macos-2026-12-10.md`.
  CUA could not attach to the standalone SDL processes and injected clicks did
  not produce a verifiable scene transition; the model-level fixture checks
  are not counted as OS-driven input evidence.

## Surprises & Discoveries

- Skia family-style lookup can return a fallback face for an unavailable
  family. The provider now checks the resolved family before accepting the
  layout, so the bold/regular selection is not silently substituted.
- The first Java Gallery rounded outline used short line segments and showed
  visible joins. A filled outer/inner round-rectangle pair removed the marks;
  the corrected screenshot is `java-gallery-2.png`.
- The C and Java demo sources compile against the same development core
  revision. The original M4 archive and JAR remain in their separate worktree
  and keep their pinned checksums.
- Recording the combined desktop display kept both app windows visible at once.
  Cropping each real app surface removed the browser and desktop gap while
  preserving synchronized C11 and Java 17 motion.
- Transferring sources from macOS to Linux initially included AppleDouble
  `._*.h` sidecars, which made the boundary checker fail while decoding those
  non-source files. Repacking without the sidecars passed the full Linux CTest
  matrix, including the deterministic Skia hash.
- MSVC 19.52 requires `/experimental:c11atomics` for C11 `<stdatomic.h>`.
  Its Windows Skia output matched the Linux headless hash, while macOS uses a
  separate reference hash; the deterministic integration test now selects by
  platform explicitly.
- Authorized remote CI exposed setup assumptions: the iOS static-consumer
  script used `rg`, which is absent on the Apple runner; the Android APK script
  also used `rg`, so both now use standard `grep`. Android setup v3's default
  includes Google's removed `tools` package, so the workflow requests only
  `platform-tools`. SDL's generated Wayland sources must stay under the SDL
  source root for its `source_group` check, so Linux CI keeps Wayland enabled
  with the SDL build tree nested under its source directory. The Linux runner
  has no graphical display, so its SDL desktop smoke runs in Xvfb.

## Decision Log

- Keep the paired M4.5 showcase comparison on macOS arm64. Record Android,
  iOS, Web, Linux, and Windows checks as separate framework smoke results; do
  not infer the showcase or release matrix from those platform demos.
- Use Lima Ubuntu arm64 for the Linux HEADLESS / CPU / Skia deterministic
  render test. Keep the existing M2 checkout untouched and use a clean source
  transfer for the Linux build.
- The original checkpoint left Windows runtime pending; the user later
  authorized remote CI. MSVC required `/experimental:c11atomics` for Board and
  Doodle C compilation, and standard C++ aggregate initialization in the Skia
  renderer. The Windows Skia run matched Linux hash
  `b4a6c6d43e590ffe`. Final run `48291059132` passed the build, CTest 15/15,
  the three-frame SDL3/CPU demo, and release artifact packaging; its log and
  downloaded package hash are in `artifacts/mdb-m4.5-refinement/manifest.json`.
- Preserve Wayland support in the Linux CI SDL build by placing its generated
  build tree beneath the pinned SDL source directory; disabling Wayland would
  hide the upstream source-group path issue instead of qualifying the desktop
  dependency configuration.
- Run Linux CTest under Xvfb so the SDL desktop smoke can create a window on a
  hosted runner without a physical display.
- Do not treat deterministic model assertions as OS-driven pointer evidence.
  When automation cannot attach to the standalone SDL demo, continue with an
  assisted run and attribute reported outcomes to the operator. Keep cases
  without an observed or operator-reported result pending.
- Fabio's live Gallery check confirmed that the Clip label toggles after
  resize, but he noticed no visible art difference. Record this interaction
  result and leave any visual clipping adjustment to a separate task.
- Use live side-by-side app-window recordings for the paired comparison clips,
  then crop and compose only the app surfaces. Do not reuse the ABI-1 expansion
  clips as ABI-2 evidence.
- Keep M5 paused and continue to use the original M4 artifacts as the later
  JVM/TCVM proof inputs.

## Outcomes & Retrospective

The bounded core and bridge changes, paired demo refinements, capture hooks,
licenses, source asset generator, 24 real-window screenshots, and three paired
live videos are committed. Local evidence includes the ABI-2 JVM build, 8/8
portable projection classes, CTest 14/14, BridgeSmoke coverage for terminal
metrics and JNI write-back failures, mixed ABI rejection in both directions,
begin/draw/end failure cleanup, Canvas state isolation, image ownership,
malformed C UTF-8, Java text/polygon boundaries, fixture verifiers, installed C
consumers, and the real-window BridgeSurfaceSmoke.
Platform smoke evidence now covers macOS, Android, iOS, Web, Linux, and
Windows. The authorized Actions matrix passed on commit
`22c44d6b96b883674d195c1ad5dc670faef3593b`: Linux CTest 15/15 included the
SDL3/CPU desktop smoke under Xvfb; Android API 24 arm64 consumer/APK, iOS device
and simulator static consumers, macOS, Web, and Windows passed. Linux and
Windows release artifacts were uploaded. Linux arm64 Skia also produced the
expected deterministic hash. Registry slot concurrency and callback-exception
preservation through injected cleanup are covered by BridgeSmoke. The new
parity cases passed. Fabio reported the live Quotes, Dashboard, and Gallery
pointer checks passed in both languages. The Gallery Clip label toggled, but
there was no noticeable art change; a visual adjustment remains separate. The
paired showcase outside macOS remains pending. Both language fixtures now
verify Quotes dismissal/reversal, Dashboard red-band/history/mode behavior,
Gallery freeze/resume and clip geometry, and responsive hit mapping. These are
model assertions; live paired showcase qualification remains macOS-only. M5
remains paused, and this checkpoint makes no cross-platform release claim.
