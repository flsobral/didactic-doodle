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
- [x] (2026-12-13 21:34Z) Accepted final Quotes list, all sheets and interaction pairs after correcting gradient coverage and kernel transforms. Worker 6588f4a. Compared the approved reference, baseline and current variants in the standalone HTML file.
- [x] (2026-12-13 21:36Z) Gallery worker 91a72bc recovered the layered morph and gridded asset. Supervisor isolated Dashboard mode label differences and matched right alignment (05f9126). Replaced shortened stripes with rotated Doodle clips, smoothed the sector (6fafeea). Approved all half-second phases and individual 2× overlap crops.
- [x] (2026-12-13 21:38Z) Rechecked ten frames after readability cleanup (011e259). Reviewed six 360-frame MP4s and compared decoded halves for all 1,080 paired frames.
- [x] (2026-12-13 21:40Z) Supervisor 95b239a cached the Dashboard chart between samples. A new sample or Reset invalidates both paths. Verified 20 identical Dashboard PNGs and repeated the macOS standard suites.
- [x] (2026-12-13 21:42Z) Reviewed 42 state pairs and 6 videos. Confirmed the cached Dashboard videos are byte-identical. Checked offline list, chart, gauge history and overlapping figure panels in Edge.
- [x] (2026-12-13 21:44Z) Verified 46 input digests, 161 evidence digests and README links. Reconciled the Editorial Report, accepted intentional differences and closed the ledger.
- [x] (2026-12-13 22:17Z) Audited the 27 commits through 2976407 after independent approval. Updated the [showcase](../README.md#examples) and reproduction guide in 49c135a. Verified the offline report from Git, the paired stills, recordings and checksums before branch publication.

## Surprises & Discoveries

The older Quotes midpoint puts the fixed footer across the moving plot. The old Gallery Clip toggle hardly changes the artwork. Old Dashboard video frames show different instantaneous pressures across languages. Capture against the frame index to avoid launch skew.

Interpolating the deterministic pressure trace with an unconstrained cubic made small false extrema on plateaus (significant). Clamp each interval to its actual sample range and lift the small units beside the readings (minor polish). The first Gallery pass drew two yellow shapes and erased the gold contour (blocking). Retain one morph at (458,218), restore the white center, correct title, sector and stripe geometry. The real 22 °C and 18% at t33 differ intentionally from illustrative 74 °C and 62%.

The first Quotes list fixed the collision but kept generic illustrations, weakly differentiated prices, navy sparklines and alternating daily jumps (significant). The next attempt corrected the data, typography and silhouettes. At 2× the gradient had dark horizontal bands (blocking). A floor/ceil pair overpainted one logical row per boundary. Use a common boundary and divisors of the plot height. Align kernels to the cob in local coordinates. The Gallery second C attempt removed the extra figure but its white outline center was offset by (64,64) and the two gold strokes were absent (significant). The ring helper already uses centered coordinates.

Corn first showed detached kernels even after rotation. The transform already centered the drawing axes. A second local translation was effectively positioning the kernels outside the tile. Recomputed the 3 × 5 lattice around zero and used one shared rotation. See rejected/corn. In Gallery the earlier line caps ended inside the samples and left jagged notches (rejected/stripes). Rotating the clip and drawing the full shapes recovered the circle and concave edge.

Difference crops isolated the Dashboard mismatch to the mode label, despite the worker attributing it to rasterization. Java measured its advance and C placed it by eye. Aligning both right edges at 770 made every Dashboard pair identical. In a subsequent run unscheduled keyboard events changed Pause. The input harness now rejects extra and delayed events. A clean run reproduced all ten states.

## Decision Log

- Decision: Use a separate Release build with producer API observation at Magic begin and end. Rationale: capture the actual pixels after Doodle completes and before presentation, without private renderer access or changes to deployed libraries. Time separately without readback. Date/Author: 2026-12-13 supervisor.
- Decision: Use the requested Gallery phase, sampled palette and Montserrat evaluation in place of older handoff suggestions. Keep the numeric data contract, scale and controls. Rationale: the current brief explicitly supersedes those visual choices. Date/Author: 2026-12-13 supervisor.
- Decision: Use the logical-commits and validate-headers skills from the M2 depot checkout with this repository's scripts/check_copyright.py and LGPL headers. Rationale: depot-specific MIT headers conflict with this project's validator. Date/Author: 2026-12-13 supervisor.

- Decision: Register each physical Montserrat variant under its own OFL derivative family, keeping glyph outlines intact. Rationale: the existing selector requests upright 400 or 700. Family selection exposes the intended italic and heavier shapes without any new API. Date/Author: 2026-12-13 supervisor.

- Decision: Compare delivered input ticks in addition to scheduling the events. Rationale: the initial Dashboard Space event requested at tick 3 repeatedly arrived at tick 4 on this host. The matched runs use ticks 2 and 14, with rejection and bounded retries for late deliveries. Date/Author: 2026-12-13 supervisor.

- Decision: Keep text measurements and geometry within the existing interfaces. Rationale: per-face registration, cached polygon contours, rotated rectangular clips and shared-boundary gradient strips cover the measured needs. No public API request or fourth rendering layer is needed. Date/Author: 2026-12-13 supervisor.
- Decision: Cache history geometry between samples. Rationale: the first follow-up exposed unnecessary repeated curve evaluations and a higher Java median. Reuse fixed arrays, add invalidation tests and retain both sets of measurements. Date/Author: 2026-12-13 supervisor.

The owner subsequently authorized publishing the complete Visual Fidelity branch to origin. Keep the approved rendering, original measurements and historical evidence intact. This authorization covers the branch alone. M5 remains paused.

## Context and Orientation

From the repository root, examples/mdb-m4.5/demos/c/main.c and examples/mdb-m4.5/demos/java/com/totalcross/mdb/demo/MdbDemos.java drive the Board callback, acquire a Magic frame and draw with Doodle. Java uses the matched ABI-2 bridge (the interface shared by Java and native code). Each scene module contains its UI and focused fixture checks. Host lifecycle, measurements and capture time remain shared. The installed consumer must find only package targets. Keep every previous artifact intact.

## Measured visual specification and task ledger

Coordinates are logical units, rectangles are x,y,width,height. Color values are sRGB, sampled as interior 7 by 7 medians. Text sizes are starting points. Compare visible ink and measured advances. Source images are plans/references/mdb-{quotes,dashboard,gallery}-mockup.png. The supervisor owns selection, shared code, integration, validation and all visual decisions. Each application owner handles both languages after the structural and typography gates. Tasks below are separate acceptance checks.

Luna quotes owns Q1–8 in c/quotes.c, java/com/totalcross/mdb/demo/Quotes.java and assets/quotes-fixture.txt below examples/mdb-m4.5/demos. Luna dashboard owns D1–6 in c/dashboard.c and Dashboard.java. Luna gallery owns G1–8 in c/gallery.c, Gallery.java and the pixel landscape and generator. Each tests against the same installed prefix in separate build/worker-<scene> directories. The supervisor reviews frames, integrates commits on the same branch and owns all shared edits.

The first typography review at 0bf5b72 rejected the temporary Soybeans collision (blocking, fit with a seven-unit gap), mixed gauge scale weights (significant, both Bold) and frontmost yellow plus hidden clipping (significant, restore measured layers). Those interim frames are preserved as foundations. Subsequent decisions are recorded below.

### Quotes

Crop (33,37,614,1106) and (684,37,612,1106) separately. Fit to 432 by 768. Q1 uses #f7f0e9, #091538 and #fbf7f2. Title at (24,131), ink about 179 by 40, subtitle baseline 169 about 155 by 22, footer (19,740), 16 bold. Menu lines x373–405, y34/44/54, width 4, open a small actionable product chooser. Q2 places two green leaves and curved #dc9d32 field furrows in (26,17,66,58). Q3 uses 56-square tiles radius 13 at x26 centered vertically, #e2ab5d, #f1754d, #facf72, #6dd8b4, with grooved diagonal beans, ridged pod, angled kernels with leaves and three yellow seeds in a green pod.

Q4 puts four cards at (12,194+107i,408,94), radius 14. Name x93 baseline +57, visible height 19, fit Soybeans individually. Price right 406 baseline +34 visible height 16, signed pill about 86 by 32 y+44. Q5 plots last seven points in x192–275, y+29 to +63 with 2.5 stroke and fading green or coral fill. Q6 keeps y115.2 sheet rest, r24, grabber and close. Local icon (24,59,62,62), product baseline 106, price baseline 180 with about 34 ink height, right pill 120 by 43. Q7 puts Last 30 days at baseline 236, plot x20–412 y250–446 with 3.4 navy stroke and fading fill. Stats (14,473,404,80) split near 153 and 296, footer local y625. Keep closing prices and compute both changes and extrema from 30 natural points. Q8 preserves 280 ms ease out, 220 ms ease in, 107/255 backdrop, reversal, focus restoration, modal input and resizing. Verify all products and keyboard-only focus indication.

### Embedded Dashboard

Fit the 1672 by 941 reference at uniform 800/1672 and distribute vertical slack above controls. D1 uses #0e243d with #153150 cards, centered white title ink 391 by 27 baseline 36 and #fc7b6f rule y49 h4. D2 keeps center (201,233), radius 155, 30 rounded 28 by 12 marks r4 at 135+i*270/29 degrees, #79fac3, #fbbd20, coral with inactive amber #76643e and coral #b05958. Scale 0–12 at radius 112, number centered, ink about 120 by 61 baseline 251, bar baseline 286. Exactly 16 lit at 6.4.

D3 keeps cards (404,68,384,73) and (404,151,384,73), r12. Labels x422 ink height 21, divider x624 width 2, digits height 37 with separate smaller units. D4 uses card (404,235,384,137), title baseline 263, pale axes (422,277) to (422,355) to (774,355), mint 3 stroke, #26646a area. Sample the real 650 ms transitions every 500 ms over 30 seconds, never invent history. D5 keeps x12/274/536 y398 w252 h68 r12, #fc7b6f, #f9c05c, #6de7be, centered ink height 27. Show mode near history. D6 verifies startup, t33, red band, mode changes, pause/resume, paused reset, resize and fixed history storage.

### Drawing Gallery

Scale 1586 by 992 to 960 by 600. G1 uses #f6f2e9, title (26,21), five working tabs centered near x79/185/288/397/490 y51, active navy pill and rule y70. Keep Clip and Pause top right. No window furniture. Artboard (26,85,908,357), r13 navy. G2 stacks heavy ivory Magic, italic gold Doodle and Board at x60 baselines 158/217/275, ink widths 187/225/195. Bars (61,300,253,39), (65,357,213,18), (65,389,178,18), #ec7964 and #7fd8bb. Two 5-wide gold diagonals from (307,159) to (367,99) offset 12.

G3 layers yellow at (458,218) side 176 behind translucent coral (560,183) side 124 angle 26, mint sector from (503,317) radius 116, white hollow rounded square (398,246) side 128 r18 angle -15 width 7 and hollow gold square (512,311) side 69 angle 20 width 5. Dashed ivory path around (533,283) r123 from -33 to 143 degrees, width 3.5. Triangle (314,417),(362,335),(392,394), mint circle (437,399) r20. G4 uses smoothstep radius fractions .5/.22/0/.22/.5 at seconds 0–4 with rotation 90 degrees/s plus inclination. G5 clips arcs centered near (864,474) outer radii 188/144/100 width 32. Cut away x873–934 y180–358 and stop rings at x873. Off reveals bands in that region. G6 uses a square gridded 8 by 8 nearest landscape (686,112,148,148). G7 cards (26,461,316,122),(363,461,275,122),(660,461,274,122) bordered r12, four shapes, two different clipped stripe silhouettes, square image. G8 verifies navigation, resize, pause, resume, all half-second phases and off/on artwork pixels.

### Acceptance ledger

The numbers below count supervisor visual decisions on the application work. Baseline inspection, shared-font trials and duplicate checks of unchanged frames are excluded. The offline report places the reference beside the baseline and both final clients.

| Scope and owner | Depends on | Reviewed checkpoints | Decision and evidence |
| --- | --- | --- | --- |
| Structure, Luna structure and supervisor | 5f8d6a4 | d83e5b3 and 2e606a0 | 26 identical frames. Approved before shared rendering changes. |
| Foundations, supervisor | Structure and 3fc49db | 0bf5b72, 9275270, b2cf21b | Approved measured type and timing. Rejected interim scene fidelity. |
| Q1–8, Luna quotes | Foundations | Initial C, paired redesign, kernel retry, final list/detail, integrated interaction and footage | **5 reviews**. Accepted 6588f4a with supervisor host cleanup. See screenshots/*-quotes-*.png and rejected/gradient. |
| D1–6, Luna dashboard | Foundations | Initial readings, bounded trace and joined stroke, live controls, corrected label and final recordings | **4 reviews**. Accepted a3273cf plus 05f9126 and 95b239a. See screenshots/*-dashboard-*.png. |
| G1–8, Luna gallery | Foundations | Initial pair, single-morph C, centered outlines and diagonals, 2× card and aperture crops, final clips and full animation | **5 reviews**. Accepted 91a72bc plus 6fafeea. See screenshots/*-gallery-*.png. |
| Evidence and final sign-off, supervisor | All scenes | cdb21b4 and subsequent checks | Controls, screenshots, movies, timing, HTML, old evidence and clean local history. M5 remains paused. |

## Plan of Work

Milestone A establishes the probe, records stills and timings and isolates scene files. Compare all decoded baseline frames for exact equality. Milestone B selects measured display faces and reusable drawing helpers without extending the public interface. Milestone C implements the tasks above in parallel with disjoint files. Milestone D requires personal visual review, correction, deterministic footage, performance report, documentation and final Editorial Report.

## Concrete Steps

Use macOS arm64, JDK 17, CMake, ffmpeg and Python with Pillow and NumPy. Set MDB_SDL2_ROOT and MDB_SDL2_SKIA_ROOT as shown in the [demo guide](../examples/mdb-m4.5/demos/README.md#run-on-macos-arm64). From the root run

    bash scripts/build-mdb-jvm-macos-arm64.sh
    bash scripts/test-mdb-jvm.sh
    bash scripts/m45/build.sh standard
    bash scripts/m45/validate.sh
    bash scripts/m45/build.sh
    python3 scripts/m45/verify.py
    a=artifacts/mdb-m4.5-visual-fidelity
    python3 scripts/m45/capture.py "$a/screenshots"
    python3 scripts/m45/interaction.py
    python3 scripts/m45/compare.py
    python3 scripts/m45/measure.py after
    python3 scripts/m45/performance.py
    python3 scripts/m45/video.py
    python3 scripts/m45/audit_video.py
    bash scripts/m45/previews.sh
    python3 scripts/m45/report.py
    python3 scripts/m45/manifest.py

Use Python 3.10 or later in a virtual environment with Pillow and NumPy. Use a 2× backing display. For an earlier baseline, use 5f8d6a4 with its own scripts and run python3 scripts/m45/measure.py before. Run all scripts from the repository root. For individual state lists, scaling and paths, see examples/mdb-m4.5/demos/README.md. The historical outputs are separate.

Build products live under build/m45-macos-arm64-sdl2-cpu-skia as c/mdb_demo_c, classes and demo.jar. Expect both fixture lines ending in passed.

## Validation and Acceptance

Run both apps at 2x with matching clocks. Read the stills against each reference. Reject clipped labels, false readings, broken controls, opaque outlines and invisible clipping. Verify decoded movie geometry, duration, 30 fps and lack of audio. Retain the same measured workloads, separate encoding, and qualify desktop only.

## Idempotence and Recovery

Use a fresh output directory for trials. Rerun scripts/m45/build.sh demos after source edits. Repeat the full build for library changes. Recover the original via a separate checkout of the starting hash. Never replace prior evidence directories.

## Artifacts and Notes

Checkpoint 47e27d4 established the measured brief. The supervisor selected Bold for ordinary labels, ExtraBold for strong emphasis and ExtraBold Italic for Doodle after the actual render in type-study.png. At 50 units Quotes advanced 160.40 in Roboto and 189.15 in MDB Bold. At 62 Doodle advanced 195.29 in Roboto and 235.91 in MDB ExtraBoldItalic. C and Java agreed to two decimals in all 16 measurements. The structural worker runs gpt-6-luna with xhigh reasoning and owns the C extraction only.

All new evidence is under artifacts/mdb-m4.5-visual-fidelity. The manifest hashes the inputs and the evidence except itself.

## Interfaces and Dependencies

The opt-in scripts/m45/probe.cmake observes magic_context_begin_frame and magic_context_end_frame with magic_frame_query_interop for CPU pixels. No installed header changes. MDB_FRAME_LIMIT selects finite 30 Hz demo time. Leave unset for interactive Board scheduling.

## Outcomes & Retrospective

All three applications are ready for a local presentation on the validated macOS profile. All 22 task groups have passed visual and behavioral review. The supervisor accepted each application after corrections. No blocking or significant visual discrepancy remains. M5 is paused. The implementation phase ended locally at 2976407. The subsequent publication audit found all deliverables tracked. Only the evidence README needed a new digest.

The central lesson came from the Gallery. The old yellow shape hid the intersections that made the drawing useful. Moving one morph behind the outlines and testing the actual colors through their interiors restored the composition. The clip test also had to distinguish revealed artwork from a change of background. A full-image similarity score would have missed both problems.

The [evidence index](../artifacts/mdb-m4.5-visual-fidelity/README.md) links the approved results. The complete implementation checkpoint is 95b239a. The remaining commits add the evidence tooling, recordings and documentation. Find the local tip with git rev-parse codex/mdb-m4.5-visual-fidelity. Preserve 4a06cd399ff8eed3fe074ff96733b225e8f29f32 as the historical source. Use the acceptance ledger to locate the owner, review stage and rejected alternatives if a future change reopens a defect.

## Editorial Report

### Editorial Summary

The earlier applications responded to input, but their screenshots obscured the intended demonstrations. Small quote illustrations and a weak price hierarchy made scanning harder. The gauge lacked the visual weight of the concept. The Gallery showed an animated shape with little visible interaction between layers. The revised clients let a reader inspect a price, watch measured pressure samples accumulate and reveal real hidden bands in either language.

### Original Plan versus Actual Outcome

The work followed the measurement, structural parity, shared rendering and independent implementation gates. Type trials started before the structural split completed. Registration was optional and all 26 comparison frames remained unchanged through extraction. An additional capture worker was unnecessary. The supervisor owned the observer, input harness, Java split and final integration. Four verified gpt-6-luna workers used Extra High (xhigh), one for the C split and one per scene. The supervisor reviewed actual output and made the final decisions.

### What Changed

Under examples/mdb-m4.5/demos, c/main.c and MdbDemos.java coordinate three independently testable scene modules per language. The assets include licensed display faces, a 4 × 30 fixture and a generated pixel landscape. NativeLoader.java registers the optional resource bundle after digest verification. scripts/m45 contains the two build profiles, the observer, deterministic input and recording tools, per-state checks, performance calculation and offline report generator. The public Board, Magic and Doodle headers and the ABI-2 bridge contract are unchanged.

### Decisions and Trade-offs

The known display family names let the ABI-2 selector resolve the heavier italic shape without exposing a native font handle. The small display bundle increases the demo package size. Contours and sampled curves require more vertices than simple rectangles. Using shared gradient boundaries and rotating the clips avoided adding a shader API. Storing the history polygons adds 725 two-float points to the C object. It eliminates repeated tessellation while the data is unchanged. CPU and RSS include platform costs.

### Unexpected Problems and Discoveries

The first Gallery correction still applied half the square width twice. A crop exposed the 64-unit displacement. Corn showed the same local-coordinate mistake. The second Quotes attempt drew overlapping translucent strips, visible as horizontal rules. Comparing matched ticks isolated a separate mode label alignment error. Off-script keyboard events could alter an otherwise correct run. The updated harness requires exactly the requested input sequence.

### Validation and Measurable Results

Run the commands in Concrete Steps from the repository root. The standard and JVM builds each passed 14/14 CTest cases. BridgeSmoke, BridgeSurfaceSmoke, both demo fixture suites, three frames of the reference application and all six standalone launch checks passed. The negative checks covered eight bad fixture variants in each language, an invalid frame limit, a wrong-scene state and a corrupt Java display resource. The public bridge reported version 2 and C ABI 2/2/2. The old M4 packages were checked by hash only.

The actual 84 screenshots cover 42 paired states. All ten Dashboard pairs and twelve Quotes pairs were identical. At native dimensions each Gallery pair differed at seven pixels by at most four channel levels. The two nonidentical resized pairs have small raster differences, detailed in comparisons.json. The counters confirmed 16 lit marks at 6.4 bar, 23 at 9.2 bar, and zero at startup and paused reset. The same-phase aperture contained 13,062 newly exposed band pixels. Both four-second endpoints matched exactly.

All six silent H.264 movies have 360 frames at 30 fps in yuv420p. The Dashboard movies were byte-identical before and after the cache. The decoded comparison check examined both halves of all 1,080 paired frames. The supervisor inspected the animations, the separated list and sheet panels, the fitted dashboard and the Gallery overlaps in the offline report. External images and a network connection are unnecessary to open it.

The eight final processes each rendered 210 frames without recording. After 30 warm-ups the measured draw p95 ranged from 4.62 to 8.22 ms. The presented p95 ranged from 6.45 to 10.45 ms. Java Dashboard draw median increased from 2.77 to 4.70 ms. Coffee medians improved from 8.20 to 5.12 ms in C and 8.68 to 3.14 ms in Java. See performance.md for all regressions, the intermediate run and memory costs. Results do not imply a throughput guarantee.

### Useful Evidence and Examples

Use the [interactive comparison](../artifacts/mdb-m4.5-visual-fidelity/index.html), [frame measurements](../artifacts/mdb-m4.5-visual-fidelity/performance.md), [platform notes](../artifacts/mdb-m4.5-visual-fidelity/platform-smokes/README.md) and [provenance](../artifacts/mdb-m4.5-visual-fidelity/manifest.json). Review scripts and decoded checks are in d4a98d5. Checkpoints ff3e508, efba36c, 6ea50b7 and bdee898 retain the timing trials, stills and comparison, videos and documentation respectively. Rejected frames are explicitly separate.

### Limitations, Remaining Work, and Open Questions

The fictional prices, deterministic sensor history and temperature/load differ intentionally from illustrative mockup figures. The Gallery adds functional controls and a constant-center morph. The hand-drawn icons, display outlines, gradients and clipped shadow approximate the originals. The demo uses a companion JAR with display resources. No public ABI change is proposed.

The desktop demos ran on macOS arm64 SDL2 CPU Skia only. The wider matrix tested the shared framework scene. The first iOS Metal sample was blank at four seconds and a separate 18-second run rendered successfully. Its startup delay remains unexplained. Windows, Linux, physical phones, embedded hardware, human touch and allocation churn were not measured. The test driver assumes one SDL window and a 2× display. There is no outstanding implementation work within this profile.

### Possible Article Angles

Graphics developers can use the ring and clipping crops to see how to demonstrate transparency with a small drawing API. Framework maintainers can use the matched timeline and event verification to compare independent language bindings. Performance engineers can use the history cache to explain why a reduction in repeated work must be distinguished from a measured latency improvement.

### Suggested Narrative

Start with the Gallery control that changed its label while revealing almost nothing. Show the constraints of the existing ABI and why another drawing backend was unnecessary. Follow the layer reconstruction, display face trials, failed outline placement, correction and same-phase aperture measurement. Close with the two-cycle recording, the Dashboard timing counterexample and the need for separate on-device profiling.

### Claims Requiring Human Review

Verify font licensing and required notices before external distribution. Review claims of fidelity, usability and physical-device performance separately. The screenshots support a desktop demonstration. Synthetic telemetry cannot establish equipment accuracy or suitability for operational use. The independent visual approval and authorization to publish this branch do not extend the tested platform coverage.

Revision 1 established measurements before delegation. Revision 2 added the early rejections and platform results. Revision 3 recorded the fill problem, history fix and SDL delivery observation. Revision 4 on 13 December 2026 reconciles implementation, corrections, final visual decisions, measured trade-offs, artifact locations and the Editorial Report.

Revision 5 on 13 December 2026 records the publication audit. The 46 input hashes and 161 evidence hashes matched the manifest. The audit checked 26 baseline PNGs, 42 final pairs, all three sets of raw measurements and all six videos with ffprobe. Opening index.html alone in Edge reproduced the Coffee chart, Dashboard history and Gallery overlaps. This documentation update required no new build, benchmark or visual qualification.
