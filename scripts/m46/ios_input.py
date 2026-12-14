# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Run XCTest and check observable app effects even if XCTest reports success."""
from pathlib import Path
import json
import os
import re
import shutil
import signal
import subprocess
import sys
import tempfile
import time
from smoke import Runner


def verify(test, log):
    assert "error-" not in log and (" submitted " in log or " resume selector " in log), log[-500:]
    if test == "Lifecycle":
        paused = re.findall(r" pause gallery time=([0-9.]+)", log)
        resumed = re.findall(r" resume gallery time=([0-9.]+)", log)
        assert len(paused) >= 20 and paused[:20] == resumed[:20], (paused, resumed)
        assert log.count(" resize gallery ") >= 20
    if test == "PublishedTransitions":
        scenes = re.findall(r" tap (\w+)", log)
        assert scenes == ["quotes", "dashboard", "gallery"] * 7, scenes
        assert log.count(" return selector ") == 21
    if test == "Transitions":
        assert re.findall(r" tap (\w+)", log) == ["dashboard", "gallery"] * 10
        assert log.count(" return selector ") == 20
    if test == "Scenes":
        verify_effects(log)


def verify_effects(log, dismiss="tap", rounds=None):
    for effect in [dismiss + r" quotes .*product=0 menu=0 sheet=1", r"tap quotes .*menu=1",
                   r"tap quotes .*product=2 menu=0 sheet=1", r"tap dashboard .*paused=1 test=0",
                   r"tap dashboard time=0.000 paused=1 test=1", r"tap dashboard .*paused=0 test=1",
                   r"tap gallery .*paused=1 test=0 clip=0 tab=2",
                   r"tap gallery .*paused=0 test=0 clip=0 tab=2"]:
        matches = re.findall(effect, log)
        assert matches and (rounds is None or len(matches) == rounds), effect


def export_scenes(out):
    logs = Path("build/m46/ui/derived/Logs/Test")
    result = max(logs.glob("*.xcresult"), key=lambda path: path.stat().st_mtime)
    with tempfile.TemporaryDirectory() as folder:
        subprocess.run(["xcrun", "xcresulttool", "export", "attachments", "--path", result,
                        "--output-path", folder], check=True)
        shots = json.loads((Path(folder) / "manifest.json").read_text())[0]["attachments"]
        for shot in sorted(shots, key=lambda item: item["timestamp"]):
            name = shot["suggestedHumanReadableName"].split("_")[0]
            if name in ("selector-after-gallery", "selector-after-dashboard", "gallery-input",
                        "dashboard-reset", "menu", "dismissed", "device-left",
                        "device-right", "direction-return"):
                shutil.copyfile(Path(folder) / shot["exportedFileName"], out / (name + ".png"))


def exercise(runner, test):
    out = runner.out / "navigation"
    out.mkdir(exist_ok=True)
    runner.stop()
    runner.clear("showcase.log")
    path = Path("build/m46/ui/navigation.mov").resolve()
    if test == "Scenes" and runner.backend == "cpu":
        path.unlink(missing_ok=True)
    recording = None
    previous = 0
    pid = None
    memory = ["cycle\tpid\trss_kib"]
    command = ["bash", "scripts/m46/ui.sh", runner.device, "test"]
    if os.getenv("MDB_M46_XCTESTRUN"):
        command = ["xcodebuild", "test-without-building", "-xctestrun", os.environ["MDB_M46_XCTESTRUN"],
                   "-derivedDataPath", "build/m46/ui/derived", "-parallel-testing-enabled", "NO",
                   "-destination", "platform=iOS Simulator,id=" + runner.device]
    with subprocess.Popen(command + ["-only-testing:TouchTests/TouchTests/test" + test]) as process:
        try:
            while process.poll() is None:
                time.sleep(.2)
                log = runner.read("showcase.log").decode()
                if " submitted " not in log:
                    continue
                count = log.count(" return selector ")
                if test == "Scenes" and runner.backend == "cpu":
                    if not recording and not count:
                        recording = subprocess.Popen(["xcrun", "simctl", "io", runner.device,
                                                      "recordVideo", "--force", "--codec=h264", path],
                                                     stderr=subprocess.PIPE)
                        for line in recording.stderr:
                            if b"Recording started" in line:
                                break
                        else:
                            raise RuntimeError("Simulator recording failed to start")
                    if recording and count >= 3:
                        time.sleep(1)
                        recording.send_signal(signal.SIGINT)
                        _, err = recording.communicate(timeout=60)
                        assert recording.returncode == 0, err
                        recording = None

                if test == "Transitions" and count > previous:
                    # Once identified, limit ps to the runner process. Enumerating
                    # every host process can take longer than a complete cycle.
                    args = ["ps", "-p", pid, "-o", "pid,rss,comm"] if pid else ["ps", "-axo", "pid,rss,comm"]
                    ps = subprocess.run(args, text=True, stdout=subprocess.PIPE).stdout
                    matches = [row.split()[:2] for row in ps.splitlines()
                               if runner.device in row and row.endswith("/MDBShowcase.app/MDBShowcase")]
                    if not matches:
                        continue
                    assert len(matches) == 1, matches
                    pid = matches[0][0]
                    previous = count
                    memory.append("\t".join([str(count), *matches[0]]))
                    (out / "cycles.tsv").write_text("\n".join(memory) + "\n")
        finally:
            if recording:
                recording.send_signal(signal.SIGINT)
                recording.communicate(timeout=60)
    trace = runner.read("showcase.log").decode()
    (out / (test.lower() + ".log")).write_text(trace)
    assert process.returncode == 0
    if test == "Transitions":
        (out / "cycles.tsv").write_text("\n".join(memory) + "\n")
        assert len(memory) >= 18, memory
        verify(test, trace)
    elif test == "Directions":
        from PIL import Image
        export_scenes(out)
        assert " submitted dashboard " in trace and trace.count(" return selector ") == 1
        assert "error-" not in trace
        # XCUIScreen encodes the two horizontal directions in the EXIF tags.
        assert {Image.open(out / (side + ".png")).getexif().get(274)
                for side in ("device-left", "device-right")} == {6, 8}
    elif test == "Scenes":
        export_scenes(out)
        assert trace.count(" return selector ") == 6
        first, second = trace.split(" pause selector ", 1)
        verify("Scenes", first)
        verify("Scenes", second)
        if runner.backend == "cpu":
            # Keep every device frame and timestamp from the native H.264 stream.
            subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", path, "-c:v", "copy",
                            "-movflags", "+faststart", out / "navigation.mp4"], check=True)
    else:
        verify(test, trace)


if __name__ == "__main__":
    runner = Runner("ios", sys.argv[1], os.getenv("MDB_M46_BACKEND", "cpu"))
    runner.install()
    for test in sys.argv[2:] or ["Scenes", "Transitions", "Lifecycle"]:
        exercise(runner, test)
