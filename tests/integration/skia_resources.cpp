/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include <board/board_backend.h>
#include <doodle/doodle_image.h>
#include <doodle/doodle_text.h>
#include <doodle/doodle_renderer.h>
#include <magic/magic_context.h>

static const uint8_t png[] = {
     0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a,
     0x00, 0x00, 0x00, 0x0d, 0x49, 0x48, 0x44, 0x52,
     0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01,
     0x08, 0x06, 0x00, 0x00, 0x00, 0x1f, 0x15, 0xc4,
     0x89, 0x00, 0x00, 0x00, 0x0d, 0x49, 0x44, 0x41,
     0x54, 0x78, 0x9c, 0x63, 0xf8, 0xcf, 0xc0, 0xf0,
     0x1f, 0x00, 0x05, 0x00, 0x01, 0xff, 0x89, 0x99,
     0x3d, 0x1d, 0x00, 0x00, 0x00, 0x00, 0x49, 0x45,
     0x4e, 0x44, 0xae, 0x42, 0x60, 0x82
};

int main() {
    BoardBackend *backend = nullptr;
    MagicContext *magic = nullptr;
    MagicFrame *frame = nullptr;
    DoodleRenderer *renderer = nullptr;
    DoodleCanvas *canvas = nullptr;
    DoodleImage *image = nullptr;
    DoodleTextLayout *layout = nullptr;
    DoodleImageInfo image_info = { sizeof(image_info), DOODLE_ABI_VERSION, 0, 0 };
    DoodleTextMetrics text_metrics = { sizeof(text_metrics), DOODLE_ABI_VERSION, 0, 0, 0, 0, {0} };
    BoardBackendConfig board_config = { sizeof(board_config), BOARD_ABI_VERSION, BOARD_BACKEND_HEADLESS, "Skia resources", 16, 16, 1.0f, 0, BOARD_HOST_MODE_FULLSCREEN_OWNED };
    MagicConfig magic_config = { sizeof(magic_config), MAGIC_ABI_VERSION, MAGIC_BACKEND_CPU, 1 };
    DoodleRendererConfig doodle_config = { sizeof(doodle_config), DOODLE_ABI_VERSION, 0 };
    int result = 1;

    if (board_backend_create(&board_config, &backend) != BOARD_OK ||
        magic_context_create(board_backend_surface(backend), &magic_config, &magic) != MAGIC_OK ||
        doodle_renderer_create(doodle_skia_provider(), magic, &doodle_config, &renderer) != DOODLE_OK) goto cleanup;
    if (doodle_image_create_png(renderer, png, sizeof(png), &image) != DOODLE_OK ||
        doodle_image_query(image, DOODLE_ABI_VERSION, &image_info) != DOODLE_OK || image_info.width != 1 || image_info.height != 1) goto cleanup;
    if (doodle_text_layout_create(renderer, "Luna", { {1.0f, 1.0f, 1.0f, 1.0f}, 12.0f, nullptr }, &layout) != DOODLE_OK ||
        doodle_text_layout_query_metrics(layout, DOODLE_ABI_VERSION, &text_metrics) != DOODLE_OK || text_metrics.advance <= 0.0f) goto cleanup;
    if (magic_context_begin_frame(magic, &frame) != MAGIC_OK || doodle_renderer_begin_frame(renderer, frame, &canvas) != DOODLE_OK) goto cleanup;
    if (doodle_canvas_draw_image(canvas, image, {1.0f, 1.0f, 8.0f, 8.0f}, DOODLE_IMAGE_SAMPLING_LINEAR) != DOODLE_OK ||
        doodle_canvas_draw_text_layout(canvas, layout, 1.0f, 14.0f) != DOODLE_OK) goto cleanup;
    doodle_image_release(image); image = nullptr;
    doodle_text_layout_release(layout); layout = nullptr;
    if (doodle_renderer_end_frame(renderer, canvas) != DOODLE_OK) goto cleanup;
    canvas = nullptr;
    {
        MagicResult end_result = magic_context_end_frame(magic, frame);
        frame = nullptr;
        if (end_result != MAGIC_OK) goto cleanup;
    }
    result = 0;

cleanup:
    if (image) doodle_image_release(image);
    if (layout) doodle_text_layout_release(layout);
    if (canvas && renderer) (void)doodle_renderer_end_frame(renderer, canvas);
    if (frame && magic) (void)magic_context_discard_frame(magic, frame);
    if (renderer) doodle_renderer_destroy(renderer);
    if (magic) magic_context_destroy(magic);
    if (backend) board_backend_destroy(backend);
    return result;
}
