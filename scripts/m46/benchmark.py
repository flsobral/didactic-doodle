# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Collect reproducible release frame timings from Android or iOS devices."""

from __future__ import annotations

import argparse
import csv
import datetime as dt
import json
import math
from pathlib import Path
import platform as py_platform
import shutil
import statistics
import subprocess
import sys
import time
from typing import Callable


PACKAGE = "com.amalgam.mdb.showcase"
ANDROID_ACTIVITY = "com.amalgam.mdb.showcase.ShowcaseActivity"
CSV_NAME = "benchmark.csv"
FRAME_COUNT = 360
WARMUP_FRAMES = 60
FIELDS = (
    "backend", "scene", "width", "height", "frame", "update_ns",
    "acquire_ns", "draw_ns", "present_ns", "interval_ns", "cpu_ns",
    "rss_bytes", "blocks", "live_bytes", "startup_ns",
)
METRICS = (
    "update_ns", "acquire_ns", "draw_ns", "present_ns", "interval_ns",
    "cpu_ns", "rss_bytes", "blocks", "live_bytes", "startup_ns",
)
SCENES = ("dashboard", "gallery", "quotes")
BACKENDS = ("cpu", "opengl", "metal", "vulkan")


class BenchmarkError(RuntimeError):
    """Raised when the device run or its output is incomplete or inconsistent."""


def run_command(args: list[str], *, timeout: float = 30, check: bool = True,
                capture_output: bool = True) -> subprocess.CompletedProcess[str]:
    proc = subprocess.run(args, text=True, capture_output=capture_output,
                          timeout=timeout)
    if check and proc.returncode:
        raise BenchmarkError(
            f"command failed ({proc.returncode}): {' '.join(args)}\n"
            f"{(proc.stderr or '')[-2000:]}"
        )
    return proc


def adb(device: str, *args: str, timeout: float = 30,
        check: bool = True) -> subprocess.CompletedProcess[str]:
    return run_command(["adb", "-s", device, *args], timeout=timeout, check=check)


def simctl(*args: str, timeout: float = 30,
           check: bool = True) -> subprocess.CompletedProcess[str]:
    return run_command(["xcrun", "simctl", *args], timeout=timeout, check=check)


def app_csv_path(platform: str, device: str) -> str:
    if platform == "android":
        return "/data/user/0/" + PACKAGE + "/files/benchmark.csv"
    return str(Path(simctl("get_app_container", device, PACKAGE, "data").stdout.strip())
               / "Documents" / CSV_NAME)


def clear_app_csv(platform: str, device: str) -> None:
    """Remove old output before starting, so a prior run can never pass validation."""
    if platform == "android":
        adb(device, "shell", "am", "force-stop", PACKAGE)
        # run-as works for the debuggable Release build used by this showcase.
        adb(device, "shell", "run-as", PACKAGE, "rm", "-f", "files/" + CSV_NAME)
    else:
        simctl("terminate", device, PACKAGE, check=False)
        path = Path(app_csv_path(platform, device))
        path.unlink(missing_ok=True)


def launch(platform: str, device: str, scene: str) -> None:
    if platform == "android":
        from rotation import rotate
        rotate(device, scene != "quotes")
        adb(device, "shell", "am", "start", "-W", "-n",
            PACKAGE + "/" + ANDROID_ACTIVITY,
            "--es", "scene", scene, "--es", "benchmark", "1", timeout=45)
    else:
        orientation = "portrait" if scene == "quotes" else "landscape"
        simctl("launch", device, PACKAGE, "-scene", scene, "-benchmark", "1", "-orientation", orientation,
               timeout=45)


def fetch_app_csv(platform: str, device: str, remote_path: str, destination: Path) -> None:
    if platform == "android":
        proc = run_command(["adb", "-s", device, "exec-out", "run-as", PACKAGE,
                            "cat", "files/" + CSV_NAME], timeout=30, check=False)
        if proc.returncode:
            raise BenchmarkError("Android benchmark.csv is not readable via run-as")
        destination.write_text(proc.stdout, encoding="utf-8", newline="")
    else:
        shutil.copyfile(remote_path, destination)


