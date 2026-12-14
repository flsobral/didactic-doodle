<!--
SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
SPDX-License-Identifier: LGPL-2.1-only
-->

# M4.6 native orientation and black margins

Local verification on 2026-12-14 against `7eabcd88044440aae521aa3711ddcf295e99a14f`. The [original qualification](../README.md) remains intact. See the [build guide](../../../examples/mdb-m4.6/README.md) for reproduction. The navigation tests open the normal selector without an orientation argument. Manual lifecycle regressions pass `free`. The separate Android direction checks also exercise fixed overrides.

## Full displays

| View | Android API 36 | iPhone 17 Simulator |
| --- | --- | --- |
| Selector · portrait | [PNG](android-cpu/selector.png) | [PNG](ios-cpu/selector.png) |
| Quotes · portrait | [PNG](android-cpu/quotes-list.png) | [PNG](ios-cpu/quotes-list.png) |
| Coffee detail · portrait | [PNG](android-cpu/quotes-coffee-open.png) | [PNG](ios-cpu/quotes-coffee-open.png) |
| Quotes menu · portrait | [PNG](android-cpu/navigation/quotes-menu.png) | [PNG](ios-cpu/navigation/menu.png) |
| Dashboard · landscape | [PNG](android-cpu/dashboard-33.png) | [PNG](ios-cpu/dashboard-33.png) |
| Return from Dashboard | [PNG](android-cpu/navigation/selector-after-dashboard.png) | [PNG](ios-cpu/navigation/selector-after-dashboard.png) |
| Gallery · landscape | [PNG](android-cpu/gallery-0.png) | [PNG](ios-cpu/gallery-0.png) |
| Return from Gallery | [PNG](android-cpu/navigation/selector-after-gallery.png) | [PNG](ios-cpu/navigation/selector-after-gallery.png) |
| Live navigation | [MP4](android-cpu/navigation/navigation.mp4) | [MP4](ios-cpu/navigation/navigation.mp4) |

The five direct launches per backend use the established comparison states. All except the selector use frozen scene time. The navigation directories contain live runs, including the menu, reset, clipping, resumed animation and return gestures. Both recordings show actual device windows. Android screenrecord fits the full display into a square encoding so both orientations remain visible. The simulator captures the physical display axes. XCTest landscape PNGs retain their orientation metadata.

## Measurement

The [pixel check](../../../scripts/m46/check_orientation.py) uses the same measured safe view as M4.6. Android portrait uses `(0,128,1080,2209)` and landscape `(128,63,2272,954)`. iOS portrait uses `(0,186,1206,2334)` and landscape `(186,0,2250,1146)`. Values give left, top, width and height in display pixels. The first iOS submission in `runtime.tsv` can precede the final safe-area resize. Measurements use the settled full-screen PNG.

For each profile the script fits 432 × 768, 800 × 480 or 960 × 600 uniformly, skips two pixels at the design boundary and checks the letterbox strips plus native surround samples away from system icons. It compares the interior without resampling to the original M4.6 screen for the same state and renderer. GPU selector comparisons use the published CPU selector because the original accelerated set did not include it. The returned selector is checked independently. Channel errors are measured on a 0–255 scale.

All **13,204,734** sampled margin pixels in 36 full-screen images were pure black. The table gives the highest mean absolute channel error of the six interiors for each renderer. The recorded comparisons include counts of pixels with a channel difference greater than 16. Small rasterization differences remain on accelerated paths.

| Profile and measurements | Margin pixels | Peak RGB channel | Highest mean error |
| --- | ---: | ---: | ---: |
| [Android CPU](android-cpu/pixels.json) | 2,612,052 | 0 | 0 |
| [Android OpenGL ES](android-opengl/pixels.json) | 2,612,052 | 0 | 0.03043 |
| [Android Vulkan](android-vulkan/pixels.json) | 2,612,052 | 0 | 0.02562 |
| [iOS CPU](ios-cpu/pixels.json) | 1,789,526 | 0 | 0 |
| [iOS OpenGL ES](ios-opengl/pixels.json) | 1,789,526 | 0 | 0.03200 |
| [iOS Metal](ios-metal/pixels.json) | 1,789,526 | 0 | 0.03148 |

## Navigation and lifecycle

The [trace audit](../../../scripts/m46/check_navigation.py) checks attachment ownership, first submissions, pause and resume state, and expected effects. Raw Android memory uses dumpsys meminfo in KiB. Native values on API 24 are private dirty pages. On API 36 they come from the Native Heap row in the App Summary. iOS uses the host simulator process resident size. Allocators, managed garbage collection and the host affect all three measurements. A short stable run cannot establish absence of leaks.

### Android

The API 36 CPU [navigation log](android-cpu/navigation/events.log) covers one recorded sequence, Home and reactivation, a second sequence, then 20 alternating Dashboard and Gallery round trips. The app opens Coffee, dismisses it with Back, switches products through the menu, returns by holding, exercises Pause, Mode, Reset and Resume, leaves Dashboard with Back and leaves Gallery by holding after clipping and tab changes. The final Back exits. The trace contains 49 attachments, first submissions and releases. Each accelerated profile completes a separate sequence with five balanced attachments.

