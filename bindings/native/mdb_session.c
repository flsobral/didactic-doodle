/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include "mdb_session.h"

#include <board/board_app.h>
#include <board/board_surface.h>
#include <doodle/doodle_canvas.h>
#include <doodle/doodle_image.h>
#include <doodle/doodle_text.h>
#include <magic/magic_context.h>
#include <math.h>
#include <stdatomic.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MDB_BRIDGE_ABI 2U
#define MDB_CAP_OFFSCREEN 0x01ULL
#define MDB_CAP_OWNED_WINDOW 0x02ULL
#define MDB_CAP_CPU 0x04ULL
#define MDB_CAP_SKIA 0x08ULL
#define MDB_CAP_PNG_IMAGE 0x10ULL
#define MDB_CAP_TEXT 0x20ULL
#define MDB_CAP_POINTER_INPUT 0x40ULL
#define MDB_CAP_FRAME_DISCARD 0x80ULL
#define MDB_CAP_WEIGHTED_TEXT 0x100ULL
#define MDB_CAP_FILL_POLYGON 0x200ULL
#define MDB_CAP_BASE (MDB_CAP_OWNED_WINDOW | MDB_CAP_CPU | MDB_CAP_SKIA | MDB_CAP_PNG_IMAGE | MDB_CAP_TEXT | MDB_CAP_POINTER_INPUT | MDB_CAP_FRAME_DISCARD)
#define MDB_CAP_KNOWN (MDB_CAP_BASE | MDB_CAP_WEIGHTED_TEXT | MDB_CAP_FILL_POLYGON)
#define MDB_TOKEN_SLOTS 1024U
#define MDB_NATIVE_EVENT_CAPACITY 256U
#define MDB_TOKEN_TYPE_SESSION 1U
#define MDB_TOKEN_TYPE_FRAME 2U
#define MDB_TOKEN_TYPE_IMAGE 3U

typedef struct MdbTokenSlot {
    uint32_t generation;
    uint32_t type;
    uint64_t owner;
    void *value;
} MdbTokenSlot;

typedef struct MdbNativeFrame {
    uint64_t token;
    MagicFrame *magic_frame;
    DoodleCanvas *canvas;
    uint64_t generation;
    uint64_t sequence;
    unsigned active : 1;
} MdbNativeFrame;

typedef struct MdbNativeImage {
    uint64_t token;
    DoodleImage *image;
} MdbNativeImage;

struct MdbNativeSession {
    uint64_t token;
    uintptr_t owner_thread;
    BoardBackend *board;
    BoardApp *app;
    MagicContext *magic;
    DoodleRenderer *renderer;
    MdbNativeFrame *active_frame;
    BoardEvent events[MDB_NATIVE_EVENT_CAPACITY];
    uint32_t event_head;
    uint32_t event_count;
    uint32_t run_frame_count;
    uint32_t run_frame_limit;
    uint64_t capabilities;
    MdbNativeFrameCallback frame_callback;
    void *frame_user_data;
    int callback_status;
    atomic_uint request_refs;
    atomic_bool closing;
    unsigned run_used : 1;
    unsigned in_frame_callback : 1;
    unsigned close_requested : 1;
};

static MdbTokenSlot mdb_slots[MDB_TOKEN_SLOTS];
static atomic_flag mdb_slots_lock = ATOMIC_FLAG_INIT;
static DoodleColor mdb_color(uint32_t argb);
#if defined(MDB_JNI_TEST_HOOKS)
static _Atomic int mdb_test_fail_next_frame_cleanup;
static _Atomic int mdb_test_frame_cleanup_failures;
#endif

static void mdb_lock(void) {
    while (atomic_flag_test_and_set_explicit(&mdb_slots_lock, memory_order_acquire)) { }
}

static void mdb_unlock(void) {
    atomic_flag_clear_explicit(&mdb_slots_lock, memory_order_release);
}

static uintptr_t mdb_thread_identity(void) {
    static _Thread_local unsigned char marker;
    return (uintptr_t)&marker;
}

static uint64_t mdb_token_make(uint32_t index, uint32_t generation) {
    return ((uint64_t)generation << 32U) | ((uint64_t)index + 1U);
}

static int mdb_token_parts(uint64_t token, uint32_t *index, uint32_t *generation) {
    const uint32_t low = (uint32_t)token;
    if (!token || (int64_t)token <= 0 || !low || low > MDB_TOKEN_SLOTS) return 0;
    *index = low - 1U;
    *generation = (uint32_t)(token >> 32U);
    return *generation != 0;
}

static uint64_t mdb_slot_allocate(uint32_t type, uint64_t owner, void *value) {
    uint32_t i;
    uint64_t token = 0;
    mdb_lock();
    for (i = 0; i < MDB_TOKEN_SLOTS; ++i) {
        if (mdb_slots[i].type == 0) {
            uint32_t generation = mdb_slots[i].generation;
            if (!generation || generation >= 0x7fffffffU) generation = 1U;
            mdb_slots[i].generation = generation;
            mdb_slots[i].type = type;
            mdb_slots[i].owner = owner;
            mdb_slots[i].value = value;
            token = mdb_token_make(i, generation);
            break;
        }
    }
    mdb_unlock();
    return token;
}

static void *mdb_slot_lookup(uint64_t token, uint32_t type, uint64_t owner) {
    uint32_t index, generation;
    void *value = NULL;
    if (!mdb_token_parts(token, &index, &generation)) return NULL;
    mdb_lock();
    if (mdb_slots[index].generation == generation && mdb_slots[index].type == type &&
        (!owner || mdb_slots[index].owner == owner)) value = mdb_slots[index].value;
    mdb_unlock();
    return value;
}

