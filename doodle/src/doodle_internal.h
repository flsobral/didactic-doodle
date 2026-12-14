/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#ifndef DOODLE_INTERNAL_H
#define DOODLE_INTERNAL_H
#include <doodle/doodle_image.h>
#include <doodle/doodle_text.h>
#include <stdatomic.h>

typedef struct DoodleFrameResource DoodleFrameResource;
struct DoodleCanvas { DoodleRenderer *renderer; void *native_canvas; DoodleResult first_error; unsigned active : 1; };
struct DoodleRenderer {
    const DoodleRendererProvider *provider;
    const DoodleRendererCanvasOps *canvas_ops;
    DoodleResult (*create_weighted_text_layout)(void *state, const char *utf8,
        DoodleTextStyle style, uint32_t weight, void **out_layout,
        DoodleTextMetrics *out_metrics);
    DoodleResult (*fill_polygon)(void *state, void *canvas,
        const DoodlePoint *points, uint32_t count, DoodleColor color);
    DoodleResult (*register_font)(void *state, const char *family,
        const uint8_t *bytes, uint64_t length);
    uint64_t capabilities;
    void *state;
    DoodleCanvas canvas;
    DoodleFrameResource *frame_resources;
    atomic_uint ref_count;
    atomic_bool destroy_requested;
    unsigned active : 1;
};
struct DoodleImage {
    atomic_uint ref_count;
    DoodleRenderer *renderer;
    uint8_t *encoded;
    uint64_t encoded_length;
    void *native_image;
    DoodleImageInfo info;
};
struct DoodleTextLayout {
    atomic_uint ref_count;
    DoodleRenderer *renderer;
    char *utf8;
    char *family;
    DoodleTextStyle style;
    void *native_layout;
    DoodleTextMetrics metrics;
};
struct DoodleFrameResource { void *resource; unsigned is_image : 1; DoodleFrameResource *next; };

void doodle_renderer_retain_internal(DoodleRenderer *renderer);
void doodle_renderer_release_internal(DoodleRenderer *renderer);
#endif