The [20 CPU samples](android-cpu/navigation/cycles.tsv) share one PID. Native memory ranges from 43,140 to 43,748 KiB and ends at 43,356 KiB. Counts fall from nine Activities and 54 views to three and 18 after collection. The [API 24 run](android-api24/cycles.tsv) uses the legacy Back callback for Quotes and 20 additional round trips, ending at 59,060 KiB PSS, three Activities and 24 views. Its trace stops at the visible selector before teardown.

The [manual lifecycle trace](lifecycle/android-cpu/events.log) includes 20 Home cycles with Gallery clipping disabled and tab 2 selected. The [extended stress test](lifecycle/stress/stress.log) includes 21 scene returns and 80 manual rotations on the same process. It ends with one live surface after 81 first submissions. [Native heap](lifecycle/stress/memory.tsv) ends at 37,480 KiB, up 732 KiB from the first four rotations.

After that run, the emulator accelerometer was set to +9.8 and −9.8 on X with Z at 0.2. The Dashboard followed the [left cutout](lifecycle/directions/landscape-left-cutout.png) and [right cutout](lifecycle/directions/landscape-right-cutout.png) positions. WindowManager reported rotations 1 and 3. The [trace](lifecycle/directions/events.log) shows a single Dashboard attachment before Back restored [portrait](lifecycle/directions/return.png). Explicit overrides also opened [Gallery in portrait](lifecycle/directions/forced-portrait.png) and [Quotes in landscape](lifecycle/directions/forced-landscape.png).

### iOS

The [CPU interaction trace](ios-cpu/navigation/scenes.log) covers two full sequences separated by Home and activation. Each includes Coffee dismissal, a menu choice, Dashboard controls, clip and tab selection in Gallery, resumption of animation, and three holds to return. The [separate lifecycle test](ios-cpu/navigation/lifecycle.log) records 20 matching Gallery pause and resume states, one attachment and 21 size updates with manual rotations enabled. XCTest terminates the process after each test. Its traces stop at the last live surface.

The [20 automatic transitions](ios-cpu/navigation/transitions.log) alternate Dashboard and Gallery. The one attachment has 41 size updates including initial layout. [Memory samples](ios-cpu/navigation/cycles.tsv) cover all 20 returns in the same process, from 352,032 KiB RSS on the first return to 183,808 on the last. Host paging influences that drop. There is no monotonic buildup in the sample.

For a [direct Dashboard launch](ios-cpu/navigation/directions.log), XCTest turned the simulator [left](ios-cpu/navigation/device-left.png) and [right](ios-cpu/navigation/device-right.png) after automatic landscape entry. The screenshots carry opposite orientation tags, 6 and 8. A long press [restored portrait](ios-cpu/navigation/direction-return.png) while the simulated device was still sideways.

## Video and package checks

The Android recording runs 32.2 seconds at 1088 × 1088. The 23.7-second iOS recording retains the 1206 × 2622 simulator display and all 1,353 H.264 frames. The elementary stream hashes match before and after remuxing. The landscape image turns with the device display. Native controls remain visible where the OS presents them.

All three APKs, three simulator apps and three unsigned arm64 iOS builds passed their SHA-256 manifests. Each iOS app contains the compiled black launch storyboard. Xcode 27.2 warned that libc++ no longer supports the selected older deployment target. The builds retain the existing iOS 13 device and iOS 14 simulator minima. Runtime checks used iOS 27.2 on the iPhone 17 Simulator and arm64 Android emulators. The accelerated Android runs used host graphics.

## Limits

During the first Dashboard entry on iOS, the scene is briefly fitted in the previous portrait view before the system turns it. Part of the scene is visible during the geometry animation. The settled display shows the complete design and the live controls respond at their new positions. The video preserves this transition.

Host memory pressure caused timeouts during some installations and recordings and Android ANR reports in system processes and the showcase on earlier attempts. Incomplete runs were discarded. Separate emulator runs completed without observed crashes or ANRs. The device sessions and short memory samples are insufficient for a performance comparison or leak certification.

The API 36 emulator sometimes shows a light gray area behind the rotating window for a few frames. The window manager creates that animation from the outgoing screenshot. The Android SDK's ScreenRotationAnimation and TransitionAnimation sources describe how the system samples border luminance. A trial deferring the request by one frame still showed gray and sometimes briefly presented landscape content in portrait. The final build requests rotation immediately. System bars stay enabled.

Window managers, multitasking, tablets and rotation policies can deny or defer geometry. The app continues fitting the actual drawable. iOS 13–15 use UIKit mask reevaluation and may need a physical turn. No physical device, old iOS runtime, multiwindow restriction or process-death recovery was qualified. No frame-time or startup benchmark matrix was repeated.
