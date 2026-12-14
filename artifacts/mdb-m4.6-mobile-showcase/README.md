<!--
SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
SPDX-License-Identifier: LGPL-2.1-only
-->

# M4.6 native mobile results

**Virtual runners passed the visual scope below. Physical qualification remains open. M5 is paused.** The [independent review index](independent-review.md) maps the 25 implementation commits to source and raw evidence. Start with the [build, installation and test guide](../../examples/mdb-m4.6/README.md). Open [index.html](index.html) from a local checkout with the neighboring M4.5 captures and plans directory in place. The report uses relative files, with a platform picker, backend choice and draggable comparison against desktop C.

## Qualification matrix

Every row uses Board's native host and Doodle Skia. A pass means that the actual requested backend initialized and displayed the tested artwork. The additional CPU checks are listed separately. Read the runtime records for identity, first-frame dimensions, timing and the host time to the completed capture. No silent Magic fallback was allowed.

| Target | Magic | Classification | Observed scope |
| --- | --- | --- | --- |
| Android 16 API 36 arm64 emulator | [CPU](android-cpu/runtime.tsv) | Passed | Selector, 21 states, touch, lifecycle, presentation export and primary measurements |
| Same | [OpenGL ES](android-opengl/runtime.tsv) | Passed | Six states and three timed launches |
| Same | [Vulkan](android-vulkan/runtime.tsv) | Passed | Six states and three timed launches |
| Android 7 API 24 arm64 emulator | [CPU](compatibility/api24/runtime.tsv) | Passed | Installation, selector, Coffee, Dashboard, Gallery, [touch and Back](compatibility/api24/touch.log) |
| API 24 | OpenGL ES, Vulkan | Not tested | Compatibility run limited to CPU |
| iPhone 17 Simulator, iOS 27.2 | [CPU](ios-cpu/runtime.tsv) | Passed | Selector, 21 states, touch, lifecycle, presentation export and primary measurements |
| Same | [OpenGL ES](ios-opengl/runtime.tsv) | Passed | Six states and three timed launches |
| Same | [Metal](ios-metal/runtime.tsv) | Passed | Six states, three timed launches and a diagnostic launch recording |
| Android physical | CPU, OpenGL ES, Vulkan | Not tested | No authorized connected hardware |
| iPhone physical | CPU, OpenGL ES, Metal | Not tested | All three arm64 device bundles linked. No connected hardware |
| iPhone development signing | All three | Blocked by a documented dependency | No current matching development profile for com.amalgam.mdb.showcase among 34 local profiles |
| Hardware GPU throughput on these virtual runners | Accelerated | Unsupported by the available environment | Android used ANGLE/SwiftShader. Simulator timing cannot qualify an iPhone GPU |

There was no unresolved failed visual combination in the tested matrix. The emulator driver is a software implementation of the graphics APIs. The iOS simulator can also defer graphics work until drawing. The [startup investigation](startup/README.md) separates visible artwork from submission and documents a measurable white launch transition. The [Release report](performance.md) includes slow frames, raw measurements and a Java follow-up. See the [portability review](portability.md) for the full source count and API findings.

## Visual review

The supervisor inspected the original [Quotes](../../plans/references/mdb-quotes-mockup.png), [Dashboard](../../plans/references/mdb-dashboard-mockup.png) and [Gallery](../../plans/references/mdb-gallery-mockup.png) concepts, [approved desktop C frames](../mdb-m4.5-visual-fidelity/screenshots/) and actual mobile captures. M4.5 is the immediate reference. For example, Coffee uses the approved fixture change of +4.00% and Dashboard at 6.4 bar shows 22 °C and 18% load. The illustrative values in the concepts differ. The native versions preserve those accepted choices.

| Scene | Android CPU | iOS CPU | Checks |
| --- | --- | --- | --- |
| Quotes | [List](android-cpu/quotes-list.png) · [Coffee](android-cpu/quotes-coffee-open.png) | [List](ios-cpu/quotes-list.png) · [Coffee](ios-cpu/quotes-coffee-open.png) | Four product charts, positive and negative gradients, sheet midpoint, scrim, labels and controls |
| Dashboard | [6.4 bar](android-cpu/dashboard-33.png) · [High](android-cpu/dashboard-red.png) | [6.4 bar](ios-cpu/dashboard-33.png) · [High](ios-cpu/dashboard-red.png) | Startup, populated history, gauge marks, high pressure, pauses and reset |
| Gallery | [Circle](android-cpu/gallery-0.png) · [Square](android-cpu/gallery-2.png) | [Circle](ios-cpu/gallery-0.png) · [Square](ios-cpu/gallery-2.png) | Half-second samples through four seconds, outline interiors, translucent overlap, stripe clipping, pixel sampling |

