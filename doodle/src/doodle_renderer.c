/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include "doodle_internal.h"
#include <stddef.h>
#include <stdlib.h>

void doodle_renderer_retain_internal(DoodleRenderer *renderer) {
    (void)atomic_fetch_add_explicit(&renderer->ref_count, 1U, memory_order_relaxed);
}

void doodle_renderer_release_internal(DoodleRenderer *renderer) {
    if (!renderer || atomic_fetch_sub_explicit(&renderer->ref_count, 1U, memory_order_acq_rel) != 1U) return;
    if (renderer->provider->destroy) renderer->provider->destroy(renderer->state);
    free(renderer);
}

DoodleResult doodle_renderer_create(const DoodleRendererProvider *provider, MagicContext *magic, const DoodleRendererConfig *config, DoodleRenderer **out_renderer) {
    DoodleRenderer *renderer;
    DoodleResult result;
    size_t provider_prefix_size = offsetof(DoodleRendererProvider, canvas_ops);
    size_t extension_pointer_end = offsetof(DoodleRendererProvider, extensions) + sizeof(provider->extensions);
    if (!provider || !magic || !config || !out_renderer || provider->struct_size < provider_prefix_size ||
        provider->abi_version != DOODLE_ABI_VERSION || config->struct_size < sizeof(*config) || config->abi_version != DOODLE_ABI_VERSION ||
        !provider->create || !provider->begin_frame || !provider->end_frame) return DOODLE_ERROR_INVALID_ARGUMENT;
    renderer = calloc(1, sizeof(*renderer));
    if (!renderer) return DOODLE_ERROR_OUT_OF_MEMORY;
    renderer->provider = provider;
    atomic_init(&renderer->ref_count, 1U);
    atomic_init(&renderer->destroy_requested, 0);
    if (provider->struct_size >= provider_prefix_size + sizeof(provider->canvas_ops)) renderer->canvas_ops = provider->canvas_ops;
    if (renderer->canvas_ops && (renderer->canvas_ops->struct_size < sizeof(*renderer->canvas_ops) || renderer->canvas_ops->abi_version != DOODLE_ABI_VERSION)) {
        free(renderer);
        return DOODLE_ERROR_VERSION;
    }
    if (renderer->canvas_ops && ((renderer->canvas_ops->create_png_image && !renderer->canvas_ops->destroy_image) ||
        (renderer->canvas_ops->draw_image && !renderer->canvas_ops->create_png_image) ||
        (renderer->canvas_ops->create_text_layout && !renderer->canvas_ops->destroy_text_layout) ||
        (renderer->canvas_ops->draw_text_layout && !renderer->canvas_ops->create_text_layout))) {
        free(renderer);
        return DOODLE_ERROR_INVALID_ARGUMENT;
    }
    if (provider->struct_size >= extension_pointer_end && provider->extensions) {
        const DoodleRendererExtensions *extensions = provider->extensions;
        const size_t header_size = offsetof(DoodleRendererExtensions, create_weighted_text_layout);
        if (extensions->struct_size < header_size || extensions->abi_version != DOODLE_ABI_VERSION) {
            free(renderer);
            return DOODLE_ERROR_VERSION;
        }
        if (extensions->struct_size >= offsetof(DoodleRendererExtensions, create_weighted_text_layout) + sizeof(extensions->create_weighted_text_layout))
            renderer->create_weighted_text_layout = extensions->create_weighted_text_layout;
        if (extensions->struct_size >= offsetof(DoodleRendererExtensions, fill_polygon) + sizeof(extensions->fill_polygon))
            renderer->fill_polygon = extensions->fill_polygon;
        if (extensions->struct_size >= offsetof(DoodleRendererExtensions, register_font) + sizeof(extensions->register_font))
            renderer->register_font = extensions->register_font;
    }
    if (renderer->create_weighted_text_layout)
        renderer->capabilities |= DOODLE_RENDERER_CAP_WEIGHTED_TEXT;
    if (renderer->fill_polygon)
        renderer->capabilities |= DOODLE_RENDERER_CAP_FILL_POLYGON;
    if (renderer->register_font)
        renderer->capabilities |= DOODLE_RENDERER_CAP_FONT_DATA;
    result = provider->create(magic, config, &renderer->state);
    if (result != DOODLE_OK) {
        if (renderer->state && provider->destroy) provider->destroy(renderer->state);
        free(renderer);
        return result;
    }
    *out_renderer = renderer;
    return DOODLE_OK;
}

