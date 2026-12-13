/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
/* Test-only SDL2 input driver for a single finite demo process.
 * Inject into SDL's queue so Board performs conversion and delivery.
 * This file is never part of ordinary Board or demo builds. */
#include <board/board_app.h>
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>

BoardResult board_probe_create(const BoardAppConfig *, BoardApp **);
static BoardAppCallbacks original;
static unsigned tick;
static FILE *script;
static unsigned next;
static char kind;
static int x, y;

static void read_action(void) {
    int n = fscanf(script, "%u %c %d %d", &next, &kind, &x, &y);
    if (n == EOF) { fclose(script); script = NULL; }
    else if (n != 4 || next < tick) abort();
}

static void push(SDL_Event *event) {
    if (SDL_PushEvent(event) != 1) abort();
}

static void after_frame(void *data, uint64_t time, double delta) {
    original.on_frame(data, time, delta);
    ++tick;
    while (script && next == tick) {
        SDL_Window *window = SDL_GetWindowFromID(1);
        if (!window) abort();
        SDL_Event event = {0};
        if (kind == 'r') {
            SDL_SetWindowSize(window, x, y);
        } else if (kind == 'p') {
            event.button.windowID = SDL_GetWindowID(window);
            event.button.button = SDL_BUTTON_LEFT;
            event.button.x = x;
            event.button.y = y;
            event.type = SDL_MOUSEBUTTONDOWN;
            push(&event);
            event.type = SDL_MOUSEBUTTONUP;
            push(&event);
        } else if (kind == 'k') {
            event.key.windowID = SDL_GetWindowID(window);
            event.key.keysym.sym = x;
            event.type = SDL_KEYDOWN;
            push(&event);
            event.type = SDL_KEYUP;
            push(&event);
        } else abort();
        read_action();
    }
}

static void input(void *data, const BoardEvent *event) {
    // Pointer transitions and frame callbacks must use the same finite clock.
    BoardEvent copy = *event;
    copy.timestamp_ns = 1000000000ULL + tick * 1000000000ULL / 30;
    if (copy.type == BOARD_EVENT_POINTER_UP || copy.type == BOARD_EVENT_KEY_DOWN ||
        copy.type == BOARD_EVENT_RESIZE || copy.type == BOARD_EVENT_SCALE_CHANGED)
        fprintf(stderr, "input %u %d\n", tick, copy.type);
    original.on_event(data, &copy);
}

BoardResult board_app_create(const BoardAppConfig *config, BoardApp **out) {
    const char *path = getenv("MDB_INPUT_SCRIPT");
    if (!path) return board_probe_create(config, out);
    if (!config || !config->callbacks.on_event || !config->callbacks.on_frame ||
        !(script = fopen(path, "r"))) return BOARD_ERROR_INVALID_ARGUMENT;
    read_action();
    BoardAppConfig driven = *config;
    original = config->callbacks;
    driven.callbacks.on_frame = after_frame;
    driven.callbacks.on_event = input;
    return board_probe_create(&driven, out);
}
