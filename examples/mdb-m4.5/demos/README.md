<!--
SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
SPDX-License-Identifier: LGPL-2.1-only
-->

# M4.5 standalone demos

This M4.5 expansion adds three independently launched scenes in C11 and Java
17: Drawing Gallery (`960 × 600`, 16:10), Embedded Dashboard (`800 × 480`),
and Quotes (`432 × 768`, 9:16). Both languages use the same Roboto font, PNG,
palette, 30-point product fixture, pressure targets, geometry, and interaction
rules. The C app links only the installed Board, Magic, and Doodle CMake
targets. Java uses the desktop MDB bridge and does not use the TotalCross SDK.

The scenes use logical units. On resize, the scene is uniformly scaled and
centered; pointer coordinates are mapped back to those same units. Dashboard
buttons are 56 units high. The Quotes sheet stays inside its `432 × 768` app
viewport: it slides from the bottom to 15% from the top, dims the list behind
it, and can reverse while moving.

## Scenes and controls

Drawing Gallery keeps its controls and labels outside the navy clipping region.
The centered rounded square changes from radius `0%` to `22%` to `50%`, then
back to `0%`, with eased transitions at seconds 0, 1, 2, 3, and 4. It makes one
full turn every four seconds. The Clip button or `C` toggles the artboard clip;
Pause/Resume or Space freezes/resumes the same animation clock. The enlarged
PNG uses nearest-neighbor sampling.

Embedded Dashboard uses fictional readings. Normal pressure targets are 3.2,
6.4, 9.2, 5.4, and 1.8 bar, changing every two seconds with a 650 ms transition.
Mode switches to the deterministic test sequence 0, 4, 6.4, 8, and 12 bar.
The gauge has 30 dashes, opens at the bottom, and lights one dash per 0.4 bar;
the 6.4 bar state therefore lights 16 dashes. Temperature and load follow
their own slower deterministic sequences. The chart samples the same paused
simulation clock every 500 ms across its rolling 30 second window. Pause,
Mode, and Reset buttons have 56-unit hit areas; Space, M, and R provide the
same actions from the keyboard. Reset sets pressure and chart history to zero;
when paused, zero remains visible until Resume.

Quotes uses four fictional prices in Brazilian reais with English/US numeric
formatting. The list sparklines use the last seven points of the shared
30-point fixture. Selecting a row opens its detail sheet. Up/Down moves row
focus and Enter opens the focused product; Escape, the close button, or a
backdrop click dismisses the sheet and restores focus to its row. Clicks inside
the sheet are consumed there. The 30-day low, high, and percentage change are
calculated from the same fixture. The UI labels these values “Simulated data”.

## Inputs and versions

The Java bridge additions are `MdbFrame.save/restore`, `translate`, `scale`,
`rotate`, `drawLine`, and `measureText`, plus sized `MdbSession.open` and
`MdbRuntime.open` overloads. The private JNI adapter maps these calls to the
existing public Doodle Canvas transforms, line, and Roboto text-layout
metrics. The initial ABI-1 expansion API was shipped as
`mdb-desktop-0.1.0-m4.5.1-dev.jar`; its manifest reports
`Implementation-Version: 0.1.0-m4.5.1-dev`. The original M4 desktop JAR and
static archive remain unchanged.

The verified M4 macOS arm64 SDL2/CPU/Skia archive has SHA-256
`2a6e55328bd453d6445a15e80f1ba37c6e604f9fccf6248e752b31ec55a9002b`; the
original M4 desktop JAR has SHA-256
`27eaab6dd2dd3737f26280fcb67a0e35f43a41797a95be3b41f01f760a2fb9df`. The
ABI-1 expansion JAR SHA-256 is recorded in
`artifacts/mdb-m4.5-expansion/manifest.json`; the ABI-2 refinement JAR hash is
recorded separately in `artifacts/mdb-m4.5-refinement/manifest.json`. The
shared bridge-smoke PNG SHA-256 is
`22aba9434bd6a2c101c69efa34da456599db9764b95e88777855d44b7dbd7afd`;
Roboto Regular SHA-256 is
`79e851404657dac2106b3d22ad256d47824a9a5765458edb72c9102a45816d95`. Its
SIL Open Font License text is included as `assets/Roboto-OFL.txt`. The quote
fixture is `assets/quotes-fixture.txt`; both applications reject rows that do
not contain exactly 30 points for each of the four named products.

Runtime and video evidence in this checkpoint was produced on macOS 27.2.1,
arm64, with AppleClang 21.0.0.21000401 and Zulu Java 17.0.12. Both demos use
the SDL2 Board backend, CPU Magic backend, and Skia Doodle renderer. This
checkpoint does not claim Android, iOS, web, Linux, or Windows execution for
the new scenes.