def wait_for_csv(platform: str, device: str, remote_path: str, destination: Path,
                 timeout: float = 240, poll: float = 1.0) -> list[dict[str, str]]:
    deadline = time.monotonic() + timeout
    last_error = "benchmark output has not appeared"
    while time.monotonic() < deadline:
        try:
            fetch_app_csv(platform, device, remote_path, destination)
            rows = read_csv(destination)
            if len(rows) > FRAME_COUNT:
                raise BenchmarkError(f"expected {FRAME_COUNT} rows, found more")
            if len(rows) == FRAME_COUNT:
                validate_rows(rows)
                return rows
            last_error = f"waiting for {FRAME_COUNT} rows (currently {len(rows)})"
        except (OSError, csv.Error, BenchmarkError) as exc:
            last_error = str(exc)
        time.sleep(poll)
    raise BenchmarkError(f"timed out waiting for complete benchmark.csv: {last_error}")


def read_csv(path: Path) -> list[dict[str, str]]:
    with path.open(newline="", encoding="utf-8") as stream:
        reader = csv.DictReader(stream)
        if tuple(reader.fieldnames or ()) != FIELDS:
            raise BenchmarkError(f"unexpected CSV header: {reader.fieldnames!r}")
        rows = list(reader)
        if any(None in row for row in rows):
            raise BenchmarkError("CSV row has extra fields")
        if any(any(row.get(field) in (None, "") for field in FIELDS) for row in rows):
            raise BenchmarkError("CSV contains an incomplete row")
        return rows


def validate_rows(rows: list[dict[str, str]], backend: str | None = None,
                  scene: str | None = None) -> list[dict[str, int | str]]:
    if len(rows) != FRAME_COUNT:
        raise BenchmarkError(f"expected exactly {FRAME_COUNT} rows, got {len(rows)}")
    result: list[dict[str, int | str]] = []
    for index, row in enumerate(rows):
        if row["frame"] != str(index):
            raise BenchmarkError(f"frame sequence mismatch at row {index}: {row['frame']!r}")
        if backend and row["backend"] != backend:
            raise BenchmarkError(f"backend mismatch at frame {index}")
        if scene and row["scene"] != scene:
            raise BenchmarkError(f"scene mismatch at frame {index}")
        if not row["backend"] or not row["scene"]:
            raise BenchmarkError(f"missing backend or scene at frame {index}")
        parsed: dict[str, int | str] = {"backend": row["backend"], "scene": row["scene"]}
        for field in FIELDS:
            if field in ("backend", "scene"):
                continue
            try:
                value = int(row[field])
            except ValueError as exc:
                raise BenchmarkError(f"non-integer {field} at frame {index}") from exc
            if field in ("width", "height") and value <= 0:
                raise BenchmarkError(f"invalid {field} at frame {index}")
            if field in METRICS and field not in ("blocks", "live_bytes") and value < 0:
                raise BenchmarkError(f"negative {field} at frame {index}")
            if field in ("blocks", "live_bytes") and value < -1:
                raise BenchmarkError(f"invalid unavailable sentinel for {field}")
            parsed[field] = value
        result.append(parsed)
    for field in ("backend", "scene", "width", "height"):
        if len({row[field] for row in result}) != 1:
            raise BenchmarkError(f"{field} changes within one run")
    first = result[0]
    if (first["width"] > first["height"]) != (first["scene"] != "quotes"):
        raise BenchmarkError("unexpected scene orientation")
    return result


def percentile(values: list[float], p: float) -> float:
    """Nearest-rank percentile, matching the M4.5 report convention."""
    if not values:
        raise ValueError("percentile requires values")
    ordered = sorted(values)
    return ordered[max(0, math.ceil(p * len(ordered)) - 1)]


def metric_stats(values: list[int | float]) -> dict[str, float | int | None]:
    usable = [float(v) for v in values if v >= 0]
    if not usable:
        return {"samples": 0, "median": None, "p95": None, "p99": None,
                "mad": None, "outliers": 0}
    med = statistics.median(usable)
    mad = statistics.median(abs(v - med) for v in usable)
    # A perfectly flat signal still has a useful zero-MAD outlier rule: every
    # non-median sample is a deviation.
    outliers = sum(abs(v - med) > 3 * mad for v in usable) if mad else sum(v != med for v in usable)
    return {"samples": len(usable), "median": med, "p95": percentile(usable, .95),
            "p99": percentile(usable, .99), "mad": mad, "outliers": outliers}


