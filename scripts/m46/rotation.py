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
    if int(shell("getprop", "ro.build.version.sdk")) >= 30:
        shell("wm", "user-rotation", "lock", rotation)
    else:
        shell("settings", "put", "system", "accelerometer_rotation", "0")
        shell("settings", "put", "system", "user_rotation", rotation)
    for _ in range(15):
        time.sleep(.2)
        state = shell("dumpsys", "window", "displays")
        size = re.search(r"cur=(\d+)x(\d+)", state)
        if size and (int(size[1]) > int(size[2])) == landscape:
            time.sleep(.65)
            return
    raise RuntimeError("Display did not rotate to " + rotation)
