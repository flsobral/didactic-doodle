<!--
SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
SPDX-License-Identifier: LGPL-2.1-only
-->

# Restore the three M4.5 demo compositions

Maintain this living ExecPlan under .agent/PLANS.md. Keep M5 paused.

## Purpose / Big Picture

The C and Java demos should look like the approved artwork at their real window sizes. A reader should be able to inspect a product, pause a live instrument, and expose hidden graphics using Clip. Reproduce this with the paired captures below. Every frame must come from the applications.

## Progress

- [x] (2026-12-13 20:55Z) Inspected history, preserved the dirty main checkout, created codex/mdb-m4.5-visual-fidelity from local refinement 4a06cd399ff8eed3fe074ff96733b225e8f29f32. No newer local descendant. Inspected all reference panels, 24 old captures, platform PNGs and sampled all three MP4s.
- [x] (2026-12-13 20:57Z) Rebuilt the installed C consumer and packaged Java 17 profile. Both fixtures, projection, bridge tests and surface smoke passed.
- [x] (2026-12-13 20:59Z) Recorded 13 baseline states per language and eight measurements with readback disabled (5f8d6a4).
- [x] (2026-12-13 21:01Z) Tested three named Montserrat faces and Roboto in C and Java. Added the optional demo font bundle (3fc49db).
- [x] (2026-12-13 21:03Z) Supervisor separated Java (d83e5b3), 13/13 PNGs identical.
- [x] (2026-12-13 21:07Z) Luna structure 2e606a0 completed the C split. All 13 C frames identical. Combined diff -qr of baseline and build/split was empty.
- [x] (2026-12-13 21:09Z) Supervisor verified shared type, outline geometry, bounded metrics/layout caches and timelines at 0bf5b72. Confirmed both fixtures, 14/14 headless tests.
- [x] (2026-12-13 21:10Z) Assigned disjoint implementations after 0bf5b72. Local model list and explicit spawn parameters confirm gpt-6-luna, xhigh on all four workers.
- [x] (2026-12-13 21:18Z) Ran framework matrix and inspected all eight platform screenshots. See platform-smokes/README.md for commands and first-attempt Metal delay. The existing M4 evidence remains unchanged.
- [x] (2026-12-13 21:21Z) Supervisor added live SDL2 input and resize verification (b2cf21b), validated host resource isolation and rejected seven malformed fixtures per language (a9129fc).
- [x] (2026-12-13 21:22Z) Personally reviewed Dashboard 33/red and Gallery 0/2 pairs. Returned bounded D3/D4 and G1/G3/G4/G7 corrections to the same Luna workers. Saved these first attempts in rejected/.
- [x] (2026-12-13 21:25Z) Reviewed initial and second Quotes attempts, four C states and then six states with paired list and sheet. Returned Q3, Q5 and Q7 changes. See rejected/c-quotes-*.png and rejected/gradient.
- [x] (2026-12-13 21:28Z) Signed off the corrected Dashboard artwork at a3273cf. Rechecked the joined pressure outline and zero history. Added a separate uninstrumented profile and rejection checks (78ef669).
- [x] (2026-12-13 21:30Z) Reviewed all 10 paired Dashboard states including live SDL resize, keys, mode changes and paused reset. Reviewed interim C Gallery 0/2 and clipping and returned the white center and gold strokes for correction.
- [ ] Reinspect corrected Q1–8, G1–8. Run integrated checks, footage and measurement.
- [ ] Compare both languages, capture stills and movies, run tests and reconcile the Editorial Report.

## Surprises & Discoveries

The older Quotes midpoint puts the fixed footer across the moving plot. The old Gallery Clip toggle hardly changes the artwork. Old Dashboard video frames show different instantaneous pressures across languages. Capture against the frame index to avoid launch skew.

