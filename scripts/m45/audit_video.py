# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Decode every comparison frame to catch timeline skew and encoding errors."""
import json
import subprocess
import numpy as np
from capture import OUT, SIZES
from video import FRAMES, verify

results = {}
for scene, size in SIZES.items():
    clean = OUT / "videos" / f"{scene}.mp4"
    pair = OUT / "videos" / f"{scene}-c-java.mp4"
    w, h = (648, 1152) if scene == "quotes" else (960, 576 if scene == "dashboard" else 600)
    verify(clean, size)
    verify(pair, (2*w,h+40))
    # Discard only the two identification captions. Compare corresponding
    # luma samples after decoding, independently of still-image checks.
    errors = []
    with subprocess.Popen(["ffmpeg", "-loglevel", "error", "-i", pair,
                           "-vf", f"crop={2*w}:{h}:0:40,scale={w//2}:{h//4}",
                           "-pix_fmt", "gray", "-f", "rawvideo", "-"],
                          stdout=subprocess.PIPE) as video:
        for i in range(FRAMES):
            frame = video.stdout.read(w*h//8)
            pixels = np.frombuffer(frame,dtype=np.uint8).reshape(h//4,w//2).astype(np.int16)
            left,right = np.hsplit(pixels,2)
            errors.append(float(abs(left-right).mean()))
        assert not video.stdout.read() and video.wait() == 0
    results[scene] = dict(frames=FRAMES, max_mean_luma_delta=max(errors),
                          worst_frame=int(np.argmax(errors)))
    print(scene, results[scene])
    assert max(errors) < 1.0, "Check this frame for alignment"
(OUT/"video-checks.json").write_text(json.dumps(results,indent=2)+"\n")