static void mdb_slot_release(uint64_t token, uint32_t type, uint64_t owner) {
    uint32_t index, generation;
    if (!mdb_token_parts(token, &index, &generation)) return;
    mdb_lock();
    if (mdb_slots[index].generation == generation && mdb_slots[index].type == type &&
        (!owner || mdb_slots[index].owner == owner)) {
        mdb_slots[index].type = 0;
        mdb_slots[index].owner = 0;
        mdb_slots[index].value = NULL;
        ++mdb_slots[index].generation;
        if (!mdb_slots[index].generation || mdb_slots[index].generation >= 0x7fffffffU)
            mdb_slots[index].generation = 1U;
    }
    mdb_unlock();
}

static int mdb_board_status(BoardResult result) {
    switch (result) {
        case BOARD_OK: return 0;
        case BOARD_ERROR_INVALID_ARGUMENT: return -1;
        case BOARD_ERROR_UNAVAILABLE: return -3;
        case BOARD_ERROR_OUT_OF_MEMORY: return -8;
        case BOARD_ERROR_PLATFORM: return -9;
        case BOARD_ERROR_VERSION: return -2;
        case BOARD_ERROR_QUEUE_FULL: return -10;
        case BOARD_ERROR_WRONG_THREAD: return -4;
        default: return -9;
    }
}

static int mdb_magic_status(MagicResult result) {
    switch (result) {
        case MAGIC_OK: return 0;
        case MAGIC_ERROR_INVALID_ARGUMENT: return -1;
        case MAGIC_ERROR_UNAVAILABLE: return -3;
        case MAGIC_ERROR_OUT_OF_MEMORY: return -8;
        case MAGIC_ERROR_SURFACE: return -9;
        case MAGIC_ERROR_VERSION: return -2;
        case MAGIC_ERROR_DEVICE_LOST: return -7;
        default: return -9;
    }
}

static int mdb_doodle_status(DoodleResult result) {
    switch (result) {
        case DOODLE_OK: return 0;
        case DOODLE_ERROR_INVALID_ARGUMENT: return -1;
        case DOODLE_ERROR_UNAVAILABLE: return -3;
        case DOODLE_ERROR_OUT_OF_MEMORY: return -8;
        case DOODLE_ERROR_RENDERER: return -9;
        case DOODLE_ERROR_VERSION: return -2;
        case DOODLE_ERROR_CAPACITY: return -10;
        default: return -9;
    }
}

static int mdb_session_thread(MdbNativeSession *session) {
    return session && session->owner_thread == mdb_thread_identity();
}

static int mdb_session_ready(uint64_t token, MdbNativeSession **out_session) {
    uint32_t index, generation;
    MdbNativeSession *session;
    int result = 0;
    if (!mdb_token_parts(token, &index, &generation)) return -5;
    mdb_lock();
    if (mdb_slots[index].generation != generation || mdb_slots[index].type != MDB_TOKEN_TYPE_SESSION) {
        result = -5;
    } else {
        session = (MdbNativeSession *)mdb_slots[index].value;
        if (!session || atomic_load_explicit(&session->closing, memory_order_acquire) || session->close_requested)
            result = -5;
        else if (!mdb_session_thread(session)) result = -4;
        else *out_session = session;
    }
    mdb_unlock();
    return result;
}

static int mdb_event_can_coalesce(const BoardEvent *previous, const BoardEvent *next) {
    if (previous->type != next->type) return 0;
    if (next->type == BOARD_EVENT_RESIZE || next->type == BOARD_EVENT_SCALE_CHANGED ||
        next->type == BOARD_EVENT_SCROLL) return 1;
    return next->type == BOARD_EVENT_POINTER_MOVE &&
        previous->data.pointer.pointer_id == next->data.pointer.pointer_id &&
        previous->data.pointer.button == next->data.pointer.button;
}

static int mdb_queue_event(MdbNativeSession *session, const BoardEvent *event) {
    uint32_t index;
    if (session->event_count == MDB_NATIVE_EVENT_CAPACITY) {
        uint32_t tail = (session->event_head + session->event_count - 1U) % MDB_NATIVE_EVENT_CAPACITY;
        if (mdb_event_can_coalesce(&session->events[tail], event)) {
            session->events[tail] = *event;
            return 0;
        }
        return -10;
    }
    index = (session->event_head + session->event_count) % MDB_NATIVE_EVENT_CAPACITY;
    session->events[index] = *event;
    ++session->event_count;
    return 0;
}

static void mdb_app_event(void *user_data, const BoardEvent *event) {
    MdbNativeSession *session = (MdbNativeSession *)user_data;
    if (!session || !event) return;
    if (event->type == BOARD_EVENT_RESIZE || event->type == BOARD_EVENT_SCALE_CHANGED) {
        int status = mdb_magic_status(magic_context_resize(session->magic,
            event->data.resize.width, event->data.resize.height, event->data.resize.scale));
        if (status) {
            if (!session->callback_status) session->callback_status = status;
            if (session->app) board_app_request_quit(session->app);
            return;
        }
    }
    if (mdb_queue_event(session, event) != 0) {
        if (!session->callback_status) session->callback_status = -10;
        if (session->app) board_app_request_quit(session->app);
    }
}

static int mdb_frame_release(MdbNativeSession *session, MdbNativeFrame *frame,
                              int present) {
    DoodleResult doodle_result = DOODLE_OK;
    MagicResult magic_result;
    if (!session || !frame || !frame->active) return -5;
    if (frame->canvas) doodle_result = doodle_renderer_end_frame(session->renderer, frame->canvas);
#if defined(MDB_JNI_TEST_HOOKS)
    if (atomic_exchange_explicit(&mdb_test_fail_next_frame_cleanup, 0,
                                 memory_order_acq_rel)) {
        atomic_fetch_add_explicit(&mdb_test_frame_cleanup_failures, 1,
                                  memory_order_acq_rel);
        if (doodle_result == DOODLE_OK) doodle_result = DOODLE_ERROR_RENDERER;
    }
#endif
    frame->canvas = NULL;
    if (present && doodle_result == DOODLE_OK) magic_result = magic_context_end_frame(session->magic, frame->magic_frame);
    else magic_result = magic_context_discard_frame(session->magic, frame->magic_frame);
    frame->magic_frame = NULL;
    frame->active = 0;
    if (session->active_frame == frame) session->active_frame = NULL;
    mdb_slot_release(frame->token, MDB_TOKEN_TYPE_FRAME, session->token);
    free(frame);
    if (doodle_result != DOODLE_OK) return mdb_doodle_status(doodle_result);
    return mdb_magic_status(magic_result);
}