Interpolating the deterministic pressure trace with an unconstrained cubic made small false extrema on plateaus (significant). Clamp each interval to its actual sample range and lift the small units beside the readings (minor polish). The first Gallery pass drew two yellow shapes and erased the gold contour (blocking). Retain one morph at (458,218), restore the white center, correct title, sector and stripe geometry. The real 22 °C and 18% at t33 differ intentionally from illustrative 74 °C and 62%.

The first Quotes list fixed the collision but kept generic illustrations, weakly differentiated prices, navy sparklines and alternating daily jumps (significant). The next attempt corrected the data, typography and silhouettes. At 2× the gradient had dark horizontal bands (blocking). A floor/ceil pair overpainted one logical row per boundary. Use a common boundary and divisors of the plot height. Align kernels to the cob in local coordinates. The Gallery second C attempt removed the extra figure but its white outline center was offset by (64,64) and the two gold strokes were absent (significant). The ring helper already uses centered coordinates.

## Decision Log

- Decision: Use a separate Release build with producer API observation at Magic begin and end. Rationale: capture the actual pixels after Doodle completes and before presentation, without private renderer access or changes to deployed libraries. Time separately without readback. Date/Author: 2026-12-13 supervisor.
- Decision: Use the requested Gallery phase, sampled palette and Montserrat evaluation in place of older handoff suggestions. Keep the numeric data contract, scale and controls. Rationale: the current brief explicitly supersedes those visual choices. Date/Author: 2026-12-13 supervisor.
- Decision: Use the logical-commits and validate-headers skills from the M2 depot checkout with this repository's scripts/check_copyright.py and LGPL headers. Rationale: depot-specific MIT headers conflict with this project's validator. Date/Author: 2026-12-13 supervisor.

- Decision: Register each physical Montserrat variant under its own OFL derivative family, keeping glyph outlines intact. Rationale: the existing selector requests upright 400 or 700. Family selection exposes the intended italic and heavier shapes without any new API. Date/Author: 2026-12-13 supervisor.

- Decision: Compare delivered input ticks in addition to scheduling the events. Rationale: the initial Dashboard Space event requested at tick 3 repeatedly arrived at tick 4 on this host. The matched runs use ticks 2 and 14, with rejection and bounded retries for late deliveries. Date/Author: 2026-12-13 supervisor.

## Context and Orientation

From the repository root, examples/mdb-m4.5/demos/c/main.c and examples/mdb-m4.5/demos/java/com/totalcross/mdb/demo/MdbDemos.java drive the Board callback, acquire a Magic frame and draw with Doodle. Java uses the matched ABI-2 bridge (the interface shared by Java and native code). The former monoliths contain simulation, UI and fixture checks. Split by application while keeping host, measurements and timing shared. The installed consumer must find only package targets. Keep every previous artifact intact.

## Measured visual specification and task ledger

Coordinates are logical units, rectangles are x,y,width,height. Color values are sRGB, sampled as interior 7 by 7 medians. Text sizes are starting points. Compare visible ink and measured advances. Source images are plans/references/mdb-{quotes,dashboard,gallery}-mockup.png. The supervisor owns selection, shared code, integration, validation and all visual decisions. Each application owner handles both languages after the structural and typography gates. Tasks below are separate acceptance checks.

Luna quotes owns Q1–8 in c/quotes.c, java/com/totalcross/mdb/demo/Quotes.java and assets/quotes-fixture.txt below examples/mdb-m4.5/demos. Luna dashboard owns D1–6 in c/dashboard.c and Dashboard.java. Luna gallery owns G1–8 in c/gallery.c, Gallery.java and the pixel landscape and generator. Each tests against the same installed prefix in separate build/worker-<scene> directories. The supervisor reviews frames, integrates commits on the same branch and owns all shared edits.

The first typography review at 0bf5b72 rejected the temporary Soybeans collision (blocking, fit with a seven-unit gap), mixed gauge scale weights (significant, both Bold) and frontmost yellow plus hidden clipping (significant, restore measured layers). Those interim frames are preserved as foundations. The next gate is paired visual review per application.

