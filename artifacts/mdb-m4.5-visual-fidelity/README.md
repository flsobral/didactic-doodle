# Visual review • M4.5

Download [index.html](index.html) with **Download raw file** on GitHub or use the file from your checkout. Open it locally in a browser. Choose a state and region, then slide between the current C image and the selected comparison. The four panels show the reference, the previous C version and the two current versions. The slider also supports previous Java and amplified C versus Java differences. The reference panels retain their proportions. The original images and all displayed pixels are embedded.

| Demo | Before | C | Java | Presentation | Technical comparison |
| --- | --- | --- | --- | --- | --- |
| Quotes | [List](baseline/c-quotes-list.png) | [List](screenshots/c-quotes-list.png) | [List](screenshots/java-quotes-list.png) | [MP4](videos/quotes.mp4) | [C and Java](videos/quotes-c-java.mp4) |
| Coffee | [Detail](baseline/c-quotes-coffee-open.png) | [Detail](screenshots/c-quotes-coffee-open.png) | [Detail](screenshots/java-quotes-coffee-open.png) | [Quotes MP4](videos/quotes.mp4) | [C and Java](videos/quotes-c-java.mp4) |
| Dashboard | [6.4 bar](baseline/c-dashboard-33.png) | [6.4 bar](screenshots/c-dashboard-33.png) | [6.4 bar](screenshots/java-dashboard-33.png) | [MP4](videos/dashboard.mp4) | [C and Java](videos/dashboard-c-java.mp4) |
| Gallery | [Start](baseline/c-gallery-0.png) | [Start](screenshots/c-gallery-0.png) | [Start](screenshots/java-gallery-0.png) | [MP4](videos/gallery.mp4) | [C and Java](videos/gallery-c-java.mp4) |

To inspect Coffee in the offline report, select **Quotes**, **coffee open** and **Chart**. Compare the [midpoint](screenshots/java-quotes-coffee-mid.png) with the settled sheet.

[Build and capture](../../examples/mdb-m4.5/demos/README.md) · [Performance](performance.md) · [Plan and review ledger](../../plans/MDB-M45-Visual-Fidelity.md) · [Framework regression matrix](platform-smokes/README.md) · [Evidence checksums](manifest.json)

## What passed

Reviewed on 13 December 2026 with the macOS arm64 Release ABI-2 development build using SDL2, CPU rendering and Skia at 2× backing scale. The app hosts used the installed C packages or the matched JVM 17 demo JAR. The observer reads the Magic CPU payload after drawing. Video cues invoke application actions at fixed ticks. Input tests use the real SDL2 queue and resize the native window. These runs do not establish human touch or physical hardware behavior.

* The ordinary library build passed 14/14 CTest cases, including C/C++ headers, boundaries, configuration, frame failure, Board events, CPU interop and Doodle tests. JVM bridge and surface smoke tests passed. The reference scene ran three frames. Both standalone fixture suites and all six uninstrumented launches passed. Each host rejected eight invalid price files, a wrong-scene selector and a zero frame count. The JVM rejected a corrupted display face with a fresh extraction cache.
* Both clients rendered 13 Quotes, 10 Dashboard and 19 Gallery states. The [per-state measurements](comparisons.json) contain changed pixel counts, counts with any RGB difference above 16, and the maximum channel delta. All 10 Dashboard pairs and 12 of 13 Quotes pairs are identical. At design size every Gallery pair has seven differing pixels, at most four levels per channel. In the two remaining resize comparisons, 3 Quotes and 166 Gallery pixels differ above 16. The supervisor reviewed the affected edges and input targets.
* Quotes selection from the menu reproduced the Corn detail. Clicking the chart left Coffee open. Dismissal reproduced the list. Keyboard dismissal restored focus to Cocoa. The midpoint is at half of opening time, 75% of eased travel. The list and sheet use different percentage periods. With the original four closes, the list reads +2.34%, −1.27%, +1.15% and −0.62%.
* The gauge center samples show 0, 16 and 23 active marks for startup, 6.4 and 9.2 bar. Paused Reset through the pointer reproduced zero pressure and empty history. Normal and Test change on the same simulation clock. Live pressure drives the presentation history from the first frame at simulation time 33 s.
* Gallery's 0 s and 4 s frames are byte-identical in each language. Compare [Clip on](screenshots/c-gallery-2.png) with [Clip off](screenshots/c-gallery-clip-off.png) at 2 s. In the rectangle from (873,180) to (934,358), all 43,432 backing pixels changed and 13,062 belong to the revealed bands. This excludes controls. Interior probes verify gold, navy and mint through hollow contours.
* [Video checks](video-checks.json) cover six silent single-stream H.264 4:2:0 files, 360 frames each at 30 fps. Full-size C recordings have no captions. Paired recordings label the two clients above the artwork. A decoded luma check across all paired frames supplements manual review. The review included two full Gallery periods and the subsequent Clip demonstration.

## Accepted differences and limits

Quotes has redrawn vector products and deterministic fictional prices. Montserrat metrics, hand-built gradients and the soft sheet shadow approximate the design. Dashboard shows the true 22 °C, 18% load and periodic pressure history at 33 s. Gallery retains a rotating morph, working navigation and action buttons, with no simulated OS controls. Its grid uses an 8 × 8 source image. The ABI-2 demos use sampled contours, gradient strips, transparent rings and transformed rectangular clips. No new public rendering interface was necessary.

The earlier reference artifacts are untouched. The baseline, foundations and rejected directories document the stages of this review. The screenshots and videos directories contain the accepted results. The matrix covers other framework runners separately. Windows, Linux, physical devices and embedded timing remain untested here. M5 remains paused.
