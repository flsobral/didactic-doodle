/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include "board_internal.h"
#include <board/board_android.h>
#include <board/board_ios.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void board_app_event(void *data, const BoardEvent *event);
static void board_app_operation_begin(BoardApp *app);
static void board_app_operation_end(BoardApp *app);
static void board_app_finalize_destroy(BoardApp *app);

static void board_lock(atomic_bool *locked) {
    while (atomic_exchange_explicit(locked, 1, memory_order_acquire)) {
    }
}

static void board_unlock(atomic_bool *locked) {
    atomic_store_explicit(locked, 0, memory_order_release);
}

uintptr_t board_thread_identity(void) {
#if defined(_MSC_VER)
    static __declspec(thread) unsigned char marker;
#else
    static _Thread_local unsigned char marker;
#endif
    return (uintptr_t)&marker;
}

static int board_backend_authorize_consumer_locked(BoardBackend *backend) {
    uintptr_t current = board_thread_identity();
    if (backend->consumer_thread_id == 0) {
        backend->consumer_thread_id = current;
        return 1;
    }
    return backend->consumer_thread_id == current;
}

BoardResult board_surface_query_interface(BoardNativeSurface *surface, BoardSurfaceInterfaceId id, uint32_t version, void *out, size_t size) {
    if (!surface || !out) return BOARD_ERROR_INVALID_ARGUMENT;
    if (version != BOARD_ABI_VERSION) return BOARD_ERROR_VERSION;
    if (id == BOARD_SURFACE_INTERFACE_CPU) {
        if (size < sizeof(BoardSurfaceCpuInterface)) return BOARD_ERROR_INVALID_ARGUMENT;
        memcpy(out, &surface->cpu, sizeof(surface->cpu));
        return BOARD_OK;
    }
    if (id == BOARD_SURFACE_INTERFACE_OPENGL && surface->opengl.create_context) {
        if (size < sizeof(BoardSurfaceOpenGLInterface)) return BOARD_ERROR_INVALID_ARGUMENT;
        memcpy(out, &surface->opengl, sizeof(surface->opengl));
        return BOARD_OK;
    }
    if (id == BOARD_SURFACE_INTERFACE_METAL && surface->metal.layer) {
        if (size < sizeof(BoardSurfaceMetalInterface)) return BOARD_ERROR_INVALID_ARGUMENT;
        memcpy(out, &surface->metal, sizeof(surface->metal));
        return BOARD_OK;
    }
    if (id == BOARD_SURFACE_INTERFACE_VULKAN && surface->vulkan.create_surface) {
        if (size < sizeof(BoardSurfaceVulkanInterface)) return BOARD_ERROR_INVALID_ARGUMENT;
        memcpy(out, &surface->vulkan, sizeof(surface->vulkan));
        return BOARD_OK;
    }
    if (id == BOARD_SURFACE_INTERFACE_WEB && surface->web.canvas_selector) {
        if (size < sizeof(BoardSurfaceWebInterface)) return BOARD_ERROR_INVALID_ARGUMENT;
        memcpy(out, &surface->web, sizeof(surface->web));
        return BOARD_OK;
    }
    return BOARD_ERROR_UNAVAILABLE;
}

BoardResult board_surface_query_metrics(BoardNativeSurface *surface, uint32_t version, BoardSurfaceMetrics *out) {
    BoardBackend *backend;
    if (!surface || !out || out->struct_size < sizeof(*out)) return BOARD_ERROR_INVALID_ARGUMENT;
    if (version != BOARD_ABI_VERSION) return BOARD_ERROR_VERSION;
    backend = surface->owner;
    if (!backend) return BOARD_ERROR_UNAVAILABLE;
    board_lock(&backend->event_locked);
    *out = surface->metrics;
    board_unlock(&backend->event_locked);
    return BOARD_OK;
}

void board_scheduler_set_wake(BoardFrameScheduler *scheduler, BoardSchedulerWake wake, void *user_data) {
    if (!scheduler) return;
    board_lock(&scheduler->locked);
    scheduler->wake = wake;
    scheduler->wake_user_data = user_data;
    board_unlock(&scheduler->locked);
}

