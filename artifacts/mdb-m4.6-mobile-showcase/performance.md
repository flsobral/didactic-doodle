<!--
SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
SPDX-License-Identifier: LGPL-2.1-only
-->

# Release frame measurements

The CPU runs produced 9,000 measured callbacks in 30 processes. Drawing Gallery had the highest median drawing cost within each runner. Short draw times did not guarantee regular delivery. In the Android Quotes runs, 572 of 1,500 intervals exceeded 25 ms. The recordings use deterministic frame export and cannot establish interactive performance.

## Primary measurements

| Runner and scene | Update µs | Draw ms median / p95 / p99 | Present ms | Interval ms | Gaps >25 ms | First submit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Android Dashboard | 1.04 | 1.553 / 3.885 / 11.413 | 3.738 | 16.809 | 325 | 548.35 |
| Android Gallery | 0.71 | 2.682 / 7.956 / 15.821 | 3.669 | 16.821 | 339 | 469.87 |
| Android Quotes | 0.71 | 1.557 / 3.717 / 8.712 | 3.474 | 17.191 | 572 | 437.28 |
| iOS Dashboard | 1 | 1.766 / 2.190 / 2.547 | 0.267 | 16.667 | 10 | 162.03 |
| iOS Gallery | <1 | 3.082 / 3.468 / 3.621 | 0.258 | 16.667 | 0 | 191.20 |
| iOS Quotes | <1 | 1.875 / 2.191 / 2.602 | 0.295 | 16.667 | 3 | 147.57 |

| Runner and scene | CPU % of one core | Peak RSS MiB | Heap MiB | Draw median range ms | Worst interval ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| Android Dashboard | 49.78 | 152.49 | 35.47 | 1.507–1.802 | 84.142 |
| Android Gallery | 50.60 | 152.29 | 34.89 | 2.563–2.738 | 133.846 |
| Android Quotes | 40.14 | 154.57 | 36.54 | 1.514–1.670 | 88.133 |
| iOS Dashboard | 31.58 | 223.14 | 28.13 | 1.736–1.836 | 417.496 |
| iOS Gallery | 39.57 | 222.97 | 25.90 | 2.987–3.141 | 16.794 |
| iOS Quotes | 34.64 | 224.28 | 27.35 | 1.829–1.961 | 83.383 |

See [each run](performance/runs.csv), [Android metrics](performance/android-cpu/summary.md) and [iOS metrics](performance/ios-cpu/summary.md). Sibling CSVs include warm-up. Individual JSONs include each metric's range of observations via sample count, median, nearest-rank p95 and p99, median absolute deviation (MAD) and outlier count. The combined summary.json files add cross-run dispersion. Run `python3 scripts/m46/analysis.py` from the repository root to reconstruct the tables from the underlying samples.

Each table reports the median of five per-run statistics unless a range, maximum or total is indicated. Each process waits 30 callbacks for the view to settle, then logs 360 frames in memory, dropping the first 60 from analysis. The collector rotates the starting scene each round. Both use Gallery at zero, Dashboard at second 33 and the Quotes list, advancing simulation in 1/30 s steps independent of callback speed. The live interactive app instead uses elapsed active time. Android's first pilot was excluded in full because its Quotes frame was landscape. After correcting intent orientation, all 15 launches were repeated. Both platforms ran separately without movie, screenshots, JNI probe or GPU capture during primary measurements.

The host was an arm64 M1 Pro Mac with 16 GiB and macOS 27.2.1. Android 16 API 36 sdk_gphone64_arm64 used a 1080 × 2400 virtual display at 420 dpi with three virtual cores, 2 GiB and swangle_indirect/SwiftShader. Apple used iPhone 17 Simulator, iOS 27.2, 1206 × 2622, 3×. Both used native Board callbacks, Magic CPU, Doodle Skia r8 and Release native code. Android allows debugging for local file collection. The 60 Hz reference budget is 16.667 ms. No normalized-resolution benchmark was run.

