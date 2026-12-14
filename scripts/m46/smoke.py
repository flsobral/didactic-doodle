# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Drive a disposable native runner from the repository root."""
import argparse
from io import BytesIO
from pathlib import Path
import subprocess
import time
from PIL import Image
import numpy as np

PKG = "com.amalgam.mdb.showcase"
ART = Path("artifacts/mdb-m4.6-mobile-showcase")
STATES = """quotes-list quotes-coffee-open quotes-coffee-mid quotes-cocoa-open
quotes-corn-open quotes-soybeans-open dashboard-0 dashboard-33 dashboard-red
dashboard-paused dashboard-reset-paused gallery-0 gallery-0.5 gallery-1 gallery-1.5
gallery-2 gallery-2.5 gallery-3 gallery-3.5 gallery-4 gallery-clip-off""".split()
KEY = "quotes-list quotes-coffee-open dashboard-33 gallery-0 gallery-2 gallery-clip-off".split()


def run(*args, check=True):
    p = subprocess.run(args, capture_output=True, timeout=100)
    if check and p.returncode:
        raise RuntimeError((args, p.stdout[-300:], p.stderr[-300:]))
    return p.stdout


class Runner:
    def __init__(self, platform, device, backend):
        self.android = platform == "android"
        self.device = device
        self.backend = backend
        self.out = ART / f"{platform}-{backend}"
        self.out.mkdir(parents=True, exist_ok=True)
        self.build = Path(f"build/m46/{platform}-{backend}-skia")

    def adb(self, *args, **kwargs):
        return run("adb", "-s", self.device, *args, **kwargs)

    def sim(self, cmd, *args, **kwargs):
        return run("xcrun", "simctl", cmd, self.device, *args, **kwargs)

    def install(self):
        if self.android:
            assert b"Success" in self.adb("install", "-r", self.build / "showcase.apk")
        else:
            self.sim("install", self.build / "examples/mdb-m4.6/ios/MDBShowcase.app")
            self.docs = Path(self.sim("get_app_container", PKG, "data").decode().strip()) / "Documents"

    def read(self, name):
        if self.android:
            return self.adb("exec-out", "run-as", PKG, "cat", "files/" + name, check=False)
        path = self.docs / name
        return path.read_bytes() if path.exists() else b""

    def clear(self, name):
        if self.android:
            self.adb("shell", "run-as", PKG, "rm", "-f", "files/" + name)
        else:
            (self.docs / name).unlink(missing_ok=True)

    def rotate(self, landscape):
        if self.android:
            from rotation import rotate
            rotate(self.device, landscape)

    def stop(self):
        if self.android:
            self.adb("shell", "am", "force-stop", PKG)
        else:
            self.sim("terminate", PKG, check=False)

    def launch(self, scene, state=None, movie=False, landscape=None):
        self.stop()
        if landscape is None:
            landscape = scene in ("dashboard", "gallery")
        self.clear("runtime.txt")
        opts = {"scene": scene}
        if state:
            opts["state"] = state
        if movie:
            opts["movie"] = "1"
            self.clear("movie.gz")
            self.clear("showcase.log")
        start = time.monotonic()
        if self.android:
            if state or movie:
                opts["orientation"] = "landscape" if landscape else "portrait"
            args = [v for k, val in opts.items() for v in ("--es", k, val)]
            self.adb("shell", "am", "start", "-W", "-n", PKG + "/.ShowcaseActivity", *args)
        else:
            opts["orientation"] = "landscape" if landscape else "portrait"
            args = [v for k, val in opts.items() for v in ("-" + k, val)]
            self.sim("launch", PKG, *args)
        while time.monotonic() - start < 60:
            text = self.read("runtime.txt").decode().strip()
            if "first_ns=" in text:
                backend, renderer, actual, w, h, *_ = text.split()
                assert backend == self.backend and actual == scene and "skia" in renderer.lower(), text
                self.size = int(w), int(h)
                if self.android and (self.size[0] > self.size[1]) != landscape:
                    time.sleep(.2)
                    continue
                self.runtime = text
                self.start = start
                return
            time.sleep(.2)
        raise RuntimeError(self.read("showcase.log")[-800:])

    def screenshot(self, name):
        if self.android:
            data = self.adb("exec-out", "screencap", "-p")
        else:
            path = self.out / f"{name}.png"
            self.sim("io", "screenshot", str(path.resolve()))
            data = path.read_bytes()
        image = Image.open(BytesIO(data)).convert("RGB")
        (self.out / f"{name}.png").write_bytes(data)
        return image

    def capture(self, states):
        orientation = None
        with (self.out / "runtime.tsv").open("w") as log:
            for state in states:
                scene = state.split("-")[0]
                want = scene in ("dashboard", "gallery")
                if want != orientation:
                    self.rotate(want)
                    orientation = want
                self.launch(scene, state if scene != "selector" else None)
                time.sleep(.45)
                for _ in range(8):
                    screen = self.screenshot(state)
                    elapsed = time.monotonic() - self.start
                    pixels = np.array(screen.resize((96, 96)), dtype=float)[12:84, 6:90]
                    if pixels.std(axis=(0, 1)).max() > 22:
                        break
                    time.sleep(.45)
                else:
                    raise RuntimeError(f"blank screen for {state}")
                print(state, self.runtime, round(elapsed, 3), sep="\t", file=log, flush=True)
                print(state, self.runtime, flush=True)
        self.stop()
        self.rotate(False)


def arguments():
    p = argparse.ArgumentParser()
    p.add_argument("platform", choices=["android", "ios"])
    p.add_argument("device")
    p.add_argument("backend")
    p.add_argument("states", nargs="*")
    return p.parse_args()


if __name__ == "__main__":
    a = arguments()
    runner = Runner(a.platform, a.device, a.backend)
    runner.install()
    runner.capture(a.states or (["selector"] + STATES if a.backend == "cpu" else KEY))