## M4.5 refinement profile

The current refinement sources extend the demo-only ABI-2 development profile
to add weighted Roboto text and solid polygon fills. Java exposes these as
`MdbSession.measureText(text, family, size, weight)`,
`MdbFrame.drawText(...)`, and `MdbFrame.fillPolygon(...)`. The native Doodle
provider reports the two optional capabilities; old provider prefixes remain
valid. The first Canvas error is returned after frame cleanup. The original M4
static archives and JAR remain unchanged and do not provide these refinement
operations.

Both demos use the same Roboto Regular and Bold files. Roboto Bold's SHA-256 is
`7d0b991ee3e0be7af01ad7ea8cd2beea6c00a25e679a0226b6737f079aafff86`; its OFL
license accompanies the Java resource and demo assets. The 16 × 16 Gallery
pixel tile is generated by `assets/generate-pixel-landscape.swift` and has
SHA-256 `63e14ca370309f2794fddef287941f1cdeac79a8f25e77dcb4460abc713bc1d9`.

The reproducible screenshot states are selected at the demo boundary with
`MDB_CAPTURE_STATE`. Supported values are `quotes-list`,
`quotes-coffee-mid`, `quotes-coffee-open`, `quotes-cocoa-open`, `dashboard-0`,
`dashboard-33`, `dashboard-paused`, `dashboard-reset-paused`, `gallery-0`,
`gallery-1`, `gallery-2`, `gallery-4`, and `gallery-clip-off`. By default each
state freezes the demo clock after applying the chosen UI state. Set
`MDB_CAPTURE_LIVE=1` to keep its clock moving. The variables do not replace the
normal interactive launch path.

The paired videos use `MDB_CAPTURE_SEQUENCE=dashboard` with
`MDB_CAPTURE_STATE=dashboard-0` to pause, resume, pause again, and reset through
the same Dashboard action handler. `MDB_CAPTURE_SEQUENCE=quotes` with
`MDB_CAPTURE_STATE=quotes-coffee-open` dismisses Coffee through the backdrop
target, then opens Cocoa through its row target. Both sequences use live
rendering and deterministic elapsed times; they are capture-only demo hooks.
Gallery motion needs only `MDB_CAPTURE_STATE=gallery-0` and
`MDB_CAPTURE_LIVE=1`.

Current paired refinement PNGs and three paired live H.264 videos, with
per-file hashes and capture provenance, are under
`artifacts/mdb-m4.5-refinement/`. They were captured from real C and Java
windows at 2× backing scale. The refinement run was qualified on macOS arm64
with SDL2 / CPU / Skia and Java 17; Android, iOS, Linux, Windows, and Web remain
unverified. The historical ABI-1 expansion videos below are retained unchanged.

Build the current Java/JNI profile with `scripts/build-mdb-jvm-macos-arm64.sh`
and `scripts/test-mdb-jvm.sh`. For a C consumer, install the development core
and configure against that prefix, not the immutable M4 package:

    M2_ROOT=/Users/flsobral/repos/didactic-doodle-mdb-luna-m2
    SDL2_ROOT="$M2_ROOT/.cache/mdb-luna-m2/sdl2/macos/arm64"
    SKIA_ROOT="$M2_ROOT/.cache/mdb-luna-m2/skia-158dc9d7-r8-macos-arm64"
    cmake --install build/mdb-jni-macos-arm64 \
      --prefix build/mdb-m4.5-refinement/install
    cmake -S examples/mdb-m4.5/demos/c \
      -B build/mdb-m4.5-refinement/demos-c \
      -DCMAKE_PREFIX_PATH="$PWD/build/mdb-m4.5-refinement/install;$SDL2_ROOT" \
      -DSDL2_DIR="$SDL2_ROOT/lib/cmake/SDL2" \
      -DDoodle_SKIA_ROOT="$SKIA_ROOT"
    cmake --build build/mdb-m4.5-refinement/demos-c --parallel
    ./build/mdb-m4.5-refinement/demos-c/mdb_demo_c --verify-fixture

The C fixture verifier checks the four 30-point quote series, pressure/dash
thresholds, Quotes midpoint and backdrop opacity, outside/Escape/X dismissal,
focus return, click-through blocking, mid-animation reversal, and resize hit
geometry. It also checks Dashboard red-band entry/fall, Mode continuity,
paused history and responsive controls, plus Gallery pause/resume phase,
clip-off control geometry, and the square/circle morph endpoints.

## Reproduce the ABI-1 expansion C build from the M4 handoff

