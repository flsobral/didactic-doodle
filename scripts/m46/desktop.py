# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Run from root after scripts/m45/build.sh. The old app uses the same ABI-2 bridge."""
from pathlib import Path
import json
import os
import re
import subprocess
import sys

build = Path("build/m45-macos-arm64-sdl2-cpu-skia")
out = Path("artifacts/mdb-m4.6-mobile-showcase/desktop")
out.mkdir(parents=True, exist_ok=True)
old = Path("build/m46/old")
old.mkdir(parents=True, exist_ok=True)
main = "com.totalcross.mdb.demo.MdbDemos"
source = "examples/mdb-m4.5/demos/java/" + main.replace(".", "/") + ".java"
(old / "MdbDemos.java").write_bytes(subprocess.check_output(["git", "show", "5f8d6a4:" + source]))
subprocess.run(["javac", "--release", "17", "-cp", build / "demo.jar", "-d", old,
                old / "MdbDemos.java"], check=True)
probe = "--probe" in sys.argv
jar = Path("build/m46/probe.jar") if probe else build / "demo.jar"
cases = [(state, version) for state in ("dashboard-33", "gallery-0") for version in ("old", "current")]
for run in range(1 if probe else 5):
    for state, version in cases[run % 4:] + cases[:run % 4]:
        print(run, state, version, flush=True)
        env = {k: v for k, v in os.environ.items() if not k.startswith("MDB_")}
        env.update(MDB_TIMING="1", MDB_FRAME_LIMIT="360", MDB_CAPTURE_LIVE="1", MDB_CAPTURE_STATE=state)
        root = old if version == "old" else build / "classes"
        p = subprocess.run(["java", "-XstartOnFirstThread", "-ea", "-cp", f"{root}:{jar}",
                            main, state.split("-")[0]], env=env, text=True, capture_output=True, timeout=150)
        rows = re.findall(r"timing (\d+) (\d+) (\d+) (\d+)", p.stderr)
        if p.returncode or len(rows) != 360:
            raise RuntimeError(p.stderr[-1000:])
        if probe:
            calls = re.findall(r"polygon (\d+) (\d+) (\d+) (\d+) (\d+)", p.stderr)
            if not calls:
                raise RuntimeError("Missing JNI samples")
            rows = calls
        suffix = "polygon" if probe else str(run)
        (out / f"{version}-{state}-{suffix}.json").write_text(
            json.dumps([list(map(int, row)) for row in rows], separators=(",", ":")) + "\n")
