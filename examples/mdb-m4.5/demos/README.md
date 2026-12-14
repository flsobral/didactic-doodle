<!--
SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
SPDX-License-Identifier: LGPL-2.1-only
-->

# M4.5 standalone demos

Run the same interactive scenes in C11 and Java 17. Both clients use the public MDB interfaces, logical coordinates, uniform scaling and inverse pointer transforms. The C consumer links installed Board, Magic and Doodle targets. Java uses the desktop JAR with its matching native bridge. The demos have no TotalCross SDK dependency.

[Watch the three demos](../../../README.md#examples) · [Screenshots and synchronized recordings](../../../artifacts/mdb-m4.5-visual-fidelity/README.md) · [Frame costs](../../../artifacts/mdb-m4.5-visual-fidelity/performance.md) · [Supervision and review log](../../../plans/MDB-M45-Visual-Fidelity.md)

## Run on macOS arm64

The validated profile uses Board SDL2 2.32.8, Magic CPU and Doodle Skia 158dc9d7 r8. Use JDK 17, Xcode command line tools, CMake, ripgrep, Python 3 and Homebrew's static libpng. Run the commands from the repository root. Set the two dependency paths to your installed packages. The example below assumes a local `.cache` with SDL2 under `sdl2/macos/arm64` and Skia in its own prefix.

    export MDB_SDL2_ROOT="$PWD/.cache/sdl2"
    export MDB_SDL2_SKIA_ROOT="$PWD/.cache/skia-158dc9d7-r8-macos-arm64"
    export JAVA_HOME=$(/usr/libexec/java_home -v 17)
    export PATH="$JAVA_HOME/bin:$PATH"
    bash scripts/build-mdb-jvm-macos-arm64.sh
    bash scripts/test-mdb-jvm.sh
    bash scripts/m45/build.sh standard
    bash scripts/m45/validate.sh

The standard build installs Release libraries, configures the separate C consumer, verifies display resource hashes and packages demo.jar with the ABI-2 JNI library and the display fonts. Both fixture commands run automatically. The validation script runs CTest, BridgeSurfaceSmoke and three real frames of each executable and scene. Keep the generated classes, JAR and native library together. The original M4 packages use an older bridge and remain separate.

Launch a window with either command below. Set scene to quotes, dashboard or gallery. Escape closes the window after dismissing any Quotes menu or sheet.

    b=build/m45-macos-arm64-sdl2-cpu-skia-standard
    scene=quotes
    "$b/c/mdb_demo_c" "$scene"
    java -XstartOnFirstThread -ea -cp "$b/classes:$b/demo.jar" com.totalcross.mdb.demo.MdbDemos "$scene"

The optional second argument is the assets directory. The C host registers the supplied fonts for this process. Java uses the SHA-256-verified fonts from demo.jar. Both read the shared price fixture for Quotes and the pixel landscape for Gallery. The fixture is a demonstration data set with four named rows, each containing 30 positive finite values below one million. Keep prices and percentages within the illustrated layout.

## Explore

* **Quotes, 432 × 768.** Choose a card or use the menu. Up and Down move keyboard focus. Enter or Space opens the selection. Click the backdrop, use the close button or press Escape to dismiss. The 280 ms opening and 220 ms closing can reverse in flight. The panel settles at 15% from the top. The list compares sample 30 with sample 24. The sheet compares sample 30 with sample 1 and reports the full series extrema. All four prices are fictional Brazilian reais in US numeric formatting.
* **Embedded Dashboard, 800 × 480.** Pause or resume with Space, switch mode with M and reset with R. Each 68-unit button also accepts pointer input. Normal targets 3.2, 6.4, 9.2, 5.4 and 1.8 bar. Test targets 0, 4, 6.4, 8 and 12. Each two-second step transitions in 650 ms. One mark lights per complete 0.4 bar of the displayed pressure. History stores 61 samples at 500 ms spacing, including both ends. Interpolation stays within each pair of readings. Startup and Reset show an empty history. Reset preserves pause and mode.
* **Drawing Gallery, 960 × 600.** Select a tab to highlight a demonstration. Space freezes or resumes the animation. C toggles clipping. The yellow figure turns once per four seconds behind translucent and hollow shapes. Its corner radius follows 50%, 22%, 0%, 22%, 50% of the side at whole seconds with smooth interpolation. Both pixel landscapes use nearest-neighbor sampling.

The desktop C host lives in c/main.c. The [native mobile clients](../../mdb-m4.6/README.md) share c/application.c, c/demo.h and the three C scenes with desktop. The Java host remains in java/com/totalcross/mdb/demo/MdbDemos.java. Scene files in those directories own drawing and the corresponding fixture checks. Keep presentation in Magic and drawing in Doodle.

## Reproduce the review

Use a Mac with a 2× backing display large enough for a 1000 × 768 logical window. The test profile contains an SDL event injector and a Magic CPU frame observer in a separate build directory. It acquires the same installed interfaces as the normal build. Allow about 4 GiB of free scratch space for a raw video stream. Use FFmpeg with drawtext, libx264 and FFV1, ffprobe and Python 3.10 or newer. Run measurements separately from recording and encoding.

    python3 -m venv build/review-env
    source build/review-env/bin/activate
    python -m pip install Pillow numpy
    bash scripts/m45/build.sh
    python scripts/m45/verify.py
    a=artifacts/mdb-m4.5-visual-fidelity
    python scripts/m45/capture.py "$a/screenshots"
    python scripts/m45/interaction.py
    python scripts/m45/compare.py
    python scripts/m45/measure.py after
    python scripts/m45/performance.py
    python scripts/m45/video.py
    python scripts/m45/audit_video.py
    bash scripts/m45/previews.sh
    python scripts/m45/report.py
    python scripts/m45/manifest.py

These commands replace this review's generated files. Use a separate checkout for experiments. To test a source-only change, run bash scripts/m45/build.sh demos followed by python scripts/m45/capture.py build/trial gallery-2 gallery-clip-off. For the original 13 states per language, use the instrumentation checkpoint 5f8d6a4 and its default state list. Reproduce the original measurement there with python scripts/m45/measure.py before.

MDB_FRAME_LIMIT selects a finite number of callbacks at 30 simulation ticks per second. MDB_CAPTURE_STATE selects a named state from capture.py. MDB_CAPTURE_LIVE=1 advances from that state. The videos dispatch timed application actions through the same handlers as UI activation. The separate interaction runs inject SDL events into a real window, verify delivery ticks and capture after resize or input. Leave these variables unset for normal use. The paired recordings align by tick. Clean recordings use the C frames at full backing size.

## Typography and provenance

The [Montserrat project](https://github.com/JulietaUla/Montserrat) supplies Bold, ExtraBold and ExtraBold Italic under the SIL Open Font License. The three MDB family names allow the existing selector to resolve distinct physical faces. Only naming metadata changed. The derivatives and original license are in assets. scripts/m45/fonts.py verifies upstream hashes before regenerating from build/fonts/{Bold,ExtraBold,ExtraBoldItalic}.ttf with fontTools. Check display.sha256 after generation. The standard JVM distribution retains its Roboto resources.

Regenerate the 8 by 8 landscape with swift examples/mdb-m4.5/demos/assets/generate-pixel-landscape.swift. The grid is drawn by each scene.

The [historical refinement evidence](../../../artifacts/mdb-m4.5-refinement/) and earlier M4 handoff remain available. Read the prior workflow with git show 4a06cd3:examples/mdb-m4.5/demos/README.md and use it with that source revision.
