<!--
SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
SPDX-License-Identifier: LGPL-2.1-only
-->

# Execute the MDB Luna integration plan

This ExecPlan follows AGENTS.md and the existing plans/ convention. It records
the M0 contract and remains the source of truth for the cross-repository pilot.
The staged work is not a release.

## Purpose / Big Picture

Produce two outputs from one Magic Doodle Board revision: a desktop JVM JAR
with the portable Java API, JVM-only bootstrap, and shared JNI libraries; and
separate static C/C++ packages consumed by TotalCross. A portable class
projection is derived from the same compiled classes. The simulator calls
shared C through JNI. TCVM converts the projection to TCZ and calls statically
linked MDB through generated native method registration and NMParams. The TCVM
boundary does not use JNI or FFI.

One SDK fixture will exercise a negotiated session, surface metrics, bounded
event delivery, frame request/acquire/present/discard, Canvas drawing, input,
and close. The same fixture, assets, logical coordinates, and event trace will
be used for M5 through M7.

## Working Set and Resume Protocol

This file is the canonical cross-repository plan. On continuation, read its
active milestone, then the relevant repository companion:

- TotalCross/.agent/plans/mdb-luna-totalcross.md records the SDK matrix,
  converter evidence, and M5-M7 TotalCross gates.
- totalcross-depot-tools/.agent/plans/mdb-luna-native-artifacts.md records
  release pins, native artifact targets, and ABI qualification work.
- TotalCross/TotalCrossSDK/agent-logs/20261207-132523-test-full.log records the
  focused Java 17 converter test output in the local M0 worktree.

M0 was executed in isolated worktrees. Commits were not pushed. The original
dirty checkouts and default branches were not edited.

## Progress

- [x] 2026-12-07: M0 source audit, profile matrix, pilot contract, fixture, and
  entry/exit gates committed in all three repositories. See the source commits
  in M0 Baselines and the companion plans.
- [x] 2026-12-07: M1 preserved ABI-2 and added the versioned
  Board/Magic/Doodle contracts, bounded events, frame discard, Canvas/resource
  providers, and headless lifecycle coverage. See M1 validation below.
- [x] 2026-12-07: M2 mobile build/link gate closed after Android API 24 APK and
  clean consumer, separate iOS device/simulator builds and consumers, and the
  Android API 24 plus modern iOS simulator runtime smokes passed. The iOS 13
  runtime remains unverified and is tracked separately from this gate.
- [x] 2026-12-07: M2 complete for the locally available build/link and runtime
  gates. It started from MDB M1 commit 5c0ead84fa723e3a3285b47d36b8e5e0f907a892
  and used TotalCross source bdd93f07fa1d59ede729d3d4db674215a045ea21 with
  depot base pin 0fd3c98727c87a441bc9c8d2c8dd2b731ef0861a. MDB dependency
  bootstrap pins policy descendant 9281e6b1c252959b708707296b8ce3babf8a3f5c.
  SDL2 desktop, Android API 24, iOS device 13.0 and simulator 14.0 links, modern
  iOS 27.2 runtime, and API 24 Android emulator runtime passed. Linux x86_64,
  aarch64, and armv7l clean consumers build/link/run against the exact v1.0.7
  profiles; Win32 x86 Release links with clang-cl/LLD and xwin. Physical
  Android, iOS 13 runtime, canonical Visual Studio execution, and Windows x86
  JNI runtime remain unavailable and are tracked for later platform-runtime
  milestones; remote CI was not dispatched.
- [x] M2: add and qualify SDL2 and complete all locally available native
  build/link consumer gates.
- [x] 2026-12-07: M3 portable Java/JNI implementation and locally available
  macOS arm64 and Linux x86_64 JVM gates passed. The combined desktop JAR and
  portable projection were checked on both runtimes. Windows x86 JNI is built
  and packaged as I386; execution remains pending a 32-bit Java 17 Windows
  host. See M3 validation below.
- [x] M3: add the portable Java API, generated JNI declarations, and the
  macOS/Linux JVM artifact path; keep Windows x86 execution separately gated.
- [x] 2026-12-08: M4 staged and verified all eight mandatory static packages,
  the M3 desktop JAR and portable projection, checksums, clean consumers, link
  maps, and a wrong-architecture rejection. No artifact was published.
- [x] M4: stage packages, headers, provenance, and checksums for the required
  target matrix.
- [x] 2026-12-08: M4.5 built and ran paired standalone C11 and Java 17 desktop
  showcases from the verified M4 macOS arm64 handoff. Resized-window input,
  drawing, interaction, animation, and close evidence is recorded below.
- [x] M4.5: consume the existing M4 archive and JAR from independent C and JVM
  showcase applications; expose Java API gaps without changing the binding.
- [x] 2026-12-08: M4.5 expansion added scoped Java Canvas state, transforms,
  line segments, and text measurement. The new macOS arm64 development JAR
  passed its focused visible-window smoke; CTest passed 12/12.
- [x] 2026-12-08: M4.5 expansion delivered three standalone scenes in C11
  and Java 17, the isolated Java drawing bridge, a separately versioned dev
  JAR, eight app captures, and three silent comparison videos. Validation and
  exact artifact checksums are recorded in the local evidence manifest below.
- [x] 2026-12-09: M4.5 refinement added optional weighted text and polygon
  drawing, the ABI-2 JNI calls, and the revised C/Java scenes. The local
  macOS arm64 profile and 24 app-only PNGs are recorded in
  `artifacts/mdb-m4.5-refinement/manifest.json`. Fault-injection and mixed-ABI
  cases, refinement MP4s, and other platform runs remain open; M5 is paused.
- [ ] M5-M7: implement the Java/JNI route, prove TCVM calls through NMParams,
  deliver the simulator slice, and verify native device behavior.
- [ ] M8-M10: deliver the scoped modal and text-editing slices, then prove one
  styled control and animation path before writing promotion criteria.

## Current Architecture and Scope

The runtime stays exactly Board -> Magic -> Doodle. Board owns hosting,
surfaces, lifecycle, events, and scheduling. Magic owns frame acquisition,
device state, presentation, and discard. Doodle owns the public Canvas API and
renderer providers. The application or private composition code coordinates
these public C APIs.

All three public C ABIs are version 2 at the M0 source revision. Preserve
existing ABI-2 layouts and entry points. New or changed representations use
additive, versioned APIs. Do not create an MDB/common/runtime C ABI or a fourth
runtime layer. The Java pilot bridge is private integration code; its Java
Native class is the only declaration source for JNI and TCVM native methods.
No Java, JNI, SDL, Skia, graphics API, or platform type enters an installed C
header.

The desktop TotalCross profile is SDL2 2.32.8-r2 + Magic CPU + Doodle Skia.
SDL3 remains available only in separate MDB profiles. Android and iOS retain
native Board hosting and lifecycle integration. The existing standalone
MDB Web/WebGL2 profile remains outside the TotalCross gate. An SDL2/Emscripten
variant stays optional and must meet the same public contract before support is
claimed.

## M0 Baselines and Source Revisions

| Repository | Approved and observed base | Isolated worktree and M0 commit |
|---|---|---|
| didactic-doodle | main and origin/main: c82ae744016f447fccb78087eed89f11b3eec0ff | ../didactic-doodle-mdb-luna-m0; this plan is committed on codex/mdb-luna-m0 |
| TotalCross | upstream master: bdd93f07fa1d59ede729d3d4db674215a045ea21; this is also the depot ref selected by that SDK revision | ../totalcross-mdb-luna-m0; 204ee9b23bfbd4b042aaf1cf700dea309dd6afe7, docs(sdk): record MDB pilot baseline and gates |
| totalcross-depot-tools | upstream main and TotalCross pinned ref: 0fd3c98727c87a441bc9c8d2c8dd2b731ef0861a | ../totalcross-depot-tools-mdb-luna-m0; b0ffb884c8bb37a180f27500c8de482aaa5da540, docs(deps): map MDB pilot artifact profiles |

The existing TotalCross checkout was dirty on codex/trusted-clock-corrections
at fe5e9769ae32b3148e443e5bb1fff783aae2c3ae. Its cached github/master
ref pointed to a2d4106ac5f8642b8353b14edef271de85f7a721, while a direct remote
query and fetch verified bdd93f07fa1d59ede729d3d4db674215a045ea21 as current
master. The existing depot checkout was dirty on main at
36f66e619298da9472c3c04aff759e61abb67d84; the SDK pin and remote main are
0fd3c98727c87a441bc9c8d2c8dd2b731ef0861a. Work used the exact approved
reference commits in new branches and did not bring changes from either dirty
checkout into the M0 plans.

The SDK pins SDL2 release sdl2-2.32.8-r2 and Skia release
skia-158dc9d7-r8 through its depot ref and deps.yml. SDL2 r2 resolves to
release commit e9ce760e3a4ba23f3af926a0c0260f4b175009a8. Skia r8 resolves to
babd51140af6927f2222bf68ee5e747112be756f. Both release commits are ancestors
of the pinned depot revision. SDL2 source is 2.32.8, tag release-2.32.8,
revision 98d1f3a45aae568ccd6ed5fec179330f47d4d356. Skia source revision is
158dc9d7d4cafb177b99b68c5dc502f8f4282092; its depot_tools revision is
e868546ad82d7d25eb0a925825d033c355e28152.

## M0 Verified Target Matrix

The current TotalCross build.yml and package.yml are the canonical SDK build
and packaging workflows at bdd93f07f. They build Linux x86_64, Linux armv7l,
Linux aarch64, Windows Win32 x86, macOS arm64, Android arm64-v8a, and iOS
arm64 device. The SDK declares Android minSdk 24 with NDK 28.2.13676358,
compileSdk 36, and targetSdk 36. Its iOS app deployment target is 13.0. The
Windows TCVM lane uses Visual Studio 17 2022, -A Win32, /MT Release and /MTd
Debug. See the TotalCross companion for exact workflow paths and target
commands.

The Linux arm32v7-cross workflow job is disabled, but the full release matrix
has an active linux-arm32v7 container build under QEMU and package.yml consumes
its linux-arm32v7 artifact. The lane is active through that path.

The following profile rows freeze each profile's entry and exit behavior.
Passing a build entry criterion does not count as runtime or package
validation.

| Profile | Entry criterion | Exit criterion |
|---|---|---|
| Headless / CPU / NONE | Use the exact M1 CMake configuration below on a supported Linux x86_64 host | Configure, build, and CTest pass; ABI, header, boundary, event, scheduler, resize, and frame lifecycle checks pass |
| Linux x86_64 JVM | JDK 17 x86_64; pinned SDL2, CPU Magic, Skia Doodle; shared JNI binary matches process architecture | Desktop JAR opens the owned SDL2 window, runs the fixture, loads libraries by absolute path, and matches the event/drawing acceptance |
| Windows Win32 x86 JVM | JDK 17 x86 and I386 JNI DLL on Windows; Visual Studio 17 2022 Win32 static runtime | A 32-bit JVM reports data model 32, loads only x86 native libraries, and completes the fixture. An x64 JVM cannot pass this row |
| Windows Win32 x86 TCVM | Canonical VS 17 2022 Win32 build with /MT and the SDK's TCVM wrapper | A clean static consumer links into Win32 TCVM and the fixture runs through NMParams |
| macOS arm64 JVM | JDK 17 arm64; pinned SDL2, CPU Magic, Skia Doodle; arm64 JNI dylib | JAR loads native resources and completes the fixture in a clean JVM process |
| macOS arm64 TCVM | Xcode 27 SDK workflow, arm64 static MDB package | Clean static consumer links and the TCVM fixture reports expected events and output |
| Linux armv7l static TCVM | Active linux/arm/v7 SDK container/QEMU lane and matching static package | Static package links with matching ARMv7 calling convention and libc; report execution separately if no armv7l runner exists |
| Linux aarch64 static TCVM | Active ubuntu-22.04-arm SDK lane and matching static package | Static package links with the target ABI; report runtime separately if no aarch64 SDK fixture runner exists |
| Android arm64-v8a TCVM | NDK 28.2.13676358, arm64-v8a, consumer minSdk 24, native Board host | Static app builds and links at M4; M7 runs the fixture on physical Android through pause/detach/resume |
| iOS arm64 device | iOS device sysroot, arm64, consumer deployment target 13.0, native Board view | Static app builds and links at M4; every linked object must support iOS 13; M7 records physical device lifecycle and input evidence |
| iOS arm64 simulator | iphonesimulator sysroot, arm64 Apple silicon, static Skia simulator slice | Build/link separately; Xcode 27.2 emitted minimum 14.0 despite a requested 13.0. Every linked object must support the emitted minimum; run on the available modern simulator |
| Additional Windows x64 JVM host | Optional Java 17 x64 process profile; separate x64 native artifacts if built | Report as its own profile. It never satisfies Windows Win32 x86 |
| Existing Web/WebGL2 | Keep the current standalone MDB Web profile and browser frame callback | Continue using its existing smoke. Web is outside the TotalCross gate |
| Existing SDL3 profiles | Keep each explicit SDL3 MDB profile separately selected | Continue its own smoke; SDL3 never fills a missing SDL2 lane |

