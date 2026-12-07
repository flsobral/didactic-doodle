/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include "../../src/board_internal.h"
#include <SDL2/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct BoardSdl2Backend {
    SDL_Window *window;
    Uint32 window_id;
    Uint32 wake_event;
} BoardSdl2Backend;

static BoardSdl2Backend *board_sdl2(BoardBackend *backend) {
    return backend ? backend->implementation : NULL;
}

static BoardResult board_sdl2_platform_error(const char *operation) {
    fprintf(stderr, "Board SDL2 %s failed: %s\n", operation, SDL_GetError());
    return BOARD_ERROR_PLATFORM;
}

static uint64_t board_sdl2_now_ns(void) {
    const Uint64 frequency = SDL_GetPerformanceFrequency();
    const Uint64 counter = SDL_GetPerformanceCounter();
    return frequency
        ? (uint64_t)(((long double)counter * 1000000000.0L) / (long double)frequency)
        : SDL_GetTicks64() * 1000000ULL;
}

static void board_sdl2_wake(void *data) {
    BoardBackend *backend = data;
    BoardSdl2Backend *state = board_sdl2(backend);
    SDL_Event event = {0};
    if (!state || !state->wake_event) return;
    event.type = state->wake_event;
    (void)SDL_PushEvent(&event);
}

static BoardPointerButton board_sdl2_button(Uint8 button) {
    if (button == SDL_BUTTON_LEFT) return BOARD_POINTER_BUTTON_LEFT;
    if (button == SDL_BUTTON_MIDDLE) return BOARD_POINTER_BUTTON_MIDDLE;
    if (button == SDL_BUTTON_RIGHT) return BOARD_POINTER_BUTTON_RIGHT;
    return BOARD_POINTER_BUTTON_NONE;
}

static BoardResult board_sdl2_measure(BoardBackend *backend, uint32_t *width, uint32_t *height, float *scale) {
    BoardSdl2Backend *state = board_sdl2(backend);
    SDL_Surface *surface;
    int logical_width = 0;
    int logical_height = 0;
    if (!state || !width || !height || !scale) return BOARD_ERROR_INVALID_ARGUMENT;
    SDL_GetWindowSize(state->window, &logical_width, &logical_height);
    surface = SDL_GetWindowSurface(state->window);
    if (!surface || logical_width <= 0 || logical_height <= 0 || surface->w <= 0 || surface->h <= 0) return BOARD_ERROR_PLATFORM;
    *width = (uint32_t)surface->w;
    *height = (uint32_t)surface->h;
    *scale = (float)surface->w / (float)logical_width;
    if (!isfinite(*scale) || *scale <= 0.0f) return BOARD_ERROR_PLATFORM;
    backend->width = *width;
    backend->height = *height;
    backend->stride = (uint32_t)surface->pitch;
    backend->scale = *scale;
    return BOARD_OK;
}

static BoardResult board_sdl2_map(void *data, void **pixels, uint32_t *width, uint32_t *height, uint32_t *stride, BoardPixelFormat *format, float *scale) {
    BoardBackend *backend = data;
    BoardSdl2Backend *state = board_sdl2(backend);
    SDL_Surface *surface;
    BoardResult result;
    if (!backend || !state || !pixels || !width || !height || !stride || !format || !scale) return BOARD_ERROR_INVALID_ARGUMENT;
    result = board_sdl2_measure(backend, width, height, scale);
    if (result != BOARD_OK) return result;
    surface = SDL_GetWindowSurface(state->window);
    if (surface->format->format == SDL_PIXELFORMAT_RGBA32 ||
        surface->format->format == SDL_PIXELFORMAT_ABGR8888 ||
        surface->format->format == SDL_PIXELFORMAT_RGBA8888 ||
        surface->format->format == SDL_PIXELFORMAT_XBGR8888) {
        *format = BOARD_PIXEL_FORMAT_RGBA8888;
    } else if (surface->format->format == SDL_PIXELFORMAT_BGRA32 ||
               surface->format->format == SDL_PIXELFORMAT_ARGB8888 ||
               surface->format->format == SDL_PIXELFORMAT_XRGB8888) {
        *format = BOARD_PIXEL_FORMAT_BGRA8888;
    } else {
        return BOARD_ERROR_UNAVAILABLE;
    }
    backend->stride = (uint32_t)surface->pitch;
    *pixels = surface->pixels;
    *stride = backend->stride;
    return BOARD_OK;
}

