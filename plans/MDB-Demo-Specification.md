# Magic Doodle Board · three standalone demos

**M4.5 visual and functional specification.** The three concept images establish the visual direction. The measurements, simulated values, and interactions in this document define implementation and acceptance. Use the English-language references for the latest dashboard and product quotes designs.

## 1. Shared direction

Deliver three independently runnable scenes in **C and Java**. The C examples consume the installed public headers and exported CMake targets. The Java examples compile and run against the desktop JAR. The two implementations use the same assets, typography, geometry, test data, and interactions. Use public MDB interfaces only. SDL and Skia stay behind MDB, and the demos have no TotalCross SDK dependency.

**Project language.** English is the default for project communication and authored material, including specifications, documentation, READMEs, examples, visible UI strings, captions, validation reports, code comments, and commit messages. Use English (US) number formatting for the demos. Preserve the original text of external licenses and quoted source material.

Use the [measured visual specification](MDB-M45-Visual-Fidelity.md#measured-visual-specification-and-task-ledger) and the original mockups under references/. Quotes uses warm paper `#F7F0E9` and navy `#091538`. Dashboard uses deep navy `#0E243D`, mint, gold and coral. Gallery uses ivory `#F6F2E9` and navy `#203960`. Select bundled Montserrat Bold, ExtraBold and ExtraBold Italic by their MDB family names in the ABI-2 demo profile.

Use logical units. Fit the layout with a uniform scale and center it when the window aspect ratio differs. Convert input coordinates through the inverse of the same scale and offset. Preserve state and avoid stretching graphics or clipping controls during resize. Measure the portrait sheet and interaction targets within the application viewport, excluding the native window frame.

## 2. Drawing gallery

**960 × 600 logical units, landscape 16:10.** Keep the approved gallery composition. A navy artboard shows filled and outlined shapes, transparency, stacked display text, a small PNG enlarged using nearest-neighbor sampling, and intentional rectangular clipping. A lower strip contains small examples of shapes, clipping, and image rendering.

- Rotate the yellow figure behind the translucent coral and hollow outlines. Keep all of those shapes visible throughout the cycle. Keep the rest of the approved composition, including the headline, PNG, and clipped artwork.
- Use a four-second loop. At seconds 0, 1, 2, 3, and 4, the corner radius is 50%, 22%, 0%, 22%, and 50% of the side. Interpolate smoothly and make one rotation per cycle. Keep the center fixed and ensure that the end matches the start.
- Provide equivalent controls in both versions for toggling clipping and pausing or resuming the animation. Keep controls and surrounding text outside the clip. Use the five tabs to highlight demonstrations. Disable Clip to reveal bands past x=873 on the right. Keep decorative parts of the concept out of the control set unless they perform an action.

## 3. Embedded Dashboard

**800 × 480 logical units, landscape 5:3.** Put the pressure gauge on the left, secondary readings on the right, and three wide controls across the bottom. Use fictional telemetry, with no live equipment or inputs.

- **Pressure gauge.** Place 30 evenly spaced radial dashes on a 270° sweep with an opening at the bottom. Progress from lower left to lower right through ten green, ten amber, and ten red dashes. Preserve spacing and keep the inactive dashes visible in dimmed versions of their respective colors. Use a scale of **0.0 to 12.0 bar**. Each dash represents 0.4 bar. Light dashes cumulatively from zero as pressure rises and extinguish them in reverse. Show one decimal place and the unit `bar` in the center. Use the displayed, clamped value to determine the number of whole steps. At **6.4 bar**, 16 dashes are lit: ten green and six amber. Include a few scale labels for orientation. The gauge consists of the dashes and numeric readout.
- **Telemetry.** Label the right cards `Temperature` and `Load`, with readings in °C and percent. The panel labeled `Last 30 s` charts pressure in bar, derived from the simulated readings. Use deterministic pressure targets `3.2, 6.4, 9.2, 5.4, 1.8` bar, one new target every 2 s, with a 650 ms transition. Repeat the cycle and sample the chart at fixed intervals on the same simulation clock. Temperature and load may use independent, slower deterministic series.
- **Controls.** Give each button a height of at least 56 logical units and visible spacing. `Pause` freezes the readings, history, and simulation clock and changes its label to `Resume`. `Mode` toggles between the labeled `Normal` and `Test` sequences. `Reset` clears history and returns the pressure to 0.0 bar. Reset while paused stays at zero until resumed.
- **Acceptance.** Check 0.0, 4.0, 6.4, 8.0, and 12.0 bar for the matching numeric readout and 0, 10, 16, 20, and 30 active dashes. Check that controls respond during animation. Capture the still image at 6.4 bar. In the video, show pressure rising through the red zone, falling, pausing, resuming, and resetting. Desktop execution at an embedded aspect ratio qualifies this demo. Physical device qualification is separate.

## 4. Quotes

**432 × 768 logical units, portrait 9:16.** Title the list `Quotes`, with subtitle `Last 7 days`. Show four fictional products with a name, current price, signed percentage change, and sparkline. Use the most recent seven points of the same fixed 30-point series used in the detail view. Store the series in a shared fixture. Show a `Simulated data` label. Use English currency formatting and retain Brazilian reais.

| Product | Example closing price | Trend |
| --- | --- | --- |
| Coffee | R$1,248.00 | Up |
| Cocoa | R$542.30 | Down |
| Corn | R$87.40 | Up |
| Soybeans | R$136.80 | Down |

**Detail sheet.** Activating an item slides a full-width panel upward from the bottom. The final top is at **15% of the usable height** and the panel covers **85%**. Round the top corners to 24 logical units, with a soft external shadow. An overlay darkens the visible list without moving it. The panel displays the product, closing price, change, a `Last 30 days` chart, labeled `Low`, `High`, and `Change` values, and a close button. Calculate prices, extremes, and percentage changes from the fixture, separately for the seven-day and 30-day periods. Percentages in the mockup are illustrative.

- **Motion.** Open in 280 ms with deceleration and close in 220 ms with acceleration. Fade the backdrop to approximately 42% opacity when open. Track closed, opening, open, and closing states. A close request during opening reverses from the current position.
- **Events.** Tap or click a row to open, or choose a product in the top-right menu. Show keyboard focus only when using the keyboard. Keep keyboard focus navigation and Enter activation. Clicking the dimmed area, pressing Esc, or activating the close button requests dismissal. A click inside the chart or sheet stays inside it. Consume the dismiss gesture and restore focus to the original row so it cannot activate the list underneath.
- **Acceptance.** Capture the list and the open Coffee sheet in both languages. In the video, open Coffee, let the sheet settle, close through the dimmed area, and open a second product whose chart is visibly different.

## 5. Public API and compatibility

Keep button, sheet, chart, and gauge behavior in the demos. Prioritize the smallest shared public drawing surface: saved/restored canvas state, transforms, stroked line segments or polylines, and text measurement. Use spaced line segments for the gauge. A few translucent layers are sufficient for the sheet shadow. Chart area fill is optional where the public API exposes a suitable primitive. Use a clear stroked line for the same data on both implementations if necessary.

If an approved operation requires extending the Java binding, isolate the API change in a focused commit and stage a separately versioned development artifact. Preserve the M4 packages and checksums and record the new inputs used by the demos. On C drawing failure, discard the acquired frame before returning. This work remains within the independent MDB showcase and ends before M5.

## 6. Evidence and delivery

| Deliverable | Acceptance |
| --- | --- |
| Demos and README | Standalone C and Java builds, exact build and run commands, backend, version and artifact checksums, plus license information and known limitations. |
| Screenshots | At least eight real PNG captures. For each language, capture the gallery, Quotes list, Coffee sheet, and Dashboard at 6.4 bar. Use equivalent sizes and states. |
| Videos | Three web-ready MP4/H.264 clips in 4:2:0 at 30 fps, about 8–16 s each, without audio. One clip per demo, identifying the C and Java runs and showing the same sequence. Capture a complete four-second gallery loop. Preserve scene proportions. |
| Repository | Commit the code, documentation, captures, and clips. Keep runtime evidence in a separate commit from implementation. Record platform, architecture, backend, input hashes, and interaction sequence. |

Use the mockups for composition and color. Use this specification for exact proportions, dash counts, values, units, and timing. The PNG captures and MP4 clips must come from the running examples. The Luna execution instructions are a separate handoff after design approval.
