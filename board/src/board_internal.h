/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#ifndef BOARD_INTERNAL_H
#define BOARD_INTERNAL_H
#include <board/board_app.h>
#include <stdatomic.h>

typedef void (*BoardSchedulerWake)(void *user_data);
struct BoardFrameScheduler { atomic_bool locked; BoardFrameCallback callback; void *user_data; BoardSchedulerWake wake; void *wake_user_data; uint64_t previous_timestamp_ns; unsigned running : 1; unsigned requested : 1; };
struct BoardNativeSurface { BoardBackend *owner; BoardSurfaceMetrics metrics; BoardSurfaceCpuInterface cpu; BoardSurfaceOpenGLInterface opengl; BoardSurfaceMetalInterface metal; BoardSurfaceVulkanInterface vulkan; BoardSurfaceWebInterface web; };
typedef BoardResult (*BoardBackendRun)(BoardBackend *backend, BoardEventSink sink, void *user_data);
typedef BoardResult (*BoardBackendStart)(BoardBackend *backend);
typedef void (*BoardBackendStop)(BoardBackend *backend);
typedef void (*BoardBackendDispose)(BoardBackend *backend);
typedef BoardResult (*BoardNativeViewSlotCreate)(BoardBackend *backend, const BoardNativeViewSlotConfig *config, BoardNativeViewSlot *slot);
typedef void (*BoardNativeViewSlotDestroy)(BoardNativeViewSlot *slot);
typedef BoardResult (*BoardNativeViewSlotApply)(BoardNativeViewSlot *slot);
struct BoardNativeViewSlot { BoardBackend *backend; void *implementation; BoardRect frame; BoardRect clip; uint8_t visible; uint8_t clip_enabled; BoardNativeViewZOrder z_order; };
struct BoardBackend { BoardNativeSurface surface; BoardFrameScheduler scheduler; atomic_bool event_locked; BoardBackendKind kind; BoardHostMode host_mode; const char *name; char version[64]; void *implementation; BoardBackendRun run; BoardBackendStart start; BoardBackendStop stop; BoardBackendDispose dispose; BoardNativeViewSlotCreate native_slot_create; BoardNativeViewSlotDestroy native_slot_destroy; BoardNativeViewSlotApply native_slot_apply; BoardEventSink event_sink; void *event_data; uintptr_t consumer_thread_id; uint64_t last_event_timestamp_ns; uint8_t *pixels; uint32_t width, height, stride; float scale; BoardEvent events[BOARD_EVENT_QUEUE_CAPACITY]; uint32_t event_head; uint32_t event_count; unsigned dispatching : 1; unsigned app_closed : 1; };
struct BoardApp { BoardBackend *backend; BoardAppCallbacks callbacks; void *user_data; uint32_t operation_depth; unsigned running : 1; unsigned started : 1; unsigned destroy_requested : 1; unsigned finalizing : 1; };
#ifdef __cplusplus
extern "C" {
#endif
BoardResult board_headless_backend_init(BoardBackend *backend, const BoardBackendConfig *config);
#if BOARD_BUILD_SDL2
BoardResult board_sdl2_backend_init(BoardBackend *backend, const BoardBackendConfig *config);
#endif
#if BOARD_BUILD_SDL3
BoardResult board_sdl3_backend_init(BoardBackend *backend, const BoardBackendConfig *config);
#endif
#if BOARD_BUILD_ANDROID
BoardResult board_android_backend_init(BoardBackend *backend, const BoardBackendConfig *config);
#endif
#if BOARD_BUILD_IOS
#ifdef __cplusplus
extern "C" {
#endif
BoardResult board_ios_backend_init(BoardBackend *backend, const BoardBackendConfig *config);
#ifdef __cplusplus
}
#endif
#endif
#if BOARD_BUILD_WEB
BoardResult board_web_backend_init(BoardBackend *backend, const BoardBackendConfig *config);
#endif
BoardResult board_backend_run_internal(BoardBackend *backend, BoardEventSink sink, void *user_data);
uintptr_t board_thread_identity(void);
void board_scheduler_set_wake(BoardFrameScheduler *scheduler, BoardSchedulerWake wake, void *user_data);
BoardResult board_backend_emit_event(BoardBackend *backend, BoardEventSink sink, void *user_data, const BoardEvent *event);
#ifdef __cplusplus
}
#endif
#endif