BoardResult board_scheduler_start(BoardFrameScheduler *scheduler, BoardFrameCallback callback, void *user_data) {
    BoardSchedulerWake wake;
    void *wake_user_data;
    if (!scheduler || !callback) return BOARD_ERROR_INVALID_ARGUMENT;
    board_lock(&scheduler->locked);
    scheduler->callback = callback;
    scheduler->user_data = user_data;
    scheduler->previous_timestamp_ns = 0;
    scheduler->running = 1;
    scheduler->requested = 1;
    wake = scheduler->wake;
    wake_user_data = scheduler->wake_user_data;
    board_unlock(&scheduler->locked);
    if (wake) wake(wake_user_data);
    return BOARD_OK;
}

BoardResult board_scheduler_request_frame(BoardFrameScheduler *scheduler) {
    BoardSchedulerWake wake = NULL;
    void *wake_user_data = NULL;
    if (!scheduler) return BOARD_ERROR_INVALID_ARGUMENT;
    board_lock(&scheduler->locked);
    if (!scheduler->running) {
        board_unlock(&scheduler->locked);
        return BOARD_ERROR_INVALID_ARGUMENT;
    }
    if (!scheduler->requested) {
        scheduler->requested = 1;
        wake = scheduler->wake;
        wake_user_data = scheduler->wake_user_data;
    }
    board_unlock(&scheduler->locked);
    if (wake) wake(wake_user_data);
    return BOARD_OK;
}

void board_scheduler_stop(BoardFrameScheduler *scheduler) {
    if (!scheduler) return;
    board_lock(&scheduler->locked);
    scheduler->running = 0;
    scheduler->requested = 0;
    board_unlock(&scheduler->locked);
}

BoardResult board_scheduler_step(BoardFrameScheduler *scheduler, uint64_t timestamp_ns) {
    BoardFrameCallback callback;
    void *user_data;
    double delta;
    if (!scheduler) return BOARD_ERROR_INVALID_ARGUMENT;
    board_lock(&scheduler->locked);
    if (!scheduler->running) {
        board_unlock(&scheduler->locked);
        return BOARD_ERROR_INVALID_ARGUMENT;
    }
    if (!scheduler->requested) {
        board_unlock(&scheduler->locked);
        return BOARD_OK;
    }
    delta = scheduler->previous_timestamp_ns && timestamp_ns >= scheduler->previous_timestamp_ns
        ? (double)(timestamp_ns - scheduler->previous_timestamp_ns) / 1000000000.0 : 0.0;
    if (timestamp_ns < scheduler->previous_timestamp_ns) timestamp_ns = scheduler->previous_timestamp_ns;
    scheduler->previous_timestamp_ns = timestamp_ns;
    scheduler->requested = 0;
    callback = scheduler->callback;
    user_data = scheduler->user_data;
    board_unlock(&scheduler->locked);
    callback(user_data, timestamp_ns, delta);
    return BOARD_OK;
}

static int board_event_is_coalescible(BoardEventType type) {
    return type == BOARD_EVENT_RESIZE || type == BOARD_EVENT_SCALE_CHANGED ||
        type == BOARD_EVENT_POINTER_MOVE || type == BOARD_EVENT_SCROLL;
}

static int board_events_can_coalesce(const BoardEvent *previous, const BoardEvent *next) {
    if (previous->type != next->type || !board_event_is_coalescible(next->type)) return 0;
    if (next->type == BOARD_EVENT_POINTER_MOVE) {
        return previous->data.pointer.pointer_id == next->data.pointer.pointer_id &&
            previous->data.pointer.button == next->data.pointer.button;
    }
    return 1;
}

static void board_backend_update_metrics_locked(BoardBackend *backend, const BoardEvent *event) {
    BoardSurfaceMetrics *metrics = &backend->surface.metrics;
    uint32_t width = event->data.resize.width;
    uint32_t height = event->data.resize.height;
    float scale = event->data.resize.scale;
    if (width == 0 || height == 0 || !isfinite(scale) || scale <= 0.0f) return;
    if (metrics->drawable_width == width && metrics->drawable_height == height && metrics->scale == scale) return;
    metrics->logical_width = (float)width / scale;
    metrics->logical_height = (float)height / scale;
    metrics->drawable_width = width;
    metrics->drawable_height = height;
    metrics->scale = scale;
    if (metrics->generation != UINT64_MAX) ++metrics->generation;
}

