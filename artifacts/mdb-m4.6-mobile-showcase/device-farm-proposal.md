<!--
SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
SPDX-License-Identifier: LGPL-2.1-only
-->

# Optional physical-device run

**Proposal only.** No packages, traces or credentials were sent anywhere. No cloud run was requested. Prefer locally connected authorized phones first. Obtain an explicit budget, data handling agreement and authorization to upload before any hosted test. Confirm device availability, OS versions, signing policy, supported harness formats, metering, storage and current rates with the operator at that time.

Use one Release-native development APK per Android backend. Prepare an Android instrumentation test APK with UI Automator for selector, tap, long press, Back, rotation and Home. The local adb harness is a behavioral reference. Avoid depending on adb settings or run-as privileges on a remote device. Capture app diagnostics through an agreed test-only export. Use a separately provisioned iOS arm64 app archive for each backend and a matching device XCTest UI runner with its packaged test products. Validate the provider's signing and re-signing requirements and launch argument handling before committing device minutes. Simulator apps, the unsigned local device bundles and simulator-only XCTest products cannot establish device coverage.

Start with a midrange arm64 Android 60 Hz handset and a current cutout phone with a higher refresh rate. Include different GPU vendors and an API 24 device if available. Include a compact iPhone with a home button and a recent full-screen iPhone with a cutout. Prefer a 60 Hz baseline and record actual refresh behavior on variable-rate models. Use CPU on the oldest profiles and test all advertised GPU paths independently on the newer profiles. Record unsupported APIs explicitly.

Plan 10–15 minutes per device and backend for launch, six reference states, touch checks, 20 transitions, rotations and background cycles. Add 8–12 minutes per CPU profile for five launches of each scene with 60 warm-up and 300 measured frames, no hosted video during timing, then a separate presentation run if needed. Four devices across three backends would consume roughly 152–228 device-minutes before provisioning, retries or optional legacy devices. These are scheduling estimates. Potential charges depend on billable device-minutes, account credits, concurrency, retries and storage. Use a written cap before running.

Retain package hashes, device and driver metadata, app launch arguments, raw frame CSVs, lifecycle sequences, process memory, full screenshots, system logs, crash reports and runner results. Keep device IDs and personal data out of shared evidence. Compare only identically configured devices, check actual runtime backends and normalize only the safe content rectangle. Flag first-frame delays, missing fonts, stale resources, submission errors and lost touch targets for reproduction locally.