def summarize_run(rows: list[dict[str, int | str]], hz: int) -> dict:
    measured = rows[WARMUP_FRAMES:]
    budget = 1_000_000_000 / hz
    metrics = {field: metric_stats([int(row[field]) for row in measured])
               for field in METRICS}
    intervals = [int(row["interval_ns"]) for row in measured]
    metrics["interval_ns"]["delayed_frames"] = sum(value > budget for value in intervals)
    metrics["interval_ns"]["frame_budget_ns"] = budget
    return {
        "frames": len(rows), "discarded_warmup_frames": WARMUP_FRAMES,
        "measured_frames": len(measured), "refresh_hz": hz,
        "frame_budget_ns": budget,
        "dimensions": {"width": rows[0]["width"], "height": rows[0]["height"]},
        "metrics": metrics,
    }


def summarize_across_runs(runs: list[dict], hz: int) -> dict:
    result: dict[str, dict] = {}
    for metric in METRICS:
        medians = [run["summary"]["metrics"][metric]["median"] for run in runs]
        medians = [float(value) for value in medians if value is not None]
        result[metric] = {
            "runs": len(medians),
            "median_of_run_medians": statistics.median(medians) if medians else None,
            "min_run_median": min(medians) if medians else None,
            "max_run_median": max(medians) if medians else None,
            "run_median_mad": statistics.median(
                abs(value - statistics.median(medians)) for value in medians
            ) if medians else None,
        }
    delayed = sum(run["summary"]["metrics"]["interval_ns"].get("delayed_frames", 0)
                  for run in runs)
    return {"refresh_hz": hz, "metrics": result, "delayed_frames_total": delayed}


def device_metadata(platform: str, device: str, backend: str) -> dict:
    info: dict[str, str | int] = {"platform": platform, "device_id": device,
                                  "backend": backend, "host_platform": py_platform.platform(),
                                  "python": sys.version.split()[0],
                                  "collected_at_utc": dt.datetime.now(dt.timezone.utc).isoformat()}
    if platform == "android":
        for key, prop in (("model", "ro.product.model"), ("release", "ro.build.version.release"),
                          ("sdk", "ro.build.version.sdk")):
            info[key] = adb(device, "shell", "getprop", prop).stdout.strip()
    else:
        inventory = json.loads(simctl("list", "devices", "--json").stdout)
        info["simulator_device"] = device
        for runtime, devices in inventory.get("devices", {}).items():
            for entry in devices:
                if entry.get("udid") == device:
                    info["simulator_name"] = entry.get("name", "")
                    info["simulator_runtime"] = runtime
                    info["simulator_state"] = entry.get("state", "")
                    break
    return info


def interleaved_scenes(scenes: list[str], runs: int) -> list[tuple[int, str]]:
    # Rotate scene order on every pass, making time/order bias less likely to
    # consistently favor a particular scene while retaining independent launches.
    return [(run_index, scenes[(offset + run_index) % len(scenes)])
            for run_index in range(runs) for offset in range(len(scenes))]