static BoardResult board_sdl2_present(void *data) {
    BoardBackend *backend = data;
    BoardSdl2Backend *state = board_sdl2(backend);
    return state && SDL_UpdateWindowSurface(state->window) == 0 ? BOARD_OK : BOARD_ERROR_PLATFORM;
}

static void board_sdl2_event(BoardBackend *backend, const SDL_Event *native, BoardEventSink sink, void *data) {
    BoardSdl2Backend *state = board_sdl2(backend);
    BoardEvent event = {
        .struct_size = sizeof(BoardEvent),
        .abi_version = BOARD_ABI_VERSION,
        .type = BOARD_EVENT_NONE,
        .timestamp_ns = board_sdl2_now_ns()
    };
    if (!state) return;
    switch (native->type) {
        case SDL_QUIT:
            event.type = BOARD_EVENT_QUIT;
            break;
        case SDL_WINDOWEVENT:
            if (native->window.windowID != state->window_id) break;
            if (native->window.event == SDL_WINDOWEVENT_CLOSE) {
                event.type = BOARD_EVENT_QUIT;
            } else if (native->window.event == SDL_WINDOWEVENT_FOCUS_GAINED ||
                       native->window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
                event.type = BOARD_EVENT_FOCUS;
            } else if (native->window.event == SDL_WINDOWEVENT_MINIMIZED) {
                event.type = BOARD_EVENT_PAUSE;
            } else if (native->window.event == SDL_WINDOWEVENT_RESTORED ||
                       native->window.event == SDL_WINDOWEVENT_SHOWN) {
                event.type = BOARD_EVENT_RESUME;
            } else if (native->window.event == SDL_WINDOWEVENT_RESIZED ||
                       native->window.event == SDL_WINDOWEVENT_SIZE_CHANGED ||
                       native->window.event == SDL_WINDOWEVENT_DISPLAY_CHANGED) {
                const uint32_t previous_width = backend->width;
                const uint32_t previous_height = backend->height;
                const float previous_scale = backend->scale;
                if (board_sdl2_measure(backend, &event.data.resize.width, &event.data.resize.height, &event.data.resize.scale) != BOARD_OK) break;
                if (previous_width == backend->width && previous_height == backend->height &&
                    fabsf(previous_scale - backend->scale) < 0.0001f) break;
                event.type = fabsf(previous_scale - backend->scale) >= 0.0001f
                    ? BOARD_EVENT_SCALE_CHANGED : BOARD_EVENT_RESIZE;
            }
            break;
        case SDL_MOUSEBUTTONDOWN:
        case SDL_MOUSEBUTTONUP:
            if (native->button.windowID != state->window_id) break;
            event.type = native->type == SDL_MOUSEBUTTONDOWN ? BOARD_EVENT_POINTER_DOWN : BOARD_EVENT_POINTER_UP;
            event.data.pointer.x = (float)native->button.x;
            event.data.pointer.y = (float)native->button.y;
            event.data.pointer.button = board_sdl2_button(native->button.button);
            break;
        case SDL_MOUSEMOTION:
            if (native->motion.windowID != state->window_id) break;
            event.type = BOARD_EVENT_POINTER_MOVE;
            event.data.pointer.x = (float)native->motion.x;
            event.data.pointer.y = (float)native->motion.y;
            break;
        case SDL_MOUSEWHEEL:
            if (native->wheel.windowID != state->window_id) break;
            event.type = BOARD_EVENT_SCROLL;
            event.data.scroll.x = (float)native->wheel.x;
            event.data.scroll.y = (float)native->wheel.y;
            break;
        case SDL_KEYDOWN:
        case SDL_KEYUP:
            if (native->key.windowID != state->window_id) break;
            event.type = native->type == SDL_KEYDOWN ? BOARD_EVENT_KEY_DOWN : BOARD_EVENT_KEY_UP;
            event.data.key.key = (int32_t)native->key.keysym.sym;
            event.data.key.repeat = native->key.repeat;
            break;
        case SDL_TEXTINPUT:
            if (native->text.windowID != state->window_id) break;
            event.type = BOARD_EVENT_TEXT_INPUT;
            SDL_strlcpy(event.data.text.text, native->text.text, sizeof(event.data.text.text));
            break;
        default:
            break;
    }
    if (event.type != BOARD_EVENT_NONE) (void)board_backend_emit_event(backend, sink, data, &event);
}

