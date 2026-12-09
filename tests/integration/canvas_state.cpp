/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include <board/board_backend.h>
#include <board/board_surface.h>
#include <doodle/doodle_canvas.h>
#include <doodle/doodle_renderer.h>
#include <magic/magic_context.h>

#include <cstdio>

static DoodleResult draw_frame(MagicContext *magic, DoodleRenderer *renderer,
                               bool transformed) {
    MagicFrame *frame = nullptr;
    DoodleCanvas *canvas = nullptr;
    if (magic_context_begin_frame(magic, &frame) != MAGIC_OK || !frame)
        return DOODLE_ERROR_RENDERER;
    if (doodle_renderer_begin_frame(renderer, frame, &canvas) != DOODLE_OK || !canvas) {
        (void)magic_context_discard_frame(magic, frame);
        return DOODLE_ERROR_RENDERER;
    }
    doodle_canvas_clear(canvas, {0, 0, 0, 1});
    if (transformed) {
        doodle_canvas_save(canvas);
        doodle_canvas_translate(canvas, 8, 8);
        doodle_canvas_clip_rect(canvas, {0, 0, 8, 8});
        doodle_canvas_draw_rect(canvas, {0, 0, 20, 20},
                                {{1, 0, 0, 1}, 1, DOODLE_PAINT_FILL});
        doodle_canvas_restore(canvas);
        doodle_canvas_restore(canvas);
        doodle_canvas_draw_rect(canvas, {32, 32, 8, 8},
                                {{0, 1, 0, 1}, 1, DOODLE_PAINT_FILL});
    } else {
        doodle_canvas_draw_rect(canvas, {0, 0, 8, 8},
                                {{0, 0, 1, 1}, 1, DOODLE_PAINT_FILL});
    }
    DoodleResult result = doodle_renderer_end_frame(renderer, canvas);
    if (result != DOODLE_OK) {
        (void)magic_context_discard_frame(magic, frame);
        return result;
    }
    return magic_context_end_frame(magic, frame) == MAGIC_OK
        ? DOODLE_OK : DOODLE_ERROR_RENDERER;
}

static bool pixel_is(void *pixels, uint32_t stride, BoardPixelFormat format, uint32_t x,
                     uint32_t y, unsigned char r, unsigned char g,
                     unsigned char b) {
    if (!pixels || format != BOARD_PIXEL_FORMAT_RGBA8888) return false;
    const auto *pixel = static_cast<const unsigned char *>(pixels) + y * stride + x * 4;
    return pixel[0] == r && pixel[1] == g && pixel[2] == b && pixel[3] == 255;
}

int main() {
    BoardBackend *backend = nullptr;
    MagicContext *magic = nullptr;
    DoodleRenderer *renderer = nullptr;
    BoardSurfaceCpuInterface surface = {};
    void *pixels = nullptr;
    uint32_t width = 0, height = 0, stride = 0;
    BoardPixelFormat format = BOARD_PIXEL_FORMAT_RGBA8888;
    float scale = 0;
    BoardBackendConfig board = {sizeof(board), BOARD_ABI_VERSION,
        BOARD_BACKEND_HEADLESS, "Canvas state", 64, 64, 1.0f, 0,
        BOARD_HOST_MODE_FULLSCREEN_OWNED};
    MagicConfig magic_config = {sizeof(magic_config), MAGIC_ABI_VERSION,
        MAGIC_BACKEND_CPU, 1};
    DoodleRendererConfig doodle_config = {sizeof(doodle_config),
        DOODLE_ABI_VERSION, 0};
    int result = 1;

    if (board_backend_create(&board, &backend) != BOARD_OK ||
        magic_context_create(board_backend_surface(backend), &magic_config,
                             &magic) != MAGIC_OK ||
        doodle_renderer_create(doodle_skia_provider(), magic, &doodle_config,
                               &renderer) != DOODLE_OK ||
        board_surface_query_interface(board_backend_surface(backend),
            BOARD_SURFACE_INTERFACE_CPU, BOARD_ABI_VERSION, &surface,
            sizeof(surface)) != BOARD_OK) goto cleanup;

    if (draw_frame(magic, renderer, true) != DOODLE_OK) goto cleanup;

    if (surface.map_pixels(surface.user_data, &pixels, &width, &height, &stride,
                           &format, &scale) != BOARD_OK || width != 64 ||
        height != 64 || stride < 64 * 4 || scale != 1.0f ||
        !pixel_is(pixels, stride, format, 9, 9, 255, 0, 0) ||
        !pixel_is(pixels, stride, format, 17, 9, 0, 0, 0) ||
        !pixel_is(pixels, stride, format, 9, 17, 0, 0, 0) ||
        !pixel_is(pixels, stride, format, 33, 33, 0, 255, 0)) goto cleanup;

    if (draw_frame(magic, renderer, false) != DOODLE_OK ||
        surface.map_pixels(surface.user_data, &pixels, &width, &height, &stride,
                           &format, &scale) != BOARD_OK ||
        !pixel_is(pixels, stride, format, 2, 2, 0, 0, 255) ||
        !pixel_is(pixels, stride, format, 33, 33, 0, 0, 0)) goto cleanup;

    result = 0;
cleanup:
    if (result != 0) std::fprintf(stderr, "Skia canvas state isolation failed\n");
    if (renderer) doodle_renderer_destroy(renderer);
    if (magic) magic_context_destroy(magic);
    if (backend) board_backend_destroy(backend);
    return result;
}
