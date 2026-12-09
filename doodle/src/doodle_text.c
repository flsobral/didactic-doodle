/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include "doodle_internal.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define DOODLE_MAX_TEXT_BYTES (1024U * 1024U)

static int doodle_utf8_valid(const unsigned char *text, size_t length) {
    size_t i = 0;
    while (i < length) {
        unsigned char a = text[i++];
        uint32_t codepoint;
        size_t continuation;
        if (a < 0x80) continue;
        if (a >= 0xc2 && a <= 0xdf) { codepoint = a & 0x1fU; continuation = 1; }
        else if (a >= 0xe0 && a <= 0xef) { codepoint = a & 0x0fU; continuation = 2; }
        else if (a >= 0xf0 && a <= 0xf4) { codepoint = a & 0x07U; continuation = 3; }
        else return 0;
        if (length - i < continuation) return 0;
        for (size_t j = 0; j < continuation; ++j) {
            unsigned char b = text[i++];
            if ((b & 0xc0U) != 0x80U) return 0;
            codepoint = (codepoint << 6) | (b & 0x3fU);
        }
        if ((continuation == 1 && codepoint < 0x80U) || (continuation == 2 && codepoint < 0x800U) ||
            (continuation == 3 && codepoint < 0x10000U) || codepoint > 0x10ffffU ||
            (codepoint >= 0xd800U && codepoint <= 0xdfffU)) return 0;
    }
    return 1;
}

static char *doodle_copy_string(const char *text, size_t length) {
    char *copy = malloc(length + 1U);
    if (!copy) return NULL;
    memcpy(copy, text, length);
    copy[length] = '\0';
    return copy;
}

static size_t doodle_bounded_length(const char *text, size_t limit) {
    size_t length = 0;
    while (length < limit && text[length] != '\0') ++length;
    return length;
}

static DoodleResult doodle_text_layout_create_internal(DoodleRenderer *renderer,
    const char *utf8, DoodleTextStyle style, uint32_t weight, int weighted,
    DoodleTextLayout **out_layout) {
    DoodleTextLayout *layout;
    DoodleResult result;
    DoodleResult (*create_layout)(void *, const char *, DoodleTextStyle, void **, DoodleTextMetrics *) = NULL;
    size_t text_length, family_length;
    if (!renderer || !utf8 || !out_layout || !isfinite(style.size) || style.size <= 0.0f ||
        atomic_load_explicit(&renderer->destroy_requested, memory_order_acquire) ||
        (weighted && weight != 400U && weight != 700U)) return DOODLE_ERROR_INVALID_ARGUMENT;
    text_length = doodle_bounded_length(utf8, DOODLE_MAX_TEXT_BYTES + 1U);
    if (text_length > DOODLE_MAX_TEXT_BYTES || !doodle_utf8_valid((const unsigned char *)utf8, text_length)) return DOODLE_ERROR_INVALID_ARGUMENT;
    family_length = style.family ? doodle_bounded_length(style.family, 256U) : 0U;
    if (family_length == 256U || (weighted && family_length == 0U)) return DOODLE_ERROR_INVALID_ARGUMENT;
    if (weighted && renderer->create_weighted_text_layout) {
        /* The extension callback also receives the requested face weight. */
    } else if (renderer->canvas_ops && renderer->canvas_ops->create_text_layout &&
               (!weighted || weight == 400U)) {
        create_layout = renderer->canvas_ops->create_text_layout;
    } else {
        return DOODLE_ERROR_UNAVAILABLE;
    }
    layout = calloc(1, sizeof(*layout));
    if (!layout) return DOODLE_ERROR_OUT_OF_MEMORY;
    layout->utf8 = doodle_copy_string(utf8, text_length);
    layout->family = doodle_copy_string(style.family ? style.family : "", family_length);
    if (!layout->utf8 || !layout->family) { free(layout->utf8); free(layout->family); free(layout); return DOODLE_ERROR_OUT_OF_MEMORY; }
    layout->style = style;
    layout->style.family = layout->family;
    layout->renderer = renderer;
    layout->metrics.struct_size = sizeof(DoodleTextMetrics);
    layout->metrics.abi_version = DOODLE_ABI_VERSION;
    atomic_init(&layout->ref_count, 1U);
    doodle_renderer_retain_internal(renderer);
    if (weighted && renderer->create_weighted_text_layout)
        result = renderer->create_weighted_text_layout(renderer->state, layout->utf8,
            layout->style, weight, &layout->native_layout, &layout->metrics);
    else
        result = create_layout(renderer->state, layout->utf8, layout->style,
            &layout->native_layout, &layout->metrics);
    if (result != DOODLE_OK || !layout->native_layout || layout->metrics.struct_size < sizeof(DoodleTextMetrics) || layout->metrics.abi_version != DOODLE_ABI_VERSION ||
        !isfinite(layout->metrics.advance) || !isfinite(layout->metrics.ascent) || !isfinite(layout->metrics.descent) || !isfinite(layout->metrics.leading) ||
        !isfinite(layout->metrics.bounds.x) || !isfinite(layout->metrics.bounds.y) || !isfinite(layout->metrics.bounds.width) || !isfinite(layout->metrics.bounds.height)) {
        if (layout->native_layout && renderer->canvas_ops->destroy_text_layout) renderer->canvas_ops->destroy_text_layout(renderer->state, layout->native_layout);
        free(layout->utf8);
        free(layout->family);
        free(layout);
        doodle_renderer_release_internal(renderer);
        return result == DOODLE_OK ? DOODLE_ERROR_RENDERER : result;
    }
    *out_layout = layout;
    return DOODLE_OK;
}

DoodleResult doodle_text_layout_create(DoodleRenderer *renderer, const char *utf8,
                                       DoodleTextStyle style,
                                       DoodleTextLayout **out_layout) {
    return doodle_text_layout_create_internal(renderer, utf8, style, 400U, 0,
                                               out_layout);
}

DoodleResult doodle_text_layout_create_weighted(DoodleRenderer *renderer,
    const char *utf8, DoodleTextStyle style, uint32_t weight,
    DoodleTextLayout **out_layout) {
    return doodle_text_layout_create_internal(renderer, utf8, style, weight, 1,
                                               out_layout);
}

void doodle_text_layout_retain(DoodleTextLayout *layout) {
    if (layout) (void)atomic_fetch_add_explicit(&layout->ref_count, 1U, memory_order_relaxed);
}

void doodle_text_layout_release(DoodleTextLayout *layout) {
    DoodleRenderer *renderer;
    if (!layout || atomic_fetch_sub_explicit(&layout->ref_count, 1U, memory_order_acq_rel) != 1U) return;
    renderer = layout->renderer;
    if (renderer->canvas_ops && renderer->canvas_ops->destroy_text_layout) renderer->canvas_ops->destroy_text_layout(renderer->state, layout->native_layout);
    free(layout->utf8);
    free(layout->family);
    free(layout);
    doodle_renderer_release_internal(renderer);
}

DoodleResult doodle_text_layout_query_metrics(DoodleTextLayout *layout, uint32_t version, DoodleTextMetrics *out_metrics) {
    if (!layout || !out_metrics || out_metrics->struct_size < sizeof(*out_metrics)) return DOODLE_ERROR_INVALID_ARGUMENT;
    if (version != DOODLE_ABI_VERSION) return DOODLE_ERROR_VERSION;
    *out_metrics = layout->metrics;
    return DOODLE_OK;
}
