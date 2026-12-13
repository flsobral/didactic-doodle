# Framework regression checks on 13 December 2026

These images exercise the repository's shared native scene. The Quotes, Dashboard and Gallery comparisons cover the separate macOS SDL2 profile. None of these runs measured physical embedded hardware.

From the repository root, run the existing scripts with local dependency roots set as documented in the root README. On this arm64 host the desktop SDL2 and headless builds used the M2 Skia r8 installation. SDL3 CPU, OpenGL and Metal used r4. Vulkan used r5 and MDB_VULKAN_SDK=/usr/local. Each desktop executable reached three frames. Headless and SDL2 each passed all 14 CTest cases. The Metal shader build and duplicate static library linker warnings did not prevent execution.

    bash scripts/test-headless-cpu-skia.sh
    ctest --test-dir build/headless/headless-cpu-skia --output-on-failure
    bash scripts/test-sdl2-cpu-skia.sh
    for backend in cpu opengl metal vulkan
    do
      bash scripts/test-desktop-$backend-skia.sh
    done

Use the platform-specific r4 caches for mobile and Web, libpng and zlib-ng for arm64, and Emscripten for the browser. Build separately from simulator launch.

    for target in ios-cpu ios-metal ios-opengl android-cpu android-opengl android-vulkan web
    do
      MDB_BUILD_ONLY=1 bash scripts/test-$target-skia.sh
    done

For iOS, install the app from build/ios/native-<backend>-skia on a temporary iPhone 17 simulator with iOS 27.2 using xcrun simctl install. Launch com.amalgam.magicdoodleboard.demo and take a simctl io screenshot. CPU and OpenGL showed the colored scene after four seconds. The first Metal screenshot (ios-metal.png) showed only the native controls. A separate run with an 18 second wait showed the scene (ios-metal-retry.png). The cause of the initial delay was not isolated.

For Android, use adb install -r with each APK under build/android/native-<backend>-skia and adb shell am start -W -n com.amalgam.magicdoodleboard.demo/.MagicDoodleBoardActivity. A read-only API 36 arm64 emulator showed all three scenes. Process, UI text and adb exec-out screencap -p checks succeeded. Native chrome crowds the lower control on this emulator. This pre-existing layout is outside the three demos.

Serve build/web/web-web-skia/examples/web over loopback and open magic_doodle_board_web_demo.html. A headless Edge capture at 960 by 720 after 8000 ms of virtual time showed the navy scene and coral square. The temporary simulator, emulator and server were stopped. Windows, Linux, physical mobile and embedded runners were not exercised.
