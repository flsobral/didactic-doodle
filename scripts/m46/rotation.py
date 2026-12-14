# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Set and verify the actual orientation on a disposable Android runner."""
import re
import subprocess
import time


def rotate(device, landscape):
    def shell(*parts):
        return subprocess.check_output(["adb", "-s", device, "shell", *parts], text=True, timeout=15)
    rotation = str(int(landscape))
    modern = int(shell("getprop", "ro.build.version.sdk")) >= 30
    # During task teardown WM can restore the previous rotation. The home
    # screen can also force portrait until an unlocked Activity is launched.
    for _ in range(5):
        if modern:
            shell("wm", "user-rotation", "lock", rotation)
        else:
            shell("settings", "put", "system", "accelerometer_rotation", "0")
            shell("settings", "put", "system", "user_rotation", rotation)
        time.sleep(.9)
        if shell("settings", "get", "system", "user_rotation").strip() != rotation:
            continue
        state = shell("dumpsys", "window", "displays")
        if not re.search(r"mCurrentFocus=.*com.amalgam.mdb.showcase", state):
            return  # smoke and benchmark check the framebuffer after launch
        size = re.search(r"cur=(\d+)x(\d+)", state)
        if size and (int(size[1]) > int(size[2])) == landscape:
            return
    raise RuntimeError("Display did not rotate to " + rotation)
