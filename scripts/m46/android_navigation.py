# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Real touches and display recording on the disposable API 36 phone."""
import re
import subprocess
import sys
import time
from smoke import PKG, Runner

r = Runner("android", sys.argv[1], sys.argv[2])
r.install()
r.stop()
r.clear("showcase.log")
r.launch("selector")
r.out = r.out / "navigation"
r.out.mkdir(exist_ok=True)
record = r.backend == "cpu"


def shell(*args):
    return r.adb("shell", *map(str, args)).decode().strip()


def events():
    log = r.read("showcase.log").decode()
    (r.out / "events.log").write_text(log)
    assert "error-" not in log, log[-600:]
    return log


def input_event(effect, *args):
    before = len(events())
    shell("input", *args)
    for _ in range(40):
        time.sleep(.15)
        log = events()
        if re.search(effect, log[before:]):
            time.sleep(.24)
            return
    raise AssertionError((effect, log[-600:]))


def tap(x, y, effect):
    input_event(effect, "tap", x, y)


def hold():
    input_event("return selector", "swipe", 550, 480, 550, 480, 900)


def settled(scene):
    for _ in range(40):
        runtime = r.read("runtime.txt").decode().split()
        if runtime[2:5] == [scene, "1080", "2209"] or runtime[2:5] == [scene, "2272", "954"]:
            if (scene == "selector") == (runtime[3] == "1080"):
                time.sleep(.42)
                return
        time.sleep(.2)
    raise AssertionError((scene, runtime, events()[-600:]))


def save(name, landscape=False):
    image = r.screenshot(name)
    assert image.size == ((2400, 1080) if landscape else (1080, 2400)), image.size


def sequence(capture):
    tap(540, 1027, "tap quotes")
    if capture:
        save("quotes-list")
    tap(105, 867, "tap quotes .*product=0")
    time.sleep(.45)
    if capture:
        save("quotes-detail")
    input_event("back quotes", "keyevent", "BACK")
    time.sleep(.45)
    tap(965, 380, "menu=1")
    if capture:
        save("quotes-menu")
    tap(660, 683, "product=2")
    time.sleep(.45)
    tap(412, 433, "tap quotes")
    time.sleep(.45)
    hold()
    for scene, y in [("dashboard", 1323), ("gallery", 1610)]:
        tap(540, y, "tap " + scene)
        settled(scene)
        if capture:
            save(scene, True)
        # Measured API 36 safe frame, with cutout on either side.
        left = 128 if "type=displayCutout frame=[0,0][128," in shell("dumpsys", "window", "displays") else 0
        if scene == "dashboard":
            tap(left + 560, 918, "paused=1")
            tap(left + 1136, 918, "paused=1 test=1")
            tap(left + 1633, 918, "time=0.000 paused=1 test=1")
            if capture:
                save("dashboard-reset", True)
            tap(left + 560, 918, "paused=0 test=1")
            input_event("back selector", "keyevent", "BACK")
        else:
            tap(left + 1748, 119, "paused=1")
            tap(left + 1557, 119, "paused=1 test=0 clip=0")
            tap(left + 831, 143, "tab=2")
            if capture:
                save("gallery-input", True)
            tap(left + 1748, 119, "paused=0 test=0 clip=0 tab=2")
            time.sleep(.8)
            hold()
        settled("selector")
        if capture:
            save("selector-after-" + scene)


settled("selector")
pid = shell("pidof", PKG)
assert pid
if record:
    path = "/sdcard/mdb-navigation.mp4"
    proc = subprocess.Popen(["adb", "-s", r.device, "shell", "screenrecord", "--size",
                             "1088x1088", "--bit-rate", "5M", "--time-limit", "180", path])
    time.sleep(2)
    recorder = shell("pidof", "screenrecord")
    assert recorder.isdecimal()
try:
    sequence(True)
    time.sleep(1)
finally:
    if record:
        shell("kill", "-2", recorder)
        assert proc.wait(timeout=15) == 0
        r.adb("pull", path, r.out / "navigation.mp4")
        shell("rm", path)
if record:
    shell("input", "keyevent", "HOME")
    time.sleep(1)
    shell("am", "start", "-W", "-n", PKG + "/.ShowcaseActivity")
    time.sleep(1)
    sequence(False)
    with (r.out / "cycles.tsv").open("w") as cycles:
        print("cycle", "scene", "pid", "pss_kib", "native_kib", "activities", "views", sep="\t", file=cycles)
        for i in range(20):
            scene, y = [("dashboard", 1323), ("gallery", 1610)][i % 2]
            tap(540, y, "tap " + scene)
            settled(scene)
            input_event("back selector", "keyevent", "BACK")
            settled("selector")
            assert shell("pidof", PKG) == pid
            state = shell("dumpsys", "meminfo", PKG)
            stats = [re.search(key + r"\s+(\d+)", state)[1] for key in
                     ("TOTAL PSS:", "Native Heap:", "Activities:", "Views:")]
            print(i + 1, scene, pid, *stats, sep="\t", file=cycles, flush=True)
            print(i + 1, *stats, flush=True)
input_event("detach selector", "keyevent", "BACK")
log = events()
assert log.count(" attach ") == log.count(" detach ") == log.count(" submitted ")
# A brief Home visit can retain or replace the TextureView.
assert log.count(" attach ") in ((49, 50) if record else (5,)), log[-600:]