static void mdb_app_frame(void *user_data, uint64_t timestamp_ns, double delta_seconds) {
    MdbNativeSession *session = (MdbNativeSession *)user_data;
    (void)timestamp_ns;
    (void)delta_seconds;
    if (!session || !session->app || session->callback_status) return;
    session->in_frame_callback = 1;
    ++session->run_frame_count;
    if (session->frame_callback && session->frame_callback(session->frame_user_data) != 0) {
        if (session->active_frame) mdb_frame_release(session, session->active_frame, 0);
        session->callback_status = -9;
        board_app_request_quit(session->app);
    }
    if (session->active_frame && session->run_frame_count >= session->run_frame_limit) {
        mdb_frame_release(session, session->active_frame, 0);
        session->callback_status = -1;
    }
    session->in_frame_callback = 0;
    if (session->close_requested || session->run_frame_count >= session->run_frame_limit ||
        session->callback_status != 0) board_app_request_quit(session->app);
}

static void mdb_session_destroy(MdbNativeSession *session) {
    if (!session) return;
    if (session->active_frame) mdb_frame_release(session, session->active_frame, 0);
    for (uint32_t i = 0; i < MDB_TOKEN_SLOTS; ++i) {
        MdbNativeImage *record = NULL;
        mdb_lock();
        MdbTokenSlot *slot = &mdb_slots[i];
        if (slot->type == MDB_TOKEN_TYPE_IMAGE && slot->owner == session->token) {
            record = (MdbNativeImage *)slot->value;
            slot->type = 0;
            slot->owner = 0;
            slot->value = NULL;
            if (++slot->generation >= 0x7fffffffU) slot->generation = 1U;
        }
        mdb_unlock();
        if (record) {
            doodle_image_release(record->image);
            free(record);
        }
    }
    if (session->app) board_app_destroy(session->app);
    if (session->renderer) doodle_renderer_destroy(session->renderer);
    if (session->magic) magic_context_destroy(session->magic);
    if (session->board) board_backend_destroy(session->board);
    mdb_slot_release(session->token, MDB_TOKEN_TYPE_SESSION, 0);
    free(session);
}

uint32_t mdb_native_bridge_abi(void) {
    return MDB_BRIDGE_ABI;
}

int mdb_native_open(uint32_t bridge_abi, uint64_t required_caps,
                    uint64_t *out_token, uint64_t out_values[6]) {
    return mdb_native_open_window(bridge_abi,required_caps,320U,240U,
                                  "Magic Doodle Board",out_token,out_values);
}

int mdb_native_open_window(uint32_t bridge_abi, uint64_t required_caps,
                           uint32_t width, uint32_t height, const char *title,
                           uint64_t *out_token, uint64_t out_values[6]) {
    MdbNativeSession *session;
    BoardBackendConfig board_config;
    MagicConfig magic_config;
    DoodleRendererConfig doodle_config;
    int result;
    if (bridge_abi != MDB_BRIDGE_ABI) return -2;
    if (!out_token || !out_values || !title || !title[0] || width<1U || height<1U || width>8192U || height>8192U) return -1;
    if (required_caps & ~MDB_CAP_KNOWN) return -3;
    session = (MdbNativeSession *)calloc(1, sizeof(*session));
    if (!session) return -8;
    session->owner_thread = mdb_thread_identity();
    atomic_init(&session->request_refs, 0U);
    atomic_init(&session->closing, 0);
    board_config = (BoardBackendConfig){sizeof(BoardBackendConfig), BOARD_ABI_VERSION,
        BOARD_BACKEND_SDL2, title, width, height, 1.0f, 1U,
        BOARD_HOST_MODE_FULLSCREEN_OWNED};
    result = mdb_board_status(board_backend_create(&board_config, &session->board));
    if (result != 0) goto failed;
    magic_config = (MagicConfig){sizeof(MagicConfig), MAGIC_ABI_VERSION, MAGIC_BACKEND_CPU, 1U};
    result = mdb_magic_status(magic_context_create(board_backend_surface(session->board),
                                                    &magic_config, &session->magic));
    if (result != 0) goto failed;
    doodle_config = (DoodleRendererConfig){sizeof(DoodleRendererConfig), DOODLE_ABI_VERSION, 0U};
    result = mdb_doodle_status(doodle_renderer_create(doodle_skia_provider(), session->magic,
                                                       &doodle_config, &session->renderer));
    if (result != 0) goto failed;
    session->capabilities = MDB_CAP_BASE;
    if (doodle_renderer_capabilities(session->renderer) & DOODLE_RENDERER_CAP_WEIGHTED_TEXT)
        session->capabilities |= MDB_CAP_WEIGHTED_TEXT;
    if (doodle_renderer_capabilities(session->renderer) & DOODLE_RENDERER_CAP_FILL_POLYGON)
        session->capabilities |= MDB_CAP_FILL_POLYGON;
    if (required_caps & ~session->capabilities) { result = -3; goto failed; }
    session->token = mdb_slot_allocate(MDB_TOKEN_TYPE_SESSION, 0, session);
    if (!session->token) { result = -10; goto failed; }
    out_values[0] = session->token;
    out_values[1] = MDB_BRIDGE_ABI;
    out_values[2] = session->capabilities;
    out_values[3] = BOARD_ABI_VERSION;
    out_values[4] = MAGIC_ABI_VERSION;
    out_values[5] = DOODLE_ABI_VERSION;
    *out_token = session->token;
    return 0;
failed:
    if (session->renderer) doodle_renderer_destroy(session->renderer);
    if (session->magic) magic_context_destroy(session->magic);
    if (session->board) board_backend_destroy(session->board);
    free(session);
    return result;
}

