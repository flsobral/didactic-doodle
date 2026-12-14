# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Extra Android stress checks on the 1080 x 2400 API 36 test profile."""
import re
import sys
import time
from smoke import CAPTURES, PKG, Runner

r = Runner("android", sys.argv[1], "cpu")
r.out = CAPTURES / "lifecycle" / "stress"
r.out.mkdir(exist_ok=True, parents=True)
r.install()
r.stop()
r.clear("showcase.log")
r.rotate(False)
r.launch("selector", orientation="free")
assert r.size == (1080, 2209)
time.sleep(.8)
pid = r.adb("shell", "pidof", PKG)
assert pid.strip()
for i in range(21):
    name, y = [("quotes", 1027), ("dashboard", 1323), ("gallery", 1610)][i % 3]
    r.adb("shell", "input", "tap", "540", str(y))
    time.sleep(.24)
    r.adb("shell", "input", "keyevent", "BACK")
    time.sleep(.24)
    log = r.read("showcase.log").decode().splitlines()
    assert ("tap " + name) in log[-2] and "back selector" in log[-1], log[-3:]
r.adb("shell", "input", "tap", "540", "1610")
time.sleep(.6)
native = []
with (r.out / "memory.tsv").open("w") as f:
    print("rotations", "pss_kib", "native_heap_kib", "activities", "views", sep="\t", file=f)
    for i in range(81):
        if i:
            r.rotate(i % 2 == 1)
        if i % 4:
            continue
        assert r.adb("shell", "pidof", PKG) == pid
        state = r.adb("shell", "dumpsys", "meminfo", PKG).decode()
        values = [re.search(pattern, state)[1] for pattern in
                  (r"TOTAL(?: PSS:)?\s+(\d+)", r"Native Heap:\s+(\d+)",
                   r"Activities:\s+(\d+)", r"Views:\s+(\d+)")]
        native.append(int(values[1]))
        print(i, *values, sep="\t", file=f, flush=True)
        log = r.read("showcase.log").decode()
        (r.out / "stress.log").write_text(log)
        assert "error-" not in log and log.count(" attach gallery ") >= i, log[-600:]
r.screenshot("after")
r.stop()
# This fixed emulator used to accumulate ~60 MiB of extra native PSS.
# Allow 16 MiB for allocator high-water marks and runner variability.
assert max(native[1:]) - native[1] < 16384, native