### Quotes

Crop (33,37,614,1106) and (684,37,612,1106) separately. Fit to 432 by 768. Q1 uses #f7f0e9, #091538 and #fbf7f2. Title at (24,131), ink about 179 by 40, subtitle baseline 169 about 155 by 22, footer (19,740), 16 bold. Menu lines x373–405, y34/44/54, width 4, open a small actionable product chooser. Q2 places two green leaves and curved #dc9d32 field furrows in (26,17,66,58). Q3 uses 56-square tiles radius 13 at x26 centered vertically, #e2ab5d, #f1754d, #facf72, #6dd8b4, with grooved diagonal beans, ridged pod, angled kernels with leaves and three yellow seeds in a green pod.

Q4 puts four cards at (12,194+107i,408,94), radius 14. Name x93 baseline +57, visible height 19, fit Soybeans individually. Price right 406 baseline +34 visible height 16, signed pill about 86 by 32 y+44. Q5 plots last seven points in x192–275, y+29 to +63 with 2.5 stroke and fading green or coral fill. Q6 keeps y115.2 sheet rest, r24, grabber and close. Local icon (24,59,62,62), product baseline 106, price baseline 180 with about 34 ink height, right pill 120 by 43. Q7 puts Last 30 days at baseline 236, plot x20–412 y250–446 with 3.4 navy stroke and fading fill. Stats (14,473,404,80) split near 153 and 296, footer local y625. Keep closing prices and compute both changes and extrema from 30 natural points. Q8 preserves 280 ms ease out, 220 ms ease in, 107/255 backdrop, reversal, focus restoration, modal input and resizing. Verify all products and keyboard-only focus indication.

### Embedded Dashboard

Fit the 1672 by 941 reference at uniform 800/1672 and distribute vertical slack above controls. D1 uses #0e243d with #153150 cards, centered white title ink 391 by 27 baseline 36 and #fc7b6f rule y49 h4. D2 keeps center (201,233), radius 155, 30 rounded 28 by 12 marks r4 at 135+i*270/29 degrees, #79fac3, #fbbd20, coral with inactive amber #76643e and coral #b05958. Scale 0–12 at radius 112, number centered, ink about 120 by 61 baseline 251, bar baseline 286. Exactly 16 lit at 6.4.

D3 keeps cards (404,68,384,73) and (404,151,384,73), r12. Labels x422 ink height 21, divider x624 width 2, digits height 37 with separate smaller units. D4 uses card (404,235,384,137), title baseline 263, pale axes (422,277) to (422,355) to (774,355), mint 3 stroke, #26646a area. Sample the real 650 ms transitions every 500 ms over 30 seconds, never invent history. D5 keeps x12/274/536 y398 w252 h68 r12, #fc7b6f, #f9c05c, #6de7be, centered ink height 27. Show mode near history. D6 verifies startup, t33, red band, mode changes, pause/resume, paused reset, resize and fixed history storage.

### Drawing Gallery

Scale 1586 by 992 to 960 by 600. G1 uses #f6f2e9, title (26,21), five working tabs centered near x79/185/288/397/490 y51, active navy pill and rule y70. Keep Clip and Pause top right. No window furniture. Artboard (26,85,908,357), r13 navy. G2 stacks heavy ivory Magic, italic gold Doodle and Board at x60 baselines 158/217/275, ink widths 187/225/195. Bars (61,300,253,39), (65,357,213,18), (65,389,178,18), #ec7964 and #7fd8bb. Two 5-wide gold diagonals from (307,159) to (367,99) offset 12.