int mdb_native_surface_metrics(uint64_t token, float logical[2], int32_t drawable[2],
                               float *scale, uint64_t *generation) {
    MdbNativeSession *session;
    BoardSurfaceMetrics metrics = {sizeof(BoardSurfaceMetrics), BOARD_ABI_VERSION};
    int result = mdb_session_ready(token, &session);
    if (result) return result;
    if (!logical || !drawable || !scale || !generation) return -1;
    result = mdb_board_status(board_surface_query_metrics(board_backend_surface(session->board),
                                                           BOARD_ABI_VERSION, &metrics));
    if (result) return result;
    logical[0] = metrics.logical_width;
    logical[1] = metrics.logical_height;
    drawable[0] = (int32_t)metrics.drawable_width;
    drawable[1] = (int32_t)metrics.drawable_height;
    *scale = metrics.scale;
    *generation = metrics.generation;
    return 0;
}

int mdb_native_drain_events(uint64_t token, uint32_t max_events,
                            MdbNativeEvent *events, uint32_t *out_count) {
    MdbNativeSession *session;
    int result = mdb_session_ready(token, &session);
    if (result) return result;
    if (!events || !out_count || max_events < 1U || max_events > 64U) return -1;
    uint32_t count = session->event_count < max_events ? session->event_count : max_events;
    for (uint32_t i = 0; i < count; ++i) {
        BoardEvent *event = &session->events[session->event_head];
        MdbNativeEvent *output = &events[i];
        memset(output, 0, sizeof(*output));
        output->record[0] = (int32_t)event->type;
        output->timestamp_ns = event->timestamp_ns;
        if (event->type == BOARD_EVENT_RESIZE || event->type == BOARD_EVENT_SCALE_CHANGED) {
            output->values[2] = (float)event->data.resize.width;
            output->values[3] = (float)event->data.resize.height;
            output->values[4] = event->data.resize.scale;
        } else if (event->type == BOARD_EVENT_POINTER_DOWN || event->type == BOARD_EVENT_POINTER_MOVE ||
                   event->type == BOARD_EVENT_POINTER_UP || event->type == BOARD_EVENT_POINTER_CANCEL) {
            output->record[1] = (int32_t)event->data.pointer.pointer_id;
            output->record[2] = (int32_t)event->data.pointer.button;
            output->values[0] = event->data.pointer.x;
            output->values[1] = event->data.pointer.y;
        } else if (event->type == BOARD_EVENT_SCROLL) {
            output->values[0] = event->data.scroll.x;
            output->values[1] = event->data.scroll.y;
        } else if (event->type == BOARD_EVENT_KEY_DOWN || event->type == BOARD_EVENT_KEY_UP) {
            output->record[3] = event->data.key.key;
        }
        session->event_head = (session->event_head + 1U) % MDB_NATIVE_EVENT_CAPACITY;
        --session->event_count;
    }
    *out_count = count;
    return 0;
}

#if defined(MDB_JNI_TEST_HOOKS)
static _Atomic int mdb_test_fail_next_finish_metrics_query;

int mdb_native_test_post_resize(uint64_t token, uint32_t width,
                                uint32_t height, float scale) {
    MdbNativeSession *session;
    BoardEvent event = {sizeof(BoardEvent), BOARD_ABI_VERSION,
                        BOARD_EVENT_RESIZE, 0};
    int result = mdb_session_ready(token, &session);
    if (result) return result;
    event.data.resize.width = width;
    event.data.resize.height = height;
    event.data.resize.scale = scale;
    result = mdb_board_status(board_backend_post_event(session->board, &event));
    if (result) return result;
    return mdb_board_status(board_backend_dispatch_events(session->board,
                                                            mdb_app_event,
                                                            session));
}

int mdb_native_test_fail_next_finish_metrics_query(void) {
    atomic_store_explicit(&mdb_test_fail_next_finish_metrics_query, 1,
                          memory_order_release);
    return 0;
}

int mdb_native_test_fail_next_frame_cleanup(void) {
    atomic_store_explicit(&mdb_test_frame_cleanup_failures, 0,
                          memory_order_release);
    atomic_store_explicit(&mdb_test_fail_next_frame_cleanup, 1,
                          memory_order_release);
    return 0;
}

int mdb_native_test_frame_cleanup_failures(void) {
    return atomic_load_explicit(&mdb_test_frame_cleanup_failures,
                                memory_order_acquire);
}

int mdb_native_test_registry_stress(uint32_t iterations) {
    if (!iterations || iterations > 100000U) return -1;
    for (uint32_t i = 0; i < iterations; ++i) {
        MdbNativeSession *sentinel = (MdbNativeSession *)calloc(1, sizeof(*sentinel));
        if (!sentinel) return -8;
        const uint64_t token = mdb_slot_allocate(MDB_TOKEN_TYPE_SESSION, 0, sentinel);
        if (!token) { free(sentinel); return -10; }
        if (mdb_slot_lookup(token, MDB_TOKEN_TYPE_SESSION, 0) != sentinel) {
            mdb_slot_release(token, MDB_TOKEN_TYPE_SESSION, 0);
            free(sentinel);
            return -9;
        }
        mdb_slot_release(token, MDB_TOKEN_TYPE_SESSION, 0);
        free(sentinel);
        if (mdb_slot_lookup(token, MDB_TOKEN_TYPE_SESSION, 0) != NULL) return -9;
    }
    return 0;
}

