<!--
SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
SPDX-License-Identifier: LGPL-2.1-only
-->

# Independent review of M4.6

**Scope** — The shared C implementation and virtual runs have provisional acceptance. Independent review and physical Android and iPhone qualification are pending. M5 remains paused.

## Scene orientation and black margins

[Review the 21 refinement commits](https://github.com/flsobral/didactic-doodle/compare/7eabcd88044440aae521aa3711ddcf295e99a14f...85090ee99c99ebdad02bd514a28d4cc57a567fd9) from the published M4.6 baseline `7eabcd8` through `85090ee`. The subsequent documentation commits add the [navigation demonstration](../../README.md#mobile-navigation) and this review guide.

| Review area | Commits in order within each group |
| --- | --- |
| Plan, shared scene policy and mobile clear | `e1d726a` `6b6c1a1` |
| Android host, explicit overrides and touch timing | `46b3d5b` `f5703ac` `d3fc69b` |
| UIKit geometry requests, black launch screen and packaging | `1285467` `6460370` |
| Capture separation, pixel checks and navigation audit | `2ba0724` `7432e65` `aab9b95` |
| Android API 24, navigation, graphics paths and lifecycle | `8a76bde` `945d6ae` `fe42db2` `65128b9` `fed5547` `509fd8e` |
| iOS navigation, graphics paths and both landscape directions | `467e61c` `685a67f` `7ef842f` `828e422` |
| Results and limitations | `85090ee` |

Start at `showcase_prefers_landscape` in [showcase.c](../../examples/mdb-m4.6/showcase.c). Only a change of axis triggers a host callback. The selector and Quotes use portrait. Dashboard and Gallery request either landscape direction. Follow Android's retained session through Activity recreation and UIKit's changing mask through safe-area layout. Check the opaque black surface clear in [application.c](../../examples/mdb-m4.5/demos/c/application.c) against the original clipped scene backgrounds. The desktop host keeps its previous clear colors.

### What to verify

* Watch the [Android](orientation-refinement/android-cpu/navigation/navigation.mp4) and [iOS](orientation-refinement/ios-cpu/navigation/navigation.mp4) recordings through the portrait return. Compare the [full-screen captures and six pixel reports](orientation-refinement/README.md) with the original scene presentations. All 13,204,734 sampled margin pixels across 36 images were black. CPU interiors matched exactly. The largest per-image mean absolute channel error on accelerated paths was 0.032 on a 0–255 scale.
* Inspect 20 automatic round trips each on [API 36](orientation-refinement/android-cpu/navigation/cycles.tsv), [API 24](orientation-refinement/android-api24/cycles.tsv) and [iOS](orientation-refinement/ios-cpu/navigation/cycles.tsv). Separately check 20 Home cycles on [Android](orientation-refinement/lifecycle/android-cpu/events.log) and [iOS](orientation-refinement/ios-cpu/navigation/lifecycle.log) and [80 manual Android rotations](orientation-refinement/lifecycle/stress/memory.tsv). Short samples cannot establish leak freedom.
* From the repository root run `python3 scripts/m46/check_navigation.py` and `python3 scripts/m46/check_orientation.py` against the saved evidence. The latter regenerates the six pixel reports. Run `python3 scripts/m46/verify.py` for the original archive. The performance results below predate this refinement.

### Limits of the virtual runs

* iOS 16 and newer can request window geometry. On iOS 13–15, UIKit reevaluates the mask and may require a physical turn. Xcode 27.2 warned that libc++ no longer supports the selected older deployment target. The unsigned builds succeeded. Compatibility on older devices remains unverified. Window policies and multitasking can also defer rotation.
* Earlier attempts under host memory pressure included simulator installation and recording timeouts and Android application-not-responding (ANR) reports in the showcase and system processes. The isolated reruns completed. Inspect the brief gray Android system backdrop and the partially visible Dashboard during the UIKit transition in the videos. Physical behavior remains open.

## Original M4.6 qualification

Compare the [published M4.5 baseline](https://github.com/flsobral/didactic-doodle/commit/dd658784e441f71e812306a38856c98b49169f82) `dd658784e441f71e812306a38856c98b49169f82` with the [M4.6 implementation](https://github.com/flsobral/didactic-doodle/commit/9e9bdb241bfc54b4184acdfa2a518fb0c09d6213) `9e9bdb241bfc54b4184acdfa2a518fb0c09d6213`. [This diff](https://github.com/flsobral/didactic-doodle/compare/dd658784e441f71e812306a38856c98b49169f82...9e9bdb241bfc54b4184acdfa2a518fb0c09d6213) excludes publication-only changes. The original diagnostic movie and review index are part of the [published M4.6 baseline](https://github.com/flsobral/didactic-doodle/commit/7eabcd88044440aae521aa3711ddcf295e99a14f).

Start with the [qualification matrix](README.md), [build guide](../../examples/mdb-m4.6/README.md) and [execution ledger and Editorial Report](../../plans/MDB-M46-Mobile-Showcase.md). To inspect the visual report offline, clone the branch and open [index.html](index.html) in place. It reads [mockups](../../plans/references/), [approved desktop screenshots](../mdb-m4.5-visual-fidelity/screenshots/) and the full mobile PNGs by relative path.

```sh
git clone --branch codex/mdb-m4.6-mobile-showcase https://github.com/flsobral/didactic-doodle.git
cd didactic-doodle
git log --reverse --oneline dd65878..9e9bdb2
git diff --stat dd65878 9e9bdb2 -- ':!artifacts'
```

### Map of the original 25 commits

| Review area | Commits in order within each group |
| --- | --- |
| Plan, acceptance gates and handoff | `b61c15b` `18bda41` `3ccddca` `9e9bdb2` |
| Doodle font support, Board callback safety and Skia reuse | `fb8a641` `c5a013f` `a20fcf4` |
| Shared C extraction and mobile frame host | `55c5d12` `c746b2e` |
| iOS and Android hosts, Release flags, packaging and launch orientation | `1f88d04` `4971008` `d663749` `5772ee0` `d9582ae` |
| Timing, Java probe, device input, rotation, comparison and startup tools | `edef5c6` `56091e4` `23c8ee3` `140f824` `a037fb4` `fdf8158` |
| Raw performance, artwork, Metal startup, lifecycle and documentation | `0eb051d` `bd46d0e` `1a64f6e` `24fb981` `d91febe` |

## Trace the application boundary

Follow one touch through [application.c](../../examples/mdb-m4.5/demos/c/application.c) to [Quotes](../../examples/mdb-m4.5/demos/c/quotes.c), [Dashboard](../../examples/mdb-m4.5/demos/c/dashboard.c) or [Gallery](../../examples/mdb-m4.5/demos/c/gallery.c). These files own application state, timing, inverse viewport mapping, drawing and hit tests. Compare the [desktop SDL2 host](../../examples/mdb-m4.5/demos/c/main.c) with [showcase.c](../../examples/mdb-m4.6/showcase.c). The latter links the Board callback to Magic acquisition, Doodle binding and drawing, Doodle end and Magic presentation. The examples remain external consumers of the three layers.

Android splits [Activity lifetime, Back and insets](../../android/showcase/src/main/java/com/amalgam/mdb/showcase/ShowcaseActivity.java), [view and pointer delivery](../../android/showcase/src/main/java/com/amalgam/mdb/showcase/ShowcaseBoardView.java) and [JNI asset and surface handling](../../android/showcase/src/main/cpp/showcase_jni.c). The [iOS controller](../../examples/mdb-m4.6/ios/MDBShowcase.mm) places Board in the safe area and supplies bundle assets and lifecycle events. Java on Android provides hosting. The full Java demos remain [desktop clients](../../examples/mdb-m4.5/demos/java/).

The [line ledger](sharing.json) counts 2,192 shared C lines out of 3,939 physical lines, or **55.65%**. The denominator includes mobile orchestration, all hosts and packaging. [Counting script](../../scripts/m46/sharing.py) and [inclusions and exclusions](portability.md) explain the 60.09% runtime-only and 78.14% mobile-only figures. The selector counts as shared compiled source even though the desktop CLI bypasses it.

## Three framework changes to inspect

1. **[Renderer-local fonts](https://github.com/flsobral/didactic-doodle/commit/fb8a64144a98745817d57db38770a75c1a4edcf7)** — System lookup could not see APK fonts. [Public API](../../doodle/include/doodle/doodle_renderer.h) adds `doodle_renderer_register_font` and `DOODLE_RENDERER_CAP_FONT_DATA`. The [optional provider callback](../../doodle/include/doodle/doodle_renderer_provider.h) is appended and [size-gated](../../doodle/src/doodle_renderer.c). Older providers report unavailable. New clients need rebuilt Doodle libraries. The Java ABI stays at 2. Inspect the [provider tests](../../doodle/tests/doodle_provider_test.c) and the [packaged faces and license](../../examples/mdb-m4.5/demos/assets/).
2. **[Choreographer lifetime](https://github.com/flsobral/didactic-doodle/commit/c5a013f04fa6603f670faa6caaf24ee188fcd1b0)** — A queued API 24 callback could outlive its backend. [Board teardown](../../board/backends/android/board_android_backend.c) clears the backend pointer and defers releasing pending state to the callback. Review the checks after event dispatch and frame execution against the [input harness](../../scripts/m46/android_input.py), [event trace](lifecycle/android-cpu/events.log) and [20 cycles](lifecycle/android-cpu/cycles.tsv). There were 26 attaches, initial submissions and detaches each.
3. **[Skia font identity](https://github.com/flsobral/didactic-doodle/commit/a20fcf4be66af19d340934b03a4817f293651710)** — Recreating renderers gave identical faces new identities. [Skia](../../doodle/renderers/skia/doodle_skia_renderer.cpp) checks the entire stream before reusing a live face through four weak references per Android thread. Registration stays renderer-local. At rotation 80 native heap PSS fell from **90,540 to 37,248 KiB**, total PSS from 136,942 to 85,554 KiB. Compare [original samples](lifecycle/stress-original/memory.tsv) and [original events](lifecycle/stress-original/stress.log) with [corrected samples](lifecycle/stress/memory.tsv) and [corrected events](lifecycle/stress/stress.log). The [stress test](../../scripts/m46/repeat.py) checks growth. Sampled PSS alone cannot certify leak freedom.

## Cross-check results and outstanding risks

* **Visual and lifecycle.** Compare [Android](android-cpu/) and [iOS](ios-cpu/) against the [crop coordinates and errors](comparisons.json). The 68 primary screens comprise two selectors, 42 CPU scene frames and 24 accelerated frames. Distinguish direct state selection from [XCTest input](../../scripts/m46/TouchTests.swift) and [verified effects](lifecycle/ios-touch.log). Check [20 iOS Home cycles](lifecycle/ios-repeat.log), [selector trips](lifecycle/ios-transitions.log) and [trace assertions](../../scripts/m46/verify.py).
* **Metal startup.** The [diagnostic recording](startup/ios-metal/metal-launch.mov) and [frame samples](startup/ios-metal/video.json) show white content through 1.386 s, recognizable rows at 1.399 s and a close match at 1.448 s. The separate [first Quotes launch](ios-metal/runtime.tsv) took 3.375 s to submit. See [clock definitions and uncertainty](startup/README.md). The historical cause and physical scan-out time remain unknown.
* **Pacing.** [Thirty Release runs](performance/runs.csv) used five launches per CPU scene and runner, each with 60 warm-up and 300 measured frames. [Android Quotes](performance/android-cpu/) had 572 of 1,500 intervals over 25 ms. [iOS Dashboard run one](performance/ios-cpu/dashboard-run-01.csv) included a 417.496 ms interval. These are callback gaps. They do not directly measure dropped compositor frames. See [method and tails](performance.md) and [collector](../../scripts/m46/benchmark.py).
* **Desktop Java.** Gallery median drawing rose from 2.346 to 3.469 ms. The [old](desktop/old-gallery-0-polygon.json) and [current](desktop/current-gallery-0-polygon.json) diagnostic streams show 2 versus 24 polygon calls per frame. Current mean JNI transfer was **9.217 µs/frame** versus 1,246.765 µs downstream. Review [all launches](desktop/), [summary](desktop/analysis.json), [temporary JNI probe](../../scripts/m46/probe.py) and [analysis](../../scripts/m46/analysis.py). The instrumented path cannot establish causation. Dashboard did not consistently reproduce the prior increase.
* **Remaining work.** The [device-loss query](../../magic/src/magic_context.c) still returns zero. Forced driver loss, orderly iOS process termination, an install-only mobile build and physical GPU performance remain unverified. Use authorized phones, a matching iOS development identity and profile, and device builds from the [installation guide](../../examples/mdb-m4.6/README.md). The [manifest](packages.sha256) identifies the local packages. Rebuilds can differ. The [hosted-device proposal](device-farm-proposal.md) has not been executed.
