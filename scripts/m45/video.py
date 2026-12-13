# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Encode the same 30 Hz demo timeline in each language, then pair by frame."""
from pathlib import Path
import json
import subprocess
import sys
import tempfile
from capture import OUT, SIZES, run

STATES = {"quotes": "quotes-list", "dashboard": "dashboard-33", "gallery": "gallery-0"}
FRAMES = 360
FONT = "examples/mdb-m4.5/demos/assets/MDB-Bold.ttf"
ENCODE = ["-an", "-c:v", "libx264", "-preset", "fast", "-crf", "16", "-pix_fmt",
          "yuv420p", "-movflags", "+faststart"]


def encode(*args):
    subprocess.run(["ffmpeg", "-loglevel", "error", "-y", *args], check=True)


def verify(path, size):
    streams = json.loads(subprocess.check_output(["ffprobe", "-v", "error", "-show_streams",
                                                  "-of", "json", path]))["streams"]
    stream, = streams
    assert (stream["width"], stream["height"]) == size
    assert stream["codec_name"] == "h264" and stream["pix_fmt"] == "yuv420p"
    assert stream["avg_frame_rate"] == "30/1" and int(stream["nb_frames"]) == FRAMES
    print(path, size, stream["duration"], flush=True)


def movies(scene, tmp):
    output = OUT / "videos"
    output.mkdir(exist_ok=True)
    w, h = SIZES[scene]
    raw = tmp / "frames"
    for lang in ("c", "java"):
        log = run(lang, STATES[scene], FRAMES, MDB_CAPTURE_LIVE="1",
                  MDB_CAPTURE_SEQUENCE=scene, MDB_PIXELS=str(raw))
        assert f"pixels {w} {h} bgra" in log and raw.stat().st_size == w*h*4*FRAMES, log
        encode("-f", "rawvideo", "-pixel_format", "bgra", "-video_size", f"{w}x{h}",
               "-framerate", "30", "-i", raw, "-c:v", "ffv1", tmp / f"{lang}.mkv")
        raw.unlink()
    clean = output / f"{scene}.mp4"
    encode("-i", tmp / "c.mkv", *ENCODE, clean)
    verify(clean, (w, h))
    paired = output / f"{scene}-c-java.mp4"
    width, height = (648, 1152) if scene == "quotes" else (960, 576 if scene == "dashboard" else 600)
    filters = []
    for i, label in enumerate(("C11", "Java 17")):
        filters.append(f"[{i}:v]scale={width}:{height}:flags=lanczos,pad=iw:ih+40:0:40:0x0e243d,"
                       f"drawtext=fontfile={FONT}:text='{label}':x=(w-tw)/2:y=(40-th)/2:"
                       f"fontsize=20:fontcolor=white[s{i}]")
    filters.append("[s0][s1]hstack=inputs=2")
    encode("-i", tmp / "c.mkv", "-i", tmp / "java.mkv", "-filter_complex",
           ";".join(filters), *ENCODE, paired)
    verify(paired, (width*2, height+40))


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(dir="build") as directory:
        for name in sys.argv[1:] or STATES:
            movies(name, Path(directory))