int mdb_native_test_measure_c_layout(uint64_t token, const char *utf8,
                                     const char *family, float size,
                                     uint32_t weight, float *out_advance) {
    MdbNativeSession *session = NULL;
    DoodleTextLayout *layout = NULL;
    DoodleTextMetrics metrics = {sizeof(metrics), DOODLE_ABI_VERSION};
    int result = mdb_session_ready(token, &session);
    if (result) return result;
    if (!utf8 || !family || !out_advance) return -1;
    result = mdb_doodle_status(doodle_text_layout_create_weighted(
        session->renderer, utf8,
        (DoodleTextStyle){{1.0f, 1.0f, 1.0f, 1.0f}, size, family},
        weight, &layout));
    if (!result) {
        result = mdb_doodle_status(doodle_text_layout_query_metrics(
            layout, DOODLE_ABI_VERSION, &metrics));
    }
    if (layout) doodle_text_layout_release(layout);
    if (!result) *out_advance = metrics.advance;
    return result;
}

int mdb_native_test_fill_polygon_c(uint64_t token, const float *xy,
                                   uint32_t offset, uint32_t point_count,
                                   float translate_x, float translate_y,
                                   uint32_t argb) {
    MdbNativeSession *session = NULL;
    DoodlePoint points[4096];
    int result = mdb_session_ready(token, &session);
    if (result) return result;
    if (!xy || !session->active_frame || !session->active_frame->active ||
        !session->active_frame->canvas || point_count < 3U ||
        point_count > 4096U || !isfinite(translate_x) ||
        !isfinite(translate_y) || point_count > (UINT32_MAX - offset) / 2U)
        return -1;
    for (uint32_t i = 0; i < point_count; ++i) {
        const float x = xy[offset + 2U * i];
        const float y = xy[offset + 2U * i + 1U];
        if (!isfinite(x) || !isfinite(y)) return -1;
        points[i] = (DoodlePoint){x, y};
    }
    DoodleCanvas *canvas = session->active_frame->canvas;
    doodle_canvas_save(canvas);
    doodle_canvas_translate(canvas, translate_x, translate_y);
    DoodleResult fill = doodle_canvas_fill_polygon(
        canvas, points, point_count, mdb_color(argb));
    doodle_canvas_restore(canvas);
    return mdb_doodle_status(fill);
}

int mdb_native_test_compare_surface_regions(uint64_t token,
    int32_t x1, int32_t y1, int32_t x2, int32_t y2,
    uint32_t pixel_width, uint32_t pixel_height) {
    MdbNativeSession *session = NULL;
    BoardSurfaceCpuInterface surface = {0};
    void *pixels = NULL;
    uint32_t width = 0, height = 0, stride = 0;
    BoardPixelFormat format = BOARD_PIXEL_FORMAT_RGBA8888;
    float scale = 0.0f;
    int result = mdb_session_ready(token, &session);
    if (result) return result;
    if (!pixel_width || !pixel_height || x1 < 0 || y1 < 0 || x2 < 0 || y2 < 0)
        return -1;
    result = mdb_board_status(board_surface_query_interface(
        board_backend_surface(session->board), BOARD_SURFACE_INTERFACE_CPU,
        BOARD_ABI_VERSION, &surface, sizeof(surface)));
    if (result) return result;
    if (!surface.map_pixels) return -3;
    result = mdb_board_status(surface.map_pixels(surface.user_data, &pixels,
        &width, &height, &stride, &format, &scale));
    if (result) return result;
    if (!pixels || !isfinite(scale) || scale <= 0.0f ||
        (uint64_t)stride < (uint64_t)width * 4U ||
        (format != BOARD_PIXEL_FORMAT_RGBA8888 &&
         format != BOARD_PIXEL_FORMAT_BGRA8888)) return -3;
    const uint64_t px1 = (uint64_t)x1;
    const uint64_t py1 = (uint64_t)y1;
    const uint64_t px2 = (uint64_t)x2;
    const uint64_t py2 = (uint64_t)y2;
    const uint64_t compare_width = pixel_width;
    const uint64_t compare_height = pixel_height;
    if (px1 + compare_width > width ||
        px2 + compare_width > width || py1 + compare_height > height ||
        py2 + compare_height > height || compare_width > SIZE_MAX / 4U) return -1;
    const unsigned char *base = (const unsigned char *)pixels;
    const size_t row_bytes = (size_t)compare_width * 4U;
    for (uint64_t row = 0; row < compare_height; ++row) {
        const unsigned char *left = base + (size_t)(py1 + row) * stride +
                                    (size_t)px1 * 4U;
        const unsigned char *right = base + (size_t)(py2 + row) * stride +
                                     (size_t)px2 * 4U;
        if (memcmp(left, right, row_bytes) != 0) {
            for (uint64_t column = 0; column < compare_width; ++column) {
                const unsigned char *a = left + (size_t)column * 4U;
                const unsigned char *b = right + (size_t)column * 4U;
                if (memcmp(a, b, 4U) != 0) {
                    fprintf(stderr, "polygon pixel mismatch at %llu,%llu: "
                        "%u,%u,%u,%u vs %u,%u,%u,%u (scale %.3f)\n",
                        (unsigned long long)column, (unsigned long long)row,
                        a[0], a[1], a[2], a[3], b[0], b[1], b[2], b[3], scale);
                    return -9;
                }
            }
            return -9;
        }
    }
    return 0;
}
#endif

int mdb_native_request_frame(uint64_t token) {
    uint32_t index, generation;
    MdbNativeSession *session;
    if (!mdb_token_parts(token, &index, &generation)) return -5;
    mdb_lock();
    if (mdb_slots[index].generation != generation || mdb_slots[index].type != MDB_TOKEN_TYPE_SESSION) {
        mdb_unlock();
        return -5;
    }
    session = (MdbNativeSession *)mdb_slots[index].value;
    if (!session || atomic_load_explicit(&session->closing, memory_order_acquire)) {
        mdb_unlock();
        return -5;
    }
    atomic_fetch_add_explicit(&session->request_refs, 1U, memory_order_acq_rel);
    mdb_unlock();
    const int status = mdb_board_status(board_scheduler_request_frame(board_backend_scheduler(session->board)));
    atomic_fetch_sub_explicit(&session->request_refs, 1U, memory_order_release);
    return status;
}

