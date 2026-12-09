/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include <board/board_backend.h>
#include <board/board_surface.h>
#include <doodle/doodle_canvas.h>
#include <doodle/doodle_recorder.h>
#include <doodle/doodle_renderer_provider.h>
#include <magic/magic_context.h>
#include <magic/magic_interop.h>

static unsigned end_calls;
static int fail_next_end;

static DoodleResult fail_line(void *state, void *canvas, DoodlePoint a,
                              DoodlePoint b, DoodlePaint paint) {
    (void)state; (void)canvas; (void)a; (void)b; (void)paint;
    return DOODLE_ERROR_OUT_OF_MEMORY;
}

static DoodleResult test_end(void *state, DoodleCanvas *canvas) {
    ++end_calls;
    DoodleResult result = doodle_recorder_provider()->end_frame(state, canvas);
    if (result != DOODLE_OK) return result;
    if (fail_next_end) {
        fail_next_end = 0;
        return DOODLE_ERROR_RENDERER;
    }
    return DOODLE_OK;
}

static int published_pixel_is(const BoardSurfaceCpuInterface *surface,
                              unsigned char expected) {
    void *pixels = NULL;
    uint32_t width = 0, height = 0, stride = 0;
    BoardPixelFormat format = BOARD_PIXEL_FORMAT_RGBA8888;
    float scale = 0.0f;
    return surface->map_pixels(surface->user_data, &pixels, &width, &height,
                               &stride, &format, &scale) == BOARD_OK &&
           pixels && width == 4 && height == 4 && stride >= 16 &&
           ((unsigned char *)pixels)[0] == expected;
}

static int present_frame(MagicContext *magic, unsigned char pixel) {
    MagicFrame *frame = NULL;
    MagicCpuInterop interop = {0};
    if (magic_context_begin_frame(magic, &frame) != MAGIC_OK || !frame ||
        magic_frame_query_interop(frame, MAGIC_INTEROP_CPU, MAGIC_ABI_VERSION,
                                  &interop, sizeof(interop)) != MAGIC_OK ||
        !interop.pixels || interop.width != 4) return 0;
    ((unsigned char *)interop.pixels)[0] = pixel;
    return magic_context_end_frame(magic, frame) == MAGIC_OK;
}

static int discard_doodle_failure(MagicContext *magic, DoodleRenderer *renderer,
                                  unsigned char pixel, int fail_end,
                                  DoodleResult expected_doodle_error) {
    MagicFrame *frame = NULL;
    MagicCpuInterop interop = {0};
    DoodleCanvas *canvas = NULL;
    if (magic_context_begin_frame(magic, &frame) != MAGIC_OK || !frame ||
        magic_frame_query_interop(frame, MAGIC_INTEROP_CPU, MAGIC_ABI_VERSION,
                                  &interop, sizeof(interop)) != MAGIC_OK ||
        !interop.pixels || interop.width != 4) return 0;
    ((unsigned char *)interop.pixels)[0] = pixel;
    if (doodle_renderer_begin_frame(renderer, frame, &canvas) != DOODLE_OK || !canvas)
        return 0;
    if (expected_doodle_error == DOODLE_ERROR_OUT_OF_MEMORY) {
        doodle_canvas_draw_line(canvas, (DoodlePoint){0,0}, (DoodlePoint){1,1},
                               (DoodlePaint){{1,1,1,1},1,DOODLE_PAINT_STROKE});
    }
    fail_next_end = fail_end;
    if (doodle_renderer_end_frame(renderer, canvas) != expected_doodle_error)
        return 0;
    return magic_context_discard_frame(magic, frame) == MAGIC_OK;
}

int main(void) {
    BoardBackend *backend = NULL;
    MagicContext *magic = NULL;
    DoodleRenderer *renderer = NULL;
    BoardSurfaceCpuInterface surface = {0};
    BoardBackendConfig board = {sizeof(board), BOARD_ABI_VERSION,
        BOARD_BACKEND_HEADLESS, "frame failure", 4, 4, 1, 0,
        BOARD_HOST_MODE_FULLSCREEN_OWNED};
    MagicConfig magic_config = {sizeof(magic_config), MAGIC_ABI_VERSION,
                                MAGIC_BACKEND_CPU, 1};
    DoodleRendererConfig doodle_config = {sizeof(doodle_config),
                                           DOODLE_ABI_VERSION, 0};
    DoodleRendererProvider provider = *doodle_recorder_provider();
    DoodleRendererCanvasOps canvas_ops = *provider.canvas_ops;
    canvas_ops.draw_line = fail_line;
    provider.canvas_ops = &canvas_ops;
    provider.end_frame = test_end;
    if (board_backend_create(&board, &backend) != BOARD_OK ||
        magic_context_create(board_backend_surface(backend), &magic_config,
                             &magic) != MAGIC_OK ||
        doodle_renderer_create(&provider, magic, &doodle_config,
                               &renderer) != DOODLE_OK ||
        board_surface_query_interface(board_backend_surface(backend),
            BOARD_SURFACE_INTERFACE_CPU, BOARD_ABI_VERSION, &surface,
            sizeof(surface)) != BOARD_OK) return 1;

    if (!present_frame(magic, 17) || !published_pixel_is(&surface, 17)) return 2;

    if (!discard_doodle_failure(magic, renderer, 99, 1,
                                DOODLE_ERROR_OUT_OF_MEMORY) ||
        end_calls != 1 || !published_pixel_is(&surface, 17)) return 3;

    if (!present_frame(magic, 23) || !published_pixel_is(&surface, 23) ||
        end_calls != 1) return 4;

    if (!discard_doodle_failure(magic, renderer, 44, 1,
                                DOODLE_ERROR_RENDERER) ||
        end_calls != 2 || !published_pixel_is(&surface, 23)) return 5;

    if (!present_frame(magic, 55) || !published_pixel_is(&surface, 55) ||
        end_calls != 2) return 6;

    doodle_renderer_destroy(renderer);
    magic_context_destroy(magic);
    board_backend_destroy(backend);
    return 0;
}
