# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Summarize per-frame timings separately from full process costs."""
from capture import OUT
import json
from statistics import median
from math import ceil


def summarize(path):
    trials = json.loads(path.read_text())
    for name, result in trials.items():
        draw, end, blocks, allocated = zip(*result["samples"][30:])
        usage = result["usage"]
        times = {x.split()[0]: float(x.split()[1]) for x in usage if x.startswith(("real ", "user ", "sys "))}
        rss = int(next(line.split()[0] for line in usage if "maximum resident set" in line))
        cpu = (times["user"] + times["sys"]) * 100 / times["real"]
        values = []
        for data in [draw, end]:
            p95 = sorted(data)[ceil(.95*len(data))-1]
            values.append(f"{median(data)/1e6:.2f} / {p95/1e6:.2f}")
        yield name, values, cpu, rss / 2**20, median(blocks), median(allocated)/2**20


report = """# M4.5 frame cost on macOS arm64

Each row is one Release process running 210 real SDL2 / CPU / Skia callbacks
at 2× backing resolution with the same 30 Hz simulation ticks. The first
30 frames warm up the process. Each pair below shows the median and nearest-rank
95th percentile of the remaining 180 frames in milliseconds. Lower is faster.

**Draw** starts immediately before Magic acquisition and stops after Doodle
completion, before Magic presentation. **Presented** includes the subsequent
Magic end call and any presentation wait. Neither includes the host event loop,
simulation update, pixel recording or encoding. Run without MDB_PIXELS.

| Scene and language | Revision | Draw ms | Presented ms | CPU | Peak RSS MiB | Live blocks | Live MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
"""
for before, after in zip(summarize(OUT/"before.json"), summarize(OUT/"after.json"), strict=True):
    assert before[0] == after[0]
    for version, (name, values, cpu, rss, blocks, heap) in zip(("Before","After"),(before,after)):
        report += f"| {name} | {version} | {values[0]} | {values[1]} | {cpu:.0f}% | {rss:.1f} | {blocks:.0f} | {heap:.1f} |\n"
report += """
## Interpretation

CPU is user plus system time divided by elapsed process time from macOS
/usr/bin/time -lp, including startup, GC, sampling and shutdown. One busy core
is 100%. Peak resident set size (RSS) includes the JVM and loaded libraries.
Live blocks and bytes are medians of malloc_zone_statistics snapshots after
presentation. They include platform overhead and omit Java object counts.
They cannot measure allocation churn, prove leak freedom or establish a
device frame budget. Each trial is a single run subject to scheduling noise.

Reproduce with scripts/m45/measure.py at the baseline instrumentation commit
5f8d6a4 and at the final sources. Use before or after as the argument in the
corresponding checkout. Each raw JSON row contains draw ns, presented ns,
live malloc blocks and bytes. Quotes uses a stationary list or settled Coffee
sheet. Dashboard starts 33 seconds into Normal, and Gallery starts at zero.
Both animated scenes advance by 209/30 seconds. Use the same Mac, display,
power configuration and JDK for both runs.
"""

# Keep the dated review separate from any future machine's results.
report += """
## Recorded review on 13 December 2026

The recorded trials used an Apple M1 Pro, macOS 27.2.1, Zulu 17.0.12,
SDL2 2.32.8 and Skia 158dc9d7 r8. The table above is regenerated from local
JSON. The observations below describe the checked-in run.

* A settled Coffee sheet drew in 5.12 ms median in C and 3.14 ms in Java,
  down from 8.20 and 8.68. The sheet avoids rendering hidden rows and
  restricts its shadow. The list improved in both medians. The Java list
  draw p95 rose slightly from 5.73 to 5.88 ms.
* Dashboard draw medians moved from 4.82 to 4.02 ms in C and 2.77 to 4.70
  ms in Java. The Java draw p95 fell from 6.46 to 5.90 ms. The intermediate
  run in before-history-cache.json measured 4.77 / 6.12 ms for Java and
  3.45 / 5.22 ms for C. Reusing the 241-point trace between samples removes
  repeated geometry work. The timings do not establish a speedup due to
  caching. The full C and Java Dashboard recordings and 20 stills were
  byte-identical after this change.
* Gallery draws more layers and real clipped bands. Its medians rose by
  0.38 ms in C and 1.22 ms in Java. Draw p95 fell in both languages. Java
  CPU use fell from 51% to 35% while peak RSS grew by 2 MiB. Median live
  malloc blocks increased from 71,066 to 80,362. The corresponding median
  live storage changed from 53.0 to 53.2 MiB.
* The final eight presented p95 values range from 6.45 to 10.45 ms.
  Nothing here establishes end-to-end latency, refresh stability, physical
  embedded performance or a sustained mobile power budget.

## Resource behavior

The C renderer owns a bounded 128-entry text layout cache. Java retains
up to 128 measured advances and caches formatted prices. The Gallery
reuses contours and bands. Dashboard stores 61 pressure samples and
reuses area and stroke arrays. Its C arrays require 725 two-float points
per demo object. The Java bridge still converts text and polygon arguments.
The real host, graphics stack and JVM can allocate during rendering.
"""
(OUT/"performance.md").write_text(report)
