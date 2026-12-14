# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Drive only a disposable Android emulator. Validate event effects from app traces."""
import re
import sys
import time
from smoke import CAPTURES, PKG, Runner

r = Runner("android", sys.argv[1], sys.argv[2] if len(sys.argv) > 2 else "cpu")
r.out = CAPTURES / "lifecycle" / ("android-" + r.backend)
r.out.mkdir(exist_ok=True, parents=True)
r.install()
r.stop()
r.clear("showcase.log")


def shell(*args):
    return r.adb("shell", *map(str, args)).decode().strip()


def check(pattern):
    # Back may pause immediately while releasing the TextureView later.
    for _ in range(40):
        text = r.read("showcase.log").decode()
        (r.out / "events.log").write_text(text)
        assert "error-" not in text, text[-600:]
        if text and re.search(pattern, text.splitlines()[-1]):
            return
        time.sleep(.2)
    raise AssertionError((pattern, text[-460:]))


def wait_for_surface(landscape):
    # The display may turn before the replacement Activity has a drawable.
    for _ in range(60):
        values = r.read("runtime.txt").decode().split()
        if len(values) >= 5 and (int(values[3]) > int(values[4])) == landscape:
            return
        time.sleep(.2)
    raise AssertionError(values)


def touch(x, y, effect, hold=False):
    w, h = design
    # Account for asymmetric system bars and the left-hand display cutout.
    insets = shell("dumpsys", "window", "displays")
    def edge(kind, index):
        match = re.search(r"type=" + kind + r" frame=\[0,0\]\[(\d+),(\d+)\] visible=true", insets)
        return int(match[index]) if match else 0
    left = edge("displayCutout", 1) if w > h else 0
    top = edge("statusBars", 2)
    vw, vh = map(int, r.read("runtime.txt").decode().split()[3:5])
    fit = min(vw / w, vh / h)
    x = round(left + vw / 2 + (x - w / 2) * fit)
    y = round(top + vh / 2 + (y - h / 2) * fit)
    if hold:
        shell("input", "swipe", x, y, x, y, 850)
    else:
        shell("input", "tap", x, y)
    time.sleep(.42)
    check(effect)


def back(pattern):
    shell("input", "keyevent", "BACK")
    time.sleep(.42)
    check(pattern)


r.rotate(False)
r.launch("selector", orientation="free")
time.sleep(.55)
design = (432, 768)
touch(215, 302, "tap quotes")
touch(42, 238, "product=0")
r.screenshot("coffee")
back("back quotes")
touch(386, 43, "menu=1")
r.screenshot("menu")
touch(264, 164, "product=2")
r.screenshot("corn")
touch(165, 64, "tap quotes")
r.screenshot("dismissed")
touch(200, 400, "return selector", True)
touch(216, 420, "tap dashboard")
r.rotate(True)
wait_for_surface(True)
time.sleep(.8)
design = (800, 480)
touch(110, 430, "paused=1")
touch(400, 430, "paused=1 test=1")
touch(650, 430, "time=0.000 paused=1 test=1")
r.screenshot("reset")
touch(110, 430, "paused=0 test=1")
touch(400, 430, "paused=0 test=0")
back("back selector")
r.rotate(False)
wait_for_surface(False)
time.sleep(.6)
design = (432, 768)
touch(216, 535, "tap gallery")
r.rotate(True)
wait_for_surface(True)
time.sleep(.6)
design = (960, 600)
touch(865, 35, "paused=1")
touch(745, 35, "paused=1 test=0 clip=0")
touch(288, 50, "tab=2")
r.screenshot("gallery-input")
touch(865, 35, "paused=0 test=0 clip=0 tab=2")
pid = shell("pidof", PKG)
assert pid
with (r.out / "cycles.tsv").open("w") as cycles:
    print("cycle", "pid", "pss_kib", "attached", "detached", sep="\t", file=cycles)
    for i in range(20):
        shell("input", "keyevent", "HOME")
        time.sleep(.55)
        shell("am", "start", "-W", "-n", PKG + "/.ShowcaseActivity")
        time.sleep(.55)
        r.rotate(i % 2 == 1)
        wait_for_surface(i % 2 == 1)
        time.sleep(.5)
        assert shell("pidof", PKG) == pid, "process replaced"
        log = r.read("showcase.log").decode()
        assert "error-" not in log and "clip=0 tab=2" in log.splitlines()[-1], log[-500:]
        mem = re.search(r"TOTAL(?: PSS:)?\s+(\d+)", shell("dumpsys", "meminfo", PKG))
        print(i + 1, pid, mem[1] if mem else "n/a", log.count(" attach "), log.count(" detach "),
              sep="\t", file=cycles, flush=True)
        print(i + 1, log.splitlines()[-1], flush=True)
r.screenshot("resumed")
back("back selector")
shell("input", "keyevent", "BACK")
time.sleep(.7)
check("detach selector")
r.rotate(False)
