# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Time launch and bound first visible artwork independently of submission."""
from pathlib import Path
import json
import subprocess
import time
from PIL import Image
import numpy as np
from smoke import ART, PKG, Runner, arguments


def reduced(frame):
    return np.array(frame.convert("RGB").resize((120, 60)), dtype=float)[7:-7, 13:-13]


def measure(r, reference, trial):
    r.stop()
    r.clear("runtime.txt")
    time.sleep(1)
    args = (["adb", "-s", r.device, "shell", "am", "start", "-W", "-n",
             PKG + "/.ShowcaseActivity", "--es", "scene", "gallery", "--es", "state", "gallery-0",
             "--es", "orientation", "landscape"]
            if r.android else ["xcrun", "simctl", "launch", r.device, PKG, "-scene", "gallery",
                               "-state", "gallery-0", "-orientation", "landscape"])
    samples = []
    start = time.monotonic()
    with subprocess.Popen(args, stdout=subprocess.PIPE) as launch:
        while time.monotonic() - start < 45:
            before = time.monotonic() - start
            frame = r.screenshot("probe")
            elapsed = time.monotonic() - start
            difference = np.abs(reduced(frame) - reference).mean()
            samples.append([round(before, 4), round(elapsed, 4), round(float(difference), 3)])
            if difference < 7:
                break
        else:
            raise RuntimeError(samples)
        stdout, _ = launch.communicate(timeout=30)
        assert launch.returncode == 0
    runtime = r.read("runtime.txt").decode().strip()
    assert runtime.startswith(r.backend + " Skia gallery ") and "first_ns=" in runtime, runtime
    if trial == 0:
        (r.out / "probe.png").replace(r.out / "visible.png")
    else:
        (r.out / "probe.png").unlink()
    return dict(runtime=runtime, samples=samples, launch=stdout.decode().strip() if r.android else "simctl")


if __name__ == "__main__":
    a = arguments()
    runner = Runner(a.platform, a.device, a.backend)
    runner.out = ART / "startup" / f"{a.platform}-{a.backend}"
    runner.out.mkdir(parents=True, exist_ok=True)
    runner.install()
    ref = reduced(Image.open(ART / f"{a.platform}-cpu/gallery-0.png"))
    trials = [measure(runner, ref, n) for n in range(3)]
    (runner.out / "observations.json").write_text(json.dumps(trials, indent=2) + "\n")
    runner.stop()
