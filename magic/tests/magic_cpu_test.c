/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include <magic/magic_context.h>
#include <magic/magic_interop.h>
#include <board/board_backend.h>
#include <string.h>

#include "../src/magic_context_private.h"

static unsigned terminal_calls;
static unsigned begin_calls;
static MagicResult (*cpu_discard)(MagicContext *, MagicFrame *);

static MagicResult fail_begin(MagicContext *context, MagicFrame *frame) {
    (void)context;
    (void)frame;
    ++begin_calls;
    return MAGIC_ERROR_SURFACE;
}

static MagicResult fail_after_release(MagicContext *context, MagicFrame *frame) {
    ++terminal_calls;
    MagicResult result = cpu_discard(context, frame);
    return result == MAGIC_OK ? MAGIC_ERROR_SURFACE : result;
}

static BoardResult post_resize(BoardBackend *backend, uint32_t width, uint32_t height, float scale) {
    BoardEvent event = { sizeof(event), BOARD_ABI_VERSION, BOARD_EVENT_RESIZE, 1, {{0}} };
    event.data.resize.width = width;
    event.data.resize.height = height;
    event.data.resize.scale = scale;
    return board_backend_post_event(backend, &event);
}

int main(void) {
    BoardBackend *backend = NULL;
    MagicContext *context = NULL;
    MagicFrame *frame = NULL;
    MagicCpuInterop pixels = {0};
    BoardSurfaceCpuInterface surface = {0};
    void *published_pixels = NULL;
    uint32_t published_width = 0, published_height = 0, published_stride = 0;
    BoardPixelFormat published_format = BOARD_PIXEL_FORMAT_RGBA8888;
    float published_scale = 0.0f;
    BoardBackendConfig board = { sizeof(board), BOARD_ABI_VERSION, BOARD_BACKEND_HEADLESS, "", 4, 4, 1, 0, BOARD_HOST_MODE_FULLSCREEN_OWNED };
    MagicConfig magic = { sizeof(magic), MAGIC_ABI_VERSION, MAGIC_BACKEND_CPU, 1 };
    if (board_backend_create(&board, &backend) != BOARD_OK || magic_context_create(board_backend_surface(backend), &magic, &context) != MAGIC_OK) return 1;
    if (board_surface_query_interface(board_backend_surface(backend), BOARD_SURFACE_INTERFACE_CPU, BOARD_ABI_VERSION, &surface, sizeof(surface)) != BOARD_OK) return 2;
    if (strcmp(magic_context_backend_name(context), "CPU") || !magic_context_backend_version(context)[0]) return 2;
    if (magic_context_begin_frame(context, &frame) != MAGIC_OK || magic_frame_sequence(frame) != 1 || magic_frame_surface_generation(frame) != 1) return 3;
    if (magic_frame_query_interop(frame, MAGIC_INTEROP_CPU, MAGIC_ABI_VERSION + 1, &pixels, sizeof(pixels)) != MAGIC_ERROR_VERSION) return 4;
    if (magic_frame_query_interop(frame, MAGIC_INTEROP_WEB, MAGIC_ABI_VERSION, &pixels, sizeof(pixels)) != MAGIC_ERROR_UNAVAILABLE) return 5;
    if (magic_frame_query_interop(frame, MAGIC_INTEROP_CPU, MAGIC_ABI_VERSION, &pixels, sizeof(pixels)) != MAGIC_OK || !pixels.pixels || pixels.width != 4) return 6;
    ((unsigned char *)pixels.pixels)[0] = 7;
    if (magic_context_end_frame(context, frame) != MAGIC_OK) return 7;
    if (surface.map_pixels(surface.user_data, &published_pixels, &published_width, &published_height, &published_stride, &published_format, &published_scale) != BOARD_OK || ((unsigned char *)published_pixels)[0] != 7) return 8;

    if (post_resize(backend, 8, 8, 2.0f) != BOARD_OK) return 9;
    if (magic_context_begin_frame(context, &frame) != MAGIC_OK || magic_frame_sequence(frame) != 2 || magic_frame_surface_generation(frame) != 2) return 9;
    if (magic_frame_width(frame) != 8 || magic_frame_height(frame) != 8 || magic_frame_scale(frame) != 2.0f) return 10;
    if (magic_frame_query_interop(frame, MAGIC_INTEROP_CPU, MAGIC_ABI_VERSION, &pixels, sizeof(pixels)) != MAGIC_OK) return 11;
    ((unsigned char *)pixels.pixels)[0] = 99;
    if (magic_context_discard_frame(context, frame) != MAGIC_OK) return 12;
    if (surface.map_pixels(surface.user_data, &published_pixels, &published_width, &published_height, &published_stride, &published_format, &published_scale) != BOARD_OK || ((unsigned char *)published_pixels)[0] != 7) return 13;

    const MagicBackendOps *cpu_ops = context->ops;
    MagicBackendOps failing_begin_ops = *cpu_ops;
    failing_begin_ops.begin_frame = fail_begin;
    context->ops = &failing_begin_ops;
    frame = (MagicFrame *)1;
    if (magic_context_begin_frame(context, &frame) != MAGIC_ERROR_SURFACE || frame != NULL || begin_calls != 1 || context->active != NULL) return 17;
    context->ops = cpu_ops;

    MagicBackendOps failing_ops = *cpu_ops;
    cpu_discard = cpu_ops->discard_frame;
    failing_ops.end_frame = fail_after_release;
    failing_ops.discard_frame = fail_after_release;
    context->ops = &failing_ops;

    if (magic_context_begin_frame(context, &frame) != MAGIC_OK) return 17;
    if (magic_context_end_frame(context, frame) != MAGIC_ERROR_SURFACE || terminal_calls != 1) return 18;

    if (magic_context_begin_frame(context, &frame) != MAGIC_OK) return 19;
    if (magic_context_discard_frame(context, frame) != MAGIC_ERROR_SURFACE || terminal_calls != 2) return 20;

    context->ops = cpu_ops;
    if (magic_context_begin_frame(context, &frame) != MAGIC_OK || magic_frame_sequence(frame) != 6) return 14;
    if (magic_frame_query_interop(frame, MAGIC_INTEROP_CPU, MAGIC_ABI_VERSION, &pixels, sizeof(pixels)) != MAGIC_OK) return 15;
    ((unsigned char *)pixels.pixels)[0] = 23;
    magic_context_destroy(context);
    if (surface.map_pixels(surface.user_data, &published_pixels, &published_width, &published_height, &published_stride, &published_format, &published_scale) != BOARD_OK || ((unsigned char *)published_pixels)[0] != 7) return 16;
    board_backend_destroy(backend);
    return 0;
}