static BoardResult board_backend_resize_headless_locked(BoardBackend *backend, const BoardEvent *event) {
    uint32_t width = event->data.resize.width;
    uint32_t height = event->data.resize.height;
    uint32_t stride;
    uint8_t *pixels;
    size_t bytes;
    uint32_t copy_width, copy_height;
    if (backend->kind != BOARD_BACKEND_HEADLESS) return BOARD_OK;
    if (backend->width == width && backend->height == height) { backend->scale = event->data.resize.scale; return BOARD_OK; }
    if (width > UINT32_MAX / 4U) return BOARD_ERROR_INVALID_ARGUMENT;
    stride = width * 4U;
    if ((size_t)height > SIZE_MAX / stride) return BOARD_ERROR_INVALID_ARGUMENT;
    bytes = (size_t)height * stride;
    pixels = calloc(1, bytes);
    if (!pixels) return BOARD_ERROR_OUT_OF_MEMORY;
    copy_width = backend->width < width ? backend->width : width;
    copy_height = backend->height < height ? backend->height : height;
    for (uint32_t row = 0; row < copy_height; ++row) memcpy(pixels + (size_t)row * stride, backend->pixels + (size_t)row * backend->stride, (size_t)copy_width * 4U);
    free(backend->pixels);
    backend->pixels = pixels;
    backend->width = width;
    backend->height = height;
    backend->stride = stride;
    backend->scale = event->data.resize.scale;
    return BOARD_OK;
}

BoardResult board_backend_post_event(BoardBackend *backend, const BoardEvent *event) {
    BoardEvent copy;
    uint32_t tail;
    if (!backend || !event || event->struct_size < sizeof(*event) || event->abi_version != BOARD_ABI_VERSION ||
        event->type < BOARD_EVENT_NONE || event->type > BOARD_EVENT_LOW_MEMORY) return BOARD_ERROR_INVALID_ARGUMENT;
    copy = *event;
    if ((copy.type == BOARD_EVENT_RESIZE || copy.type == BOARD_EVENT_SCALE_CHANGED) &&
        (!copy.data.resize.width || !copy.data.resize.height || !isfinite(copy.data.resize.scale) || copy.data.resize.scale <= 0.0f)) return BOARD_ERROR_INVALID_ARGUMENT;
    if (copy.type == BOARD_EVENT_POINTER_MOVE || copy.type == BOARD_EVENT_POINTER_DOWN || copy.type == BOARD_EVENT_POINTER_UP || copy.type == BOARD_EVENT_POINTER_CANCEL) {
        if (!isfinite(copy.data.pointer.x) || !isfinite(copy.data.pointer.y)) return BOARD_ERROR_INVALID_ARGUMENT;
    }
    if (copy.type == BOARD_EVENT_SCROLL && (!isfinite(copy.data.scroll.x) || !isfinite(copy.data.scroll.y))) return BOARD_ERROR_INVALID_ARGUMENT;

    board_lock(&backend->event_locked);
    if (backend->app_closed) {
        board_unlock(&backend->event_locked);
        return BOARD_ERROR_UNAVAILABLE;
    }
    if ((copy.type == BOARD_EVENT_RESIZE || copy.type == BOARD_EVENT_SCALE_CHANGED) && backend->consumer_thread_id != 0 && backend->consumer_thread_id != board_thread_identity()) {
        board_unlock(&backend->event_locked);
        return BOARD_ERROR_WRONG_THREAD;
    }
    if (copy.timestamp_ns <= backend->last_event_timestamp_ns) {
        if (backend->last_event_timestamp_ns == UINT64_MAX) {
            board_unlock(&backend->event_locked);
            return BOARD_ERROR_PLATFORM;
        }
        copy.timestamp_ns = backend->last_event_timestamp_ns + 1;
    }
    if (backend->event_count > 0) {
        tail = (backend->event_head + backend->event_count - 1) % BOARD_EVENT_QUEUE_CAPACITY;
        if (!board_events_can_coalesce(&backend->events[tail], &copy) && backend->event_count == BOARD_EVENT_QUEUE_CAPACITY) {
            board_unlock(&backend->event_locked);
            return BOARD_ERROR_QUEUE_FULL;
        }
        if (copy.type == BOARD_EVENT_RESIZE || copy.type == BOARD_EVENT_SCALE_CHANGED) {
            BoardResult resize_result = board_backend_resize_headless_locked(backend, &copy);
            if (resize_result != BOARD_OK) { board_unlock(&backend->event_locked); return resize_result; }
        }
        if (board_events_can_coalesce(&backend->events[tail], &copy)) {
            if (copy.type == BOARD_EVENT_SCROLL) {
                float x = backend->events[tail].data.scroll.x + copy.data.scroll.x;
                float y = backend->events[tail].data.scroll.y + copy.data.scroll.y;
                if (!isfinite(x) || !isfinite(y)) {
                    board_unlock(&backend->event_locked);
                    return BOARD_ERROR_INVALID_ARGUMENT;
                }
                backend->events[tail].data.scroll.x = x;
                backend->events[tail].data.scroll.y = y;
            } else {
                backend->events[tail] = copy;
            }
            backend->events[tail].timestamp_ns = copy.timestamp_ns;
        } else {
            tail = (backend->event_head + backend->event_count) % BOARD_EVENT_QUEUE_CAPACITY;
            backend->events[tail] = copy;
            ++backend->event_count;
        }
    } else {
        if (copy.type == BOARD_EVENT_RESIZE || copy.type == BOARD_EVENT_SCALE_CHANGED) {
            BoardResult resize_result = board_backend_resize_headless_locked(backend, &copy);
            if (resize_result != BOARD_OK) { board_unlock(&backend->event_locked); return resize_result; }
        }
        backend->events[backend->event_head] = copy;
        backend->event_count = 1;
    }
    backend->last_event_timestamp_ns = copy.timestamp_ns;
    if (copy.type == BOARD_EVENT_RESIZE || copy.type == BOARD_EVENT_SCALE_CHANGED) board_backend_update_metrics_locked(backend, &copy);
    board_unlock(&backend->event_locked);
    (void)board_scheduler_request_frame(&backend->scheduler);
    return BOARD_OK;
}

