#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
# Run the uninstrumented installed-package and packaged-JVM clients.
set -euo pipefail
cd "$(dirname "$0")/../.."
b=build/m45-macos-arm64-sdl2-cpu-skia-standard
ctest --test-dir "$b/native" --output-on-failure
cp="$b/classes:$b/demo.jar"
javac --release 17 -cp "$b/demo.jar" -d "$b/classes" \
  examples/mdb-m4.5/java/com/totalcross/mdb/showcase/BridgeSurfaceSmoke.java
java -XstartOnFirstThread -ea -cp "$cp" com.totalcross.mdb.showcase.BridgeSurfaceSmoke
for scene in quotes dashboard gallery; do
  MDB_FRAME_LIMIT=3 "$b/c/mdb_demo_c" "$scene"
  MDB_FRAME_LIMIT=3 java -XstartOnFirstThread -ea -cp "$cp" com.totalcross.mdb.demo.MdbDemos "$scene"
done
