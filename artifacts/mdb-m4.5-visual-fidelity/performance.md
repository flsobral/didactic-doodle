# M4.5 frame cost on macOS arm64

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
| c-quotes-list | Before | 4.05 / 5.57 | 6.69 / 9.76 | 32% | 126.0 | 59444 | 20.5 |
| c-quotes-list | After | 3.41 / 5.19 | 5.84 / 8.53 | 30% | 126.5 | 59999 | 20.8 |
| java-quotes-list | Before | 4.43 / 5.73 | 6.77 / 9.28 | 38% | 187.5 | 72601 | 52.2 |
| java-quotes-list | After | 2.18 / 5.88 | 3.78 / 9.13 | 33% | 166.9 | 74221 | 45.8 |
| c-quotes-coffee-open | Before | 8.20 / 9.10 | 9.37 / 10.33 | 41% | 126.5 | 59767 | 20.8 |
| c-quotes-coffee-open | After | 5.12 / 7.65 | 6.50 / 10.26 | 32% | 126.5 | 59887 | 20.9 |
| java-quotes-coffee-open | Before | 8.68 / 9.64 | 9.86 / 10.91 | 48% | 171.0 | 75840 | 52.5 |
| java-quotes-coffee-open | After | 3.14 / 8.22 | 4.45 / 10.45 | 36% | 167.5 | 78648 | 46.1 |
| c-dashboard-33 | Before | 4.82 / 6.61 | 6.86 / 10.12 | 33% | 130.3 | 59850 | 22.7 |
| c-dashboard-33 | After | 4.02 / 5.36 | 6.96 / 8.69 | 33% | 130.9 | 60594 | 23.2 |
| java-dashboard-33 | Before | 2.77 / 6.46 | 4.36 / 9.04 | 37% | 169.6 | 71972 | 47.8 |
| java-dashboard-33 | After | 4.70 / 5.90 | 7.64 / 9.10 | 38% | 170.2 | 72960 | 48.3 |
| c-gallery-0 | Before | 2.78 / 5.77 | 5.18 / 9.06 | 32% | 145.7 | 59441 | 28.0 |
| c-gallery-0 | After | 3.16 / 4.79 | 5.13 / 7.08 | 31% | 145.9 | 60124 | 28.4 |
| java-gallery-0 | Before | 2.35 / 5.64 | 4.30 / 8.35 | 51% | 183.8 | 71066 | 53.0 |
| java-gallery-0 | After | 3.57 / 4.62 | 5.47 / 6.45 | 35% | 185.8 | 80362 | 53.2 |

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