static BoardResult board_backend_drain_internal(BoardBackend *backend, uint32_t max_events, BoardEvent *out_events, uint32_t *out_count, int dispatch_owner) {
    uint32_t count;
    if (!backend || !out_events || !out_count || max_events == 0 || max_events > BOARD_EVENT_DRAIN_MAX) return BOARD_ERROR_INVALID_ARGUMENT;
    board_lock(&backend->event_locked);
    if (!board_backend_authorize_consumer_locked(backend)) {
        board_unlock(&backend->event_locked);
        return BOARD_ERROR_WRONG_THREAD;
    }
    if (backend->dispatching && !dispatch_owner) {
        board_unlock(&backend->event_locked);
        return BOARD_ERROR_INVALID_ARGUMENT;
    }
    count = backend->event_count < max_events ? backend->event_count : max_events;
    for (uint32_t i = 0; i < count; ++i) {
        out_events[i] = backend->events[backend->event_head];
        backend->event_head = (backend->event_head + 1) % BOARD_EVENT_QUEUE_CAPACITY;
    }
    backend->event_count -= count;
    *out_count = count;
    board_unlock(&backend->event_locked);
    return BOARD_OK;
}

BoardResult board_backend_drain_events(BoardBackend *backend, uint32_t max_events, BoardEvent *out_events, uint32_t *out_count) {
    return board_backend_drain_internal(backend, max_events, out_events, out_count, 0);
}

