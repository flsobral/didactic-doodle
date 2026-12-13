# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Capture the installed C consumer and packaged JVM demo at matched ticks."""
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
from PIL import Image

BUILD = Path("build/m45-macos-arm64-sdl2-cpu-skia")
OUT = Path("artifacts/mdb-m4.5-visual-fidelity")
BASE = """quotes-list quotes-coffee-mid quotes-coffee-open quotes-cocoa-open
dashboard-0 dashboard-33 dashboard-paused dashboard-reset-paused
gallery-0 gallery-1 gallery-2 gallery-4 gallery-clip-off""".split()
STATES = BASE + """quotes-corn-open quotes-soybeans-open dashboard-red
gallery-0.5 gallery-1.5 gallery-2.5 gallery-3 gallery-3.5""".split()
SIZES = {"quotes": (864, 1536), "dashboard": (1600, 960), "gallery": (1920, 1200)}


def command(lang, scene):
    if lang == "c":
        return [str(BUILD / "c/mdb_demo_c"), scene]
    return ["java", "-XstartOnFirstThread", "-ea", "-cp",
            f"{BUILD}/classes:{BUILD}/demo.jar", "com.totalcross.mdb.demo.MdbDemos", scene]


def run(lang, state, count=1, **opts):
    env = {k: v for k, v in os.environ.items() if not k.startswith("MDB_")}
    env.update(MDB_CAPTURE_STATE=state, MDB_FRAME_LIMIT=str(count), **opts)
    proc = subprocess.run(command(lang, state.split("-")[0]), env=env,
                          capture_output=True, text=True, timeout=120)
    if proc.returncode:
        raise RuntimeError(proc.stderr or proc.stdout or str(proc.returncode))
    return proc.stderr


def grab(lang, state, dest):
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp) / "frame"
        log = run(lang, state, MDB_PIXELS=str(path))
        w, h, fmt = re.search(r"pixels (\d+) (\d+) (\w+)", log).groups()
        size = int(w), int(h)
        assert size == SIZES[state.split("-")[0]], size
        assert path.stat().st_size == int(w)*int(h)*4
        im = Image.frombytes("RGBA", size, path.read_bytes(), "raw", fmt.upper())
        im.convert("RGB").save(dest / f"{lang}-{state}.png")


if __name__ == "__main__":
    dest = Path(sys.argv[1])
    dest.mkdir(parents=True, exist_ok=True)
    for state in sys.argv[2:] or STATES:
        print(state, flush=True)
        for lang in ("c", "java"):
            grab(lang, state, dest)