DoodleResult doodle_renderer_register_font(DoodleRenderer *renderer, const char *family,
                                           const uint8_t *bytes, uint64_t length) {
    if (!renderer || !family || !*family || !bytes || !length || length > SIZE_MAX ||
        renderer->active || atomic_load_explicit(&renderer->destroy_requested, memory_order_acquire))
        return DOODLE_ERROR_INVALID_ARGUMENT;
    if (!renderer->register_font) return DOODLE_ERROR_UNAVAILABLE;
    return renderer->register_font(renderer->state, family, bytes, length);
}

void doodle_renderer_destroy(DoodleRenderer *renderer) {
    if (!renderer || atomic_exchange_explicit(&renderer->destroy_requested, 1, memory_order_acq_rel)) return;
    if (renderer->active) (void)doodle_renderer_end_frame(renderer, &renderer->canvas);
    doodle_renderer_release_internal(renderer);
}

DoodleResult doodle_renderer_begin_frame(DoodleRenderer *renderer, MagicFrame *frame, DoodleCanvas **out_canvas) {
    DoodleCanvas *native_canvas = NULL;
    DoodleResult result;
    if (!renderer || !frame || !out_canvas || renderer->active || atomic_load_explicit(&renderer->destroy_requested, memory_order_acquire)) return DOODLE_ERROR_INVALID_ARGUMENT;
    *out_canvas = NULL;
    result = renderer->provider->begin_frame(renderer->state, frame, &native_canvas);
    if (result != DOODLE_OK) return result;
    if (!native_canvas) return DOODLE_ERROR_RENDERER;
    renderer->canvas.renderer = renderer;
    renderer->canvas.native_canvas = native_canvas;
    renderer->canvas.first_error = DOODLE_OK;
    renderer->canvas.active = 1;
    renderer->active = 1;
    renderer->frame_resources = NULL;
    doodle_renderer_retain_internal(renderer);
    *out_canvas = &renderer->canvas;
    return DOODLE_OK;
}

static void doodle_renderer_release_frame_resources(DoodleRenderer *renderer) {
    DoodleFrameResource *resource = renderer->frame_resources;
    renderer->frame_resources = NULL;
    while (resource) {
        DoodleFrameResource *next = resource->next;
        if (resource->is_image) doodle_image_release((DoodleImage *)resource->resource);
        else doodle_text_layout_release((DoodleTextLayout *)resource->resource);
        free(resource);
        resource = next;
    }
}

DoodleResult doodle_renderer_end_frame(DoodleRenderer *renderer, DoodleCanvas *canvas) {
    DoodleResult result;
    if (!renderer || !canvas || !renderer->active || canvas != &renderer->canvas || !canvas->active) return DOODLE_ERROR_INVALID_ARGUMENT;
    result = renderer->provider->end_frame(renderer->state, (DoodleCanvas *)canvas->native_canvas);
    if (canvas->first_error != DOODLE_OK) result = canvas->first_error;
    canvas->active = 0;
    canvas->native_canvas = NULL;
    renderer->active = 0;
    doodle_renderer_release_frame_resources(renderer);
    doodle_renderer_release_internal(renderer);
    return result;
}

const char *doodle_renderer_name(const DoodleRenderer *renderer) { return renderer && renderer->provider && renderer->provider->name ? renderer->provider->name : "unknown"; }
const char *doodle_renderer_version(const DoodleRenderer *renderer) { return renderer && renderer->provider && renderer->provider->version ? renderer->provider->version : "unknown"; }
uint64_t doodle_renderer_capabilities(const DoodleRenderer *renderer) { return renderer ? renderer->capabilities : 0; }
