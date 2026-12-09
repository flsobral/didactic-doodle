/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include "doodle_internal.h"
#include <math.h>
#include <stdlib.h>

static DoodleRenderer *doodle_canvas_renderer(DoodleCanvas *canvas) {
    return canvas && canvas->active && canvas->renderer && canvas->renderer->active ? canvas->renderer : NULL;
}

static void *doodle_canvas_native(DoodleCanvas *canvas) {
    return canvas ? canvas->native_canvas : NULL;
}

static void doodle_canvas_record(DoodleCanvas *canvas, DoodleResult result) {
    if (canvas && canvas->first_error == DOODLE_OK && result != DOODLE_OK)
        canvas->first_error = result;
}

static DoodleResult doodle_canvas_dispatch_image(DoodleCanvas *canvas, DoodleImage *image, DoodleRect destination, uint32_t sampling) {
    DoodleRenderer *renderer = doodle_canvas_renderer(canvas);
    DoodleResult result;
    DoodleFrameResource *reference;
    if (!renderer || !image || image->renderer != renderer || !isfinite(destination.x) || !isfinite(destination.y) || !isfinite(destination.width) || !isfinite(destination.height) ||
        destination.width <= 0.0f || destination.height <= 0.0f || sampling > DOODLE_IMAGE_SAMPLING_LINEAR) return DOODLE_ERROR_INVALID_ARGUMENT;
    if (!renderer->canvas_ops || !renderer->canvas_ops->draw_image) {
        doodle_canvas_record(canvas, DOODLE_ERROR_UNAVAILABLE);
        return DOODLE_ERROR_UNAVAILABLE;
    }
    reference = malloc(sizeof(*reference));
    if (!reference) {
        doodle_canvas_record(canvas, DOODLE_ERROR_OUT_OF_MEMORY);
        return DOODLE_ERROR_OUT_OF_MEMORY;
    }
    doodle_image_retain(image);
    result = renderer->canvas_ops->draw_image(renderer->state, doodle_canvas_native(canvas), image->native_image, destination, sampling);
    doodle_canvas_record(canvas, result);
    if (result != DOODLE_OK) {
        doodle_image_release(image);
        free(reference);
        return result;
    }
    reference->resource = image;
    reference->is_image = 1;
    reference->next = renderer->frame_resources;
    renderer->frame_resources = reference;
    return DOODLE_OK;
}

void doodle_canvas_save(DoodleCanvas *canvas) {
    DoodleRenderer *renderer = doodle_canvas_renderer(canvas);
    if (!renderer) return;
    if (renderer->canvas_ops && renderer->canvas_ops->save) doodle_canvas_record(canvas, renderer->canvas_ops->save(renderer->state, doodle_canvas_native(canvas)));
    else if (renderer->provider->canvas_save) renderer->provider->canvas_save((DoodleCanvas *)doodle_canvas_native(canvas));
}

void doodle_canvas_restore(DoodleCanvas *canvas) {
    DoodleRenderer *renderer = doodle_canvas_renderer(canvas);
    if (!renderer) return;
    if (renderer->canvas_ops && renderer->canvas_ops->restore) doodle_canvas_record(canvas, renderer->canvas_ops->restore(renderer->state, doodle_canvas_native(canvas)));
    else if (renderer->provider->canvas_restore) renderer->provider->canvas_restore((DoodleCanvas *)doodle_canvas_native(canvas));
}

void doodle_canvas_translate(DoodleCanvas *canvas, float x, float y) {
    DoodleRenderer *renderer = doodle_canvas_renderer(canvas);
    if (renderer && renderer->canvas_ops && renderer->canvas_ops->translate && isfinite(x) && isfinite(y)) doodle_canvas_record(canvas, renderer->canvas_ops->translate(renderer->state, doodle_canvas_native(canvas), x, y));
}

void doodle_canvas_scale(DoodleCanvas *canvas, float x, float y) {
    DoodleRenderer *renderer = doodle_canvas_renderer(canvas);
    if (renderer && renderer->canvas_ops && renderer->canvas_ops->scale && isfinite(x) && isfinite(y)) doodle_canvas_record(canvas, renderer->canvas_ops->scale(renderer->state, doodle_canvas_native(canvas), x, y));
}

void doodle_canvas_rotate(DoodleCanvas *canvas, float degrees) {
    DoodleRenderer *renderer = doodle_canvas_renderer(canvas);
    if (renderer && renderer->canvas_ops && renderer->canvas_ops->rotate && isfinite(degrees)) doodle_canvas_record(canvas, renderer->canvas_ops->rotate(renderer->state, doodle_canvas_native(canvas), degrees));
}

void doodle_canvas_clip_rect(DoodleCanvas *canvas, DoodleRect rect) {
    DoodleRenderer *renderer = doodle_canvas_renderer(canvas);
    if (renderer && renderer->canvas_ops && renderer->canvas_ops->clip_rect && isfinite(rect.x) && isfinite(rect.y) && isfinite(rect.width) && isfinite(rect.height) && rect.width >= 0.0f && rect.height >= 0.0f) doodle_canvas_record(canvas, renderer->canvas_ops->clip_rect(renderer->state, doodle_canvas_native(canvas), rect));
}

void doodle_canvas_clear(DoodleCanvas *canvas, DoodleColor color) {
    DoodleRenderer *renderer = doodle_canvas_renderer(canvas);
    if (!renderer) return;
    if (renderer->canvas_ops && renderer->canvas_ops->clear) doodle_canvas_record(canvas, renderer->canvas_ops->clear(renderer->state, doodle_canvas_native(canvas), color));
    else if (renderer->provider->canvas_clear) renderer->provider->canvas_clear((DoodleCanvas *)doodle_canvas_native(canvas), color);
}

