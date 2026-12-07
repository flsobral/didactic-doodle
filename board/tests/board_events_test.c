/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include "../src/board_internal.h"
#include <math.h>
#include <string.h>
#if defined(BOARD_TEST_THREADS)
#include <pthread.h>
#endif

typedef struct TestState { BoardBackend *backend; BoardApp *app; uint32_t events; uint32_t frames; uint32_t app_events; uint32_t shutdowns; uint8_t post_from_callback; uint8_t close_on_quit; } TestState;
typedef struct ProducerArgs { BoardBackend *backend; uint32_t count; BoardResult result; } ProducerArgs;
typedef struct WakeState { BoardFrameScheduler *scheduler; uint32_t calls; BoardResult reentrant_result; } WakeState;

static void test_wake(void *data) {
    WakeState *state = data;
    ++state->calls;
    state->reentrant_result = board_scheduler_request_frame(state->scheduler);
}

static void on_frame(void *data, uint64_t timestamp, double delta) {
    TestState *state = data;
    (void)timestamp; (void)delta;
    ++state->frames;
}

static void on_app_event(void *data, const BoardEvent *event) {
    TestState *state = data;
    ++state->app_events;
    if (state->close_on_quit && event->type == BOARD_EVENT_QUIT) {
        BoardApp *app = state->app;
        state->app = NULL;
        board_app_destroy(app);
    }
}

static void on_shutdown(void *data) {
    ++((TestState *)data)->shutdowns;
}

static BoardEvent make_event(BoardEventType type, uint64_t timestamp) {
    BoardEvent event = { sizeof(BoardEvent), BOARD_ABI_VERSION, type, timestamp, {{0}} };
    return event;
}

static void test_sink(void *data, const BoardEvent *event) {
    TestState *state = data;
    ++state->events;
    if (event->type == BOARD_EVENT_POINTER_DOWN && !state->post_from_callback) {
        BoardEvent nested = make_event(BOARD_EVENT_KEY_DOWN, event->timestamp_ns);
        nested.data.key.key = 42;
        state->post_from_callback = 1;
        (void)board_backend_post_event(state->backend, &nested);
    }
}

#if defined(BOARD_TEST_THREADS)
static void *produce_events(void *value) {
    ProducerArgs *args = value;
    args->result = BOARD_OK;
    for (uint32_t i = 0; i < args->count; ++i) {
        BoardEvent event = make_event(BOARD_EVENT_KEY_DOWN, 1000);
        event.data.key.key = (int32_t)i;
        BoardResult result = board_backend_post_event(args->backend, &event);
        if (result != BOARD_OK) { args->result = result; break; }
    }
    return NULL;
}

static void *wrong_consumer(void *value) {
    ProducerArgs *args = value;
    BoardEvent event;
    uint32_t count;
    args->result = board_backend_drain_events(args->backend, 1, &event, &count);
    return NULL;
}
#endif

static int post_resize(BoardBackend *backend, uint32_t width, uint32_t height, float scale, uint64_t timestamp) {
    BoardEvent event = make_event(BOARD_EVENT_RESIZE, timestamp);
    event.data.resize.width = width;
    event.data.resize.height = height;
    event.data.resize.scale = scale;
    return board_backend_post_event(backend, &event);
}

