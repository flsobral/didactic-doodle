# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Audit full-screen navigation and manual lifecycle traces after device runs."""
from collections import Counter
import csv
import re
from ios_input import verify, verify_effects
from smoke import CAPTURES


def audit(path):
    lines = (CAPTURES / path).read_text().splitlines()
    counts = Counter(line.split()[1] for line in lines)
    live = submitted = False
    paused = None
    for line in lines:
        _, event, state = line.split(" ", 2)
        assert not event.startswith("error-"), line
        if event == "attach":
            assert not live, line
            live = True
            submitted = False
        elif event == "submitted":
            assert live and not submitted, line
            submitted = True
        elif event == "detach":
            assert live and submitted, line
            live = False
        elif event == "pause":
            assert paused is None, line
            paused = state
        elif event == "resume":
            assert paused == state, (paused, state)
            paused = None
        elif event in ("tap", "resize", "return", "back"):
            assert live, line
    assert counts["attach"] == counts["submitted"] > 0
    assert counts["detach"] + int(live) == counts["attach"]
    print(path, dict(counts))
    return counts


def cycles(profile):
    folder = CAPTURES / profile
    if profile != "android-api24":
        folder /= "navigation"
    with (folder / "cycles.tsv").open() as file:
        rows = list(csv.DictReader(file, delimiter="\t"))
    samples = [int(row["cycle"]) for row in rows]
    assert samples == sorted(set(samples)) and samples[0] <= 2 and samples[-1] >= 19
    assert len(samples) >= (17 if profile == "ios-cpu" else 20)
    assert len({row["pid"] for row in rows}) == 1
    for key in rows[0]:
        if key.endswith("_kib") or key in ("activities", "views"):
            values = [int(row[key]) for row in rows]
            print(profile, key, "min/max/last", min(values), max(values), values[-1])


def android_actions(path, repeated):
    text = (CAPTURES / path).read_text()
    rounds = 2 if repeated else 1
    verify_effects(text, "back", rounds)
    if repeated:
        tail = text.rsplit(" return selector ", 1)[-1]
        assert re.findall(r" tap (\w+)", tail) == ["dashboard", "gallery"] * 10


if __name__ == "__main__":
    cycles("android-api24")
    compat = audit("android-api24/events.log")
    assert compat["back"] == 21 and compat["attach"] == 41
    for platform in ("android", "ios"):
        cycles(platform + "-cpu")
        for backend in ("cpu", "opengl", "vulkan" if platform == "android" else "metal"):
            root = platform + "-" + backend + "/navigation/"
            if platform == "android":
                counts = audit(root + "events.log")
                android_actions(root + "events.log", backend == "cpu")
                assert counts["attach"] == counts["detach"]
                assert counts["attach"] in ((49, 50) if backend == "cpu" else (5,))
                assert counts["back"] == (24 if backend == "cpu" else 2)
                assert counts["return"] == (4 if backend == "cpu" else 2)
            else:
                counts = audit(root + "scenes.log")
                assert counts["return"] == 6 and counts["attach"] == 1
                assert counts["resume"] >= 1
                first, second = (CAPTURES / root / "scenes.log").read_text().split(" pause selector ", 1)
                verify("Scenes", first)
                verify("Scenes", second)
    assert audit("lifecycle/android-cpu/events.log")["resume"] >= 20
    assert audit("lifecycle/directions/events.log")["back"] == 1
    stress = audit("lifecycle/stress/stress.log")
    assert stress["back"] == 21 and stress["resume"] >= 80
    directions = audit("ios-cpu/navigation/directions.log")
    assert directions["attach"] == 1 and directions["return"] == 1
    lifecycle = "ios-cpu/navigation/lifecycle.log"
    assert audit(lifecycle)["resume"] >= 20
    verify("Lifecycle", (CAPTURES / lifecycle).read_text())
    transitions = audit("ios-cpu/navigation/transitions.log")
    assert transitions["return"] == 20 and transitions["attach"] == 1
    text = (CAPTURES / "ios-cpu/navigation/transitions.log").read_text()
    verify("Transitions", text)
