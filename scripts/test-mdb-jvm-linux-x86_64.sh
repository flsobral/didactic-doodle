#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
build="$root/build/mdb-jvm"
jar="$build/mdb-desktop.jar"
java=${JAVA_HOME:+"$JAVA_HOME/bin/java"}
java=${java:-java}

[[ -x "$java" || "$java" == java ]] || { echo "Java executable not found: $java" >&2; exit 1; }
[[ -f "$jar" ]] || { echo "Build the desktop JAR first" >&2; exit 1; }
[[ -d "$build/test-classes" ]] || { echo "Compile the bridge smoke tests first" >&2; exit 1; }

arch=$("$java" -XshowSettings:properties -version 2>&1 |
  sed -n 's/^[[:space:]]*os.arch = //p' | head -n 1)
case "$arch" in
  amd64|x86_64) ;;
  *) echo "Linux x86_64 smoke requires an x86_64 Java process; got $arch" >&2; exit 1 ;;
esac

export SDL_VIDEODRIVER=dummy
"$java" -ea -cp "$build/test-classes:$jar" \
  com.totalcross.mdb.BridgeSmoke "$jar"
"$java" -ea -jar "$jar" 3