Current package.yml additionally exercises the assembled SDK on Windows x64,
macOS arm64, and Linux x86_64 with JDK 17. Its Windows x64 package test runs
the deployer for Win32; it does not load an x64 TCVM or JNI binary. Current
depot manifests also contain SDL2 Windows x64/arm64 and Skia Windows x64/arm64
and wasm32 artifacts. These are verified additional native artifact lanes,
not required TotalCross device targets. The selected SDK does not ship
Windows x64/ARM64 TCVM or macOS Intel. WinCE is excluded.

M0 recorded three compatibility differences for later gates:

- TotalCross Linux VM jobs use totalcross/linux images v1.0.7. The pinned
  depot native-build policy resolves v2.0.4 images. M2 must align the images
  or prove glibc and ARMv7 link compatibility for SDL2, Skia, and MDB.
- TotalCross app and VM minimum Android API is 24. Depot's global NDK default
  and pinned Skia Android build use API 23. Keep minSdk 24 at the app/profile
  boundary. M2 changed the local source-build default and Skia input to API 24,
  then passed the clean API 24 static consumer; runtime on API 24 hardware is
  still unverified.
- TotalCross iOS uses xcode-27 and deployment target 13.0. The pinned Skia
  release build manifests show Xcode 16.4 with iOS 18.5 device and simulator
  SDK roots, but do not state a minimum deployment target. M2's Xcode 27.2
  links emitted repeated warnings that Skia r8 objects were built for iOS 18.5
  while MDB targets iOS 13.0. The arm64 simulator consumer reports minimum
  14.0 even when passed 13.0. M2 rebuilt from the same pinned Skia source with
  explicit iOS 13.0 device and 14.0 simulator GN/compiler minimums, then passed
  archive-object checks and clean consumer links. Published r8 release
  artifacts remain unchanged.

## M0 Frozen Pilot Contract

### Public shape and status

The Java package is com.totalcross.mdb. The portable façade contains
MdbSession, MdbFrame, MdbImage, MdbEvent, and SurfaceMetrics. Internal.Native
is package-private and owns the stable native method declarations. The JVM-only
bootstrap lives under com.totalcross.mdb.jvm and is excluded from the portable
projection.

The private bridge ABI is version 1. The Board, Magic, and Doodle public C
ABIs remain version 2. Native.open negotiates the bridge version and required
capabilities, then reports the three C ABI versions. It returns no token when a
version or required capability is unsupported.

The bridge's stable status values are: 0 OK; -1 invalid argument or range;
-2 ABI mismatch; -3 unsupported backend/capability; -4 wrong thread;
-5 stale/closed handle; -6 stale surface generation; -7 device lost;
-8 out of memory; -9 backend/renderer failure; -10 capacity or queue limit.
Java façade methods translate nonzero statuses into MdbException while
preserving the numeric status for tests. These values are private to the Java
bridge, not a shared C ABI.

Capability bits are OFFSCREEN 0x01, OWNED_WINDOW 0x02, CPU 0x04, SKIA 0x08,
PNG_IMAGE 0x10, TEXT 0x20, POINTER_INPUT 0x40, and FRAME_DISCARD 0x80.
Each build returns only the bits it actually implements.

All Java long handle values are positive generation-checked tokens allocated by
a native-owned table; they are never cast pointers. Tokens for sessions, frames,
and images are scoped and validated against the owning session. The table frees
resources only after outstanding frames and callbacks release their references.

### Units, pixels, and threads

- Logical coordinates are finite float32 values in logical pixels, origin at
  top-left with positive y downward. Pointer event coordinates use the same
  unit. A radius is a logical-pixel value.
- Surface metrics return logical width/height as float32, drawable width/height
  as integer physical pixels, scale as float32 pixels per logical pixel, and a
  uint64 generation. A drawable replacement, resize, or scale change advances
  the generation. An acquired frame records its generation.
- The pilot uses CPU output as 8-bit RGBA sRGB, premultiplied alpha, with stride
  in bytes at least drawable_width * 4. Java paint colors are straight-alpha
  sRGB 0xAARRGGBB byte values. DoodleColor values are normalized channels.
- The fixture's PNG is decoded to immutable image pixels. Image creation copies
  or decodes input before returning. Doodle retains any renderer resources
  needed by an outstanding frame until the frame ends.
- open and native surface changes run on the platform UI/host thread. On mobile
  this is the UI thread. Event drain and event callbacks run on Board's
  authorized consumer thread. Frame acquisition, drawing, present, and discard
  run on the graphics-owner thread. M1 starts with coincident Board/CPU
  graphics affinity; any later split uses a bounded full-scene handoff.
- requestFrame is thread-safe, nonblocking, and coalesced. It wakes Board and
  survives an empty-queue-to-sleep race.
- close is idempotent. When called inside an event/frame callback it prevents
  new work immediately and defers destruction until that callback unwinds.
  When called outside callbacks it waits for quiescence before freeing callback
  state. Close discards outstanding frames and releases session-owned images.

### Stable Java native descriptors

Every raw Native method returns an int status. Java façade objects hide all
native tokens.

