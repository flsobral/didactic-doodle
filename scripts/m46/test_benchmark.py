# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Synthetic checks for mobile benchmark collection and aggregation."""

import csv
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import benchmark


def make_rows(scene="dashboard", backend="cpu"):
    rows = []
    for frame in range(benchmark.FRAME_COUNT):
        rows.append({
            "backend": backend,
            "scene": scene,
            "width": "1080" if scene == "quotes" else "2400",
            "height": "2400" if scene == "quotes" else "1080",
            "frame": str(frame),
            "update_ns": "1000",
            "acquire_ns": "2000",
            "draw_ns": str(1_000_000 if frame != 80 else 9_000_000),
            "present_ns": "3000",
            "interval_ns": str(20_000_000 if frame == 90 else 16_000_000),
            "cpu_ns": "4000",
            "rss_bytes": "50000000",
            "blocks": "-1",
            "live_bytes": "-1",
            "startup_ns": "700000",
        })
    return rows


class BenchmarkTests(unittest.TestCase):
    def test_csv_round_trip_and_contract(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "benchmark.csv"
            rows = make_rows()
            with path.open("w", newline="", encoding="utf-8") as stream:
                writer = csv.DictWriter(stream, fieldnames=benchmark.FIELDS)
                writer.writeheader()
                writer.writerows(rows)
            parsed = benchmark.validate_rows(benchmark.read_csv(path), "cpu", "dashboard")
        self.assertEqual(len(parsed), 360)
        self.assertEqual(parsed[0]["frame"], 0)
        self.assertEqual(parsed[-1]["frame"], 359)
        self.assertEqual(parsed[0]["blocks"], -1)

    def test_rejects_incomplete_mismatched_or_nonsequential_data(self):
        with self.assertRaisesRegex(benchmark.BenchmarkError, "exactly 360"):
            benchmark.validate_rows(make_rows()[:-1])
        rows = make_rows()
        rows[17]["scene"] = "gallery"
        with self.assertRaisesRegex(benchmark.BenchmarkError, "scene changes"):
            benchmark.validate_rows(rows)
        rows = make_rows()
        rows[10]["frame"] = "11"
        with self.assertRaisesRegex(benchmark.BenchmarkError, "sequence mismatch"):
            benchmark.validate_rows(rows)
        with self.assertRaisesRegex(benchmark.BenchmarkError, "backend mismatch"):
            benchmark.validate_rows(make_rows(), "metal", "dashboard")

    def test_rejects_landscape_quotes(self):
        rows = make_rows()
        for row in rows:
            row["scene"] = "quotes"
        with self.assertRaisesRegex(benchmark.BenchmarkError, "orientation"):
            benchmark.validate_rows(rows)

    def test_warmup_is_discarded_and_delay_and_outlier_counts_are_reported(self):
        validated = benchmark.validate_rows(make_rows())
        summary = benchmark.summarize_run(validated, 60)
        self.assertEqual(summary["measured_frames"], 300)
        draw = summary["metrics"]["draw_ns"]
        self.assertEqual(draw["median"], 1_000_000)
        self.assertEqual(draw["outliers"], 1)
        self.assertEqual(summary["metrics"]["interval_ns"]["delayed_frames"], 1)
        self.assertEqual(summary["metrics"]["blocks"]["samples"], 0)

    def test_percentile_and_cross_run_dispersion(self):
        self.assertEqual(benchmark.percentile([9, 1, 5, 3], .5), 3)
        one = {"summary": {"metrics": {key: {"median": 10.0} for key in benchmark.METRICS}}}
        two = {"summary": {"metrics": {key: {"median": 14.0} for key in benchmark.METRICS}}}
        combined = benchmark.summarize_across_runs([one, two], 60)
        self.assertEqual(combined["metrics"]["draw_ns"]["median_of_run_medians"], 12)
        self.assertEqual(combined["metrics"]["draw_ns"]["run_median_mad"], 2)

    def test_scene_order_rotates_between_runs(self):
        self.assertEqual(benchmark.interleaved_scenes(["a", "b", "c"], 2),
                         [(0, "a"), (0, "b"), (0, "c"),
                          (1, "b"), (1, "c"), (1, "a")])

    def test_markdown_contains_units_and_delayed_frame_summary(self):
        metadata = {"platform": "ios", "device_id": "sim-1", "backend": "metal",
                    "refresh_hz": 60}
        summary = benchmark.summarize_run(benchmark.validate_rows(make_rows()), 60)
        run = {"summary": summary}
        report = {"dashboard": {"runs": [run],
                  "across_runs": benchmark.summarize_across_runs([run], 60)}}
        markdown = benchmark.render_markdown(metadata, report)
        self.assertIn("interval_ns", markdown)
        self.assertIn("Delayed frames", markdown)
        self.assertIn("60 Hz", markdown)


if __name__ == "__main__":
    unittest.main()