int mdb_native_acquire_frame(uint64_t token, uint64_t out_values[3]) {
    MdbNativeSession *session;
    MdbNativeFrame *frame;
    DoodleCanvas *canvas = NULL;
    int result = mdb_session_ready(token, &session);
    if (result) return result;
    if (!out_values) return -1;
    if (session->active_frame) return -10;
    frame = (MdbNativeFrame *)calloc(1, sizeof(*frame));
    if (!frame) return -8;
    result = mdb_magic_status(magic_context_begin_frame(session->magic, &frame->magic_frame));
    if (result) { free(frame); return result; }
    result = mdb_doodle_status(doodle_renderer_begin_frame(session->renderer, frame->magic_frame, &canvas));
    if (result) {
        (void)magic_context_discard_frame(session->magic, frame->magic_frame);
        free(frame);
        return result;
    }
    frame->canvas = canvas;
    frame->generation = magic_frame_surface_generation(frame->magic_frame);
    frame->sequence = magic_frame_sequence(frame->magic_frame);
    frame->active = 1;
    frame->token = mdb_slot_allocate(MDB_TOKEN_TYPE_FRAME, session->token, frame);
    if (!frame->token) {
        (void)doodle_renderer_end_frame(session->renderer, canvas);
        (void)magic_context_discard_frame(session->magic, frame->magic_frame);
        free(frame);
        return -10;
    }
    session->active_frame = frame;
    out_values[0] = frame->token;
    out_values[1] = frame->generation;
    out_values[2] = frame->sequence;
    return 0;
}

static int mdb_validate_frame(uint64_t session_token, uint64_t frame_token,
                              MdbNativeSession **out_session, MdbNativeFrame **out_frame) {
    int result = mdb_session_ready(session_token, out_session);
    if (result) return result;
    *out_frame = (MdbNativeFrame *)mdb_slot_lookup(frame_token, MDB_TOKEN_TYPE_FRAME, session_token);
    if (!*out_frame || !(*out_frame)->active || (*out_session)->active_frame != *out_frame) return -5;
    return 0;
}

int mdb_native_finish(uint64_t token, uint64_t frame_token, int present,
                      int32_t *out_consumed) {
    MdbNativeSession *session;
    MdbNativeFrame *frame;
    if (!out_consumed) return -1;
    *out_consumed = 0;
    int result = mdb_validate_frame(token, frame_token, &session, &frame);
    if (result) return result;

    if (present) {
        BoardSurfaceMetrics metrics = {sizeof(BoardSurfaceMetrics), BOARD_ABI_VERSION};
#if defined(MDB_JNI_TEST_HOOKS)
        if (atomic_exchange_explicit(&mdb_test_fail_next_finish_metrics_query, 0,
                                     memory_order_acq_rel)) {
            result = -9;
        } else
#endif
        result = mdb_board_status(board_surface_query_metrics(
            board_backend_surface(session->board), BOARD_ABI_VERSION, &metrics));
        if (!result && metrics.generation != frame->generation) result = -6;
    }
    int release_status = mdb_frame_release(session, frame, present && !result);
    *out_consumed = 1;
    return result ? result : release_status;
}

int mdb_native_discard(uint64_t token, uint64_t frame_token) {
    int32_t consumed;
    return mdb_native_finish(token, frame_token, 0, &consumed);
}

static DoodleColor mdb_color(uint32_t argb) {
    return (DoodleColor){((argb >> 16U) & 0xffU) / 255.0f,
                         ((argb >> 8U) & 0xffU) / 255.0f,
                         (argb & 0xffU) / 255.0f,
                         ((argb >> 24U) & 0xffU) / 255.0f};
}

int mdb_native_clear(uint64_t token, uint64_t frame_token, uint32_t argb) {
    MdbNativeSession *session;
    MdbNativeFrame *frame;
    int result = mdb_validate_frame(token, frame_token, &session, &frame);
    if (result) return result;
    doodle_canvas_clear(frame->canvas, mdb_color(argb));
    return 0;
}

int mdb_native_save(uint64_t token, uint64_t frame_token) {
    MdbNativeSession *session; MdbNativeFrame *frame;
    int result = mdb_validate_frame(token, frame_token, &session, &frame);
    if (result) return result;
    doodle_canvas_save(frame->canvas);
    return 0;
}

int mdb_native_restore(uint64_t token, uint64_t frame_token) {
    MdbNativeSession *session; MdbNativeFrame *frame;
    int result = mdb_validate_frame(token, frame_token, &session, &frame);
    if (result) return result;
    doodle_canvas_restore(frame->canvas);
    return 0;
}

int mdb_native_translate(uint64_t token, uint64_t frame_token, float x, float y) {
    MdbNativeSession *session; MdbNativeFrame *frame;
    int result = mdb_validate_frame(token, frame_token, &session, &frame);
    if (result) return result;
    if (!isfinite(x) || !isfinite(y)) return -1;
    doodle_canvas_translate(frame->canvas, x, y);
    return 0;
}

int mdb_native_scale(uint64_t token, uint64_t frame_token, float x, float y) {
    MdbNativeSession *session; MdbNativeFrame *frame;
    int result = mdb_validate_frame(token, frame_token, &session, &frame);
    if (result) return result;
    if (!isfinite(x) || !isfinite(y) || x == 0.0f || y == 0.0f) return -1;
    doodle_canvas_scale(frame->canvas, x, y);
    return 0;
}

int mdb_native_rotate(uint64_t token, uint64_t frame_token, float degrees) {
    MdbNativeSession *session; MdbNativeFrame *frame;
    int result = mdb_validate_frame(token, frame_token, &session, &frame);
    if (result) return result;
    if (!isfinite(degrees)) return -1;
    doodle_canvas_rotate(frame->canvas, degrees);
    return 0;
}

