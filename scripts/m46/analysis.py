# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Recompute the performance tables from the original app and JVM samples."""
from pathlib import Path
from statistics import median
import csv
import json
from benchmark import SCENES, metric_stats, read_csv, validate_rows

root = Path("artifacts/mdb-m4.6-mobile-showcase")
rows = []
for platform in ("android", "ios"):
    for scene in SCENES:
        for n in range(1, 6):
            file = root / "performance" / (platform + "-cpu") / f"{scene}-run-{n:02d}.csv"
            data = validate_rows(read_csv(file), "cpu", scene)[60:]
            def samples(key):
                return [row[key] for row in data]
            costs = metric_stats(samples("draw_ns"))
            interval = samples("interval_ns")
            rows.append(dict(platform=platform, scene=scene, run=n,
                **{key + "_ms": round(costs[key] / 1e6, 5) for key in ("median", "p95", "p99", "mad")},
                cpu_percent=round(sum(samples("cpu_ns")) / sum(interval) * 100, 2),
                max_rss_mib=round(max(samples("rss_bytes")) / 2**20, 2),
                median_heap_mib=round(median(samples("live_bytes")) / 2**20, 2),
                over_25ms=sum(i > 25000000 for i in interval),
                worst_gap_ms=round(max(interval) / 1e6, 3),
                first_ms=round(data[0]["startup_ns"] / 1e6, 3)))
        runs = rows[-5:]
        print(platform, scene, *[round(median(r[key] for r in runs), 3)
              for key in ("median_ms", "p95_ms", "p99_ms", "cpu_percent",
                          "max_rss_mib", "median_heap_mib", "first_ms")],
              sum(r["over_25ms"] for r in runs), max(r["worst_gap_ms"] for r in runs))
with (root / "performance/runs.csv").open("w", newline="") as f:
    writer = csv.DictWriter(f, fieldnames=rows[0], lineterminator="\n")
    writer.writeheader()
    writer.writerows(rows)

desktop = {}
for state in ("dashboard-33", "gallery-0"):
    for revision in ("old", "current"):
        name = revision + "-" + state
        def load(suffix):
            return json.loads((root / "desktop" / f"{name}-{suffix}.json").read_text())
        runs = []
        for n in range(5):
            data = load(n)
            assert len(data) == 360
            runs.append({key: metric_stats([r[col] / 1e6 for r in data[60:]])
                         for col, key in enumerate(["draw_ms", "including_present_ms"])})
        calls = load("polygon")
        totals = [round(sum(v) / 360, 2) for v in zip(*calls)]
        desktop[name] = dict(runs=runs, calls_per_frame=len(calls)/360,
                             per_frame=dict(zip(["points", "temporary_ns", "transfer_ns",
                                                "conversion_ns", "submission_ns"], totals)))
        print(name, *[round(median(r["draw_ms"][key] for r in runs), 3)
                      for key in ("median", "p95", "p99")], len(calls)/360, totals)
(root / "desktop/analysis.json").write_text(json.dumps(desktop, indent=2) + "\n")