All comparisons retain full original screens. [Metrics](comparisons.json) record the exact content boxes and number of pixels with a channel differing by more than 16. The safe-area origin and extent in px were (0,128,1080,2209) and (128,63,2272,954) on API 36, and (0,186,1206,2334) and (186,0,2250,1146) on iOS. Fit once using the smaller axis ratio. Reduce the resulting rectangle and reference to design dimensions with Lanczos. No color matching, per-element warping or selective masks. Mean absolute RGB error on a 0–255 scale ranged from 1.235–2.662 on Android CPU, 0.772–1.443 on iOS CPU, 1.199–2.640 on Android GL, 1.202–2.638 on Vulkan, 0.744–1.280 on iOS GL and 0.743–1.280 on Metal. No capture exceeded the review trigger of 4. Text shapes, weights, line lengths and alignment agree with desktop. Registration checks the font family's actual name and rejects invalid data.

Accelerated states are the Quotes list, open Coffee, populated Dashboard and Gallery circle, square and Clip Off. The [API 36 recheck](compatibility/api36-recheck/) repeats these states on the final CPU build. The [reference captures](reference/) are separate executions of the original native controls example, including API 24. The desktop baseline, its Java application and all historical evidence remain separate.

## Interaction and resource lifetime

Frozen screenshots use direct state requests. [Android adb input](lifecycle/android-cpu/) and [XCTest](lifecycle/ios/) use platform events. The [iOS touch trace](lifecycle/ios-touch.log) confirms menu, Coffee, Corn, backdrop dismissal, Dashboard pause, Test, reset and resume, and Gallery pause, clipping, navigation and resume. The native XCTest landscape attachments retain the device's portrait storage orientation. [Android rapid taps](compatibility/api36-recheck/reverse.log) hit the backdrop during opening, including at 0.585 progress. The shared C fixture also reverses a closing sheet back to opening, preserving its interpolated progress. That direction was exercised by internal action. Gallery and Dashboard control changes in the movies are scripted.

The [iOS lifecycle trace](lifecycle/ios-repeat.log) records 20 Home/activate pairs with matching animation times and 21 resize callbacks. [Selector trips](lifecycle/ios-transitions.log) cover seven entries per scene. Earlier traces ios-first.log and ios.log document missed taps during rotation. A settled wait and checks of the resulting app state prevent a false pass based only on XCTest completion. The iOS simulator re-created views on relaunch and resized live views. Backgrounding does not guarantee a kernel suspension. There is no proof of orderly destructor execution on forced process termination.

The Android runner used Back, return by long press, rotation, Activity replacement and Home. The [final trace](lifecycle/android-cpu/events.log) includes 26 attachments, 26 initial submissions and 26 detachments. All 44 resume events match their pause states. The last pause precedes Activity teardown. The [20-cycle sample](lifecycle/android-cpu/cycles.tsv) retained a single PID and went from 60,398 to 66,982 KiB PSS. [Extended checks](lifecycle/stress/) retained one process over 21 scene trips and 80 rotations. [The original run](lifecycle/stress-original/) and [original interaction trace](lifecycle/android-initial/) predate the typeface reuse fix. No forced GPU reset or full memory leak certification was attempted. First submissions and lifecycle events are observable. They cannot rule out every duplicate scheduling or synchronization fault.

## Presentation exports

| Platform | Quotes | Dashboard | Gallery | Two-cycle loop |
| --- | --- | --- | --- | --- |
| Android | [12 s](presentations/android/quotes.mp4) | [12 s](presentations/android/dashboard.mp4) | [12 s](presentations/android/gallery.mp4) | [8 s](presentations/android/gallery-loop.mp4) |
| iOS | [12 s](presentations/ios/quotes.mp4) | [12 s](presentations/ios/dashboard.mp4) | [12 s](presentations/ios/gallery.mp4) | [8 s](presentations/ios/gallery-loop.mp4) |

All eight exports use the native CPU app's pre-presentation framebuffer, a centered design crop and 2× output. H.264, 4:2:0, 30 fps, no audio. Dashboard starts with history and ends operating. The [media audit](media.json) covers frame counts and cycle agreement at 320 × 200 in luma. The two loop halves differ by less than 0.007 mean levels after encoding. These are clean deterministic presentations. The separate full-screen PNGs establish what reached each device.

## Reproduction and gaps

[SHA-256 values](packages.sha256) cover the three local APKs and six per-file .app manifests in build/m46. Run `shasum -a 256 -c artifacts/mdb-m4.6-mobile-showcase/packages.sha256` at the repository root for this build. Android signatures verified locally. Apple device products are unsigned. No installation binary is tracked. Repeat the physical checklist in the guide when authorized phones and a profile are available. The [optional hosted-device proposal](device-farm-proposal.md) is unexecuted. Installation packages remain local. No cloud execution or release occurred.