| Native method and descriptor | Inputs and outputs | Ownership, thread, and error rule |
|---|---|---|
| open(int, long, long[]) — (IJ[J)I | requested bridge ABI, required capability mask; out[0..5] = session token, negotiated bridge ABI, granted caps, Board ABI, Magic ABI, Doodle ABI | Host/UI thread. out length >= 6. On error no session is created and out is unchanged |
| surfaceMetrics(long, float[], int[], float[], long[]) — (J[F[I[F[J)I | output arrays hold logical width/height, drawable width/height, scale, and generation | Snapshot query; arrays need lengths 2, 2, 1, 1. No pointers escape |
| drainEvents(long, int, int[], float[], long[], int[]) — (JI[I[F[J[I)I | max 1..64; records have 4 ints/event [type,pointerId,button,keyCode]; values have 5 floats/event [x,y,width,height,scale]; timestamps are monotonic ns; outCount[0] is the count | Board consumer thread. Validate all arrays and multiplication before dequeue. Write only prefixes; errors leave queue and arrays unchanged |
| requestFrame(long) — (J)I | session token | Any thread; nonblocking and coalesced. Invalid/closed token returns stale handle |
| acquireFrame(long, long[]) — (J[J)I | out[0..2] = frame token, surface generation, sequence | Graphics-owner thread. out length >= 3; frame owns one acquired target until one terminal action |
| present(long, long) — (JJ)I | session and frame tokens | Graphics-owner thread. Success consumes the frame. Stale generation consumes by discard and returns stale surface |
| discard(long, long) — (JJ)I | session and frame tokens | Graphics-owner thread. Releases CPU maps, drawables, and backend sync without presentation; consumes the frame |
| clear(long, long, int) — (JJI)I | session, frame, ARGB | Graphics-owner thread and active frame only. Immediate validation; renderer failure is returned at frame completion |
| clipRect(long, long, float, float, float, float) — (JJFFFF)I | logical x, y, width, height | Graphics-owner thread; finite positive bounds; active frame |
| roundRect(long, long, float, float, float, float, float, int) — (JJFFFFFI)I | logical rect, logical radius, ARGB | Graphics-owner thread; active frame; invalid geometry returns invalid argument |
| createImage(long, byte[], int, int, long[]) — (J[BII[J)I | session, PNG bytes and checked offset/length; out[0] = image token | Session control thread, before drawing. Copy bytes synchronously; reject null, short, overflow, unsupported PNG, or allocation failure |
| drawImage(long, long, long, float, float, float, float) — (JJJFFFF)I | session, frame, image token, destination rect in logical pixels | Graphics-owner thread and active frame. Image is immutable; renderer retains it through the frame |
| releaseImage(long, long) — (JJ)I | session and image token | Idempotent Java Image.close releases the table owner reference; frame references defer destruction |
| drawLabel(long, long, String, float, float, float, int) — (JJLjava/lang/String;FFFI)I | session, frame, Java text, baseline x/y, logical size, ARGB | Graphics-owner thread and active frame. Uses the session's bundled Roboto Regular font |
| close(long) — (J)I | session token | Host/UI thread. Idempotent façade close; callback close defers final destruction until callback unwind |

The bridge uses JNI names generated from this same Native class for the desktop
JVM. TCVM's generator consumes the compiled portable class projection and
creates native wrappers that read NMParams, validate values, and call the same
private C operation helpers directly. Java long values are passed as signed
64-bit integers; no FFI buffer or JNI object is used by TCVM.

Array marshalling copies only the validated slice into native-owned memory.
JNI array/string pointers are released before queueing, waiting, invoking Java,
or calling a Board callback. Output arrays are fully capacity-checked before
native state changes. UTF-16 String length is measured in 16-bit code units;
valid surrogate pairs are converted to UTF-8 for Doodle, unpaired surrogates
and U+0000 are rejected, and no Java character pointer is retained. A byte[]
image slice is bounds-checked with overflow-safe arithmetic and copied before
decode. TCVM performs the equivalent copy from NMParams using the same
descriptor and helper validation.

One acquired frame has exactly one terminal action: present or discard.
Repeated terminal calls return stale handle. A presentation that detects a
stale surface generation releases the frame as discard and reports stale
surface. Session close also discards any outstanding frame. No Doodle renderer
presents directly.

## M0 Lookup: Call, Owner, Source, and Test

This table maps every pilot call to its owning public API, implementation
location, and narrow test. Paths marked new are planned additions; all current
ABI-2 entry points remain available.

| Pilot call | Owning API and implementation path | Narrow test |
|---|---|---|
| Open and ABI/capability handshake | Private composition in bindings/native/mdb_session.c; Board board_backend_create in board/src/board_core.c; Magic magic_context_create in magic/src/magic_context.c; ABI macros in each layer's version header | New tests/integration/session_open_test.c and existing tests/integration/consumer |
| Owned window or offscreen surface | Board backend config and board_backend_surface; new board/backends/sdl2/board_sdl2_backend.c for desktop; existing board/backends/headless/board_headless_backend.c for offscreen | Existing board/tests/board_headless_test.c; new SDL2 backend smoke |
| Surface metrics and generation | New versioned BoardSurfaceMetrics query in board/include/board/board_surface.h and board/src/board_core.c | New board/tests/board_surface_metrics_test.c: ABI mismatch, resize, generation |
| Bounded event drain | New board_backend_drain_events in board/include/board/board_backend.h and a bounded queue helper in board/src/board_event_queue.c | New board/tests/board_event_queue_test.c: limit, order, capacity, coalescing |
| Frame request | board_scheduler_request_frame in board/include/board/board_scheduler.h and board/src/board_core.c | New board/tests/board_scheduler_test.c: coalescing and empty-to-sleep wake |
| Acquire frame | magic_context_begin_frame in magic/include/magic/magic_context.h and magic/src/magic_context.c | Existing magic/tests/magic_cpu_test.c, extended for generation and ownership |
| Present or discard | magic_context_end_frame for present; new magic_context_discard_frame in magic/include/magic/magic_context.h and magic/src/magic_context.c | magic/tests/magic_cpu_test.c: exactly one terminal action and no present on discard |
| Clear, clip, and round rect | doodle_canvas_clear, doodle_canvas_clip_rect, doodle_canvas_draw_round_rect in doodle/include/doodle/doodle_canvas.h and doodle/src/doodle_renderer.c | Existing doodle/tests/doodle_provider_test.c and tests/integration/headless_skia.cpp |
| One image and lifetime | New DoodleImage creation/release and doodle_canvas_draw_image in doodle/include/doodle/doodle_image.h, doodle/include/doodle/doodle_canvas.h, doodle/src/doodle_image.c, and renderer provider ops | New doodle/tests/doodle_image_test.c: copy, retain, release, draw |
| One label | doodle_canvas_draw_text in doodle/include/doodle/doodle_canvas.h; immutable layout/measure additions in doodle/include/doodle/doodle_text.h and Doodle Skia provider | New doodle/tests/doodle_text_test.c for metrics and UTF-8; Java marshalling test for UTF-16 |
| Pointer down/up | BoardEvent values and bounded drain; no Java pointer or platform types | New board/tests/board_event_queue_test.c and TotalCrossSDK/src/test/java/com/totalcross/mdb/NativeMarshallingTest.java |
| Idempotent close | Private composition cleanup in bindings/native/mdb_session.c; destroy in Board, Magic, and Doodle owners | New tests/integration/session_lifecycle_test.c: repeated close, close in callback, late work |

The Java sources are planned under bindings/java/api and bindings/java/jvm.
The generated JNI header and private adapter live under bindings/java/jni.
The TotalCross fixture source and the two hashed assets are staged under
TotalCrossSDK/src/smokeTest/java/com/totalcross/mdb and
TotalCrossSDK/src/smokeTest/resources/mdb-luna. M5 adds the SDK projection
input and converter/bridge checks. Its native static adapter lives under
TotalCrossVM/src/nm/mdb and is registered through the existing bridge generator.
These locations do not create another public runtime layer.

## M0 Shared Fixture

The TotalCross fixture uses the exact asset bytes recorded by M0:

- TotalCrossSDK/src/main/resources/Roboto Regular.ttf, SHA-256
  79e851404657dac2106b3d22ad256d47824a9a5765458edb72c9102a45816d95.
- TotalCrossSDK/src/smokeTest/resources/image-compact/alpha-gradient.png,
  8 x 6 RGBA, SHA-256
  22aba9434bd6a2c101c69efa34da456599db9764b95e88777855d44b7dbd7afd.

Bundle the same font/image bytes for the M5-M7 fixture and include a manifest of
their hashes. Preserve the existing font license notice. Use one 320 x 240
logical view, origin top-left, scale 1 for the final frame.

The scene clears 0xFFF4F1EA, clips to [16,16,288,208], draws a filled round
rect [24,24,272,192] with radius 16 and color 0xFF233B68, draws the 8 x 6
image at [40,64,64,48] using nearest sampling, and draws the single label
Luna · café Ω · 1 at baseline (120,80), size 18, white, using the bundled font.
The final count of one records the scripted pointer up. Use the same drawing
order on every renderer and no platform fonts.

Before the final frame, resize the same logical view to drawable 640 x 480 at
scale 2, query generation 2, restore drawable 320 x 240 at scale 1, query
generation 3, then inject one pointer down/up pair. The expected drained event
trace is:

    RESIZE(320x240, scale=2, generation=2)
    RESIZE(320x240, scale=1, generation=3)
    POINTER_DOWN(id=7, LEFT, x=48, y=160, t=1033333334 ns)
    POINTER_UP(id=7, LEFT, x=48, y=160, t=1050000001 ns)

Resize events are drained before each generation assertion. Drain the input pair
with maxEvents=1 twice to prove bounded delivery and preserved order. The four
timestamps are monotonic: 1000000000, 1016666667, 1033333334, and 1050000001
ns. The fixture calls requestFrame after input and records the resulting
coalesced frame sequence. Every acquired frame is explicitly presented or
discarded.

The CPU output is sRGB premultiplied RGBA8888. M1 creates a deterministic
same-profile golden and stores its hash under artifacts/mdb-luna. Compare exact
bytes only when Skia source/build flags, font, size, scale, and CPU profile are
equivalent. For different supported raster builds, geometry bounds may differ
by at most 1 logical pixel; opaque interior color channels by at most 2/255;
antialiased edge and alpha coverage by at most 12/255. Compare text bounds
within 1 logical pixel and keep the same bundled font. Record the measured
goldens and tolerances in the fixture manifest; do not infer a common hash
across different Skia builds.

## Plan of Work and Gates

### M0 — Contract, matrix, fixture and acceptance criteria

Completed in planning-only commits in MDB, TotalCross, and depot. Sources and
revisions are listed above. The TotalCross Java17ClassFileTest passed with
Zulu 17.0.12. Local plans record target resolution, build/package sources, and
all identified toolchain differences.

### M1 — Evolve Board, Magic and Doodle

Preserve ABI-2, add versioned metrics and bounded event drain, monotonic event
timestamps, critical ordering, safe coalescing, and a wake handshake. Add exactly
one present/discard terminal action for every acquired frame. Keep callbacks
outside locks and deliver them on Board's authorized consumer thread. Move
portable Canvas dispatch into Doodle core, add Skia and recorder provider
coverage, immutable text layout/measurement, image creation, and resource
lifetime.

Acceptance commands:

    cmake -S . -B build/mdb-headless -DBOARD_BACKEND=HEADLESS -DMAGIC_BACKEND=CPU -DDOODLE_RENDERER=NONE -DMDB_BUILD_TESTS=ON -DMDB_BUILD_EXAMPLES=OFF
    cmake --build build/mdb-headless
    ctest --test-dir build/mdb-headless --output-on-failure

Also pass C/C++ public headers, boundary checks, provider/consumer tests, close,
resize, discard, late-work and managed exception-path tests when that boundary
exists. Preserve the existing demo and renderer profiles.

### M2 — Add SDL2 and qualify native toolchains

Use TotalCross revision bdd93f07fa1d59ede729d3d4db674215a045ea21 as the exact
integration source. That SDK source selects depot base revision
0fd3c98727c87a441bc9c8d2c8dd2b731ef0861a; MDB's dependency bootstrap pins the
tested M2 policy descendant 9281e6b1c252959b708707296b8ce3babf8a3f5c. The
descendant preserves the SDK-selected dependency/source revisions while adding
the API 24 and iOS deployment-target policy required by MDB. The SDK pins SDL2 2.32.8-r2 and Skia
158dc9d7-r8, plus libpng 1.6.48-r3, zlib-ng 2.1.6-r3, and zlib 1.3.1-r3.
Use SDL2 only for desktop; Android and iOS keep their native Board hosts.
Add explicit BOARD_BACKEND=SDL2 and Board::Sdl2 using SDL2::SDL2, implement
owned-window event delivery, wake, input, text, resize, scale, and CPU
presentation, and keep SDL3 profiles separate.

The canonical Linux SDK jobs use Ubuntu 22.04 and totalcross/linux images
v1.0.7, while depot's native-build policy uses totalcross/linux images v2.0.4.
Qualify glibc and ARMv7 compatibility from the actual static consumers before
accepting those artifacts. The required Windows target is Win32 x86 on
windows-2022 with Visual Studio 17 2022, -A Win32, /MT Release and /MTd Debug.
The required macOS target is arm64 on xcode-27. Android uses ubuntu-24.04,
SDK/target 36, minimum API 24, arm64-v8a, and NDK 28.2.13676358. iOS uses
xcode-27 and separate arm64 device and simulator builds. The device minimum is
13.0; Xcode 27.2 emits simulator arm64 minimum 14.0 when passed 13.0. The SDK
source workflow builds only the device archive; M2 added and passed a separate
arm64 simulator consumer in MDB.

For every CMake profile, preserve outputs under
build/mdb-<target>-<board>-<magic>-<doodle>; stage eventual M4 artifacts under
artifacts/mdb-luna/<target>/ so device and simulator archives cannot overwrite
one another. Build aggregation is compile evidence only; launch and runtime
smokes are recorded independently.

The local host is Apple silicon with Xcode 27.2 (Build 27B52), iOS SDKs 27.2,
CMake 4.3.0, Ninja 1.11.1, Android SDK 36, and NDK 28.2.13676358. iOS 27.2
simulator runtime and devices are available, but iOS 13 runtime is not
installed. The Android Emulator 36.3.10 and Android 7/API 24 arm64 system image
are installed; a dedicated API 24 AVD passed the app smoke. No physical Android
device is available. Docker, Podman, and a Windows/Visual Studio runner are
unavailable locally. Do not represent modern iOS simulator execution as iOS
13 runtime evidence, or a build as a device smoke. Continue local lanes; do
not dispatch remote CI or publish artifacts.

M2 first closes the mobile build/link gate only after an API 24 Android APK
and clean static consumer link, plus separate iOS arm64 device and simulator
builds and clean consumer links, pass with Skia built from the pinned r8 source
revision at supported deployment minimums. The published r8 iOS archives do
not meet that criterion. Inspect Android minimum SDK, iOS platform and minimum
version metadata, and Skia archive object metadata. Runtime evidence is a
separate report; use the available iOS 27.2 simulator only as a modern-runtime
smoke. The complete M2 gate also
requires the SDL2 desktop smoke and all available Linux and Win32 x86 consumer
build/link checks. A disabled linux-arm32v7-cross job does not replace the
active QEMU matrix lane.

#### M2 local evidence (2026-12-07)

The reconstructed cross-build and clean-consumer procedure, per-target
toolchains, cache boundaries, dependency checksums, artifact locations, and
known unrecoverable details are recorded in
[M2 Local Cross-Compilation Record](m2-cross-compilation-record.md).

- The freshly configured HEADLESS/CPU/NONE profile built and passed CTest 10/10.
  `python3 tests/configuration/check_combinations.py . cmake` also passed the
  supported/rejected backend configuration matrix.
- `scripts/test-sdl2-cpu-skia.sh` passed its three-frame SDL2 2.32.8 desktop
  smoke. After the GCC 7 compatibility fix it passed CTest 12/12, linked a
  clean installed-package consumer, and repeated the three-frame runtime smoke.
  The demo reported Board SDL2, Magic CPU, and Doodle Skia.
- `bash scripts/tests/test_fetch_depot_tools.sh` passed: fresh pinned fetch,
  reuse with untracked generated caches, and safe rejection of tracked edits or
  an existing checkout at a different ref.
- `bash scripts/test-android-api24.sh` built the Android arm64-v8a APK with
  minimum API 24, target SDK 36, and NDK 28.2.13676358. The APK manifest
  reports `sdkVersion:'24'`, `targetSdkVersion:'36'`, and `arm64-v8a`.
  `scripts/test-mobile-static-consumers.sh android-arm64-v8a` also built and
  linked a clean installed-package consumer at API 24.
- API 24 runtime: Android Emulator 36.3.10 booted the Android 7.0/API 24
  `default;arm64-v8a` system image, revision 9, in the new
  `MDB_M2_API24_ARM64` AVD. After the GCC 7 compatibility fix, the APK
  reinstalled successfully and `MagicDoodleBoardActivity` resumed in the
  foreground; logcat records `native overlay slot attached` and no fatal
  exception. Screenshot:
  `build/mdb-luna-m2/android-api24-runtime/api24-emulator-post-cstr.png`
  (SHA-256 `b969a2f0c3edb86f3deb6d2d59cdab7605cda7e1a2f304b9df777b1a57282f8e`).
  APK SHA-256: `87a4eabd781942968a345cfde03712d3eae036d2bb7e8b92d1333a43d39893b3`.
  This is API 24 emulator evidence; no physical device was available. Logs are
  under `build/mdb-luna-m2/android-api24-runtime/`.
- `scripts/build-mdb-ios-skia.sh ios-arm64` rebuilt pinned Skia source
  `158dc9d7d4cafb177b99b68c5dc502f8f4282092`. The 723-object archive has
  maximum minimum OS 13.0, SHA-256
  `9a19db58e000dc66e079ba3ea785702e6ec21df71a13558af693fd18cb232264`.
  `scripts/test-ios-static-consumer.sh ios-arm64` passed; the linked Mach-O
  reports the iOS device platform and minimum 13.0. Log:
  `build/mdb-luna-m2/ios-arm64-consumer.log`.
- `scripts/build-mdb-ios-skia.sh ios-simulator-arm64` rebuilt the same source
  for Xcode 27.2's arm64 simulator minimum 14.0. The 723-object archive has
  maximum minimum OS 14.0, SHA-256
  `6f5a4986d55c7472b73289a745f13358d25b1b7a0af6b7ed25cfe531cb7be9c5`.
  `scripts/test-ios-static-consumer.sh ios-simulator-arm64` passed; its linked
  Mach-O reports the iOS Simulator platform and minimum 14.0. Log:
  `build/mdb-luna-m2/ios-simulator-arm64-consumer.log`.
- After the GCC 7 compatibility fix, Android API 24 APK/consumer and both iOS
  device/simulator installed-package consumers were rebuilt. The iOS linked
  consumers still report device minimum 13.0 and simulator minimum 14.0. The
  two iOS clean-consumer commands used the already-qualified pinned r8 caches
  and dependency artifacts; the depot's current documentation-only commit
  differs from the revision recorded in those Skia cache markers.
- `scripts/test-ios-cpu-skia.sh` built, installed, and launched the CPU/Skia
  demo on the available iPhone 18 Pro / iOS 27.2 simulator. The captured screen
  shows the Doodle scene and native controls. Evidence:
  `artifacts/final/ios-cpu-simulator.png`. This is modern-runtime evidence only;
  it does not establish iOS 13 runtime behavior.
- Win32 x86 static link: LLVM clang-cl 23.1.7, LLD 23.1.7, CMake 4.3.0, xwin
  0.10.0 with Windows SDK 10.0.26100 and CRT version macros 14.44.35220. The full
  SDL2/CPU/Skia Release package built with the static `/MT` runtime, installed,
  and linked a clean consumer against the exported Board, Magic, and Doodle
  packages. Its executable is PE32/I386 (`IMAGE_FILE_MACHINE_I386`) and imports
  only Win32 system DLLs. Object directives confirm
  `RuntimeLibrary=MT_StaticRelease`. The repeatable check is
  `scripts/test-win32-x86-static-consumer.sh`; it builds, installs, and links
  but deliberately does not attempt to execute PE32 on macOS. The Skia Windows
  x86 r8 archive SHA-256 is
  `27d9a34f721340d5bf45181fc087568022433683830cd8526ceb38b857f27d3a`; SDL2,
  libpng, and zlib-ng archive hashes are `764aed2ee3b8dde0339b458fe716fc8d1ca2ff8293b68be0aac22072d122f0a1`,
  `79964d1c1b595489cdc56a12fcc54b64303d777e1c86af104f26945d9cbd9811`, and
  `23a7460da4789fd9aed22f5b945ad0fa8ee2d109408b2116de2ecb336b62be30`.
  The post-compatibility-fix consumer executable SHA-256 is
  `7485e81e249dde7de222bfdfb9dd8614853e590e201dff6d834ead6c4b8679b7`.
  Build and consumer logs are under
  `build/mdb-win32-x86-sdl2-cpu-skia-clang-release/`. This cross-link catches target
  architecture and package-export issues; Windows execution and the canonical
  Visual Studio 17 2022 builder remain unverified.
- Linux x86_64 clean consumer: built, installed, linked, and executed in
  `totalcross/linux-amd64:v1.0.7` under QEMU x86_64 on the local Lima arm64 VM.
  The image uses GCC 7.5.0 and GLIBC 2.27. ELF machine is X86-64, maximum
  required GLIBC is 2.27, consumer SHA-256
  `176678f5e731d7ada76c5d3002a94f23255d7393e820c94b4fb245e0ec1975d4`, and
  pinned Skia archive SHA-256
  `cf91ad98d7f20365245cb2aa84dce825402b2838c05dee8d6d2b9cdbf076f8c3`.
  Build and link logs are under
  `build/mdb-linux-x86_64-totalcross-v1.0.7-headless-cpu-skia/`.
- Linux aarch64 clean consumer: built, installed, linked, and executed in
  `totalcross/linux-arm64:v1.0.7`. The image uses GCC 7.5.0 and GLIBC 2.27.
  ELF machine is AArch64, maximum required GLIBC is 2.27, consumer SHA-256
  `937c7303021cda20721db441eba28dc410b777d47f8dc352fae101cd1ae4f513`, and
  pinned Skia archive SHA-256
  `9c034d320313f3ce83868391fde6d01b1e8834fe97f42743727b72b2d0f66b26`.
  Build and link logs are under
  `build/mdb-linux-aarch64-totalcross-v1.0.7-headless-cpu-skia/`.
- Linux armv7l clean consumer: built and installed with the exact v1.0.7
  armhf rootfs sysroot, GCC 11.4 hard-float cross tools, and pinned r8 Skia,
  libpng, and zlib-ng; the updated Skia renderer additionally compiled in
  GCC 7.5 C++17 mode from the exact image. The consumer linked against the
  exported packages and ran with `qemu-arm-static -cpu cortex-a7`. ELF is
  32-bit ARM EABI5 with `Tag_ABI_VFP_args=VFP registers` and maximum GLIBC
  2.27. Its merged CPU attribute says v8 because zlib-ng includes two
  runtime-dispatched ARMv8 objects; all project, Skia, and libpng objects are
  v7. The headless Skia pixel smoke passed with hash `b4a6c6d43e590ffe`, and
  the PNG decode/text layout/render resource smoke also passed under the
  Cortex-A7 model. Consumer SHA-256
  `75eac80d42a6d1f8f11752ac6555fbd9259ea7cd4d08b97a76ac3e00150c442b`; Skia
  archive SHA-256
  `630ce8030425e9b91a88a8dc55e13020f36c438a68853433f2e5046e270d0e98`.
  Build, clean consumer, and GCC 7.5 assembly logs/artifacts are under
  `build/mdb-linux-armv7l-totalcross-v1.0.7-headless-cpu-skia/`.
- ARMv7 headless Skia integration tests were also compiled from the installed
  API and run on QEMU Cortex-A7: `mdb_headless_skia` produced the expected
  deterministic pixel hash `b4a6c6d43e590ffe`, and `mdb_skia_resources`
  passed PNG decoding, text layout, draw, and frame lifetime checks.
- No physical Android device was available; API 24 emulator coverage passed.
  Remote CI was not dispatched. iOS 13 runtime coverage remains open.

### M3 — Add portable Java API and JVM/JNI route

Compile the portable API once at Java 17. Use javac -h on the internal Native
class and adapters to the same private C helpers. Package one desktop JAR with
platform/architecture native resources under META-INF/mdb/natives. Extract to
an immutable hash/variant directory, validate the manifest, and load by
absolute path. Keep the JVM bootstrap separate and excluded from the portable
class projection. Select native resources by OS and process architecture, not
by Java pointer width assumptions. Validate Java 17 converter compatibility
independently and reject unsupported APIs and JVM-only class references.

Gate: run the fixture and ABI/error tests in clean JVM processes on available
Linux x86_64, Windows x86, and macOS arm64 hosts. Windows x86 is only validated
when a 32-bit Java 17 runtime loads the I386 JNI binary. Verify class digests
for the portable projection and absence of JVM bootstrap classes/resources.

For the desktop SDL2 profile, the JVM bootstrap enters the existing
`board_app_run` loop on the caller thread and invokes a Java frame callback
from Board's frame callback. This is the host integration point for explicit
acquire/draw/present operations; it keeps SDL polling private and preserves the
M1 UI/graphics thread affinity. The callback is bounded by a frame limit for
the reference smoke and may close the session to request loop exit.

#### M3 validation record

- Java API, JVM bootstrap, and tests compiled with Zulu Java 17.0.12. `javac
  -h` generated the JNI header from `Internal.Native`; the portable projection
  contains 8 byte-identical classes and excludes JVM bootstrap classes and
  native resources.
- Configuring `MDB_BUILD_JNI=ON` with HEADLESS/CPU/NONE failed at configure
  time with the required SDL2/CPU/Skia profile message.
- macOS arm64: `scripts/build-mdb-jvm-macos-arm64.sh` and
  `scripts/test-mdb-jvm.sh` passed. CTest passed 12/12, `BridgeSmoke` passed,
  and the reference scene reported ABI 1 with C ABI 2/2/2 and 3 rendered
  frames. Cocoa required `-XstartOnFirstThread`.
- Linux x86_64: built and ran with Java 17.0.12 in
  `totalcross/linux-amd64:v1.0.7`
  (`sha256:d8917b7e05abd410dcf5ba640d686312ae6015af9b70076a2ed82007d11b766e`)
  under x86 emulation. `scripts/test-mdb-jvm-linux-x86_64.sh` passed with
  `SDL_VIDEODRIVER=dummy`; `BridgeSmoke` passed and the reference scene
  reported ABI 1, C ABI 2/2/2, and 3 frames. This is a headless/container run,
  not a physical Linux desktop/display run.
- Windows x86: clang-cl 23.1.7 + LLD + xwin produced an I386 PE32 JNI DLL and
  the DLL is present in the combined JAR. The DLL exports the generated JNI
  declarations and uses the static CRT. No 32-bit Java 17 Windows process or
  Windows runtime was available, so load and execution are not claimed.
- The combined JAR SHA-256 is
  `27eaab6dd2dd3737f26280fcb67a0e35f43a41797a95be3b41f01f760a2fb9df`; the
  portable JAR SHA-256 is
  `ecf7faed1b4c873fa52445ce049bf496cd2af43a57d0a5138b4dd6ddab5eae96`.
  The JAR contains `macos-arm64`, `linux-x86_64`, and `windows-x86` variants.
  Linux's `libpng16.so.16` is bundled and SHA-256 checked before loading.
- JNI library hashes: macOS arm64
  `807e3b0f1cde02da26dcecd78622a2c7383fb338dd04b91cc29e6f76b08bd5df`, Linux
  x86_64 `7eeec1246f10204316bb8d884fb73e8c2ce5c811a5805500a137e9fdeb7de5e6`,
  and Windows x86
  `6d1cca32b1968b8312741143bb764bad23644f71370623f338ca87f097b5efab`.
- The selected Roboto Regular asset is bundled with its OFL notice and
  registered for each JVM process through CoreText, Fontconfig, or the Windows
  private-font API before a session opens. Its SHA-256 is
  `79e851404657dac2106b3d22ad256d47824a9a5765458edb72c9102a45816d95`.
- No remote CI was dispatched and no artifact was published. The Windows x86
  runtime gate remains open for a real 32-bit Java 17 Windows host.

### M4 — Package and verify the artifact handoff

Install versioned static archives, public headers, CMake configs/targets, and
transitive dependency identities separately from the desktop JAR. Stage every
required target and the iOS arm64 simulator slice. Record OS/arch, ABI/API,
compiler/CRT, backend/profile, dependency pins, checksums, and provenance. Test
clean consumers, link maps for duplicate Skia/SDL major versions, and
wrong-architecture diagnostics.

Gate: every mandatory static package and the local JAR/projection has a
checksum and clean-consumer result. Record exact artifact paths and pins. A
missing mandatory artifact keeps downstream gates closed.

#### M4 local execution (2026-12-08)

- `python3 scripts/package-mdb-static.py --m2-root <M2-worktree> --m3-root
  <M3-worktree> --depot-root <TotalCross-depot-worktree>` staged eight
  deterministic archives under ignored `build/mdb-m4/archives/`, installed
  package trees under `build/mdb-m4/packages/`, and the M3 JAR/projection under
  `build/mdb-m4/desktop-jvm/`. The script verifies the M2 producer commit,
  clean tracked M2 tree, each external archive checksum, and each embedded
  Skia checksum before writing `artifacts/mdb-m4/package-manifest.json` and
  `artifacts/mdb-m4/SHA256SUMS`.
- Extract each archive with
  `tar -xzf build/mdb-m4/archives/mdb-static-0.1.0-<profile>.tar.gz -C
  build/mdb-m4/extracted/<profile>/`. Configure a fresh build directory from
  `tests/integration/consumer` with
  `-DCMAKE_PREFIX_PATH=build/mdb-m4/extracted/<profile>/install` and
  `-DMDB_CONSUMER_LINK_SKIA=ON`; add each profile's target toolchain and pinned
  dependency roots. The configure/build logs, CMake caches, clean consumer
  binaries, and linker maps are under `build/mdb-m4/consumers/<profile>/`.
- `python3 scripts/finalize-mdb-m4-report.py` verifies the extracted file lists
  and per-file SHA-256 values, archive checksums, fresh-consumer prefixes and
  binaries, target architecture/minimum metadata, one pinned Skia identity per
  map, the desktop SDL2 identities, and the wrong-architecture rejection. It
  writes `artifacts/mdb-m4/consumer-report.json` and marks the package consumer
  results as passed. `shasum -a 256 -c artifacts/mdb-m4/SHA256SUMS` verifies all
  eight static archives and both JVM artifacts.
- All eight fresh archive consumers built and linked. macOS arm64 linked at
  13.0 and ran; Win32 x86 linked as PE32/I386 Release `/MT`; Linux x86_64,
  aarch64, and armv7l linked with maximum GLIBC 2.27 and ran in their pinned
  TotalCross v1.0.7 profiles (ARMv7 under QEMU Cortex-A7); Android arm64-v8a
  linked at consumer API 24 (producer library build API 26); iOS device linked
  at 13.0; and iOS simulator arm64 linked at 14.0. Windows runtime and mobile
  device/simulator execution remain outside this artifact handoff gate.
- The staged M3 desktop JAR passed `BridgeSmoke` and its three-frame reference
  scene. The staged portable projection matched all eight portable classes in
  the JAR. A macOS arm64 CMake consumer rejected the Win32 x86 package during
  package discovery and reported its Board config as `0.1.0 (32bit)`; the
  package archive's object header reports `IMAGE_FILE_MACHINE_I386`.
- Package and dependency identities, target profiles, ABI/API values, compiler
  and CRT details, archive/file checksums, consumer hashes, and report paths
  are in `artifacts/mdb-m4/package-manifest.json` and
  `artifacts/mdb-m4/consumer-report.json`. `artifacts/mdb-m4/README.md` records
  the local handoff procedure. Third-party dependency archives remain external.
- Mac M2 producer caches did not explicitly pin a deployment target. The
  archived package's fresh consumer was linked with an explicit macOS 13.0
  target and its Mach-O reports minimum 13.0; the producer-target omission is
  retained in the profile metadata rather than inferred away.
- `MDB-M2-Linux-ARM64` was started only for the Linux clean consumers and is
  stopped after validation. M2 and depot worktrees/caches remain read-only.

### M4.5 — Consume the handoff from standalone C and JVM showcases

Build two independent macOS arm64 applications from the exact M4 static archive
and desktop JAR. Both expose Drawing and Interaction views with the same
320-by-240 logical scene, palette, PNG, controls, and 600 ms transition. Keep
the C app in C11 and use only installed public MDB headers/targets; compile the
Java app against the public M3 API on Java 17. Do not rebuild or modify M4
artifacts, change the bridge, or add TotalCross SDK dependencies.

Gate: both clean consumers compile and open real SDL2/CPU/Skia windows. Confirm
view switching, clipped and transformed artwork, image/text/shapes, mouse and
keyboard activation, hover/pressed visuals, transition completion, resizing,
and clean close. Document the Java gaps and exact build/run commands. Keep the
existing BridgeSmoke fixture intact and stop before M5.

#### M4.5 local execution (2026-12-08)

- Consumed, without rebuilding, the M4 archive
  mdb-static-0.1.0-macos-arm64-sdl2-cpu-skia.tar.gz with SHA-256
  2a6e55328bd453d6445a15e80f1ba37c6e604f9fccf6248e752b31ec55a9002b and
  mdb-desktop.jar with SHA-256
  27eaab6dd2dd3737f26280fcb67a0e35f43a41797a95be3b41f01f760a2fb9df.
  The copied alpha-gradient.png has SHA-256
  22aba9434bd6a2c101c69efa34da456599db9764b95e88777855d44b7dbd7afd.
  The jar contains META-INF/mdb/natives/macos-arm64/libmdb_jni.dylib; the
  extracted library reports Mach-O arm64. Archive and jar hashes match the M4
  handoff manifest; the asset hash matches the M3 fixture.
- Extracted the archive under ignored build/mdb-m4.5/, then configured and
  built a fresh C consumer against its installed headers and CMake exports in
  build/mdb-m4.5/c-consumer-ui/. The C source remains C11; its CMake target
  selects the C++ linker driver because the installed Skia static libraries
  need the C++ runtime. The resulting executable is Mach-O arm64.
- Compiled the standalone Java consumer with javac --release 17 against the
  exact M4 jar and ran it with Zulu Java 17.0.12 and -XstartOnFirstThread.
  No JAR or binding changes were needed. Exact clean build and launch commands
  are in examples/mdb-m4.5/README.md.
- In real macOS windows, both versions switched views, rendered the same
  clipped composition and PNG, accepted pointer and keyboard activation, and
  completed the short progress animation. Hover color and layered translucent
  rounded-rectangle shadow were visible. Window Zoom exercised the resize path
  in both applications. The C window exited on Esc; the Java window exited via
  the macOS Window > Close command. A process check found neither app running.
- Captured both views from each live window at resized dimensions:
  artifacts/mdb-m4.5/screenshots/c-drawing.png,
  artifacts/mdb-m4.5/screenshots/c-interaction.png,
  artifacts/mdb-m4.5/screenshots/java-drawing.png, and
  artifacts/mdb-m4.5/screenshots/java-interaction.png. The Java interaction
  capture shows the hovered button after pointer and Space activation; the C
  interaction capture shows the normal button after pointer and keyboard use.
- Recorded Java API gaps in the sample README: no Canvas transform/save/restore,
  simple rectangle primitive, text measurement, named key constants, or frame
  callback timestamp; clipRect has no restore. The app handles these locally
  with affine coordinate math, rounded-rectangle primitives, System.nanoTime,
  ASCII-compatible SDL2 key values, and by clipping content after drawing the
  header and footer. No binding changes were made.
- The existing M4 branch codex/mdb-luna-m4 was pushed and already synchronized
  with origin on 2026-12-08; its build artifacts remain unpublished. M4.5 is a
  local review checkpoint only. M5-M7 remain not started.

### M4.5 expansion local execution (2026-12-08)

This checkpoint implements the user's M4.5 demo request from the exact base
commit `b87c01b4dbff0bda9e23e8c6dd948bc30f8eee7f`. The attached
`plans/MDB-Demo-Specification.md` defines visible scene details and acceptance;
the three attached mockups in `plans/references/` guide the colors and
composition. The separate Luna handoff and all M5 work remain outside this
checkpoint.

`examples/mdb-m4.5/demos/c/main.c` is a standalone C11 application that uses
the installed public M4 Board, Magic, and Doodle package exports.
`examples/mdb-m4.5/demos/java/com/totalcross/mdb/demo/MdbDemos.java` is its
Java 17 counterpart. Each starts one of three resizable windows: Drawing
Gallery at 960 × 600, Embedded Dashboard at 800 × 480, or Quotes at 432 × 768.
They share the same Roboto font, palette, nearest-neighbor PNG, four-product
30-point fixture, simulated pressure sequences, and interaction behavior.
The runnable commands and platform limits are in
`examples/mdb-m4.5/demos/README.md`.

The Java API needed saved canvas state, translate/scale/rotate, stroked lines,
and Roboto text measurement. These were added to `MdbFrame` through private
JNI entries. Additive sized `MdbSession.open` and `MdbRuntime.open` overloads
preserve the prior default-size API while allowing the three scene viewports.
The separately versioned development artifact is
`mdb-desktop-0.1.0-m4.5.1-dev.jar`; the archived M4 JAR and static package were
consumed unchanged.

C and Java fixture checks both report four products with 30 points each and
dashboard gauge acceptance steps `0/10/16/20/30`. The live bridge smoke
renders transforms, lines and Roboto text in a real window, measures the test
string at 57.86 logical units, rejects zero scale, and then discards the frame.
The fresh C demo build passed, Java 17 compilation and fixture verification
passed, and CTest passed 12/12. Both apps ran in macOS arm64 windows. Evidence
contains eight app-only PNGs and three silent H.264 MP4s in
`artifacts/mdb-m4.5-expansion/`; `manifest.json` records input and output
hashes, dimensions, versions, codecs, durations, and interaction sequence.
Gallery video duration is 8.4 seconds: it shows the complete 4.2-second live
capture twice to satisfy the clip-length range while preserving a full loop.
The dashboard clip is 13 seconds, and Quotes is 15 seconds. The videos are
1920 × 1080, yuv420p, 30 fps, with no audio.

M4.5 expansion is complete as a local review checkpoint. No artifact was
published or branch pushed. M5 remains not started.

### M4.5 refinement

The expansion review is recorded in
[the architectural handoff](MDB-M45-Architecture-and-Visual-Handoff.md).
The refinement branch contains the C frame-lifetime correction, private ABI-2
JVM bridge, first-error Canvas cleanup, optional weighted-text and polygon
provider table, revised Quotes composition, Gallery circle/outline fixes, and
Dashboard pressure/history corrections. The development JAR reports
implementation version `0.1.0-m4.5.2-dev`; its SHA-256 is
`160e51b02271f27d249a78f50849e9724bcdebf3bbbb2e0b6fdf1a79132ea559`. The JNI
library SHA-256 is
`beaf45fd50e07d3a758d296c523859013886094453b5b9cf0d91988ed9bb8f90`.

The local macOS arm64 qualification used SDL2 / CPU / Skia and Zulu Java
17.0.12. `scripts/build-mdb-jvm-macos-arm64.sh` succeeded;
`scripts/test-mdb-jvm.sh` reported portable projection 8/8, CTest 12/12,
`MDB bridge smoke passed`, and the three-frame reference scene smoke. The C
consumer built against an install of the same development core. Both C and
Java `--verify-fixture` checks passed. The 24 real-window images and their
hashes are in `artifacts/mdb-m4.5-refinement/manifest.json`.

This is a local review checkpoint, not full acceptance. The specified
fault-injection/mixed-ABI cases and three refinement MP4s remain pending. The
video recorder could not reliably isolate the Java window in the local desktop
session, so the historical ABI-1 clips remain untouched and are not cited as
refinement evidence. Android, iOS, Linux, Windows, and Web remain unqualified.
The original M4 artifacts remain the baseline for M5, which stays paused. The
user authorized pushing the refinement branch; no merge, PR, or remote CI was
requested.

### M5 — Prove the JVM/TCVM bridge with a headless SDK app

Add an explicit MDB portable-class allowlist/projection input to Gradle, J2TC
validation, and NativeBridgeGenerator. Register generated NMParams wrappers in
TCVM after declaration/definition and 32-character encoded-symbol collision
checks. Link MDB only into opt-in VM builds. Keep one descriptor source and one
C helper per semantic operation. Feed the portable classes once into the pilot
TCZ conversion input; do not expand to shared SDK TCZ packaging in this pilot.

Gate: run the fixture on JVM and headless TCVM for handshake, 64-bit token,
array slice, UTF-16 text, error, input order, and close. Compare class digests
before conversion and status/event traces after it. Confirm the stock TCVM
without MDB still builds. Run 32-bit TCVM execution on Win32 or armv7l if a
runner is available.

### M6 — Deliver the opt-in Java simulator slice

Route a real SDK application through MDB in the current simulator. Begin with
an owned SDL2 CPU/Skia window. Preserve launcher and event-thread contracts.
Use offscreen MDB with PreviewFrameSink for IDE preview and define the pixel
format, row stride, and immutable snapshot lifetime. On macOS arm64 verify
initial process thread, AWT EDT, managed event thread, graphics ownership, and
reopen/classloader behavior. Keep the 7.x default unchanged and retain the
legacy simulator as recovery.

Gate: the app opens, draws, receives input, resizes, closes and reopens.
Preview and multi-session/classloader smoke pass separately. Windows Win32
requires a compatible 32-bit JVM run; Windows x64 cannot stand in for it.

### M7 — Prove static device slice and advance 7.x integration

Run the same fixture and Java implementation as TCZ on desktop TCVM with SDL2
and on physical Android using the native host. Verify redraw, pause/detach/
resume, stale-frame rejection, input, scale, and shutdown. Build/link MDB on
the full static matrix and verify physical iOS plus an embedded Linux reference
before promoting a profile. Compare current 7.x path and pilot for event order,
CPU frame p50/p95/p99, memory, Java allocations, and readbacks using the same
scene and assets.

Gate: one fixture and API behave consistently in JVM and TCVM, every required
static target has build/link evidence, hardware evidence is explicit, and a
rollback procedure is recorded.

### M8 — Add asynchronous modal callbacks

Implement a scoped result dispatcher for issue #574 and callback variant for
issue #423. Keep legacy popup() behavior. New modal flow blocks parent focus
without a nested pump, returns a dismiss/cancel handle, restores focus, and
delivers one result on a later UI turn.

Gate: button, back, programmatic cancel, suspend, termination, repeated cancel,
and modal-during-composition cases pass on the current simulator and a native
TCVM profile. Keep biometric and permission APIs outside this change.

### M9 — Add structured text editing

Add UTF-16 edit/snapshot handling for Edit and MultiEdit while preserving
physical keyboard paths. Bind Android InputConnection and iOS editor integration
to a session/revision with local surrounding text, selection, and caret
snapshot. Test replacement, deletion, committed/composing text, stale
acknowledgements, focus, rotation, autocorrect, accented and supplementary
characters, ZWJ input, and selection on real keyboards.

Gate: emulator protocol tests and physical Android/iOS keyboard validation pass;
report unavailable hardware explicitly.

### M10 — Prove styles, animation, and promotion criteria

Move one real styled control through shared drawing and animation while keeping
current Graphics behavior outside the fixture. Extend the scene with transition,
clip, image, and text coverage. Measure redraw, scale, idle, interruption,
allocations, and regression budgets on physical hardware. Keep GPU optional and
qualify by host. Keep the current backend default throughout the pilot.

Gate: the control and fixture pass on JVM and TCVM. Record profile support,
recompile/TCZ compatibility, and rollback evidence in a promotion handoff.

## Surprises & Discoveries

- The SDK pin already selects the exact SDL2 2.32.8-r2 and Skia
  158dc9d7-r8 releases named by the pilot. Depot target resolution maps Win32
  to Visual Studio 17 2022 and MultiThreaded.
- The active Linux armv7l SDK matrix uses QEMU/container builds even though its
  separate cross-build job is disabled.
- Azul Zulu lists a Windows x86 32-bit JDK 17. The local host is macOS arm64
  with Zulu JDK 17.0.12, so it cannot validate Windows x86 JNI execution.
- The SDK/depot Linux image tags, Android API defaults, and iOS Xcode/deployment
  metadata differed. M2 resolved Linux with v1.0.7/GLIBC 2.27 consumer evidence
  and aligned the mobile build floors; M4 must preserve those package profiles.
- The M2 macOS producer cache does not pin `CMAKE_OSX_DEPLOYMENT_TARGET`.
  M4 records that omission and independently links the extracted static package
  into a clean arm64 consumer with macOS 13.0 as its explicit minimum.
- A native Ubuntu 22.04 arm64 build required GLIBC_2.34, newer than the
  TotalCross v1.0.7 images' GLIBC_2.27. Building and running the clean
  x86_64/aarch64 consumers in their exact Ubuntu 18.04 image profiles reduced
  the maximum requirement to GLIBC_2.27 and passed in both targets.
- The first Linux package configuration selected the x86_64 Skia archive for
  every Linux processor. The Doodle build and installed-package config now map
  x86_64, aarch64, and armv7l explicitly and fail for other Linux processors.
  CMake 3.22 also needs `find_package(OpenGL COMPONENTS OpenGL EGL)` to expose
  the Skia r8 `OpenGL::EGL` target; the build and installed config now export
  both imported targets.
- GCC 7.5's libstdc++ in the TotalCross image does not provide the C++17
  non-const `std::string::data()` symbol emitted by the renderer. Replacing the
  two calls with `c_str()` made the installed Skia consumer link against the
  SDK runtime. The changed renderer also compiled with the image's GCC 7.5
  headers and C++17 mode.
- The armv7l image cannot directly start on the local aarch64 Lima kernel,
  including with its registered QEMU binfmt handler. M2 instead used the
  image's extracted armhf sysroot, hard-float GCC 11 cross tools, pinned Skia,
  libpng, and zlib-ng, and QEMU user-mode. The clean consumer runs under both
  `qemu-arm-static` and the Cortex-A7 CPU model. Its ELF is ARM EABI5 with VFP
  arguments and maximum GLIBC_2.27. This proves the linked ABI and target
  runtime on ARMv7 but is not a native GCC 7.5 package build.
- At the exact TotalCross source SHA, Gradle already declares SDK/target 36,
  minSdk 24, NDK 28.2.13676358, and iOS 13.0 on xcode-27. MDB Gradle still
  declares SDK/target 35 and its mobile workflows only inspect source files.
- The selected depot base source had API 23 as its global Android build default
  and Skia r8 Android build input. M2 changed the local source-build policy to
  API 24 and the clean consumer passed; published archives remain untouched.
- The TotalCross workflow has no iOS simulator archive/consumer job. MDB must
  build device and simulator slices separately; only iOS 27.2 runtime is
  locally available, so iOS 13 runtime behavior remains unverified.
- The MDB depot bootstrap file deps/totalcross-depot-tools.ref contains the
  Skia release label skia-158dc9d7-r7, but deps/fetch-depot-tools.sh
  interprets its value as a Git commit. M2 replaced the mismatched label with
  the policy descendant recorded in the Decision Log; TotalCross's base pin is
  unchanged.
- The first SDL2 demo build linked successfully but backend creation returned
  BOARD_ERROR_PLATFORM with an empty SDL error. Inspection showed the port had
  reused SDL3's boolean SDL_Init condition; SDL2 returns zero on success. The
  backend now follows SDL2's return contracts, and the three-frame runtime
  smoke passed after correction.
- The M4.5 C executable uses a C++ linker driver despite its C11 source because
  the installed Skia renderer is distributed as C++ static libraries. Keeping
  this at the example target avoids changing any public layer boundary.
- The SDL2 desktop backend already drives frames at 60 Hz. Requesting another
  frame from each callback flooded wake events and starved the window; removing
  the redundant requests restored input responsiveness. Retina drawing also
  needs drawable-pixel transforms while pointer hit testing stays in logical
  coordinates, so the sample keeps separate input and render transforms.
- M3's public Java Canvas API omits transforms/save/restore, a plain rectangle,
  text metrics, named key constants, and frame timestamps. clipRect cannot be
  restored. The Java showcase records and works around those gaps locally; they
  do not block side-by-side use of the archived API.
- The M4.5 expansion specification intentionally changes the earlier
  sample-only workaround: gauge segments, rotated morph geometry, and layered
  modal clipping need the same save/restore, transforms, line, and text-width
  operations in Java. The additive methods are private-bridge backed and are
  packaged into a separate development JAR; the M4 JAR and archive hashes
  remain unchanged. Focused Java smoke reports a Roboto advance of 57.86 units,
  and rejects a zero transform scale while discarding its acquired frame.
- The existing Java open methods selected a fixed 320 × 240 window. The three
  specification viewports therefore required additive width/height overloads;
  retaining the old overloads preserves prior callers.
- Automated menu scripting did not produce click events in the screen-capture
  frames. A small temporary macOS CGEvent mouse helper delivered the backdrop
  and row clicks used by the Quotes recording; sampled frames show Coffee,
  the dismissed list, and Cocoa in that order.
- The gallery’s real screen recording covered one 4.2-second loop, shorter
  than the specification’s approximate 8–16-second video range. Repeating
  that captured loop once produces the committed 8.4-second clip without
  claiming a second distinct interaction.
- The SDK package workflow configures Pods for arm64 simulator architecture but
  only packages an iOS device build. The published depot Skia simulator slice
  has iOS 18.5 object minimums, above MDB's 14.0 floor; the separately rebuilt
  slice passed its clean consumer.
- Both published Skia r8 iOS archives contain objects marked for iOS 18.5. The
  Xcode 27.2 clean device consumer links with output minimum 13.0 but emits
  linker warnings about those objects. The arm64 simulator consumer links
  with output minimum 14.0 despite `-mios-simulator-version-min=13.0`, and its
  Skia objects are marked 18.5. Neither published slice currently qualifies
  the intended deployment floor.
- The first local rebuild set GN's `ios_min_target=13.0` but still produced
  objects marked iOS 27.2. That GN value alone does not set the compiler's
  deployment target for this static-library build. Rebuild with the matching
  `IPHONEOS_DEPLOYMENT_TARGET` exported to GN and Ninja; corrected archives
  now report minimums 13.0 (device) and 14.0 (simulator).
- The first iOS 27.2 launch stayed on SpringBoard because this SDK requires
  scene lifecycle adoption. The iOS demo now declares a UIWindowScene
  configuration and creates its window in a scene delegate; the repeated
  simulator smoke reached the rendered scene and native controls.
- M1 used available Skia r4/r5/r7 caches. M2 separately rebuilt the exact
  pinned r8 source revision for iOS; the published r8 archive remains
  incompatible with the deployment floors and was not rewritten.
- The installed NDK sysroot has `libvulkan.so` from API 26 upward, not at API
  24. The local Android arm64 CPU/Skia compile therefore used API 26; the clean
  installed-package consumer separately linked the app at API 24. Device
  runtime evidence remains unavailable.
- The SDL3/OpenGL smoke initially blocked in Cocoa's swap wait with a
  non-active window. SDL3 now leaves GL swap nonblocking because Board's
  scheduler owns the desktop frame cadence; the isolated three-frame smoke
  then passed.
- Vulkan validation exposed that Skia's default semaphore wait takes ownership
  of the acquire semaphore. The provider now passes `false`, leaving the
  semaphore owned and destroyed by Magic as required by the interop lifetime.
- On this macOS host, xwin plus clang-cl/LLD could produce a real Win32 x86
  static consumer. The first clean link found two Windows-only export defects:
  the installed Doodle package selected the x64 Skia archive and omitted
  `opengl32`. The package config now selects by pointer size and exports that
  Windows system library; a fresh Release consumer then linked successfully.
- A Debug `/MTd` attempt is not supported by the locally fetched xwin payload:
  it does not include `libcmtd.lib`, and the published Skia archive is a
  Release build with `_ITERATOR_DEBUG_LEVEL=0`. Only Release `/MT` is claimed
  from this cross toolchain; the canonical Visual Studio builder must validate
  its separate Debug profile.
- The armv7l zlib-ng archive contains two ARMv8-annotated CRC/insert objects in
  its runtime-dispatched archive. The linked consumer therefore advertises
  `Tag_CPU_arch=v8` despite every Skia, pinned libpng, and project object being
  ARMv7. The CPU-dispatched headless draw and PNG/text resource integration
  tests both passed under Cortex-A7; the optional ARMv8 functions were not
  executed on the tested path.
- The refinement Skia family lookup can silently return a fallback face for
  an unavailable requested family. The provider now checks the resolved
  family before accepting the weighted layout.
- The first Java Gallery outline used separately stroked short line segments;
  their joins were visible in the real-window capture. Filling an outer
  rounded rectangle and repainting its inner surface produced a clean outline
  in the corrected Java phase-2 capture.
- AVFoundation screen capture worked for the C window but did not reliably
  isolate the Java window in this local desktop session. Refinement MP4s stay
  pending instead of treating the historical ABI-1 videos as equivalent.

## Decision Log

- Decision: keep Java 17 as the first JVM and portable-class target.
  Rationale: it matches the SDK build and package workflows, and the Java 17
  converter fixture passed under the SDK converter.
- Decision (M0, superseded by M2): keep the application Android minimum at API
  24 while retaining the depot-wide NDK API default at 23.
  Rationale: the initial plan treated the lower static build target as
  independent of app deployment. The user's M2 requirement explicitly calls
  for an API 24 depot build/consumer profile, so M2 updated the depot
  default and Skia build input while leaving existing immutable release
  artifacts unchanged.
- Decision: treat Android API 24 and both iOS arm64 destinations as a mobile
  build/link gate independent of runtime availability.
  Rationale: the local machine has the required NDK and Xcode toolchains, an
  Android API 24 emulator, and a modern iOS 27.2 simulator, but no physical
  Android device or iOS 13 runtime. This keeps the API 24 and modern simulator
  runtime evidence distinct from physical-device and iOS 13 runtime claims.
- Decision: keep TotalCross's source pin at depot base
  0fd3c98727c87a441bc9c8d2c8dd2b731ef0861a, and set MDB's
  deps/totalcross-depot-tools.ref to tested local policy descendant
  9281e6b1c252959b708707296b8ce3babf8a3f5c.
  Rationale: the original Skia r7 label was a package release tag, not a Git
  source revision. The descendant retains the selected source/dependency
  revisions while carrying the M2 API 24 and iOS deployment-target policies
  required by MDB's reproducible builders. The TotalCross source itself remains
  unchanged.
- Decision: implement the SDL2 provider against SDL2's zero-success return
  convention and keep SDL3-specific conventions isolated in its adapter.
  Rationale: the source APIs have materially different signatures and success
  values; the first linked runtime exposed this mismatch before the SDL2 lane
  was accepted.
- Decision: build and export Linux Skia archives by explicit processor, and
  discover both OpenGL and EGL for the Linux r8 renderer.
  Rationale: the x86_64-only selection failed on the aarch64 SDK container,
  while CMake 3.22 did not create `OpenGL::EGL` from an unqualified OpenGL
  lookup. Clean installed consumers now link for x86_64, aarch64, and armv7l.
- Decision: retain `std::string::c_str()` at the Skia text boundaries for the
  C++17 renderer.
  Rationale: it preserves the read-only text contract and links against the
  GCC 7.5 libstdc++ shipped in TotalCross's Linux SDK images; C++17's mutable
  `data()` overload is absent there.
- Decision: qualify the SDK/depot Linux image mismatch and iOS prebuilt
  deployment floor using actual consumer objects and runtime checks; do not
  change central policies based on names alone.
  Rationale: a native Ubuntu 22.04 consumer exceeded the SDK's GLIBC_2.27
  baseline, while consumers built in the v1.0.7 images fit it. The armv7l
  consumer uses the exact image sysroot and a Cortex-A7 QEMU runtime because
  the local aarch64 guest cannot launch its arm32 container directly.
- Decision: keep published Skia r8 artifacts immutable and rebuild locally
  from its exact pinned source revision with explicit iOS 13.0 device and 14.0
  arm64 simulator minimums. Pass each minimum through both the GN argument and
  `IPHONEOS_DEPLOYMENT_TARGET`; accept a slice only when its archive objects
  and clean consumer agree with that platform minimum.
  Rationale: Xcode 27.2 reports iOS 18.5 object minimums in published r8
  archives, and the first GN-only local rebuild produced 27.2 objects. The
  arm64 simulator consumer emitted 14.0 even when passed 13.0. These artifacts
  cannot prove either deployment floor without compile-target verification.
- Decision: keep Windows x64 optional and separate from required Win32 x86.
  Rationale: current SDK ships Win32 x86 TCVM; a 64-bit Java host cannot load
  an I386 JNI library.
- Decision (M3): expose a bounded JVM-only run-loop entry through the private
  `Internal.Native` declaration class and call the Java frame callback from
  Board's existing frame callback on the caller thread.
  Rationale: SDL2 event polling is private to `board_app_run`; no public
  nonblocking pump exists. A callback keeps event polling private and makes
  frame operations execute on the SDL/UI thread without adding another public
  C ABI. The descriptor is additive to the M0 list and is excluded from
  TotalCross-specific behavior; it uses only `java.lang.Runnable`.
- Decision (M3): register the bundled Roboto Regular font in each JVM process
  before opening the native session. The loader extracts the licensed font to
  an immutable, hash-named location and invokes a private per-platform
  registration method.
  Rationale: a JAR-only font resource is not visible to the selected Skia text
  provider. Process registration keeps the Java fixture's expected text face
  stable without adding a public C font API.
- Decision (M3): bundle Linux `libpng16.so.16` as a manifest-verified JNI
  dependency and load it by absolute path before `libmdb_jni.so`.
  Rationale: the Linux JNI library uses the pinned system PNG build while the
  macOS JNI library links the static PNG archive; explicit dependency loading
  avoids relying on a build-time loader path.
- Decision (M4): stage eight required static target packages from the verified
  M2 install trees at commit `29e11058667c96a19a9ca4b91152929c665a1999`;
  validate relocated copies with fresh installed-package consumers and keep
  the Java JAR/projection as separate artifacts.
  Rationale: M2 already built and linked each target against its approved
  system profile. M4 verifies the actual staged handoff rather than rebuilding
  those libraries under an unrecorded toolchain.
- Decision (M4): write versioned static package archives under the ignored
  `build/mdb-m4/` directory, and check in only the machine-readable provenance,
  checksums, and consumer report under `artifacts/mdb-m4/`.
  Rationale: the install bundles are generated outputs and the third-party
  Skia, SDL2, PNG, and zlib archives must remain external; the report keeps
  their identities and hashes reviewable without vendoring binaries.
- Decision (M4.5): keep the paired C and Java showcases under
  examples/mdb-m4.5/ and consume only the already staged M4 archive/JAR.
  Rationale: this proves that installed CMake exports and the public Java API
  support standalone consumers while preserving the immutable handoff and
  making Java gaps visible without adding binding scope.
- Decision (M4.5): map Java drawing transforms explicitly in sample code, draw
  header/footer before the non-restorable content clip, and layer translucent
  rounded rectangles for the soft shadow.
  Rationale: these sample-local techniques work with the published M3 API and
  do not imply new renderer or widget APIs.
- Decision (M4.5): use the SDL2 backend's existing frame cadence and separate
  logical pointer transforms from drawable-pixel rendering transforms.
  Rationale: extra per-frame requests starved input, and Retina surfaces use a
  distinct drawable size while hit testing remains in window coordinates.
- Decision (M4.5 expansion): add Java `MdbFrame` save/restore,
  translate/scale/rotate, stroked-line, and Roboto text-measure operations
  through the existing private JNI bridge; keep the stable M4 package and Java
  JAR immutable, and package the development variant separately.
  Rationale: the expanded showcase requires rotating rounded geometry, 30
  individual gauge dashes, scoped clipping, and matching C/Java text layout.
  Sample-local geometry workarounds would duplicate Canvas semantics and could
  not restore clips. The API methods map to existing public Doodle operations;
  text measurement queries the same Roboto `DoodleTextLayout` used by drawing.
  The focused bridge smoke, source tests, and new artifact hash qualify this
  additive route without changing the M4 handoff.
- Decision (M4.5 expansion): add sized Java window-open overloads alongside
  the existing defaults, and keep the drawing methods additive in the
  separately versioned development JAR.
  Rationale: the demos need three exact logical viewport sizes, while the
  released M4 JAR must remain immutable and existing Java callers must retain
  their original defaults.
- Decision (M4.5 expansion): share one 30-point data fixture and one set of
  layout/interaction rules across the C11 and Java 17 implementations; store
  source, docs, and checksummed runtime evidence in Git.
  Rationale: paired source code and a deterministic fixture make cross-language
  behavior reviewable, while generated package/JAR outputs remain reproducible
  build products rather than new vendored runtime dependencies.
- Decision (M4.5 expansion): repeat the live-captured 4.2-second Gallery clip
  once to produce an 8.4-second comparison video.
  Rationale: the result retains the full morph cycle and reaches the specified
  approximate video duration; the manifest discloses that it is a repeated
  capture.
- Decision (M4.5 refinement): keep weighted text and solid polygon fill as
  optional, size-checked Doodle provider extensions and keep the ABI-2 Java
  calls private to the bridge.
  Rationale: the scenes need those two primitives, while the existing public
  provider prefix and stable M4 artifacts remain compatible and unchanged.
- Decision (M4.5 refinement): record the macOS arm64 profile and 24 screenshot
  states, but leave video capture and the listed ABI/failure-injection cases
  pending when they cannot be evidenced reliably.
  Rationale: a static image or historical ABI-1 clip cannot establish live
  animation or behavior of the new bridge.
- Decision (M4.5 refinement): push only the refinement branch after the user
  requested that the completed commits be sent; do not merge, open a PR, or
  dispatch remote CI.
  Rationale: the authorization is scoped to sending the branch commits, while
  the checkpoint and M5 boundary remain unchanged.
- Decision: use clang-cl 23.1.7, LLD, and xwin only as supplemental Win32 x86
  Release compile/link evidence on macOS; keep Visual Studio 17 2022 on
  windows-2022 as the canonical target lane.
  Rationale: no Windows runner is available locally, but the cross toolchain
  can consume the pinned I386 archives and verify the installed static package
  ABI without claiming Windows runtime or MSVC validation. The failed Debug
  attempt is recorded separately and is not accepted as a gate.
- Decision: implement Board event delivery with a fixed-capacity 256-event
  queue guarded by a short C11 atomic lock. Coalesce only adjacent compatible
  resize, scale, pointer-move, and scroll events; never evict critical events;
  return an explicit capacity error when the queue cannot preserve one.
  Rationale: producers may post from platform threads while one Board consumer
  drains bounded batches, and callbacks must run without the queue lock.
- Decision: preserve the existing ABI-2 Doodle provider prefix and append a
  size-checked canvas/resource operations table. Doodle core owns the public
  canvas dispatch and resource references; legacy providers retain their
  existing begin/end path.
  Rationale: this enables one portable Canvas API without reinterpreting the
  existing provider ABI or exposing renderer types in public headers.
- Decision: use a provider-owned immutable text layout and PNG image object,
  with Doodle-core ownership and frame-scoped retains.
  Rationale: renderers can measure/decode with their native implementation;
  an image or layout released during a frame remains valid through end_frame.
- Decision: render CPU frames into a Magic-owned staging buffer and copy them
  to the Board surface only on `magic_context_end_frame()`.
  Rationale: writing into a mapped surface during an acquired frame would make
  a discarded frame visible despite the new explicit discard operation.
- Decision: defer `BoardApp` final destruction while a Board callback is active
  and close the backend event sink before releasing it.
  Rationale: an application may request destruction from an input, update, or
  frame callback; shutdown must run once after the callback unwinds, and late
  producer work must be rejected.
- Decision: cap encoded PNG input at 64 MiB, decoded RGBA at 256 MiB, text at
  1 MiB, and recorder output at 1024 commands.
  Rationale: image, layout, and test-provider allocations must fail explicitly
  before unbounded resource growth.
- Decision: discard an acquired Vulkan image by waiting for device work and
  recreating the swapchain when swapchain-maintenance support is unavailable.
  Rationale: the image must not be presented or reused as an acquired frame;
  the SDL3/MoltenVK validation smoke confirmed the release path twice.
- Decision: keep SDL3/OpenGL swap nonblocking and let Board schedule desktop
  frames at its normal cadence.
  Rationale: a blocking Cocoa swap stalled the local headless smoke runner and
  duplicated the pacing already performed by Board's event loop.
- Decision: retain the pinned TotalCross dependency source revisions as the
  gate while leaving published release assets immutable.
  Rationale: M1 used local Skia r4/r5/r7 caches; M2 rebuilt exact Skia r8 source
  for the iOS floors. Original archive versions remain separately identified
  in provenance and are not silently replaced.

## Validation and Acceptance

M0 used source inspection at the three stated revisions, remote ref checks,
depot target resolution, asset hashes, current Azul Zulu availability, and the
focused converter test below. No release, package build, runtime demo, JNI
launch, or platform cross-build was run because M0 is planning-only.

From TotalCrossSDK on the clean bdd93f07f worktree:

    ./gradlew-agent test --tests tc.tools.converter.modernjava.Java17ClassFileTest

Result: passed in 17 seconds with Zulu JDK 17.0.12. The wrapper log is
TotalCrossSDK/agent-logs/20261207-132523-test-full.log in the local M0
worktree. The Java 17 fixture compiles and reaches J2TC construction; it does
not prove full MDB API conversion or TCZ runtime behavior.

M1 entry command:

    cmake -S . -B build/mdb-headless -DBOARD_BACKEND=HEADLESS -DMAGIC_BACKEND=CPU -DDOODLE_RENDERER=NONE -DMDB_BUILD_TESTS=ON -DMDB_BUILD_EXAMPLES=OFF
    cmake --build build/mdb-headless
    ctest --test-dir build/mdb-headless --output-on-failure

M1 results recorded on 2026-12-07 in the isolated `codex/mdb-luna-m1`
worktree, based on M0 commit `f025ea0`:

- The exact headless / CPU / NONE acceptance configuration built and passed
  CTest 10/10, covering public C/C++ headers, architectural boundaries,
  configuration rejection, Board events/scheduler/resize/close, Magic present
  and discard, and Doodle provider/recorder behavior.
- Headless / CPU / Skia using the local 158dc9d7-r7 cache built and passed
  CTest 12/12, including deterministic frame output, PNG decode, text metrics,
  and resource retention until `end_frame()`.
- Standalone Board, Magic, and Doodle packages rebuilt, passed their tests
  (2/2, 1/1, and 3/3), and installed their static targets, CMake exports, and
  public headers. Installed headers match their layer include trees.
- SDL3 / CPU / Skia passed CTest 12/12. SDL3 / OpenGL / Skia passed CTest
  13/13 after the nonblocking swap adjustment. SDL3 / Metal / Skia passed
  CTest 13/13. Each desktop demo test ran three frames.
- SDL3 / Vulkan / Skia built and passed the validation-layer smoke: two
  acquire/discard cycles followed by a three-frame presented demo, with no
  Vulkan validation errors in captured stdout or stderr.
- iOS simulator / CPU / Skia compiled successfully for arm64. No iOS simulator
  was booted, so this is build evidence only.
- Android native / CPU / Skia compiled for arm64-v8a with NDK 28.2 at API 26.
  API 24 compatibility and APK/device execution remain unverified.

The local renderer builds used cached Skia 158dc9d7-r4/r5/r7 artifacts; the
exact pinned r8 dependency, the Windows and Linux consumer toolchains, and
mobile runtime behavior are not part of this M1 evidence. No package was
published and no change was merged into a default branch.

## Risks and Open Questions

- Run the Android app on physical API 24 hardware when available; APK metadata,
  clean static consumer link, and Android 7/API 24 arm64 emulator smoke pass.
- Run on an iOS 13 device/runtime. M2 verified the iOS 13 device archive and
  consumer link, plus a modern iOS 27.2 simulator smoke.
- Carry the selected Roboto font's license notice into the pilot fixture.
- Build and run the required Windows x86 JNI profile only with an actual
  32-bit Java 17 process and I386 library.
- Validate the Win32 x86 package on the canonical Windows Server 2022 / Visual
  Studio 17 2022 `-A Win32` builder when a local or authorized runner is
  available; the current clang-cl/xwin lane is supplemental cross-link evidence.

## Idempotence and Recovery

Keep all follow-up work in isolated feature worktrees based on reviewed
integration commits. Use focused additive APIs, inspect staged paths, and run
git diff --cached --check before every commit. Never amend, rebase, force-push,
push, merge, publish artifacts, or create issues/PRs without explicit
authorization. Preserve the pre-existing dirty checkouts and local artifacts.

The M0 source plan and matrix can be re-read and inspected without side effects.
The converter test is safe to rerun; the SDK wrapper writes its logs under
TotalCrossSDK/agent-logs. Native build/package outputs are not part of M0.

## Outcomes & Retrospective

M0 committed a revision-pinned plan and profile matrix in all three planning
repositories. The Java 17 converter test and depot target-resolution checks
passed. M0 did not change runtime code, build profiles, package metadata, or
published artifacts.

M1 is complete in the local isolated MDB worktree. ABI-2 remains intact; Board
now exposes bounded/coalesced event delivery and metrics, Magic provides a
present-or-discard frame lifecycle, and Doodle core dispatches portable Canvas
operations with a recorder and immutable image/text resources. The acceptance
and locally available native profile checks passed as listed above.

M2 is complete for all locally available build/link gates: SDL2 desktop,
Android API 24 APK/consumer/emulator runtime, rebuilt iOS device 13.0 and
simulator 14.0 archive/consumer gates, modern iOS simulator runtime, Win32 x86
Release cross-link, and Linux x86_64/aarch64/ARMv7 hard-float consumers against
the TotalCross v1.0.7 / GLIBC 2.27 targets. The published iOS r8 archives
remain incompatible with the target floors; locally rebuilt outputs are
qualified and recorded. Physical Android, iOS 13 device runtime, canonical
Windows Visual Studio validation, and Windows x86 JNI execution remain
environment-dependent follow-ups. No remote CI or artifact publication was
performed.

M3 is complete for the locally available implementation and JVM gates. The
portable Java projection and combined desktop JAR passed the macOS arm64 and
Linux x86_64 Java 17.0.12 smokes; macOS CTest passed all 12 tests. The combined
JAR also carries the Win32 x86 I386 DLL, but Windows runtime loading remains
unverified until a 32-bit Java 17 Windows host is available. No remote CI was
dispatched and no artifact was published.

M4 is complete for the local package handoff gate. Eight deterministic static
archives, the desktop JAR, and portable projection have checksums and provenance
in `artifacts/mdb-m4/`; every static archive passed a clean consumer built from
its extracted package. The available desktop and Linux consumers also ran, the
link maps contain one pinned Skia archive per profile and only SDL2 for desktop,
and the Win32 I386 package was rejected by a 64-bit macOS consumer at package
discovery. Windows runtime and mobile device execution were not part of this
handoff. M4 artifacts were not published. The codex/mdb-luna-m4 branch was
pushed at the user's request and was already synchronized with origin.

M4.5 is complete for the local consumer showcase gate. The C11 and Java 17
applications built from the unmodified M4 handoff, rendered and interacted in
real macOS windows, resized, and closed cleanly. Four resized-window captures,
exact build/run commands, input hashes, and the Java API gap inventory are
checked in with the example and this checkpoint. No M4 artifact was published.
M4.5 itself was not pushed. M5 remains not started.

The M4.5 expansion is complete as a local checkpoint from exact base commit
`b87c01b4dbff0bda9e23e8c6dd948bc30f8eee7f`. It adds the standalone C11 and
Java 17 Gallery, Dashboard, and Quotes applications, a focused additive Java
Canvas bridge and sized-open API, and separately versioned development-JAR
instructions. C and Java use the same font, PNG, fixture, palette, dimensions,
and visible behavior. The stable M4 JAR and static package hashes remain
unchanged. Both fixture verifiers passed, the C app built, Java compiled, the
live bridge smoke passed, and CTest passed 12/12. Eight app captures and three
silent H.264 videos are recorded with checksums and runtime metadata in
`artifacts/mdb-m4.5-expansion/manifest.json`. The Gallery capture is repeated
once to reach 8.4 seconds; the Dashboard and Quotes videos run 13 and 15
seconds. The new scenes were executed on macOS arm64 with SDL2/CPU/Skia; other
platforms remain unverified. Nothing was published or pushed. M5 remains not
started.

The M4.5 refinement checkpoint is implemented and locally qualified on macOS
arm64. It adds weighted text and polygon drawing to Doodle and the private
ABI-2 bridge, aligns the C and Java scenes, and records 24 real-window PNGs.
The ABI-2 development JAR and JNI library hashes, asset hashes, screenshot
states, and local smoke results are recorded in
`artifacts/mdb-m4.5-refinement/manifest.json`. The existing CTest/JVM suite
passed 12/12.

The three refinement MP4s, all listed wrong-thread/callback-close/stale-handle
and mixed-ABI cases, and execution outside macOS arm64 remain open. The Java
screen recorder did not reliably capture its window, so no video was fabricated
or borrowed from the ABI-1 expansion. The refinement branch was pushed at the
user's request; M5 remains paused.

## Editorial Report — M4.5 expansion checkpoint

### Editorial Summary

The original standalone M4.5 examples demonstrated that C and Java could
consume the same desktop handoff, but they did not provide the three visual
scenes or the Java drawing operations needed for closer parity. This
checkpoint adds those scenes and records their visible behavior in comparable
C/Java captures and clips. Reviewers can follow the build commands in
`examples/mdb-m4.5/demos/README.md`, launch each scene, and compare the files in
`artifacts/mdb-m4.5-expansion/`.

### Original Plan versus Actual Outcome

The attached specification requested Gallery, Dashboard, and Quotes in C and
Java, a minimal Java Canvas extension where needed, and separate implementation
and runtime-evidence commits. All three apps and the bridge extension were
implemented. The requested eight PNGs and three silent MP4s were captured and
committed separately from source. Gallery’s live 4.2-second capture
is repeated once in the 8.4-second delivery clip to meet both full-loop and
approximate clip-length expectations; the manifest discloses this choice. The
checkpoint stops before M5 and the separate Luna integration handoff.

### What Changed

`bindings/java/api/com/totalcross/mdb/MdbSession.java`,
`bindings/java/api/com/totalcross/mdb/Internal.java`,
`bindings/java/jvm/com/totalcross/mdb/jvm/MdbRuntime.java`,
`bindings/java/jni/mdb_jni.cpp`, and the native session files add the sized
open and Canvas operations. `scripts/package-mdb-jvm-jar.py` can set a
separate development implementation version while preserving its default
stable-JAR behavior. `examples/mdb-m4.5/demos/c/` and
`examples/mdb-m4.5/demos/java/` implement the paired apps. Shared font, license,
PNG, fixture, documentation, attached spec and mockup references are recorded
under `examples/mdb-m4.5/demos/` and `plans/`. PNG and video evidence is under
`artifacts/mdb-m4.5-expansion/`.

### Decisions and Trade-offs

The Java additions use existing public Doodle Canvas operations through the
private JNI adapter, so no new C runtime layer or foreign graphics type was
introduced. Sized-open overloads preserve older Java calls. One fixture and
shared geometry rules support direct comparison; the M4 archive and stable
JAR remain unchanged. Runtime captures use a side-by-side 1920 × 1080 canvas,
which preserves scene proportions and gives both implementations the same
input sequence. Repeating the Gallery capture satisfies the requested video
length but does not add a new animation pass beyond the original recorded
loop.

### Unexpected Problems and Discoveries

The Java session API only opened the default 320 × 240 window, so it could not
represent the three specified viewports until additive size overloads were
added. Automated menu scripting also failed to put physical click events into
the screen recording; a temporary CGEvent helper produced the Quotes backdrop
and row clicks that appear in the final frames. The first Gallery recording
was 4.2 seconds, so the final clip repeats it once and records that fact in its
manifest.

### Validation and Measurable Results

The C demo was built with `cmake --build build/mdb-m4.5/demos-c --parallel`.
`./build/mdb-m4.5/demos-c/mdb_demo_c --verify-fixture` and the Java
`MdbDemos --verify-fixture` both reported four products × 30 points and passed
gauge steps 0/10/16/20/30. Java sources compiled with `javac --release 17`.
The real-window `BridgeSurfaceSmoke` measured the Roboto sample at 57.86
logical units, rejected a zero scale, then discarded the frame. `ctest --test-dir build/mdb-jni-m4.5-dev --output-on-failure` passed
12/12. All eight PNGs are
app-only captures. The three MP4s are silent H.264, 1920 × 1080, yuv420p, 30
fps, with durations 8.4, 13, and 15 seconds. Exact hashes and image/video
metadata are in `artifacts/mdb-m4.5-expansion/manifest.json`.

### Useful Evidence and Examples

The primary implementation is in `examples/mdb-m4.5/demos/`; build and launch
commands and controls are in its `README.md`. The implementation is recorded
in commit `f052f93`; `examples/mdb-m4.5/java/com/totalcross/mdb/showcase/BridgeSurfaceSmoke.java`
exercises the new Java operations against a real window. The eight stills and
three paired videos demonstrate the gallery morph, the dashboard at 6.4 bar
and through its controls, and the Quotes list plus Coffee/Cocoa detail states.
`plans/MDB-Demo-Specification.md` and `plans/references/` preserve the
provided acceptance text and mockups.

### Limitations, Remaining Work, and Open Questions

Only macOS arm64 SDL2/CPU/Skia execution is claimed for the new scenes. Android,
iOS, Linux, Windows, web, and physical-device behavior remain unverified. The
versioned development JAR is built under ignored `build/` output; its checksum
and exact rebuild commands are documented, but the binary itself is not
checked in. The Gallery video repeats a recorded cycle once. M5, TCVM, the
Luna integration handoff, publication, and push remain outside this completed
checkpoint.

### Possible Article Angles

For C and Java graphics-binding maintainers, “Keeping two standalone drawing
clients visually aligned” can explain how one fixture, shared logical units,
and side-by-side running-app evidence catch drift. For JNI authors, “Adding
just enough Canvas state to a Java bridge” can show the small set of operations
required to preserve transform and clipping behavior while keeping native
handles private.

### Suggested Narrative

Start with three independently styled mockups and the gap between the M3 Java
Canvas API and the drawing operations required by the Gallery, gauge, and
modal sheet. Explain the constraints: immutable M4 binaries, independent C and
Java clients, common data and viewport sizes, and a checkpoint before M5.
Compare sample-local workarounds with an additive JNI-backed Canvas extension.
Describe the sized-open overload and the real-click capture issue, then show
the paired scenes, fixture checks, bridge smoke, and eight stills/three clips.
State that only macOS arm64 was executed and that the Gallery clip repeats one
recorded loop. The next separate decision is whether to begin M5.

### Claims Requiring Human Review

Keep the dashboard and market prices labeled simulated; they are deterministic
fixtures, not live telemetry or financial data. Preserve the Roboto license
text when redistributing its font. No external publication or compatibility
claim for untested platforms is supported by this checkpoint.

Revision note: 2026-12-08. Replaced the M4.5 expansion in-progress note with
observed build/runtime outcomes and a factual editorial report after completing
the three scenes, bridge smoke, CTest, screenshots, and videos. This records
the requested scope only; M5 and the Luna handoff remain paused.
