# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Compare matched application pixels, including artwork-only clipping and loop tests."""
import json
import numpy as np
from PIL import Image
from capture import OUT, SIZES, STATES
from interaction import CASES
from math import cos, sin, radians

stills = OUT / "screenshots"
results = {}


def pixels(lang, state):
    im = Image.open(stills / f"{lang}-{state}.png")
    scene = state.split("-")[0]
    resized = {"quotes":(1120,1408), "dashboard":(1800,840), "gallery":(2000,1080)}
    assert im.size == (resized if state.endswith("-resized") else SIZES)[scene]
    return np.asarray(im, dtype=np.int16)


for state in sorted(STATES + list(CASES)):
    delta = abs(pixels("c",state)-pixels("java",state))
    changed = np.any(delta > 0, axis=2)
    results[state] = dict(changed=int(changed.sum()), pixels=changed.size,
                          above16=int(np.any(delta > 16,axis=2).sum()), maximum=int(delta.max()))
    print(state, results[state])
    # Integer viewports should agree to within rasterizer rounding. The two
    # clients round fractional resize transforms differently at glyph edges.
    if state.endswith("-resized"):
        assert results[state]["above16"] < changed.size / 1000, state
    else:
        assert results[state]["maximum"] <= 8, state

for lang in ("c", "java"):
    assert np.array_equal(pixels(lang,"gallery-0"),pixels(lang,"gallery-4"))
    # The white outline crosses the disk. Its interior must preserve the
    # original gold on one side and the original navy on the other.
    start = pixels(lang,"gallery-0")
    assert np.array_equal(start[492,800], [249,201,96])
    assert np.array_equal(start[492,710], [32,57,96])
    assert np.array_equal(start[666,1040], [127,216,187])
    # Exclude all UI and captions. The aperture is 61 by 178 logical units.
    on = pixels(lang,"gallery-2")[360:716,1746:1868]
    off = pixels(lang,"gallery-clip-off")[360:716,1746:1868]
    exposed = int(np.any(abs(on-off)>16,axis=2).sum())
    assert exposed > 8000, (lang, exposed)
    # Prove that real colored bands cross the boundary, independently of
    # the aperture's paper background and the header toggle.
    colored = 0
    for rgb in ((127,216,187), (249,201,96), (236,121,100)):
        band = np.all(abs(off-rgb)<4,axis=2)
        colored += int((band & np.any(abs(on-off)>16,axis=2)).sum())
    assert colored > 4000, (lang,colored)
    results[lang+"-aperture"] = {"exposed": exposed, "pixels": int(on.size//3), "bands": colored}
    print(lang,"revealed",exposed)
    assert not np.array_equal(pixels(lang,"gallery-0"),pixels(lang,"gallery-2"))
    for state, count in (("0",0), ("33",16), ("red",23), ("cleared",0)):
        gauge = pixels(lang,"dashboard-"+state)
        lit = []
        for i in range(30):
            angle = radians(135 + 270*i/29)
            color = gauge[round(466+310*sin(angle)),round(402+310*cos(angle))]
            lit.append(bool(max(color) > 200))
        assert lit == [i < count for i in range(30)], (lang, state, lit)
    for state, full in (("0",False), ("33",True), ("cleared",False)):
        plot = pixels(lang,"dashboard-"+state)[560:705,850:1536]
        area = int((plot[:,:,1] > 80).sum())
        assert (area > 15000) == full, (state,area)
    assert np.array_equal(pixels(lang,"dashboard-cleared"),pixels(lang,"dashboard-reset-paused"))
    assert not np.array_equal(pixels(lang,"quotes-menu"),pixels(lang,"quotes-list"))
    assert not np.array_equal(pixels(lang,"quotes-focus"),pixels(lang,"quotes-list"))
    for actual, expected in (("selected","corn-open"), ("dismissed","list"), ("consumed","coffee-open")):
        assert np.array_equal(pixels(lang,"quotes-"+actual),pixels(lang,"quotes-"+expected)), actual
    for state in ("shapes","transforms","clipping","image"):
        art = pixels(lang,"gallery-"+state)[160:]
        normal = pixels(lang,"gallery-drawing")[160:]
        assert np.any(art != normal), state
    for scene in ("gallery", "dashboard"):
        assert not np.array_equal(pixels(lang,scene+"-paused")[170:700],
                                  pixels(lang,scene+"-resumed")[170:700])
(OUT/"comparisons.json").write_text(json.dumps(results,indent=2)+"\n")
