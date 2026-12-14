# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Compare the real safe view and fitted artwork on the two recorded phone profiles."""
import json
import math
import sys
import numpy as np
from PIL import Image
from report import DESIGN, VIEWS
from smoke import ART, CAPTURES

PROFILES = ["android-cpu", "ios-cpu", "android-opengl", "android-vulkan", "ios-opengl", "ios-metal"]
STATES = ["selector", "quotes-list", "quotes-coffee-open", "dashboard-33", "gallery-0"]


def measure(profile, name, reference):
    platform, backend = profile.split("-")
    frame = Image.open(CAPTURES / profile / (name + ".png")).convert("RGB")
    scene = reference.split("-")[0]
    w, h = frame.size
    dw, dh = DESIGN["quotes" if scene == "selector" else scene]
    assert (w > h) == (dw > dh), (name, frame.size)
    x, y, vw, vh = VIEWS[platform, w, h]
    scale = min(vw / dw, vh / dh)
    left = x + (vw - scale * dw) / 2
    top = y + (vh - scale * dh) / 2
    right, bottom = left + scale * dw, top + scale * dh
    # Ignore a two-pixel fringe at fractional design edges. Keep system chrome
    # out of the measurement but sample the native surroundings separately.
    pixels = np.asarray(frame)
    strips = [pixels[y:y+vh, x:math.floor(left)-2] if left > x + 2 else None,
              pixels[y:y+vh, math.ceil(right)+2:x+vw],
              pixels[y:math.floor(top)-2, x:x+vw] if top > y + 2 else None,
              pixels[math.ceil(bottom)+2:y+vh, x:x+vw]]
    if w < h:
        strips.extend([pixels[y-20:y-4, w//3:2*w//3], pixels[y+vh+2:y+vh+10, w//6:w//3]])
    else:
        strips.append(pixels[h//4:h//3, 40:60])
    strips = [strip for strip in strips if strip is not None and strip.size]
    samples = sum(strip.size // 3 for strip in strips)
    peak = max(int(strip.max()) for strip in strips)
    assert samples > 100000 and peak == 0, (profile, name, samples, peak, [s.max() for s in strips])
    old = ART / (platform + "-cpu" if scene == "selector" else profile) / (reference + ".png")
    approved = Image.open(old).convert("RGB")
    assert approved.size == frame.size
    box = math.ceil(left)+2, math.ceil(top)+2, math.floor(right)-2, math.floor(bottom)-2
    diff = np.abs(np.array(frame.crop(box), dtype=np.int16) - np.asarray(approved.crop(box)))
    result = dict(size=[w, h], bounds=[left, top, right, bottom], margin_pixels=samples, peak=peak,
                  reference=str(old.relative_to(ART)), mae=round(float(diff.mean()), 5),
                  pixels_over_16=int((diff.max(axis=2) > 16).sum()))
    print(profile, name, samples, peak, result["mae"], result["pixels_over_16"], flush=True)
    assert diff.mean() < 1, (profile, name, result)
    return result


if __name__ == "__main__":
    for profile in sys.argv[1:] or PROFILES:
        folder = CAPTURES / profile
        lines = (folder / "runtime.tsv").read_text().splitlines()
        for state in STATES:
            assert any(line.split()[:4] == [state, profile.split("-")[1], "Skia", state.split("-")[0]]
                       for line in lines), state
        results = {state: measure(profile, state, state) for state in STATES}
        if (folder / "navigation/selector-after-gallery.png").exists():
            results["returned"] = measure(profile, "navigation/selector-after-gallery", "selector")
        (folder / "pixels.json").write_text(json.dumps(results, indent=2) + "\n")