Run from the repository root. These commands extract the immutable M4 package
to the ignored `build/` tree and compile this example as C11. The C++ linker
driver is selected only because the installed Skia package contains C++ static
libraries.

    M4_ROOT=/Users/flsobral/repos/didactic-doodle-mdb-luna-m4
    M2_ROOT=/Users/flsobral/repos/didactic-doodle-mdb-luna-m2
    ARCHIVE="$M4_ROOT/build/mdb-m4/archives/mdb-static-0.1.0-macos-arm64-sdl2-cpu-skia.tar.gz"
    INSTALL="$PWD/build/mdb-m4.5/extracted/macos-arm64-sdl2-cpu-skia/install"
    SDL2_ROOT="$M2_ROOT/.cache/mdb-luna-m2/sdl2/macos/arm64"
    SKIA_ROOT="$M2_ROOT/.cache/mdb-luna-m2/skia-158dc9d7-r8-macos-arm64"

    mkdir -p build/mdb-m4.5/extracted/macos-arm64-sdl2-cpu-skia
    tar -xzf "$ARCHIVE" -C build/mdb-m4.5/extracted/macos-arm64-sdl2-cpu-skia
    cmake -S examples/mdb-m4.5/demos/c -B build/mdb-m4.5/demos-c \
      -DCMAKE_PREFIX_PATH="$INSTALL;$SDL2_ROOT" \
      -DSDL2_DIR="$SDL2_ROOT/lib/cmake/SDL2" \
      -DDoodle_SKIA_ROOT="$SKIA_ROOT"
    cmake --build build/mdb-m4.5/demos-c --parallel
    ./build/mdb-m4.5/demos-c/mdb_demo_c --verify-fixture

Run one scene per process from the repository root:

    ./build/mdb-m4.5/demos-c/mdb_demo_c gallery examples/mdb-m4.5/demos/assets
    ./build/mdb-m4.5/demos-c/mdb_demo_c dashboard examples/mdb-m4.5/demos/assets
    ./build/mdb-m4.5/demos-c/mdb_demo_c quotes examples/mdb-m4.5/demos/assets

## Reproduce the ABI-1 Java expansion build

The Java build uses Java 17 and builds a separate arm64 development JAR from
the working sources. It does not overwrite `build/mdb-m4/desktop-jvm/` or any
file in the M4 artifact directory.

    mkdir -p build/mdb-m4.5-dev/classes build/mdb-m4.5-dev/generated \
      build/mdb-m4.5-dev/demo-classes build/mdb-m4.5-dev/test-classes
    javac --release 17 -h build/mdb-m4.5-dev/generated \
      -d build/mdb-m4.5-dev/classes \
      $(rg --files bindings/java/api bindings/java/jvm -g '*.java')
    cmake -S . -B build/mdb-jni-m4.5-dev \
      -DSDL2_DIR=/Users/flsobral/repos/didactic-doodle-mdb-luna-m2/.cache/mdb-luna-m2/sdl2/macos/arm64/lib/cmake/SDL2 \
      -DPNG_LIBRARY=/opt/homebrew/lib/libpng.a \
      -DBOARD_BACKEND=SDL2 -DMAGIC_BACKEND=CPU -DDOODLE_RENDERER=SKIA \
      -DDOODLE_SKIA_ROOT=/Users/flsobral/repos/didactic-doodle-mdb-luna-m2/.cache/mdb-luna-m2/skia-158dc9d7-r8-macos-arm64 \
      -DMDB_BUILD_JNI=ON \
      -DMDB_JNI_GENERATED_DIR="$PWD/build/mdb-m4.5-dev/generated" \
      -DMDB_BUILD_TESTS=ON -DMDB_BUILD_EXAMPLES=OFF
    cmake --build build/mdb-jni-m4.5-dev --target mdb_jni --parallel
    python3 scripts/check-mdb-jni-dependencies.py \
      build/mdb-jni-m4.5-dev/libmdb_jni.dylib
    python3 scripts/package-mdb-jvm-jar.py \
      --classes build/mdb-m4.5-dev/classes \
      --resources bindings/java/resources \
      --output build/mdb-m4.5-dev/mdb-desktop-0.1.0-m4.5.2-dev.jar \
      --implementation-version 0.1.0-m4.5.2-dev --bridge-abi 2 \
      --native macos-arm64=build/mdb-jni-m4.5-dev/libmdb_jni.dylib
    javac --release 17 \
      -cp build/mdb-m4.5-dev/mdb-desktop-0.1.0-m4.5.2-dev.jar \
      -d build/mdb-m4.5-dev/demo-classes \
      examples/mdb-m4.5/demos/java/com/totalcross/mdb/demo/MdbDemos.java
    java -ea \
      -cp build/mdb-m4.5-dev/demo-classes:build/mdb-m4.5-dev/mdb-desktop-0.1.0-m4.5.2-dev.jar \
      com.totalcross.mdb.demo.MdbDemos --verify-fixture

The Java fixture verifier runs the same state and hit-geometry assertions as
the C verifier against the Java demo model.