int main(void) {
    BoardBackend *backend = NULL;
    BoardApp *app = NULL;
    BoardEvent events[BOARD_EVENT_DRAIN_MAX];
    BoardSurfaceMetrics metrics = { sizeof(metrics), BOARD_ABI_VERSION, 0, 0, 0, 0, 0, 0 };
    BoardBackendConfig backend_config = { sizeof(backend_config), BOARD_ABI_VERSION, BOARD_BACKEND_HEADLESS, "events", 16, 12, 1.0f, 0, BOARD_HOST_MODE_FULLSCREEN_OWNED };
    BoardAppCallbacks callbacks = { sizeof(callbacks), BOARD_ABI_VERSION, NULL, NULL, NULL, on_frame, NULL };
    BoardAppConfig app_config = { sizeof(app_config), BOARD_ABI_VERSION, NULL, {0}, NULL };
    TestState state = {0};
    WakeState wake = {0};
    uint32_t count = 99;
    uint64_t previous_timestamp = 0;

    if (board_backend_create(&backend_config, &backend) != BOARD_OK) return 1;
    state.backend = backend;
    wake.scheduler = board_backend_scheduler(backend);
    board_scheduler_set_wake(wake.scheduler, test_wake, &wake);
    if (board_surface_query_metrics(board_backend_surface(backend), BOARD_ABI_VERSION, &metrics) != BOARD_OK ||
        metrics.logical_width != 16 || metrics.logical_height != 12 || metrics.drawable_width != 16 || metrics.drawable_height != 12 || metrics.generation != 1) return 2;
    if (board_surface_query_metrics(board_backend_surface(backend), BOARD_ABI_VERSION + 1, &metrics) != BOARD_ERROR_VERSION) return 35;
    metrics.struct_size = (uint32_t)(sizeof(metrics) - 1U);
    if (board_surface_query_metrics(board_backend_surface(backend), BOARD_ABI_VERSION, &metrics) != BOARD_ERROR_INVALID_ARGUMENT) return 36;
    metrics.struct_size = sizeof(metrics);
    app_config.backend = backend;
    app_config.callbacks = callbacks;
    app_config.user_data = &state;
    callbacks.on_event = on_app_event;
    callbacks.on_shutdown = on_shutdown;
    app_config.callbacks = callbacks;
    if (board_app_create(&app_config, &app) != BOARD_OK || board_app_start(app) != BOARD_OK) return 3;
    state.app = app;
    if (wake.calls != 1 || wake.reentrant_result != BOARD_OK) return 34;

    for (uint32_t i = 1; i <= 3; ++i) {
        BoardEvent move = make_event(BOARD_EVENT_POINTER_MOVE, 100);
        move.data.pointer.pointer_id = 7;
        move.data.pointer.x = (float)i;
        move.data.pointer.y = (float)i * 2.0f;
        if (board_backend_post_event(backend, &move) != BOARD_OK) return 4;
    }
    {
        BoardEvent down = make_event(BOARD_EVENT_POINTER_DOWN, 100);
        down.data.pointer.pointer_id = 7;
        down.data.pointer.button = BOARD_POINTER_BUTTON_LEFT;
        down.data.pointer.x = 4;
        down.data.pointer.y = 6;
        if (board_backend_post_event(backend, &down) != BOARD_OK) return 5;
    }
    for (uint32_t i = 4; i <= 5; ++i) {
        BoardEvent move = make_event(BOARD_EVENT_POINTER_MOVE, 100);
        move.data.pointer.pointer_id = 7;
        move.data.pointer.x = (float)i;
        move.data.pointer.y = (float)i * 2.0f;
        if (board_backend_post_event(backend, &move) != BOARD_OK) return 6;
    }
    if (post_resize(backend, 32, 24, 2.0f, 100) != BOARD_OK) return 7;
    {
        BoardEvent up = make_event(BOARD_EVENT_POINTER_UP, 100);
        up.data.pointer.pointer_id = 7;
        up.data.pointer.button = BOARD_POINTER_BUTTON_LEFT;
        up.data.pointer.x = 5;
        up.data.pointer.y = 10;
        if (board_backend_post_event(backend, &up) != BOARD_OK) return 8;
    }
    if (board_surface_query_metrics(board_backend_surface(backend), BOARD_ABI_VERSION, &metrics) != BOARD_OK ||
        metrics.logical_width != 16 || metrics.logical_height != 12 || metrics.drawable_width != 32 || metrics.drawable_height != 24 || metrics.scale != 2.0f || metrics.generation != 2) return 9;
    if (post_resize(backend, 16, 12, 1.0f, 100) != BOARD_OK) return 10;
    if (board_surface_query_metrics(board_backend_surface(backend), BOARD_ABI_VERSION, &metrics) != BOARD_OK || metrics.generation != 3) return 11;
    if (board_backend_drain_events(backend, 0, events, &count) != BOARD_ERROR_INVALID_ARGUMENT || count != 99) return 12;
    for (uint32_t i = 0; i < 6; ++i) {
        count = 0;
        if (board_backend_drain_events(backend, 1, events, &count) != BOARD_OK || count != 1) return 13;
        if (events[0].timestamp_ns <= previous_timestamp) return 14;
        previous_timestamp = events[0].timestamp_ns;
        if (i == 0 && (events[0].type != BOARD_EVENT_POINTER_MOVE || events[0].data.pointer.x != 3)) return 15;
        if (i == 1 && events[0].type != BOARD_EVENT_POINTER_DOWN) return 16;
        if (i == 2 && (events[0].type != BOARD_EVENT_POINTER_MOVE || events[0].data.pointer.x != 5)) return 17;
        if (i == 3 && events[0].type != BOARD_EVENT_RESIZE) return 18;
        if (i == 4 && events[0].type != BOARD_EVENT_POINTER_UP) return 19;
        if (i == 5 && events[0].type != BOARD_EVENT_RESIZE) return 20;
    }

    {
        BoardEvent down = make_event(BOARD_EVENT_POINTER_DOWN, 100);
        down.data.pointer.pointer_id = 1;
        if (board_backend_post_event(backend, &down) != BOARD_OK || board_backend_dispatch_events(backend, test_sink, &state) != BOARD_OK) return 21;
        if (state.events != 1 || state.post_from_callback != 1) return 22;
        if (board_backend_dispatch_events(backend, test_sink, &state) != BOARD_OK || state.events != 2) return 23;
    }

#if defined(BOARD_TEST_THREADS)
    {
        pthread_t producers[4];
        ProducerArgs args[4];
        for (uint32_t i = 0; i < 4; ++i) { args[i] = (ProducerArgs){ backend, 64, BOARD_OK }; if (pthread_create(&producers[i], NULL, produce_events, &args[i]) != 0) return 24; }
        for (uint32_t i = 0; i < 4; ++i) { if (pthread_join(producers[i], NULL) != 0 || args[i].result != BOARD_OK) return 25; }
        {
            BoardEvent overflow = make_event(BOARD_EVENT_QUIT, 100);
            if (board_backend_post_event(backend, &overflow) != BOARD_ERROR_QUEUE_FULL) return 26;
        }
        {
            pthread_t thread;
            ProducerArgs args_wrong = { backend, 0, BOARD_OK };
            if (pthread_create(&thread, NULL, wrong_consumer, &args_wrong) != 0 || pthread_join(thread, NULL) != 0 || args_wrong.result != BOARD_ERROR_WRONG_THREAD) return 27;
        }
        previous_timestamp = 0;
        for (uint32_t batch = 0; batch < 4; ++batch) {
            count = 0;
            if (board_backend_drain_events(backend, BOARD_EVENT_DRAIN_MAX, events, &count) != BOARD_OK || count != BOARD_EVENT_DRAIN_MAX) return 28;
            for (uint32_t i = 0; i < count; ++i) {
                if (events[i].type != BOARD_EVENT_KEY_DOWN || events[i].timestamp_ns <= previous_timestamp) return 29;
                previous_timestamp = events[i].timestamp_ns;
            }
        }
    }
#endif

    if (board_backend_step(backend, 1000) != BOARD_OK || state.frames != 1) return 30;
    if (board_scheduler_request_frame(board_backend_scheduler(backend)) != BOARD_OK || board_scheduler_request_frame(board_backend_scheduler(backend)) != BOARD_OK) return 31;
    if (wake.calls != 2 || wake.reentrant_result != BOARD_OK) return 35;
    if (board_backend_step(backend, 2000) != BOARD_OK || state.frames != 2) return 32;
    if (board_backend_step(backend, 3000) != BOARD_OK || state.frames != 2) return 33;

    state.close_on_quit = 1;
    {
        BoardEvent quit = make_event(BOARD_EVENT_QUIT, 4000);
        BoardEvent late = make_event(BOARD_EVENT_KEY_DOWN, 4001);
        if (board_backend_post_event(backend, &quit) != BOARD_OK || board_backend_post_event(backend, &late) != BOARD_OK) return 36;
    }
    if (board_app_step(app, 5000) != BOARD_OK) return 37;
    app = NULL;
    if (state.app || state.app_events != 1 || state.shutdowns != 1) return 38;
    {
        BoardEvent late = make_event(BOARD_EVENT_KEY_DOWN, 6000);
        uint32_t drained = 99;
        if (board_backend_post_event(backend, &late) != BOARD_ERROR_UNAVAILABLE) return 39;
        if (board_backend_drain_events(backend, 1, events, &drained) != BOARD_OK || drained != 0) return 40;
        if (board_app_create(&app_config, &app) != BOARD_ERROR_UNAVAILABLE || app != NULL) return 41;
    }
    board_backend_destroy(backend);
    return 0;
}
