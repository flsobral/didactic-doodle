<!--
SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
SPDX-License-Identifier: LGPL-2.1-only
-->

# Java and JVM bridge

`com.totalcross.mdb` is the portable Java façade. It owns session, frame,
image, event, and surface-metrics values without exposing native handles.
`Internal.Native` is package-private and is the declaration source for the
private JNI adapter. `com.totalcross.mdb.jvm.MdbRuntime` is JVM-only: it selects
the native resource for the current OS and process architecture, verifies and
extracts the bundled libraries, and registers the bundled Roboto font before
opening a session.

The desktop JAR targets Java 17. The portable projection is built from the same
class files and excludes the JVM bootstrap, native libraries, and packaged
resources. The bridge package stays private; it adds no installed C API.

## Build and smoke checks

Build the macOS arm64 JNI library, Java classes, portable projection, and
single-platform JAR with:

```sh
scripts/build-mdb-jvm-macos-arm64.sh
scripts/test-mdb-jvm.sh
```

The Linux x86_64 JAR smoke is:

```sh
JAVA_HOME=/path/to/java-17 scripts/test-mdb-jvm-linux-x86_64.sh
```

It uses SDL's dummy video driver so it can also run in a headless Linux
container. A combined desktop JAR is made with
`scripts/package-mdb-jvm-jar.py`; pass one `--native VARIANT=FILE` for every
available platform binary and `--dependency VARIANT=FILE` for each bundled
runtime dependency. The generated manifest records SHA-256 values for the
native resources and dependencies. The loader checks those hashes and uses
absolute paths when loading.

## Current profile evidence

- macOS arm64: Java 17.0.12 smoke and CTest pass; launch Cocoa with
  `-XstartOnFirstThread`.
- Linux x86_64: Java 17.0.12 smoke passes in the pinned TotalCross Linux image
  under x86 emulation. This exercises JNI and the headless SDL driver.
- Windows x86: the I386 JNI DLL is built and included in the combined JAR.
  Loading and running it still requires a 32-bit Java 17 process on Windows.

## M4.5 development surface

The standalone M4.5 demos add Java `MdbFrame` save/restore, translate, scale,
rotate, stroked line, and Roboto text measurement calls, plus window dimensions
and title on the `MdbRuntime.open` / `MdbSession.open` overloads. These are
additive Java calls over existing public Doodle Canvas and text-layout
operations; no foreign graphics types enter public headers. The M4.5 artifact
is packaged separately with
`scripts/package-mdb-jvm-jar.py --implementation-version 0.1.0-m4.5.1-dev`.
The default M3/M4 packaging command omits that option and retains the existing
manifest version behavior. See `examples/mdb-m4.5/demos/README.md` for the
standalone app build and the focused real-window bridge smoke.

## Refinement ABI

The refinement build uses private bridge ABI 2. Build its desktop JAR and
portable projection from the same Java output and package only JNI libraries
built from the same revision. A portable or JVM open checks the native ABI
before allocating a session. ABI 1 belongs to the archived M4/M4.5 artifacts.

The owner thread presents and closes frames. A call rejected on another thread
leaves the frame open. After the owner starts finishing an active frame, the
frame is consumed even when the backend returns an error. Session close also
releases any outstanding frame and images.