BoardResult board_backend_dispatch_events(BoardBackend *backend, BoardEventSink sink, void *user_data) {
    BoardEvent batch[BOARD_EVENT_DRAIN_MAX];
    uint32_t snapshot;
    BoardApp *app = sink == board_app_event ? (BoardApp *)user_data : NULL;
    if (!backend || !sink) return BOARD_ERROR_INVALID_ARGUMENT;
    board_lock(&backend->event_locked);
    if (!board_backend_authorize_consumer_locked(backend)) {
        board_unlock(&backend->event_locked);
        return BOARD_ERROR_WRONG_THREAD;
    }
    if (backend->dispatching) {
        board_unlock(&backend->event_locked);
        return BOARD_ERROR_INVALID_ARGUMENT;
    }
    backend->dispatching = 1;
    snapshot = backend->event_count;
    board_unlock(&backend->event_locked);
    if (app) board_app_operation_begin(app);
    while (snapshot > 0) {
        uint32_t count = 0;
        uint32_t limit = snapshot < BOARD_EVENT_DRAIN_MAX ? snapshot : BOARD_EVENT_DRAIN_MAX;
        BoardResult result = board_backend_drain_internal(backend, limit, batch, &count, 1);
        if (result != BOARD_OK) {
            board_lock(&backend->event_locked);
            backend->dispatching = 0;
            board_unlock(&backend->event_locked);
            if (app) board_app_operation_end(app);
            return result;
        }
        if (count == 0) break;
        snapshot -= count;
        for (uint32_t i = 0; i < count; ++i) sink(user_data, &batch[i]);
    }
    board_lock(&backend->event_locked);
    backend->dispatching = 0;
    board_unlock(&backend->event_locked);
    if (app) board_app_operation_end(app);
    return BOARD_OK;
}

BoardResult board_backend_emit_event(BoardBackend *backend, BoardEventSink sink, void *user_data, const BoardEvent *event) {
    BoardResult result = board_backend_post_event(backend, event);
    if (result != BOARD_OK || !sink) return result;
    return board_backend_dispatch_events(backend, sink, user_data);
}

BoardResult board_backend_create(const BoardBackendConfig *config, BoardBackend **out_backend) {
    BoardBackend *backend;
    BoardResult result;
    if (!config || !out_backend || config->struct_size < offsetof(BoardBackendConfig, host_mode) || config->abi_version != BOARD_ABI_VERSION ||
        !config->width || !config->height || !isfinite(config->scale) || config->scale < 0.0f) return BOARD_ERROR_INVALID_ARGUMENT;
    backend = calloc(1, sizeof(*backend));
    if (!backend) return BOARD_ERROR_OUT_OF_MEMORY;
    atomic_init(&backend->event_locked, 0);
    atomic_init(&backend->scheduler.locked, 0);
    backend->surface.owner = backend;
    backend->kind = config->kind;
    backend->host_mode = config->struct_size >= sizeof(*config) ? config->host_mode : BOARD_HOST_MODE_FULLSCREEN_OWNED;
    backend->name = config->kind == BOARD_BACKEND_HEADLESS ? "Headless" : config->kind == BOARD_BACKEND_SDL2 ? "SDL2" : config->kind == BOARD_BACKEND_SDL3 ? "SDL3" : config->kind == BOARD_BACKEND_WEB ? "Web" : config->kind == BOARD_BACKEND_ANDROID ? "Android" : config->kind == BOARD_BACKEND_IOS ? "iOS" : config->kind == BOARD_BACKEND_GLFW ? "GLFW" : config->kind == BOARD_BACKEND_WINIT ? "winit" : "unknown";
    snprintf(backend->version, sizeof(backend->version), "%u.%u.%u", BOARD_VERSION_MAJOR, BOARD_VERSION_MINOR, BOARD_VERSION_PATCH);
    if (backend->host_mode != BOARD_HOST_MODE_FULLSCREEN_OWNED && backend->host_mode != BOARD_HOST_MODE_EMBEDDED && backend->host_mode != BOARD_HOST_MODE_HYBRID_OVERLAY) {
        free(backend);
        return BOARD_ERROR_INVALID_ARGUMENT;
    }
    if (config->kind == BOARD_BACKEND_HEADLESS) result = board_headless_backend_init(backend, config);
#if BOARD_BUILD_SDL2
    else if (config->kind == BOARD_BACKEND_SDL2) result = board_sdl2_backend_init(backend, config);
#endif
#if BOARD_BUILD_SDL3
    else if (config->kind == BOARD_BACKEND_SDL3) result = board_sdl3_backend_init(backend, config);
#endif
#if BOARD_BUILD_ANDROID
    else if (config->kind == BOARD_BACKEND_ANDROID) result = board_android_backend_init(backend, config);
#endif
#if BOARD_BUILD_IOS
    else if (config->kind == BOARD_BACKEND_IOS) result = board_ios_backend_init(backend, config);
#endif
#if BOARD_BUILD_WEB
    else if (config->kind == BOARD_BACKEND_WEB) result = board_web_backend_init(backend, config);
#endif
    else result = BOARD_ERROR_UNAVAILABLE;
    if (result != BOARD_OK) {
        free(backend);
        return result;
    }
    backend->surface.metrics.struct_size = sizeof(BoardSurfaceMetrics);
    backend->surface.metrics.abi_version = BOARD_ABI_VERSION;
    backend->surface.metrics.scale = backend->scale > 0.0f ? backend->scale : 1.0f;
    backend->surface.metrics.drawable_width = backend->width;
    backend->surface.metrics.drawable_height = backend->height;
    backend->surface.metrics.logical_width = (float)backend->width / backend->surface.metrics.scale;
    backend->surface.metrics.logical_height = (float)backend->height / backend->surface.metrics.scale;
    backend->surface.metrics.generation = 1;
    *out_backend = backend;
    return BOARD_OK;
}

