# M4.5 platform smoke evidence

Captured 2026-12-09 for the `codex/mdb-luna-m4.5-refinement` review checkpoint. These runs exercise the framework's shared demo/runtime; Android, iOS, Web, and Linux results do not qualify the paired C/Java M4.5 showcase outside macOS.

| Platform | Configuration | Command / observable result | Evidence |
|---|---|---|---|
| macOS 27.2.1 arm64 | SDL2 / CPU / Skia | `scripts/test-sdl2-cpu-skia.sh`; after adding the Canvas state test, the installed consumer built, CTest 14/14, and demo ran 3 frames. Runtime reported Board SDL2 2.32.8, Magic CPU 0.1.0, Doodle Skia 158dc9d7-r8-macos-arm64. | `macos-sdl2-cpu-skia.log`; latest run in `../fixture-interactions/macos-installed-package.log` |
| Android API 36 arm64 | Native Android / CPU / Skia | `scripts/test-android-cpu-skia.sh`; Gradle build succeeded, APK installed and launched, UI remained visible. | `android-cpu-skia-api36.log`, `android-cpu-skia-api36.png` |
| iOS 27.2 simulator | Native iOS / CPU / Skia | `scripts/test-ios-cpu-skia.sh`; app built, installed, launched, and screenshot captured on iPhone 17 Pro simulator. Build emitted existing `UIScreen.mainScreen` deprecation warnings. | `ios-cpu-skia-iphone17-pro.log`, `ios-cpu-skia-iphone17-pro.png` |
| Web / Wasm32 | Web / WebGL2 / Skia | `scripts/test-web-skia.sh`; Wasm build succeeded and Safari HTTP smoke ran for 8 seconds. Browser inspection also showed the canvas scene rendering with WebGL 2. | `web-skia-safari.log`, `web-skia-artifacts.txt` |
| Linux Ubuntu 22.04 arm64 | HEADLESS / CPU / Skia | Rebuilt the latest source on the existing Lima arm64 VM; CTest 14/14 including `mdb_canvas_state`. `mdb_headless_skia` reported deterministic hash `b4a6c6d43e590ffe`. | Initial run logs in this directory; latest configure/build/CTest and focused Canvas state logs in `../fixture-interactions/linux-arm64-canvas-state/` |

Windows runtime was not run: this host has no Windows runner or VM. Remote CI was not run. The Linux run qualifies the deterministic headless CPU/Skia combination only; it does not qualify Linux SDL desktop. Exact evidence file hashes and detailed commands are recorded in the sibling `manifest.json`.