G3 layers yellow at (458,218) side 176 behind translucent coral (560,183) side 124 angle 26, mint sector from (503,317) radius 116, white hollow rounded square (398,246) side 128 r18 angle -15 width 7 and hollow gold square (512,311) side 69 angle 20 width 5. Dashed ivory path around (533,283) r123 from -33 to 143 degrees, width 3.5. Triangle (314,417),(362,335),(392,394), mint circle (437,399) r20. G4 uses smoothstep radius fractions .5/.22/0/.22/.5 at seconds 0–4 with rotation 90 degrees/s plus inclination. G5 clips arcs centered near (864,474) outer radii 188/144/100 width 32. Cut away x873–934 y180–358 and stop rings at x873. Off reveals bands in that region. G6 uses a square gridded 8 by 8 nearest landscape (686,112,148,148). G7 cards (26,461,316,122),(363,461,275,122),(660,461,274,122) bordered r12, four shapes, two different clipped stripe silhouettes, square image. G8 verifies navigation, resize, pause, resume, all half-second phases and off/on artwork pixels.

## Plan of Work

Milestone A establishes the probe, records stills and timings and isolates scene files. Compare all decoded baseline frames for exact equality. Milestone B selects measured display faces and reusable drawing helpers without extending the public interface. Milestone C implements the tasks above in parallel with disjoint files. Milestone D requires personal visual review, correction, deterministic footage, performance report, documentation and final Editorial Report.

## Concrete Steps

Use macOS arm64, JDK 17, CMake, ffmpeg, Python with Pillow and NumPy. From the root run

    bash scripts/build-mdb-jvm-macos-arm64.sh
    bash scripts/test-mdb-jvm.sh
    scripts/m45/build.sh
    python3 scripts/m45/capture.py build/stills
    python3 scripts/m45/measure.py before

The scripts default to /Users/flsobral/repos/didactic-doodle-mdb-luna-m2/.cache/mdb-luna-m2 with sdl2/macos/arm64 and skia-158dc9d7-r8-macos-arm64. Override MDB_SDL2_ROOT (parent of macos) and MDB_SDL2_SKIA_ROOT for other checkouts. Build products live under build/m45-macos-arm64-sdl2-cpu-skia as c/mdb_demo_c, classes and demo.jar. Expect both fixture lines ending in passed.

## Validation and Acceptance

Run both apps at 2x with matching clocks. Read the stills against each reference. Reject clipped labels, false readings, broken controls, opaque outlines and invisible clipping. Verify decoded movie geometry, duration, 30 fps and lack of audio. Retain the same measured workloads, separate encoding, and qualify desktop only.

## Idempotence and Recovery

Use a fresh output directory for trials. Rerun scripts/m45/build.sh demos after source edits. Repeat the full build for library changes. Recover the original via a separate checkout of the starting hash. Never replace prior evidence directories.

## Artifacts and Notes

Checkpoint 47e27d4 established the measured brief. The supervisor selected Bold for ordinary labels, ExtraBold for strong emphasis and ExtraBold Italic for Doodle after the actual render in type-study.png. At 50 units Quotes advanced 160.40 in Roboto and 189.15 in MDB Bold. At 62 Doodle advanced 195.29 in Roboto and 235.91 in MDB ExtraBoldItalic. C and Java agreed to two decimals in all 16 measurements. The structural worker runs gpt-6-luna with xhigh reasoning and owns the C extraction only.

New evidence belongs only in artifacts/mdb-m4.5-visual-fidelity. Record revisions, rejected output and remaining tasks here.

## Interfaces and Dependencies

The opt-in scripts/m45/probe.cmake observes magic_context_begin_frame and magic_context_end_frame with magic_frame_query_interop for CPU pixels. No installed header changes. MDB_FRAME_LIMIT selects finite 30 Hz demo time. Leave unset for interactive Board scheduling.

## Outcomes & Retrospective

The original macOS profile is reproducible. Visual acceptance remains open.

## Editorial Report

Reconcile the final observations after both language runs and all corrections.

Revision 3 records rejected fills, corrected history and observed SDL delivery behavior.

Revision 2 records the scoped rejections and additional platform results.

Revision 1 records baseline observations and measured targets before implementation.