void board_backend_destroy(BoardBackend *backend) {
    if (!backend) return;
    board_scheduler_stop(&backend->scheduler);
    if (backend->stop) backend->stop(backend);
    if (backend->dispose) backend->dispose(backend);
    free(backend);
}

const char *board_backend_name(const BoardBackend *backend) { return backend && backend->name ? backend->name : "unknown"; }
const char *board_backend_version(const BoardBackend *backend) { return backend && backend->version[0] ? backend->version : "unknown"; }
BoardNativeSurface *board_backend_surface(BoardBackend *backend) { return backend ? &backend->surface : NULL; }
BoardFrameScheduler *board_backend_scheduler(BoardBackend *backend) { return backend ? &backend->scheduler : NULL; }
BoardResult board_backend_step(BoardBackend *backend, uint64_t timestamp_ns) { return backend ? board_scheduler_step(&backend->scheduler, timestamp_ns) : BOARD_ERROR_INVALID_ARGUMENT; }
BoardResult board_backend_run_internal(BoardBackend *backend, BoardEventSink sink, void *user_data) { return !backend || !sink || !backend->run ? BOARD_ERROR_UNAVAILABLE : backend->run(backend, sink, user_data); }

#if !BOARD_BUILD_IOS
BoardResult board_ios_view_get(BoardBackend *backend, void **out_view) { (void)backend; (void)out_view; return BOARD_ERROR_UNAVAILABLE; }
#endif
#if !BOARD_BUILD_ANDROID
BoardResult board_android_attach(BoardBackend *backend, void *native_app) { (void)backend; (void)native_app; return BOARD_ERROR_UNAVAILABLE; }
BoardResult board_android_attach_window(BoardBackend *backend, void *native_window) { (void)backend; (void)native_window; return BOARD_ERROR_UNAVAILABLE; }
BoardResult board_android_resize_window(BoardBackend *backend) { (void)backend; return BOARD_ERROR_UNAVAILABLE; }
BoardResult board_android_set_host_view(BoardBackend *backend, void *jni_environment, void *native_view) { (void)backend; (void)jni_environment; (void)native_view; return BOARD_ERROR_UNAVAILABLE; }
#endif

static void board_app_operation_begin(BoardApp *app) {
    if (app) ++app->operation_depth;
}

static void board_app_operation_end(BoardApp *app) {
    if (!app || app->operation_depth == 0) return;
    --app->operation_depth;
    if (app->operation_depth == 0 && app->destroy_requested) board_app_finalize_destroy(app);
}

static void board_app_finalize_destroy(BoardApp *app) {
    BoardBackend *backend;
    if (!app || app->finalizing) return;
    app->finalizing = 1;
    backend = app->backend;
    board_app_request_quit(app);
    board_lock(&backend->event_locked);
    if (backend->event_data == app) {
        backend->event_sink = NULL;
        backend->event_data = NULL;
    }
    backend->event_head = 0;
    backend->event_count = 0;
    backend->app_closed = 1;
    board_unlock(&backend->event_locked);
    if (app->started && app->callbacks.on_shutdown) app->callbacks.on_shutdown(app->user_data);
    free(app);
}

