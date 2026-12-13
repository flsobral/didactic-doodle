<!--
SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
SPDX-License-Identifier: LGPL-2.1-only
-->

# M4.5 desktop showcases

Start with [Quotes, Embedded Dashboard and Drawing Gallery](../../README.md#examples).
The [standalone demo guide](demos/README.md) builds both clients from this
checkout. C11 uses the installed libraries and Java 17 uses the matching
ABI-2 demo JAR. The [visual review](../../artifacts/mdb-m4.5-visual-fidelity/README.md)
covers macOS arm64 with SDL2, CPU rendering and Skia.

## Original two-view showcase

The following examples preserve the M4 archive, JAR and API-gap comparison.

This folder contains two standalone apps with the same 320 × 240 logical
layout, palette, PNG, keyboard and pointer controls, and 600 ms interaction
transition:

- c/ uses the installed Board, Magic, and Doodle public C APIs.
- java/ uses the public M3 Java/JVM API from the exact M4 desktop JAR.

Both apps have **Drawing** and **Interaction** views. Click either tab or press
1 / 2 to switch views. In Interaction, click the card or hold and release
Enter / Space to activate it. Esc or the window close control exits.
Resize either window to compare the fitted, centered layout.

Surface metrics keep pointer hit testing in logical window coordinates and
scale Canvas coordinates to the drawable size for Retina displays.

The Drawing view clips a translated and scaled composition containing rounded
shapes, Roboto text, and assets/alpha-gradient.png. C applies Canvas
translation and scale. Java's M3 frame API does not expose Canvas transforms,
so the sample maps each shape, image, radius, and text coordinate through its
own affine helper. Both use the same nearest-neighbor image sampling and
coordinates.

The C source is compiled as C11. CMake uses the C++ linker driver because the
installed Skia renderer and Skia archive are C++ static libraries. The SDL2
desktop backend supplies its own 60 Hz frame cadence; the samples do not
request another frame from inside each frame callback.

The Interaction button is sample-owned. Its normal, hover, and pressed colors,
pointer/keyboard activation, activation count, and short animation live in the
two showcase programs. The soft-shadow approximation draws six offset,
translucent rounded rectangles; it does not use a renderer filter or add a
widget API.

## Build and run

Run these commands from the M4.5 worktree root. They consume the M4 package and
JAR in the separate M4 worktree and the dependency roots from the M2 cache.
They never rebuild those artifacts.

~~~~sh
M4_ROOT=/Users/flsobral/repos/didactic-doodle-mdb-luna-m4
M2_ROOT=/Users/flsobral/repos/didactic-doodle-mdb-luna-m2
ARCHIVE="$M4_ROOT/build/mdb-m4/archives/mdb-static-0.1.0-macos-arm64-sdl2-cpu-skia.tar.gz"
INSTALL="$PWD/build/mdb-m4.5/extracted/macos-arm64-sdl2-cpu-skia/install"
SDL2_ROOT="$M2_ROOT/.cache/mdb-luna-m2/sdl2/macos/arm64"
SKIA_ROOT="$M2_ROOT/.cache/mdb-luna-m2/skia-158dc9d7-r8-macos-arm64"
JAR="$M4_ROOT/build/mdb-m4/desktop-jvm/mdb-desktop.jar"

mkdir -p build/mdb-m4.5/extracted/macos-arm64-sdl2-cpu-skia
tar -xzf "$ARCHIVE" -C build/mdb-m4.5/extracted/macos-arm64-sdl2-cpu-skia

cmake -S examples/mdb-m4.5/c -B build/mdb-m4.5/c-consumer-ui \
  -DCMAKE_PREFIX_PATH="$INSTALL;$SDL2_ROOT" \
  -DSDL2_DIR="$SDL2_ROOT/lib/cmake/SDL2" \
  -DDoodle_SKIA_ROOT="$SKIA_ROOT"
cmake --build build/mdb-m4.5/c-consumer-ui --parallel
./build/mdb-m4.5/c-consumer-ui/mdb_showcase_c examples/mdb-m4.5/assets/alpha-gradient.png
~~~~

In another terminal, compile the Java sample against the packaged public API
and launch it with the macOS first-thread flag required by SDL/Cocoa:

~~~~sh
JAR=/Users/flsobral/repos/didactic-doodle-mdb-luna-m4/build/mdb-m4/desktop-jvm/mdb-desktop.jar
mkdir -p build/mdb-m4.5/java/classes-ui
javac --release 17 -cp "$JAR" -d build/mdb-m4.5/java/classes-ui \
  examples/mdb-m4.5/java/com/totalcross/mdb/showcase/MdbShowcase.java
java -XstartOnFirstThread -ea \
  -cp "build/mdb-m4.5/java/classes-ui:$JAR" \
  com.totalcross.mdb.showcase.MdbShowcase \
  examples/mdb-m4.5/assets/alpha-gradient.png
~~~~

## M3 Java API gaps recorded by the sample

The Java frame API has no transform/save/restore operations, simple rectangle
primitive, text measurement, named key constants, or timestamp on the frame
callback. The sample supplies affine coordinate math, uses rounded rectangles
for the visual primitives, and times the transition with System.nanoTime().
The Java bridge forwards SDL2 key codes without named Java constants; this
sample handles the ASCII-compatible 1, 2, Enter, Space, and Escape values.
MdbFrame.clipRect has no matching restore operation, so each view draws its
header and footer first and applies its one content clip last. The existing
bounded runFrames callback hosts the window; no binding changes are made by
this sample.

## Runtime captures

Both applications were opened on macOS arm64 using the exact M4 handoff above.
Window > Zoom exercised the resized layout before the window captures were
saved. C and Java use the same artwork and scene geometry; the Java interaction
capture retains the hover color after a mouse activation and Space activation.

- C, Drawing: [c-drawing.png](../../artifacts/mdb-m4.5/screenshots/c-drawing.png)
- C, Interaction: [c-interaction.png](../../artifacts/mdb-m4.5/screenshots/c-interaction.png)
- Java, Drawing: [java-drawing.png](../../artifacts/mdb-m4.5/screenshots/java-drawing.png)
- Java, Interaction: [java-interaction.png](../../artifacts/mdb-m4.5/screenshots/java-interaction.png)

On macOS, pressing 1 and 2 switched views in both apps. Pointer and keyboard
activation updated the interaction count and completed its progress transition.
The C window exited on Escape, and the Java window closed through macOS Window
> Close. Both processes were absent after close.
