# Mobile release benchmark

- Platform: ios
- Device: 496E72BA-E151-43C7-836D-03B12BB09265
- Backend: cpu
- Refresh target: 60 Hz
- Samples per run: 360 (60 warm-up discarded)

Each cell shows the median of run medians with their range in brackets.

p95, p99, and MAD columns show the median of those per-run statistics.

| Scene | Metric | Median [run range] | p95 / p99 | MAD | Outliers | Delayed frames |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| dashboard | update_ns | 1000 [0–1000] | 1000 / 1000 | 0 | 709 | — |
| dashboard | acquire_ns | 257000 [244000–281500] | 375000 / 498000 | 24000 | 177 | — |
| dashboard | draw_ns | 1766000 [1736000–1836000] | 2190000 / 2547000 | 71500 | 205 | — |
| dashboard | present_ns | 266500 [261500–272500] | 328000 / 372000 | 23500 | 62 | — |
| dashboard | interval_ns | 16666500 [16666000–16667000] | 16701000 / 16750000 | 8500 | 182 | 748 |
| dashboard | cpu_ns | 5165000 [5104500–5504500] | 6051000 / 7118000 | 206500 | 157 | — |
| dashboard | rss_bytes | 233979904 [231456768–234078208] | 233979904 / 233979904 | 0 | 150 | — |
| dashboard | blocks | 31905 [31724–32009] | 32107 / 32107 | 174 | 150 | — |
| dashboard | live_bytes | 29500736 [29492848–29512080] | 29769360 / 29769360 | 267664 | 0 | — |
| dashboard | startup_ns | 162029000 [126777000–250705000] | 162029000 / 162029000 | 0 | 0 | — |
| gallery | update_ns | 0 [0–0] | 1000 / 1000 | 0 | 576 | — |
| gallery | acquire_ns | 264000 [234000–280000] | 435000 / 546000 | 28000 | 235 | — |
| gallery | draw_ns | 3081500 [2987000–3141000] | 3468000 / 3621000 | 96500 | 153 | — |
| gallery | present_ns | 258000 [238000–268000] | 318000 / 367000 | 18500 | 109 | — |
| gallery | interval_ns | 16667000 [16666000–16668000] | 16692000 / 16710000 | 8000 | 147 | 755 |
| gallery | cpu_ns | 6532000 [6297500–6705500] | 7216000 / 7811000 | 214000 | 114 | — |
| gallery | rss_bytes | 233799680 [226918400–245940224] | 233799680 / 233799680 | 0 | 120 | — |
| gallery | blocks | 30772 [30330–31623] | 30904 / 30904 | 76 | 150 | — |
| gallery | live_bytes | 27152952 [27119904–27167528] | 27161984 / 27161984 | 6512 | 240 | — |
| gallery | startup_ns | 191204000 [141654000–1192726000] | 191204000 / 191204000 | 0 | 0 | — |
| quotes | update_ns | 0 [0–0] | 1000 / 1000 | 0 | 550 | — |
| quotes | acquire_ns | 280000 [254000–316500] | 442000 / 629000 | 25000 | 248 | — |
| quotes | draw_ns | 1874500 [1828500–1961000] | 2191000 / 2602000 | 48500 | 194 | — |
| quotes | present_ns | 294500 [273500–313000] | 351000 / 477000 | 17500 | 132 | — |
| quotes | interval_ns | 16666500 [16666000–16668000] | 16695000 / 16724000 | 8500 | 197 | 758 |
| quotes | cpu_ns | 5628500 [5430500–5930000] | 6614000 / 8348000 | 161500 | 191 | — |
| quotes | rss_bytes | 235175936 [235044864–235323392] | 235175936 / 235175936 | 0 | 30 | — |
| quotes | blocks | 30771 [30481–30818] | 30906 / 30906 | 90 | 0 | — |
| quotes | live_bytes | 28675376 [28671840–28685136] | 28684016 / 28684016 | 5760 | 420 | — |
| quotes | startup_ns | 147567000 [127963000–188086000] | 147567000 / 147567000 | 0 | 0 | — |

Timing and memory values are in the units named by each CSV column. `blocks` and `live_bytes` exclude unavailable (`-1`) samples. Delayed frames have `interval_ns` above the configured refresh budget. Outliers use a robust three-MAD threshold and are counted in each run JSON.