static void board_app_event(void *data, const BoardEvent *event) {
    BoardApp *app = data;
    if (!app || app->destroy_requested) return;
    if (event->type == BOARD_EVENT_QUIT) board_app_request_quit(app);
    if (!app->destroy_requested && app->callbacks.on_event) app->callbacks.on_event(app->user_data, event);
}

static void board_app_frame(void *data, uint64_t timestamp_ns, double delta) {
    BoardApp *app = data;
    if (!app) return;
    board_app_operation_begin(app);
    if (!app->running || app->destroy_requested) { board_app_operation_end(app); return; }
    if (app->callbacks.on_update) app->callbacks.on_update(app->user_data, delta);
    if (app->running && !app->destroy_requested && app->callbacks.on_frame) app->callbacks.on_frame(app->user_data, timestamp_ns, delta);
    board_app_operation_end(app);
}

BoardResult board_app_create(const BoardAppConfig *config, BoardApp **out_app) {
    BoardApp *app;
    if (!config || !out_app || !config->backend || config->struct_size < sizeof(*config) || config->abi_version != BOARD_ABI_VERSION || config->callbacks.struct_size < sizeof(BoardAppCallbacks) || config->callbacks.abi_version != BOARD_ABI_VERSION) return BOARD_ERROR_INVALID_ARGUMENT;
    if (config->backend->app_closed) return BOARD_ERROR_UNAVAILABLE;
    app = calloc(1, sizeof(*app));
    if (!app) return BOARD_ERROR_OUT_OF_MEMORY;
    app->backend = config->backend;
    app->callbacks = config->callbacks;
    app->user_data = config->user_data;
    *out_app = app;
    return BOARD_OK;
}

void board_app_destroy(BoardApp *app) {
    if (!app || app->destroy_requested) return;
    app->destroy_requested = 1;
    board_app_request_quit(app);
    if (app->operation_depth == 0) board_app_finalize_destroy(app);
}

BoardResult board_app_start(BoardApp *app) {
    BoardResult result;
    if (!app || app->started) return BOARD_ERROR_INVALID_ARGUMENT;
    board_app_operation_begin(app);
    app->running = 1;
    app->started = 1;
    board_lock(&app->backend->event_locked);
    app->backend->consumer_thread_id = board_thread_identity();
    board_unlock(&app->backend->event_locked);
    app->backend->event_sink = board_app_event;
    app->backend->event_data = app;
    if (app->callbacks.on_start) app->callbacks.on_start(app->user_data);
    if (app->destroy_requested) { board_app_operation_end(app); return BOARD_OK; }
    result = board_scheduler_start(&app->backend->scheduler, board_app_frame, app);
    if (result == BOARD_OK && app->backend->start) result = app->backend->start(app->backend);
    board_app_operation_end(app);
    return result;
}

void board_app_request_quit(BoardApp *app) {
    if (app && app->running) {
        app->running = 0;
        board_scheduler_stop(&app->backend->scheduler);
        if (app->backend->stop) app->backend->stop(app->backend);
    }
}

BoardResult board_app_step(BoardApp *app, uint64_t timestamp_ns) {
    BoardResult result;
    if (!app || !app->started) return BOARD_ERROR_INVALID_ARGUMENT;
    board_app_operation_begin(app);
    result = board_backend_dispatch_events(app->backend, board_app_event, app);
    if (result == BOARD_OK && !app->destroy_requested) result = board_backend_step(app->backend, timestamp_ns);
    board_app_operation_end(app);
    return result;
}

BoardResult board_app_run(BoardApp *app) {
    if (!app || !app->started) return BOARD_ERROR_INVALID_ARGUMENT;
    if (board_thread_identity() != app->backend->consumer_thread_id) return BOARD_ERROR_WRONG_THREAD;
    board_app_operation_begin(app);
    BoardResult result = board_backend_run_internal(app->backend, board_app_event, app);
    board_app_operation_end(app);
    return result;
}
