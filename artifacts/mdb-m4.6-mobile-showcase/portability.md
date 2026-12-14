<!--
SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
SPDX-License-Identifier: LGPL-2.1-only
-->

# What an external application can reuse

The C client shares **2,192 of 3,939 lines (55.65%)** across desktop, Android and iOS. The mobile pair also shares 418 lines. This measures the complete example implementation including its hosts and build integration. It does not estimate engineering time.

| Scope | Physical lines | Responsibility |
| --- | ---: | --- |
| Three-platform C | 2,192 | State, geometry, fixtures, typography, draw, input, clocks and the selector in the common translation units |
| Mobile C | 418 | Board callbacks, frame coordination, suspension, asset intake, timing and movie export |
| Desktop C | 308 | SDL2 host, arguments, file loading, process font setup and validation |
| Android | 503 | Activity and view, JNI, touch, Back, assets, native session and configuration changes |
| iOS | 227 | Scene delegate, safe-area constraints, view controller, NSBundle and launch policy |
| Build and package | 291 | Example CMake, Gradle, plist, manifest, root integration and build driver |

Run `python3 scripts/m46/sharing.py` from the checkout root and compare [the ledger](sharing.json). Count physical lines including comments, blank lines, embedded tests, measurement logic and private headers once per file. The numerator is source compiled into all three clients. This includes the selector code in application.c even though normal desktop launches use the CLI. Count both root build fragments where they enable the showcase. Without packaging the same numerator is 60.09% of runtime source. For mobile runtime only, (2192 + 418) / (2192 + 418 + 503 + 227) is 78.14%.

Exclude framework implementations and dependencies, general SDK/toolchain setup, existing repository-wide packaging tools, generated code, binary and data assets, documentation and out-of-process validation. The parallel Java desktop application is an independent preserved implementation outside this C portability question. Include the required Android Java and JNI code, Objective-C++ and all three C hosts. No platform owns a separate scene algorithm. Device navigation such as Back and the native orientation request are host policy.

## Reproduction from public packages

A developer can compile these scenes against rebuilt public C headers and targets. The standalone macOS example already uses installed packages. Separate Android API 24, iOS simulator and iOS device consumers linked against installed static packages. The mobile showcase builds here still compose the three projects from source. An end-to-end install-only mobile showcase build remains unverified. Existing M4 binaries do not contain the new font entry point.

To adapt a separate mobile project, use the Board native target, Magic::Magic and Doodle::Skia for a matching architecture, SDK and backend, compile the sources listed in examples/mdb-m4.6/sources.cmake and supply the host and resources. The Android app still needs the BoardView Java integration, Android SDK/NDK and JNI lifecycle callbacks. iOS still needs UIKit, a plist, framework linkage and a signing setup. The application calls only public MDB headers. No public ABI exposes UIKit, Java or graphics driver types.

## Costs uncovered by the port

* Font loading was the one new public requirement. A system-family lookup cannot see APK assets. The size-gated Doodle renderer extension copies supplied data, validates the intrinsic family and resolves weighted layouts against that renderer's registrations. Call outside a frame. A new consumer needs rebuilt libraries. Older providers report unavailable. Existing entry points, provider offsets and the Java ABI-2 profile remain in place. The three renamed Montserrat faces carry distinct family names. Registration rejects mismatches and the runtime checks every load. A general font manager, shaping engine and fallback chain are outside this work.
* Repeated Android surface replacement destroyed renderer-local layout objects correctly but created new Skia typeface identities. Native heap PSS reached 98,712 KiB in the original 80-rotation run. Reusing byte-identical live faces through four weak references per Android render thread held it below 38,000 KiB on the second run. Family visibility stays local. See [before](lifecycle/stress-original/memory.tsv) and [after](lifecycle/stress/memory.tsv). These samples cannot exclude every leak.
* An outstanding Android Choreographer callback could outlive the surface owner. Board now retires pending work safely. A host still has to know when the Java view is usable, when to detach and how to retain scene state across an Activity replacement. A reusable BoardView binding with pointer forwarding, configurable Back dispatch and explicit surface generation notifications would remove duplicated glue.
* Android here delivers view pixels with scale 1. The emulator's 420 dpi setting is separate. UIKit uses points with a 3× backing store. The same minimum-axis fit and inverse transform work for both when the host supplies the safe content area. Exposing the safe content rectangle and density consistently in Board would simplify this integration.
* A small application-owned resource reader works with regular files, AAssetManager or NSBundle. A documented read-only stream example and a packaged resource manifest would help developers reproduce the asset layout, digest verification and error paths. The fixture and image are decoded from memory. Immutable resources never depend on installation paths or a writable bundle.
* Magic submission timing stops at the return of end_frame. A public presentation timestamp or completion signal would permit precise first-visible and missed-refresh measurements. Context recreation on surface loss was exercised. The current magic_context_is_device_lost implementation in magic/src/magic_context.c always returns zero. Forced driver reset, device-loss reporting and automatic in-place recovery still need implementation and a dedicated harness. A lifecycle log alone cannot certify the absence of duplicate callbacks or stale GPU work.

The next portability test should build the entire mobile client from installed exports on clean machines, then run physical rotation, background, memory pressure and long-lived GPU tests before making device performance or production-readiness claims.