int mdb_native_draw_line(uint64_t token, uint64_t frame_token, float x1, float y1,
                         float x2, float y2, float stroke_width, uint32_t argb) {
    MdbNativeSession *session; MdbNativeFrame *frame;
    int result = mdb_validate_frame(token, frame_token, &session, &frame);
    if (result) return result;
    if (!isfinite(x1) || !isfinite(y1) || !isfinite(x2) || !isfinite(y2) ||
        !isfinite(stroke_width) || stroke_width <= 0.0f) return -1;
    doodle_canvas_draw_line(frame->canvas, (DoodlePoint){x1, y1}, (DoodlePoint){x2, y2},
        (DoodlePaint){mdb_color(argb), stroke_width, DOODLE_PAINT_STROKE});
    return 0;
}

int mdb_native_clip_rect(uint64_t token, uint64_t frame_token, float x, float y,
                         float width, float height) {
    MdbNativeSession *session;
    MdbNativeFrame *frame;
    int result = mdb_validate_frame(token, frame_token, &session, &frame);
    if (result) return result;
    if (!isfinite(x) || !isfinite(y) || !isfinite(width) || !isfinite(height) || width <= 0.0f || height <= 0.0f) return -1;
    doodle_canvas_clip_rect(frame->canvas, (DoodleRect){x, y, width, height});
    return 0;
}

int mdb_native_round_rect(uint64_t token, uint64_t frame_token, float x, float y,
                          float width, float height, float radius, uint32_t argb) {
    MdbNativeSession *session;
    MdbNativeFrame *frame;
    int result = mdb_validate_frame(token, frame_token, &session, &frame);
    if (result) return result;
    if (!isfinite(x) || !isfinite(y) || !isfinite(width) || !isfinite(height) ||
        !isfinite(radius) || width <= 0.0f || height <= 0.0f || radius < 0.0f) return -1;
    doodle_canvas_draw_round_rect(frame->canvas, (DoodleRect){x, y, width, height}, radius,
                                  (DoodlePaint){mdb_color(argb), 1.0f, DOODLE_PAINT_FILL});
    return 0;
}

int mdb_native_create_image(uint64_t token, const uint8_t *png, uint64_t length,
                            uint64_t *out_image) {
    MdbNativeSession *session;
    MdbNativeImage *record;
    DoodleImage *image = NULL;
    int result = mdb_session_ready(token, &session);
    if (result) return result;
    if (!png || !out_image || !length || length > DOODLE_MAX_ENCODED_IMAGE_BYTES) return -1;
    record = (MdbNativeImage *)calloc(1, sizeof(*record));
    if (!record) return -8;
    result = mdb_doodle_status(doodle_image_create_png(session->renderer, png, length, &image));
    if (result) { free(record); return result; }
    record->image = image;
    record->token = mdb_slot_allocate(MDB_TOKEN_TYPE_IMAGE, token, record);
    if (!record->token) { doodle_image_release(image); free(record); return -10; }
    *out_image = record->token;
    return 0;
}

int mdb_native_draw_image(uint64_t token, uint64_t frame_token, uint64_t image_token,
                          float x, float y, float width, float height) {
    MdbNativeSession *session;
    MdbNativeFrame *frame;
    MdbNativeImage *record;
    int result = mdb_validate_frame(token, frame_token, &session, &frame);
    if (result) return result;
    record = (MdbNativeImage *)mdb_slot_lookup(image_token, MDB_TOKEN_TYPE_IMAGE, token);
    if (!record) return -5;
    if (!isfinite(x) || !isfinite(y) || !isfinite(width) || !isfinite(height) || width <= 0.0f || height <= 0.0f) return -1;
    return mdb_doodle_status(doodle_canvas_draw_image(frame->canvas, record->image,
        (DoodleRect){x, y, width, height}, DOODLE_IMAGE_SAMPLING_NEAREST));
}

int mdb_native_release_image(uint64_t token, uint64_t image_token) {
    MdbNativeSession *session;
    MdbNativeImage *record;
    int result = mdb_session_ready(token, &session);
    if (result) return result;
    (void)session;
    record = (MdbNativeImage *)mdb_slot_lookup(image_token, MDB_TOKEN_TYPE_IMAGE, token);
    if (!record) return -5;
    mdb_slot_release(image_token, MDB_TOKEN_TYPE_IMAGE, token);
    doodle_image_release(record->image);
    free(record);
    return 0;
}

int mdb_native_draw_label(uint64_t token, uint64_t frame_token, const char *utf8,
                          float x, float baseline_y, float size, uint32_t argb) {
    MdbNativeSession *session;
    MdbNativeFrame *frame;
    DoodleTextLayout *layout = NULL;
    DoodleTextStyle style;
    int result = mdb_validate_frame(token, frame_token, &session, &frame);
    if (result) return result;
    if (!utf8 || !isfinite(x) || !isfinite(baseline_y) || !isfinite(size) || size <= 0.0f) return -1;
    style = (DoodleTextStyle){mdb_color(argb), size, "Roboto"};
    result = mdb_doodle_status(doodle_text_layout_create(session->renderer, utf8, style, &layout));
    if (result) return result;
    result = mdb_doodle_status(doodle_canvas_draw_text_layout(frame->canvas, layout, x, baseline_y));
    doodle_text_layout_release(layout);
    return result;
}

int mdb_native_measure_text(uint64_t token, const char *utf8, float size,
                            float *out_advance) {
    MdbNativeSession *session;
    DoodleTextLayout *layout = NULL;
    DoodleTextMetrics metrics = {sizeof(DoodleTextMetrics), DOODLE_ABI_VERSION};
    int result = mdb_session_ready(token, &session);
    if (result) return result;
    if (!utf8 || !isfinite(size) || size <= 0.0f || !out_advance) return -1;
    result = mdb_doodle_status(doodle_text_layout_create(session->renderer, utf8,
        (DoodleTextStyle){mdb_color(0xffffffffU), size, "Roboto"}, &layout));
    if (result) return result;
    result = mdb_doodle_status(doodle_text_layout_query_metrics(layout, DOODLE_ABI_VERSION,
                                                                 &metrics));
    if (!result) *out_advance = metrics.advance;
    doodle_text_layout_release(layout);
    return result;
}