def collect(args: argparse.Namespace, command: Callable = run_command) -> Path:
    out = Path(args.out).expanduser().resolve()
    out.mkdir(parents=True, exist_ok=True)
    # Probe required tools and connected target before making run artifacts.
    if args.platform == "android":
        command(["adb", "-s", args.device, "get-state"], timeout=20)
    else:
        command(["xcrun", "simctl", "list", "devices"], timeout=30)
    metadata = device_metadata(args.platform, args.device, args.backend)
    metadata.update({"runs_per_scene": args.runs, "scenes": args.scenes,
                     "refresh_hz": args.hz, "frames_per_run": FRAME_COUNT,
                     "discarded_warmup_frames": WARMUP_FRAMES,
                     "release_build_required": True})
    (out / "metadata.json").write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")

    grouped: dict[str, list[dict]] = {scene: [] for scene in args.scenes}
    records = interleaved_scenes(args.scenes, args.runs)
    for ordinal, (run_index, scene) in enumerate(records, 1):
        run_name = f"{scene}-run-{run_index + 1:02d}"
        print(f"[{ordinal}/{len(records)}] {run_name}", flush=True)
        clear_app_csv(args.platform, args.device)
        launch(args.platform, args.device, scene)
        csv_path = out / f"{run_name}.csv"
        rows = wait_for_csv(args.platform, args.device, app_csv_path(args.platform, args.device),
                            csv_path)
        validated = validate_rows(rows, args.backend, scene)
        summary = summarize_run(validated, args.hz)
        record = {"run": run_name, "csv": csv_path.name, "summary": summary}
        grouped[scene].append(record)
        (out / f"{run_name}.json").write_text(json.dumps(record, indent=2) + "\n", encoding="utf-8")

    report = {scene: {"runs": grouped[scene],
                      "across_runs": summarize_across_runs(grouped[scene], args.hz)}
              for scene in args.scenes}
    (out / "summary.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    (out / "summary.md").write_text(render_markdown(metadata, report), encoding="utf-8")
    return out


def render_markdown(metadata: dict, report: dict) -> str:
    lines = ["# Mobile release benchmark", "",
             f"- Platform: {metadata['platform']}",
             f"- Device: {metadata['device_id']}",
             f"- Backend: {metadata['backend']}",
             f"- Refresh target: {metadata['refresh_hz']} Hz",
             f"- Samples per run: {FRAME_COUNT} ({WARMUP_FRAMES} warm-up discarded)", ""]
    lines.extend(["Each cell shows the median of run medians with their range in brackets.", "",
                  "p95, p99, and MAD columns show the median of those per-run statistics.", "",
                  "| Scene | Metric | Median [run range] | p95 / p99 | MAD | Outliers | Delayed frames |",
                  "| --- | --- | ---: | ---: | ---: | ---: | ---: |"])
    show = METRICS
    for scene, data in report.items():
        runs = data["runs"]
        for metric in show:
            across = data["across_runs"]["metrics"][metric]
            p95s = [run["summary"]["metrics"][metric]["p95"] for run in runs
                    if run["summary"]["metrics"][metric]["p95"] is not None]
            p99s = [run["summary"]["metrics"][metric]["p99"] for run in runs
                    if run["summary"]["metrics"][metric]["p99"] is not None]
            mads = [run["summary"]["metrics"][metric]["mad"] for run in runs
                    if run["summary"]["metrics"][metric]["mad"] is not None]
            outliers = sum(run["summary"]["metrics"][metric]["outliers"] for run in runs)
            p95 = statistics.median(p95s) if p95s else None
            p99 = statistics.median(p99s) if p99s else None
            mad = statistics.median(mads) if mads else None
            median = across["median_of_run_medians"]
            lo, hi = across["min_run_median"], across["max_run_median"]
            delayed = sum(run["summary"]["metrics"]["interval_ns"]["delayed_frames"]
                          for run in runs) if metric == "interval_ns" else "—"
            lines.append(f"| {scene} | {metric} | {fmt(median)} [{fmt(lo)}–{fmt(hi)}] | "
                         f"{fmt(p95)} / {fmt(p99)} | {fmt(mad)} | {outliers} | {delayed} |")
    lines.extend(["", "Timing and memory values are in the units named by each CSV column. "
                  "`blocks` and `live_bytes` exclude unavailable (`-1`) samples. "
                  "Delayed frames have `interval_ns` above the configured refresh budget. "
                  "Outliers use a robust three-MAD threshold and are counted in each run JSON.", ""])
    return "\n".join(lines)


def fmt(value) -> str:
    return "n/a" if value is None else f"{value:.0f}"


def parse_args(argv: list[str] | None = None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--platform", required=True, choices=("android", "ios"))
    parser.add_argument("--backend", required=True, choices=BACKENDS)
    parser.add_argument("--device", required=True, help="adb serial or simctl UDID")
    parser.add_argument("--runs", type=int, default=5, help="independent launches per scene")
    parser.add_argument("--scenes", nargs="+", choices=SCENES, default=list(SCENES))
    parser.add_argument("--out", required=True, help="directory for raw runs and reports")
    parser.add_argument("--hz", type=int, default=60, help="target refresh rate")
    args = parser.parse_args(argv)
    if args.runs < 1 or args.hz < 1:
        parser.error("--runs and --hz must be positive")
    if len(set(args.scenes)) != len(args.scenes):
        parser.error("--scenes cannot contain duplicates")
    return args


def main(argv: list[str] | None = None) -> int:
    args = parse_args(argv)
    try:
        out = collect(args)
    except (BenchmarkError, OSError, subprocess.SubprocessError) as exc:
        print(f"benchmark failed: {exc}", file=sys.stderr)
        return 1
    print(f"Benchmark artifacts: {out}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
