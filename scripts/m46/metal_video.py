# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Secondary simulator-only diagnostic with video capture enabled."""
from pathlib import Path
import json
import signal
import subprocess
import sys
import time
import numpy as np
from PIL import Image
from smoke import ART, PKG, Runner, run

r = Runner("ios", sys.argv[1], "metal")
r.install()
r.stop()
r.clear("runtime.txt")
time.sleep(1)
path = Path("build/m46/metal-launch.mov").resolve()
with subprocess.Popen(["xcrun", "simctl", "io", r.device, "recordVideo", "--force",
                       "--codec=h264", str(path)], stderr=subprocess.PIPE) as proc:
    try:
        for line in proc.stderr:
            if b"Recording started" in line:
                break
        else:
            raise RuntimeError("recordVideo failed")
        anchor = time.monotonic()
        time.sleep(1)
        start = time.monotonic()
        r.sim("launch", PKG, "-scene", "quotes", "-state", "quotes-list", "-orientation", "portrait")
        launch_return = time.monotonic() - start
        time.sleep(6)
    finally:
        if proc.poll() is None:
            proc.send_signal(signal.SIGINT)
        proc.communicate(timeout=45)
assert proc.returncode == 0
runtime = r.read("runtime.txt").decode().strip()
assert runtime.startswith("metal Skia quotes")
r.stop()
pts = json.loads(run("ffprobe", "-v", "error", "-select_streams", "v:0",
                     "-show_entries", "frame=best_effort_timestamp_time", "-of", "json", path))
raw = run("ffmpeg", "-v", "error", "-threads", "2", "-i", path, "-vf", "scale=120:260",
          "-fps_mode", "passthrough", "-f", "rawvideo", "-pix_fmt", "rgb24", "-")
frames = np.frombuffer(raw, np.uint8).reshape((-1, 260, 120, 3))
assert len(frames) == len(pts["frames"])
reference = np.array(Image.open(ART / "ios-metal/quotes-list.png").convert("RGB").resize((120, 260)))
first = float(pts["frames"][0]["best_effort_timestamp_time"])
samples = []
for frame, meta in zip(frames, pts["frames"]):
    t = float(meta["best_effort_timestamp_time"]) - first - (start - anchor)
    region = frame[32:208, 4:-4].astype(float)
    error = np.abs(region - reference[32:208, 4:-4]).mean()
    samples.append([round(t, 5), round(float(error), 3), round(float(region.std()), 3)])
# Both background and the product rows must be visible.
matched = next(t for t, error, std in samples if t > 0 and error < 5 and std > 22)
print(runtime, launch_return, matched)
result = dict(runtime=runtime, simctl_return_s=launch_return, matched_s=matched, samples=samples)
(ART / "startup/ios-metal/video.json").write_text(json.dumps(result, indent=2) + "\n")
