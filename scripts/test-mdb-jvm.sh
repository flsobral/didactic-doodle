#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
build="$root/build/mdb-jvm"
jar="$build/mdb-desktop.jar"
[[ -f "$jar" ]] || { echo "Build the macOS JAR first with scripts/build-mdb-jvm-macos-arm64.sh" >&2; exit 1; }

ctest --test-dir "$root/build/mdb-jni-macos-arm64" --output-on-failure
java -XstartOnFirstThread -ea -cp "$build/test-classes:$jar" \
  com.totalcross.mdb.BridgeSmoke "$jar" \
  "$root/examples/mdb-m4.5/demos/assets/alpha-gradient.png"
java -XstartOnFirstThread -ea -jar "$jar" 3
