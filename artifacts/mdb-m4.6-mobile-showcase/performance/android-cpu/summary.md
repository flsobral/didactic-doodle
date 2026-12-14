# Mobile release benchmark

- Platform: android
- Device: emulator-5588
- Backend: cpu
- Refresh target: 60 Hz
- Samples per run: 360 (60 warm-up discarded)

Each cell shows the median of run medians with their range in brackets.

p95, p99, and MAD columns show the median of those per-run statistics.

| Scene | Metric | Median [run range] | p95 / p99 | MAD | Outliers | Delayed frames |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| dashboard | update_ns | 1041 [1000–1083] | 1709 / 2083 | 167 | 153 | — |
| dashboard | acquire_ns | 377666 [374730–416042] | 620958 / 1052917 | 57812 | 154 | — |
| dashboard | draw_ns | 1552521 [1506542–1801500] | 3885417 / 11412833 | 169646 | 174 | — |
| dashboard | present_ns | 3738062 [3388000–4851938] | 15103667 / 17725250 | 2005750 | 612 | — |
| dashboard | interval_ns | 16808500 [16742438–17227417] | 34671084 / 36644041 | 489562 | 421 | 884 |
| dashboard | cpu_ns | 8172876 [6354646–9100542] | 17786502 / 19988627 | 4518626 | 126 | — |
| dashboard | rss_bytes | 159895552 [159760384–160034816] | 159895552 / 159895552 | 0 | 0 | — |
| dashboard | blocks | n/a [n/a–n/a] | n/a / n/a | n/a | 0 | — |
| dashboard | live_bytes | 37194784 [37190392–37212192] | 37283488 / 37283488 | 81896 | 0 | — |
| dashboard | startup_ns | 548349750 [440367875–622358834] | 548349750 / 548349750 | 0 | 0 | — |
| gallery | update_ns | 709 [625–750] | 1000 / 1208 | 124 | 69 | — |
| gallery | acquire_ns | 382416 [370354–393166] | 627667 / 791583 | 58771 | 143 | — |
| gallery | draw_ns | 2682146 [2562812–2738104] | 7955667 / 15821000 | 179958 | 202 | — |
| gallery | present_ns | 3668729 [2372479–4164521] | 13428250 / 15567584 | 1924562 | 618 | — |
| gallery | interval_ns | 16820938 [16805562–16979270] | 34432375 / 37233500 | 601166 | 422 | 923 |
| gallery | cpu_ns | 9311396 [6125750–9948751] | 17778543 / 20358708 | 4652124 | 287 | — |
| gallery | rss_bytes | 159686656 [159436800–160161792] | 159686656 / 159686656 | 0 | 0 | — |
| gallery | blocks | n/a [n/a–n/a] | n/a / n/a | n/a | 0 | — |
| gallery | live_bytes | 36587080 [36578072–36709216] | 36591120 / 36591120 | 4040 | 90 | — |
| gallery | startup_ns | 469873750 [362975542–624605208] | 469873750 / 469873750 | 0 | 0 | — |
| quotes | update_ns | 708 [625–791] | 1042 / 1209 | 124 | 115 | — |
| quotes | acquire_ns | 432063 [405687–457667] | 752250 / 1285042 | 55563 | 224 | — |
| quotes | draw_ns | 1557396 [1513730–1670270] | 3717458 / 8712292 | 138980 | 210 | — |
| quotes | present_ns | 3473562 [2805104–4643166] | 12350083 / 14681041 | 1666104 | 567 | — |
| quotes | interval_ns | 17190812 [16749584–32447833] | 34915167 / 36761375 | 1227542 | 440 | 1065 |
| quotes | cpu_ns | 7554438 [6292478–10339499] | 15969958 / 18453792 | 3747396 | 98 | — |
| quotes | rss_bytes | 162078720 [161910784–162516992] | 162078720 / 162078720 | 0 | 0 | — |
| quotes | blocks | n/a [n/a–n/a] | n/a / n/a | n/a | 0 | — |
| quotes | live_bytes | 38314336 [38309808–38320480] | 38320448 / 38320448 | 4344 | 0 | — |
| quotes | startup_ns | 437279751 [429903292–647797583] | 437279751 / 437279751 | 0 | 0 | — |

Timing and memory values are in the units named by each CSV column. `blocks` and `live_bytes` exclude unavailable (`-1`) samples. Delayed frames have `interval_ns` above the configured refresh budget. Outliers use a robust three-MAD threshold and are counted in each run JSON.
