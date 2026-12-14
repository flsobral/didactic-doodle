# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Encode the app's opt-in, pre-presentation CPU readback. No benchmark runs."""
import gzip
import json
from pathlib import Path
import shutil
import subprocess
import time
from smoke import Runner, arguments, ART, PKG, run

DESIGN = {"dashboard": (800, 480), "gallery": (960, 600), "quotes": (432, 768)}


def encode(source, scene, dest):
    dw, dh = DESIGN[scene]
    with gzip.open(source) as f:
        w, h, fmt = f.readline().decode().split()
        w, h = int(w), int(h)
        scale = min(w / dw, h / dh)
        cw, ch = round(dw * scale), round(dh * scale)
        video = dest / (scene + ".mp4")
        cmd = ["ffmpeg", "-loglevel", "error", "-threads", "2", "-y", "-f", "rawvideo",
               "-s", f"{w}x{h}", "-pix_fmt", fmt, "-r", "30", "-i", "-", "-an",
               "-vf", f"crop={cw}:{ch},scale={dw*2}:{dh*2}:flags=lanczos,setsar=1",
               "-c:v", "libx264", "-threads", "3", "-preset", "veryfast", "-crf", "15",
               "-pix_fmt", "yuv420p", "-movflags", "+faststart", video]
        with subprocess.Popen(cmd, stdin=subprocess.PIPE) as encoder:
            shutil.copyfileobj(f, encoder.stdin, 1024 * 1024)
        assert encoder.returncode == 0
    if scene == "gallery":
        run("ffmpeg", "-y", "-loglevel", "error", "-i", video, "-frames:v", "240",
            "-an", "-c:v", "libx264", "-threads", "3", "-crf", "15", "-pix_fmt", "yuv420p",
            "-movflags", "+faststart", dest / "gallery-loop.mp4")
    return dict(scene=scene, framebuffer=[w, h], crop=[cw, ch], format=fmt)


def capture(r, scene, dest):
    r.rotate(scene != "quotes")
    r.launch(scene, movie=True)
    for _ in range(360):
        log = r.read("showcase.log")
        if b"error-" in log:
            raise RuntimeError(log)
        if b"complete" in log:
            break
        time.sleep(1)
    else:
        raise RuntimeError("missing movie completion")
    r.stop()
    if r.android:
        path = Path("build/m46/movie.gz")
        with path.open("wb") as f:
            subprocess.run(["adb", "-s", r.device, "exec-out", "run-as", PKG,
                            "cat", "files/movie.gz"], stdout=f, check=True)
    else:
        path = r.docs / "movie.gz"
    result = encode(path, scene, dest)
    r.clear("movie.gz")
    if r.android:
        path.unlink()
    return result


if __name__ == "__main__":
    a = arguments()
    assert a.backend == "cpu"
    r = Runner(a.platform, a.device, a.backend)
    r.install()
    dest = ART / "presentations" / a.platform
    dest.mkdir(parents=True, exist_ok=True)
    for scene in a.states or DESIGN:
        print(scene, flush=True)
        info = capture(r, scene, dest)
        (dest / f"{scene}.json").write_text(json.dumps(info) + "\n")
    r.rotate(False)
    for movie in dest.glob("*.mp4"):
        streams = json.loads(run("ffprobe", "-loglevel", "error", "-show_streams", "-of", "json", movie))["streams"]
        assert len(streams) == 1 and streams[0]["codec_name"] == "h264"
        assert streams[0]["pix_fmt"] == "yuv420p" and int(streams[0]["nb_frames"]) == (
            240 if "loop" in movie.name else 360)
