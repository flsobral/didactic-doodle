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

The submitted refinement commits were statically inspected. Build, local
runtime, revised captures, weighted text, the canvas error latch and solid
polygon fill are pending at the start of this handoff.