void doodle_canvas_draw_rect(DoodleCanvas *canvas, DoodleRect rect, DoodlePaint paint) {
    DoodleRenderer *renderer = doodle_canvas_renderer(canvas);
    if (!renderer) return;
    if (renderer->canvas_ops && renderer->canvas_ops->draw_rect) doodle_canvas_record(canvas, renderer->canvas_ops->draw_rect(renderer->state, doodle_canvas_native(canvas), rect, paint));
    else if (renderer->provider->canvas_draw_rect) renderer->provider->canvas_draw_rect((DoodleCanvas *)doodle_canvas_native(canvas), rect, paint);
}

void doodle_canvas_draw_round_rect(DoodleCanvas *canvas, DoodleRect rect, float radius, DoodlePaint paint) {
    DoodleRenderer *renderer = doodle_canvas_renderer(canvas);
    if (renderer && renderer->canvas_ops && renderer->canvas_ops->draw_round_rect && isfinite(radius) && radius >= 0.0f) doodle_canvas_record(canvas, renderer->canvas_ops->draw_round_rect(renderer->state, doodle_canvas_native(canvas), rect, radius, paint));
}

void doodle_canvas_draw_line(DoodleCanvas *canvas, DoodlePoint a, DoodlePoint b, DoodlePaint paint) {
    DoodleRenderer *renderer = doodle_canvas_renderer(canvas);
    if (renderer && renderer->canvas_ops && renderer->canvas_ops->draw_line) doodle_canvas_record(canvas, renderer->canvas_ops->draw_line(renderer->state, doodle_canvas_native(canvas), a, b, paint));
}

void doodle_canvas_draw_circle(DoodleCanvas *canvas, DoodlePoint center, float radius, DoodlePaint paint) {
    DoodleRenderer *renderer = doodle_canvas_renderer(canvas);
    if (renderer && renderer->canvas_ops && renderer->canvas_ops->draw_circle && isfinite(radius) && radius >= 0.0f) doodle_canvas_record(canvas, renderer->canvas_ops->draw_circle(renderer->state, doodle_canvas_native(canvas), center, radius, paint));
}

void doodle_canvas_draw_text(DoodleCanvas *canvas, const char *text, float x, float y, DoodleTextStyle style) {
    DoodleRenderer *renderer = doodle_canvas_renderer(canvas);
    DoodleTextLayout *layout = NULL;
    if (!renderer || !text) return;
    DoodleResult result = doodle_text_layout_create(renderer, text, style, &layout);
    if (result != DOODLE_OK) { doodle_canvas_record(canvas, result); return; }
    (void)doodle_canvas_draw_text_layout(canvas, layout, x, y);
    doodle_text_layout_release(layout);
}

DoodleResult doodle_canvas_draw_text_layout(DoodleCanvas *canvas, DoodleTextLayout *layout, float x, float baseline_y) {
    DoodleRenderer *renderer = doodle_canvas_renderer(canvas);
    DoodleResult result;
    DoodleFrameResource *reference;
    if (!renderer || !layout || layout->renderer != renderer || !isfinite(x) || !isfinite(baseline_y)) return DOODLE_ERROR_INVALID_ARGUMENT;
    if (!renderer->canvas_ops || !renderer->canvas_ops->draw_text_layout) {
        doodle_canvas_record(canvas, DOODLE_ERROR_UNAVAILABLE);
        return DOODLE_ERROR_UNAVAILABLE;
    }
    reference = malloc(sizeof(*reference));
    if (!reference) {
        doodle_canvas_record(canvas, DOODLE_ERROR_OUT_OF_MEMORY);
        return DOODLE_ERROR_OUT_OF_MEMORY;
    }
    doodle_text_layout_retain(layout);
    result = renderer->canvas_ops->draw_text_layout(renderer->state, doodle_canvas_native(canvas), layout->native_layout, x, baseline_y);
    doodle_canvas_record(canvas, result);
    if (result != DOODLE_OK) {
        doodle_text_layout_release(layout);
        free(reference);
        return result;
    }
    reference->resource = layout;
    reference->is_image = 0;
    reference->next = renderer->frame_resources;
    renderer->frame_resources = reference;
    return DOODLE_OK;
}

DoodleResult doodle_canvas_draw_image(DoodleCanvas *canvas, DoodleImage *image, DoodleRect destination, DoodleImageSampling sampling) {
    return doodle_canvas_dispatch_image(canvas, image, destination, (uint32_t)sampling);
}

DoodleResult doodle_canvas_fill_polygon(DoodleCanvas *canvas,
    const DoodlePoint *points, uint32_t count, DoodleColor color) {
    DoodleRenderer *renderer = doodle_canvas_renderer(canvas);
    DoodleResult result;
    if (!renderer || !points || count < 3U || count > 4096U ||
        !isfinite(color.r) || !isfinite(color.g) || !isfinite(color.b) ||
        !isfinite(color.a)) return DOODLE_ERROR_INVALID_ARGUMENT;
    for (uint32_t i = 0; i < count; ++i)
        if (!isfinite(points[i].x) || !isfinite(points[i].y))
            return DOODLE_ERROR_INVALID_ARGUMENT;
    if (!renderer->fill_polygon) {
        doodle_canvas_record(canvas, DOODLE_ERROR_UNAVAILABLE);
        return DOODLE_ERROR_UNAVAILABLE;
    }
    result = renderer->fill_polygon(renderer->state, doodle_canvas_native(canvas),
                                    points, count, color);
    doodle_canvas_record(canvas, result);
    return result;
}
