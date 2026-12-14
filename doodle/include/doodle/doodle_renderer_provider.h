/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#ifndef DOODLE_RENDERER_PROVIDER_H
#define DOODLE_RENDERER_PROVIDER_H
#include <stdint.h>
#include <magic/magic_context.h>
#include "doodle_canvas.h"
#include "doodle_version.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct DoodleRendererConfig { uint32_t struct_size; uint32_t abi_version; uint32_t flags; } DoodleRendererConfig;
typedef struct DoodleRendererCanvasOps {
    uint32_t struct_size;
    uint32_t abi_version;
    DoodleResult (*save)(void *state, void *canvas);
    DoodleResult (*restore)(void *state, void *canvas);
    DoodleResult (*translate)(void *state, void *canvas, float x, float y);
    DoodleResult (*scale)(void *state, void *canvas, float x, float y);
    DoodleResult (*rotate)(void *state, void *canvas, float degrees);
    DoodleResult (*clip_rect)(void *state, void *canvas, DoodleRect rect);
    DoodleResult (*clear)(void *state, void *canvas, DoodleColor color);
    DoodleResult (*draw_rect)(void *state, void *canvas, DoodleRect rect, DoodlePaint paint);
    DoodleResult (*draw_round_rect)(void *state, void *canvas, DoodleRect rect, float radius, DoodlePaint paint);
    DoodleResult (*draw_line)(void *state, void *canvas, DoodlePoint a, DoodlePoint b, DoodlePaint paint);
    DoodleResult (*draw_circle)(void *state, void *canvas, DoodlePoint center, float radius, DoodlePaint paint);
    DoodleResult (*create_png_image)(void *state, const uint8_t *bytes, uint64_t length, void **out_image, uint32_t *out_width, uint32_t *out_height);
    void (*destroy_image)(void *state, void *image);
    DoodleResult (*draw_image)(void *state, void *canvas, void *image, DoodleRect destination, uint32_t sampling);
    DoodleResult (*create_text_layout)(void *state, const char *utf8, DoodleTextStyle style, void **out_layout, DoodleTextMetrics *out_metrics);
    void (*destroy_text_layout)(void *state, void *layout);
    DoodleResult (*draw_text_layout)(void *state, void *canvas, void *layout, float x, float baseline_y);
} DoodleRendererCanvasOps;
typedef struct DoodleRendererExtensions {
    uint32_t struct_size;
    uint32_t abi_version;
    DoodleResult (*create_weighted_text_layout)(void *state, const char *utf8,
        DoodleTextStyle style, uint32_t weight, void **out_layout,
        DoodleTextMetrics *out_metrics);
    DoodleResult (*fill_polygon)(void *state, void *canvas,
        const DoodlePoint *points, uint32_t count, DoodleColor color);
    DoodleResult (*register_font)(void *state, const char *family,
        const uint8_t *bytes, uint64_t length);
} DoodleRendererExtensions;
typedef struct DoodleRendererProvider { uint32_t struct_size; uint32_t abi_version; const char *name; DoodleResult (*create)(MagicContext *magic, const DoodleRendererConfig *config, void **out_state); void (*destroy)(void *state); DoodleResult (*begin_frame)(void *state, MagicFrame *frame, DoodleCanvas **out_canvas); DoodleResult (*end_frame)(void *state, DoodleCanvas *canvas); void (*canvas_save)(DoodleCanvas *canvas); void (*canvas_restore)(DoodleCanvas *canvas); void (*canvas_clear)(DoodleCanvas *canvas, DoodleColor color); void (*canvas_draw_rect)(DoodleCanvas *canvas, DoodleRect rect, DoodlePaint paint); const char *version; const DoodleRendererCanvasOps *canvas_ops; const DoodleRendererExtensions *extensions; } DoodleRendererProvider;
const DoodleRendererProvider *doodle_skia_provider(void);
const DoodleRendererProvider *doodle_blend2d_provider(void);
const DoodleRendererProvider *doodle_nanovg_provider(void);
const DoodleRendererProvider *doodle_vello_provider(void);
const DoodleRendererProvider *doodle_recorder_provider(void);
#ifdef __cplusplus
}
#endif
#endif
