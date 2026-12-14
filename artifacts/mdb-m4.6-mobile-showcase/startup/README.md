<!--
SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
SPDX-License-Identifier: LGPL-2.1-only
-->

# Native startup and first visible artwork

All 18 process launches reached the requested Magic backend, submitted and showed Gallery at its circular start. Each row gives medians of three runs in ms. Surface, context, draw, present and first refer to application time. Visible is a coarse host upper bound including the launch tool and screenshot overhead. Raw launch records and samples are linked below.

| Variant | Surface ready | Context | First draw | Present | First submission | Visible by |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [android-cpu](android-cpu/observations.json) | 189.236 | 0.003 | 21.536 | 93.579 | 421.6 | 2659.3 |
| [android-opengl](android-opengl/observations.json) | 309.562 | 17.58 | 502.913 | 14.407 | 1003.571 | 2691.0 |
| [android-vulkan](android-vulkan/observations.json) | 295.306 | 69.546 | 356.515 | 451.26 | 1388.082 | 2649.7 |
| [ios-cpu](ios-cpu/observations.json) | 83.377 | 0.005 | 18.905 | 0.304 | 164.077 | 1375.6 |
| [ios-metal](ios-metal/observations.json) | 145.938 | 2.238 | 37.986 | 0.069 | 254.251 | 5415.3 |
| [ios-opengl](ios-opengl/observations.json) | 76.112 | 12.55 | 327.478 | 7.548 | 458.994 | 2157.0 |

Surface ready spans the Android JNI session creation or iOS main marker to the application attaching its Board surface. It includes host setup. Context includes Magic context creation, backend verification and Skia renderer creation. Deferred GPU work can occur during the first draw. First submission includes resource loading, callback delay, acquisition, binding, drawing and Magic end. The other columns are components with different start points. The first drawable can still be settling during iOS rotation. Observed landscape frames initially reported 2250 × 960 and settled at 2250 × 1146.

Run `python3 scripts/m46/startup.py ios "$sim" metal` after obtaining the matching CPU screenshot. The same script takes android or ios and a compatible backend. After stopping the previous app, launch and independently obtain device images until the central region of a 120 × 60 thumbnail matches the settled CPU screen within 7 RGB levels of mean absolute difference. Each sample gives the start and end of capture in seconds since the host launch invocation and the error. The final matching scores were all below 0.13. The matching screenshot for trial one is preserved. The OS may spend seconds starting tools, rotating, capturing and transferring the image. Do not subtract app timestamps from these host bounds to infer GPU latency. Android also records am start -W launch results. Repeated processes can benefit from cached shaders and a warm OS.

## Metal startup investigation

The independent reference app was visible at [four seconds](../reference/ios-metal.png) and [sixteen seconds](../reference/ios-metal-late.png). The first showcase Quotes launch after simulator boot took 3,375 ms from main through submission, including 2,837 ms inside draw and 6.887 ms in context setup. The [runtime log](../ios-metal/runtime.tsv) records a second Quotes launch with 851 ms draw. Conversely the three later Gallery startup probes had a 38 ms median first draw. Differences include state, cache and host load. The coarse screenshot tool took up to 6.71 s to deliver matching Gallery pixels.

For a second observation, `python3 scripts/m46/metal_video.py "$sim"` records a local simulator movie during a separate portrait launch. simctl reports when it has processed its first frame. The script aligns frame presentation timestamps to that host signal and subtracts the measured pre-launch interval. This is an estimate subject to tool and encoder delay. [Video samples](ios-metal/video.json) contain relative seconds, RGB error to the settled Metal list and spatial variation. The [original diagnostic recording](ios-metal/metal-launch.mov) includes the simulator home screen before launch. Its 312 video frames correspond in order to the 312 timestamped samples. The simctl launch command returned at 319 ms. In the application clock, first submission came 702 ms after main. In the video clock the center was white through 1.386 s, recognizable at 1.399 s and within the stricter error limit of five levels at 1.448 s. The list remained visible at 6.314 s. This capture is excluded from all benchmarks.

![Two launch frames followed by visible Quotes rows](ios-metal/transition.jpg)

A fixed early screenshot can show the launch background. Initial drawing and the OS transition both warrant attention. The test did not reproduce a permanently lost first submission or a stall requiring input. It cannot determine the historical cause, isolate shader compilation, rule out intermittent scheduling bugs or establish scan-out time. Keep the readiness check tied to actual artwork and investigate cold startup on real devices.