| Scene | Design | Android target px | iOS target px |
| --- | --- | --- | --- |
| Quotes | 432 × 768 | 1080 × 2209 | 1206 × 2334 |
| Dashboard | 800 × 480 | 2272 × 954 | 2250 × 1146 |
| Gallery | 960 × 600 | 2272 × 954 | 2250 × 1146 |

Update includes clock and state changes before acquisition. Work done inside a scene draw remains in draw. The latter runs from acquisition return through Doodle end, including binding. Acquisition is reported separately. Present measures Magic end and handoff. Intervals span callback starts. First submit is elapsed from the native launch marker to the first successful Magic end, including settling startup. See [external startup observations](startup/) for visible pixels. Timers have finite resolution, including zero microsecond update samples. CPU is summed process clock deltas divided by summed intervals. RSS is the maximum observed getrusage high-water mark. Heap is the median live allocation snapshot. Memory samples are taken every 30 frames and held in between. The iOS malloc zone supplies block counts and bytes. Android mallinfo supplies bytes and reports unavailable blocks as -1. These measures cannot identify transient allocation counts or every GPU allocation.

A strict interval above budget includes ordinary jitter. The 25 ms column counts gaps above 1.5 nominal refresh periods. Neither count measures actual compositor drops. Three-MAD flags include every unequal sample when MAD is zero. The iOS Dashboard first run reached 417.496 ms while its draw p99 was 7.485 ms. Android Gallery reached 133.846 ms in run one. Those tails remain in the results. The cause of each individual stall is unknown. Different virtual display stacks and resolutions preclude a device ranking or an embedded performance prediction. Accelerated backends have startup and visual tests only.

## Desktop Java follow-up

The [approved M4.5 timings](../mdb-m4.5-visual-fidelity/performance.md) showed Dashboard changing from 2.77 to 4.70 ms median and Gallery from 2.35 to 3.57 ms. This follow-up used Java 17, SDL2, CPU Skia, Release and the same ABI-2 development bridge, display assets, 2× design resolution, host and interleaved process order. Recompile the old scene implementation from `5f8d6a4` and the current one against the same package using the commands below. Keep all prior evidence untouched.

```sh
bash scripts/build-mdb-jvm-macos-arm64.sh
bash scripts/m45/build.sh
python3 scripts/m46/desktop.py
python3 scripts/m46/probe.py
python3 scripts/m46/desktop.py --probe
python3 scripts/m46/analysis.py
```

| Implementation | Draw median / p95 / p99 ms | Polygons / points per frame | Temporary / JNI copy / conversion / downstream µs per frame |
| --- | ---: | ---: | ---: |
| Dashboard old | 2.217 / 5.503 / 6.102 | 1 / 63 | 0.143 / 0.636 / 0.058 / 88.815 |
| Dashboard current | 2.172 / 4.977 / 5.668 | 2 / 725 | 0.962 / 1.731 / 0.157 / 192.108 |
| Gallery old | 2.346 / 5.475 / 6.053 | 2 / 6 | 0.228 / 2.911 / 0.055 / 31.473 |
| Gallery current | 3.469 / 4.444 / 5.159 | 24 / 1314 | 4.925 / 9.217 / 0.685 / 1246.765 |

[Per-run statistics](desktop/analysis.json) use five independent processes per case and 300 samples after 60 warm-up frames. Desktop draw includes acquisition. The four raw values in each sample are draw ns, elapsed through presentation ns, live blocks and live bytes. Process timing includes ordinary JVM and host variability. Dashboard did not consistently reproduce the earlier median increase. Gallery did. Tail changes did not track the medians.

The separate probe builds a temporary instrumented copy of the JNI method. Each *-polygon.json stores points, vector preparation ns, GetFloatArrayRegion ns, geometry conversion ns and submission ns. The four diagnostic runs include all 360 frames. Means above sum call costs per frame, including probe clock overhead. Vector construction and resizing cover temporary storage preparation, excluding subsequent destruction. The downstream call includes bridge, renderer and drawing work. Timing and diagnostic logging perturb execution, and simulator activity on the same host is a possible confounder. The Gallery submission path merits a focused experiment on repeated paths and draw calls before considering a JNI transfer optimization. No production JNI code changed.
