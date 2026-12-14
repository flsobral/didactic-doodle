# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Verify the recorded qualification set without starting or touching a device."""
from collections import Counter
import csv
import json
from smoke import ART, KEY, STATES
from ios_input import verify

lifecycle = ART / "lifecycle"
for test, name in [("Lifecycle", "repeat"), ("PublishedTransitions", "transitions"), ("Scenes", "touch")]:
    verify(test, (lifecycle / f"ios-{name}.log").read_text())

for file in ["android-cpu/events.log", "stress/stress.log", "ios-repeat.log"]:
    rows = [line.split() for line in (lifecycle / file).read_text().splitlines()]
    counts = Counter(row[1] for row in rows)
    pauses = [row[2:] for row in rows if row[1] == "pause"]
    resumes = [row[2:] for row in rows if row[1] == "resume"]
    assert len(resumes) >= 20 and pauses[:len(resumes)] == resumes, file
    active = False
    for row in rows:
        action = row[1]
        if action == "attach":
            assert not active, row
            active = True
        if action == "detach":
            assert active, row
            active = False
        if action in ("tap", "submitted"):
            assert active, row
        assert not action.startswith("error-"), row
    assert counts["submitted"] == counts["attach"], file
    if file.startswith("android"):
        assert not active and counts["detach"] >= 20 and rows[-1][1:3] == ["detach", "selector"]
    if file.startswith("stress"):
        assert counts["back"] == 21 and counts["resume"] >= 80
    print(file, dict(counts))
cycles = list(csv.DictReader((lifecycle / "android-cpu/cycles.tsv").open(), delimiter="\t"))
assert len(cycles) == 20 and len({row["pid"] for row in cycles}) == 1
metrics = json.loads((ART / "comparisons.json").read_text())
assert set(metrics) == set(STATES)
for platform, backends in [("ios", ["cpu", "opengl", "metal"]), ("android", ["cpu", "opengl", "vulkan"])]:
    for backend in backends:
        name = f"{platform}-{backend}"
        runtime = (ART / name / "runtime.tsv").read_text().splitlines()
        expected = ["selector"] + STATES if backend == "cpu" else KEY
        assert [row.split()[0] for row in runtime] == expected
        for line in runtime:
            state, actual, renderer, scene, *_ = line.split()
            assert actual == backend and renderer == "Skia" and state.split("-")[0] == scene
            assert (ART / name / (state + ".png")).is_file()
            if state != "selector":
                assert metrics[state][name]["mae"] <= 4, (name, state)
        runs = json.loads((ART / "startup" / name / "observations.json").read_text())
        assert len(runs) == 3 and all(run["samples"][-1][2] < 7 for run in runs)
        print(name, len(expected), "screens and three visible launches")