static int mdb_native_family_valid(const char *family) {
    size_t length = 0;
    if (!family) return 0;
    while (length < 256U && family[length]) ++length;
    return length > 0U && length <= 255U;
}

int mdb_native_draw_text_styled(uint64_t token, uint64_t frame_token,
    const char *utf8, float x, float baseline_y, const char *family,
    float size, uint32_t weight, uint32_t argb) {
    MdbNativeSession *session;
    MdbNativeFrame *frame;
    DoodleTextLayout *layout = NULL;
    int result = mdb_validate_frame(token, frame_token, &session, &frame);
    if (result) return result;
    if (!(session->capabilities & MDB_CAP_WEIGHTED_TEXT)) return -3;
    if (!utf8 || !mdb_native_family_valid(family) || !isfinite(x) ||
        !isfinite(baseline_y) || !isfinite(size) || size <= 0.0f ||
        (weight != 400U && weight != 700U)) return -1;
    result = mdb_doodle_status(doodle_text_layout_create_weighted(
        session->renderer, utf8, (DoodleTextStyle){mdb_color(argb), size, family},
        weight, &layout));
    if (result) return result;
    result = mdb_doodle_status(doodle_canvas_draw_text_layout(frame->canvas,
        layout, x, baseline_y));
    doodle_text_layout_release(layout);
    return result;
}

int mdb_native_measure_text_styled(uint64_t token, const char *utf8,
    const char *family, float size, uint32_t weight, float *out_advance) {
    MdbNativeSession *session;
    DoodleTextLayout *layout = NULL;
    DoodleTextMetrics metrics = {sizeof(DoodleTextMetrics), DOODLE_ABI_VERSION};
    int result = mdb_session_ready(token, &session);
    if (result) return result;
    if (!(session->capabilities & MDB_CAP_WEIGHTED_TEXT)) return -3;
    if (!utf8 || !mdb_native_family_valid(family) || !isfinite(size) ||
        size <= 0.0f || (weight != 400U && weight != 700U) || !out_advance)
        return -1;
    result = mdb_doodle_status(doodle_text_layout_create_weighted(
        session->renderer, utf8, (DoodleTextStyle){mdb_color(0xffffffffU), size,
        family}, weight, &layout));
    if (result) return result;
    result = mdb_doodle_status(doodle_text_layout_query_metrics(layout,
        DOODLE_ABI_VERSION, &metrics));
    if (!result) *out_advance = metrics.advance;
    doodle_text_layout_release(layout);
    return result;
}

int mdb_native_fill_polygon(uint64_t token, uint64_t frame_token,
    const DoodlePoint *points, uint32_t count, uint32_t argb) {
    MdbNativeSession *session;
    MdbNativeFrame *frame;
    int result = mdb_validate_frame(token, frame_token, &session, &frame);
    if (result) return result;
    if (!(session->capabilities & MDB_CAP_FILL_POLYGON)) return -3;
    return mdb_doodle_status(doodle_canvas_fill_polygon(frame->canvas, points,
        count, mdb_color(argb)));
}

int mdb_native_close(uint64_t token) {
    uint32_t index, generation;
    MdbNativeSession *session;
    if (!mdb_token_parts(token, &index, &generation)) return -5;
    mdb_lock();
    if (mdb_slots[index].generation != generation || mdb_slots[index].type != MDB_TOKEN_TYPE_SESSION) {
        mdb_unlock();
        return -5;
    }
    session = (MdbNativeSession *)mdb_slots[index].value;
    if (!session) { mdb_unlock(); return -5; }
    if (!mdb_session_thread(session)) { mdb_unlock(); return -4; }
    if (atomic_exchange_explicit(&session->closing, 1, memory_order_acq_rel)) {
        mdb_unlock();
        return 0;
    }
    mdb_unlock();
    if (session->in_frame_callback) {
        session->close_requested = 1;
        if (session->app) board_app_request_quit(session->app);
        return 0;
    }
    while (atomic_load_explicit(&session->request_refs, memory_order_acquire) != 0U) { }
    mdb_session_destroy(session);
    return 0;
}

int mdb_native_run(uint64_t token, uint32_t max_frames,
                   MdbNativeFrameCallback callback, void *user_data) {
    MdbNativeSession *session;
    BoardAppCallbacks callbacks;
    BoardAppConfig config;
    int result = mdb_session_ready(token, &session);
    if (result) return result;
    if (!max_frames || !callback || session->run_used || session->app) return -1;
    session->run_used = 1;
    session->run_frame_limit = max_frames;
    session->frame_callback = callback;
    session->frame_user_data = user_data;
    session->callback_status = 0;
    callbacks = (BoardAppCallbacks){sizeof(BoardAppCallbacks), BOARD_ABI_VERSION,
                                    NULL, mdb_app_event, NULL, mdb_app_frame, NULL};
    config = (BoardAppConfig){sizeof(BoardAppConfig), BOARD_ABI_VERSION,
                              session->board, callbacks, session};
    result = mdb_board_status(board_app_create(&config, &session->app));
    if (result) { session->app = NULL; return result; }
    result = mdb_board_status(board_app_start(session->app));
    if (!result) result = mdb_board_status(board_app_run(session->app));
    session->frame_callback = NULL;
    session->frame_user_data = NULL;
    if (session->active_frame) mdb_frame_release(session, session->active_frame, 0);
    if (session->close_requested) {
        while (atomic_load_explicit(&session->request_refs, memory_order_acquire) != 0U) { }
        mdb_session_destroy(session);
        return result;
    }
    return session->callback_status ? session->callback_status : result;
}