Run a scene with the Cocoa first-thread flag:

    java -XstartOnFirstThread -ea \
      -cp "build/mdb-m4.5-dev/demo-classes:build/mdb-m4.5-dev/mdb-desktop-0.1.0-m4.5.2-dev.jar" \
      com.totalcross.mdb.demo.MdbDemos gallery examples/mdb-m4.5/demos/assets
    java -XstartOnFirstThread -ea \
      -cp "build/mdb-m4.5-dev/demo-classes:build/mdb-m4.5-dev/mdb-desktop-0.1.0-m4.5.2-dev.jar" \
      com.totalcross.mdb.demo.MdbDemos dashboard examples/mdb-m4.5/demos/assets
    java -XstartOnFirstThread -ea \
      -cp "build/mdb-m4.5-dev/demo-classes:build/mdb-m4.5-dev/mdb-desktop-0.1.0-m4.5.2-dev.jar" \
      com.totalcross.mdb.demo.MdbDemos quotes examples/mdb-m4.5/demos/assets

The bridge smoke uses a real window to verify the 432 × 768 open overload,
state save/restore, all transforms, line drawing, Roboto measurement, invalid
scale rejection, and frame discard:

    javac --release 17 \
      -cp build/mdb-m4.5-dev/mdb-desktop-0.1.0-m4.5.2-dev.jar \
      -d build/mdb-m4.5-dev/test-classes \
      examples/mdb-m4.5/java/com/totalcross/mdb/showcase/BridgeSurfaceSmoke.java
    java -XstartOnFirstThread -ea \
      -cp "build/mdb-m4.5-dev/test-classes:build/mdb-m4.5-dev/mdb-desktop-0.1.0-m4.5.2-dev.jar" \
      com.totalcross.mdb.showcase.BridgeSurfaceSmoke

## Refinement checkpoint

The refinement sources use private bridge ABI 2 and the development version
`0.1.0-m4.5.2-dev`. The original M4 artifacts remain the inputs to the planned
JVM/TCVM proof. The expansion's captures below show its historical ABI-1 run.
The current capture set and local validation results are recorded in
`artifacts/mdb-m4.5-refinement/manifest.json` and
[the validation handoff](../../../plans/MDB-M45-Luna-Validation.md).

## Runtime evidence

The committed app-only PNG captures are under
`artifacts/mdb-m4.5-expansion/screenshots/`: Gallery, Quotes list, Coffee
sheet, and Dashboard at 6.4 bar for both C and Java. Gallery and Quotes are
captured at the same 2× Retina backing scale (1920 × 1200 and 864 × 1536
pixels, respectively); Dashboard uses 1600 × 960 pixels.

The three silent videos are under `artifacts/mdb-m4.5-expansion/videos/`.
Each compares C and Java side by side in a 1920 × 1080 H.264 / yuv420p
30-fps frame. Gallery shows a complete 4.2-second live morph-and-rotation
capture twice in an 8.4-second clip, satisfying both the full-cycle and clip
length requirements. Dashboard shows the same normal pressure sequence rising
through red, falling, pausing, resuming, pausing again, and resetting to 0.0
bar. Quotes
opens Coffee, closes the sheet with a real backdrop click, then opens Cocoa so
the declining chart can be compared with Coffee's rising chart. The manifest
records hashes, capture dimensions, runtime versions, and interaction timing.

    artifacts/mdb-m4.5-expansion/screenshots/c-gallery.png
    artifacts/mdb-m4.5-expansion/screenshots/java-gallery.png
    artifacts/mdb-m4.5-expansion/screenshots/c-quotes-list.png
    artifacts/mdb-m4.5-expansion/screenshots/java-quotes-list.png
    artifacts/mdb-m4.5-expansion/screenshots/c-coffee-sheet.png
    artifacts/mdb-m4.5-expansion/screenshots/java-coffee-sheet.png
    artifacts/mdb-m4.5-expansion/screenshots/c-dashboard-6.4.png
    artifacts/mdb-m4.5-expansion/screenshots/java-dashboard-6.4.png

    artifacts/mdb-m4.5-expansion/videos/gallery-c-java.mp4
    artifacts/mdb-m4.5-expansion/videos/dashboard-c-java.mp4
    artifacts/mdb-m4.5-expansion/videos/quotes-c-java.mp4

The refinement capture set contains twelve states for each language:
Quotes list / midpoint / Coffee / Cocoa; Dashboard 6.4 / paused / reset; and
Gallery phases 0 / 1 / 2 / 4 plus clipping disabled. Each PNG is an app-only
capture with a matching logical viewport and 2× backing size. The manifest
records the SHA-256, UI state, viewport, and capture provenance. The three
requested refinement videos remain pending; they are not represented by the
older expansion clips.
