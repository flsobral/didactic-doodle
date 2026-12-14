# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Exercise legacy Back and retained sessions on the 1080 x 1920 API 24 AVD."""
import re
import sys
import time
from smoke import CAPTURES, PKG, Runner

r = Runner("android", sys.argv[1], "cpu")
r.out = CAPTURES / "android-api24"
r.out.mkdir(exist_ok=True)


def shell(*args):
    return r.adb("shell", *args).decode().strip()


def check(name):
    for _ in range(40):
        time.sleep(.15)
        log = r.read("showcase.log").decode()
        (r.out / "events.log").write_text(log)
        assert "error-" not in log
        if not log:
            continue
        _, event, current, *_ = log.splitlines()[-1].split()
        if current != name or event not in ("submitted", "back", "tap"):
            continue
        if event == "tap" and name != "quotes":
            continue
        size = re.search(r"cur=(\d+)x(\d+)", shell("dumpsys", "window", "displays"))
        if size and (int(size[1]) > int(size[2])) == (name in ("dashboard", "gallery")):
            time.sleep(.35)
            return
    raise AssertionError((name, log[-450:]))


assert shell("getprop", "ro.build.version.sdk") == "24"
r.install()
r.capture(["selector", "quotes-list", "dashboard-33", "gallery-0"])
r.clear("showcase.log")
r.launch("selector")
assert r.size == (1080, 1731)
time.sleep(.7)
r.screenshot("start")
pid = shell("pidof", PKG)
assert pid
shell("input", "tap", "540", "799")
check("quotes")
r.screenshot("tap-quotes")
shell("input", "keyevent", "BACK")
check("selector")
with (r.out / "cycles.tsv").open("w") as f:
    print("cycle", "scene", "pid", "pss_kib", "native_private_kib", "activities", "views", sep="\t", file=f)
    for i in range(20):
        scene, y = [("dashboard", "1046"), ("gallery", "1296")][i % 2]
        shell("input", "tap", "540", y)
        check(scene)
        if i < 2:
            assert r.screenshot("tap-" + scene).size == (1920, 1080)
        shell("input", "keyevent", "BACK")
        check("selector")
        assert shell("pidof", PKG) == pid
        mem = shell("dumpsys", "meminfo", PKG)
        stats = [re.search(key + r"\s+(\d+)", mem)[1] for key in
                 ("TOTAL:", "Native Heap:", "Activities:", "Views:")]
        print(i + 1, scene, pid, *stats, sep="\t", file=f, flush=True)
assert r.screenshot("returned").size == (1080, 1920)
log = r.read("showcase.log").decode()
assert log.count(" attach ") == log.count(" submitted ") == 41
assert log.count(" back selector ") == 21
r.stop()