static BoardResult board_sdl2_run(BoardBackend *backend, BoardEventSink sink, void *data) {
    BoardSdl2Backend *state = board_sdl2(backend);
    SDL_Event event = {0};
    uint64_t last_frame_ns = board_sdl2_now_ns();
    if (!backend || !state || !sink) return BOARD_ERROR_INVALID_ARGUMENT;
    while (backend->scheduler.running) {
        event = (SDL_Event){0};
        if (SDL_WaitEventTimeout(&event, 16)) {
            if (event.type == state->wake_event) (void)board_backend_step(backend, board_sdl2_now_ns());
            else board_sdl2_event(backend, &event, sink, data);
        }
        while (SDL_PollEvent(&event)) {
            if (event.type == state->wake_event) (void)board_backend_step(backend, board_sdl2_now_ns());
            else board_sdl2_event(backend, &event, sink, data);
        }
        const uint64_t now_ns = board_sdl2_now_ns();
        (void)board_backend_step(backend, now_ns);
        if (now_ns - last_frame_ns >= 16666667ULL) {
            (void)board_scheduler_request_frame(&backend->scheduler);
            (void)board_backend_step(backend, now_ns);
            last_frame_ns = now_ns;
        }
    }
    return BOARD_OK;
}

static void board_sdl2_dispose(BoardBackend *backend) {
    BoardSdl2Backend *state = board_sdl2(backend);
    if (state) {
        SDL_StopTextInput();
        SDL_DestroyWindow(state->window);
        free(state);
    }
    backend->implementation = NULL;
    SDL_Quit();
}

BoardResult board_sdl2_backend_init(BoardBackend *backend, const BoardBackendConfig *config) {
    BoardSdl2Backend *state;
    SDL_Surface *surface;
    SDL_version version;
    Uint32 flags = SDL_WINDOW_ALLOW_HIGHDPI;
    if (!backend || !config) return BOARD_ERROR_INVALID_ARGUMENT;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) return board_sdl2_platform_error("SDL_Init");
    if (config->resizable) flags |= SDL_WINDOW_RESIZABLE;
    state = calloc(1, sizeof(*state));
    if (!state) {
        SDL_Quit();
        return BOARD_ERROR_OUT_OF_MEMORY;
    }
    state->window = SDL_CreateWindow(
        config->title ? config->title : "Magic Doodle Board",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        (int)config->width, (int)config->height, flags);
    state->wake_event = SDL_RegisterEvents(1);
    if (!state->window || state->wake_event == (Uint32)-1) {
        if (!state->window) board_sdl2_platform_error("SDL_CreateWindow");
        else board_sdl2_platform_error("SDL_RegisterEvents");
        if (state->window) SDL_DestroyWindow(state->window);
        free(state);
        SDL_Quit();
        return BOARD_ERROR_PLATFORM;
    }
    state->window_id = SDL_GetWindowID(state->window);
    if (!state->window_id) {
        board_sdl2_platform_error("SDL_GetWindowID");
        SDL_DestroyWindow(state->window);
        free(state);
        SDL_Quit();
        return BOARD_ERROR_PLATFORM;
    }
    surface = SDL_GetWindowSurface(state->window);
    if (!surface || surface->w <= 0 || surface->h <= 0 || surface->pitch <= 0) {
        board_sdl2_platform_error("SDL_GetWindowSurface");
        SDL_DestroyWindow(state->window);
        free(state);
        SDL_Quit();
        return BOARD_ERROR_PLATFORM;
    }
    backend->implementation = state;
    backend->width = (uint32_t)surface->w;
    backend->height = (uint32_t)surface->h;
    backend->stride = (uint32_t)surface->pitch;
    {
        int logical_width = 0;
        int logical_height = 0;
        SDL_GetWindowSize(state->window, &logical_width, &logical_height);
        if (logical_width <= 0 || logical_height <= 0) {
            board_sdl2_platform_error("SDL_GetWindowSize");
            board_sdl2_dispose(backend);
            return BOARD_ERROR_PLATFORM;
        }
        backend->scale = (float)surface->w / (float)logical_width;
    }
    if (!isfinite(backend->scale) || backend->scale <= 0.0f) {
        board_sdl2_dispose(backend);
        return BOARD_ERROR_PLATFORM;
    }
    SDL_GetVersion(&version);
    snprintf(backend->version, sizeof(backend->version), "%u.%u.%u", version.major, version.minor, version.patch);
    backend->surface.cpu = (BoardSurfaceCpuInterface){ sizeof(BoardSurfaceCpuInterface), BOARD_ABI_VERSION, backend, board_sdl2_map, board_sdl2_present };
    board_scheduler_set_wake(&backend->scheduler, board_sdl2_wake, backend);
    backend->run = board_sdl2_run;
    backend->dispose = board_sdl2_dispose;
    SDL_StartTextInput();
    return BOARD_OK;
}
