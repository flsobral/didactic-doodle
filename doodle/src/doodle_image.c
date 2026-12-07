/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include "doodle_internal.h"
#include <stdlib.h>
#include <string.h>

static uint32_t doodle_png_u32(const uint8_t *bytes) {
    return ((uint32_t)bytes[0] << 24) | ((uint32_t)bytes[1] << 16) | ((uint32_t)bytes[2] << 8) | (uint32_t)bytes[3];
}

DoodleResult doodle_image_create_png(DoodleRenderer *renderer, const uint8_t *bytes, uint64_t length, DoodleImage **out_image) {
    static const uint8_t signature[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
    DoodleImage *image;
    DoodleResult result;
    uint32_t width, height;
    if (!renderer || !bytes || !out_image || length < 24 || length > DOODLE_MAX_ENCODED_IMAGE_BYTES ||
        memcmp(bytes, signature, sizeof(signature)) != 0 || memcmp(bytes + 12, "IHDR", 4) != 0 ||
        atomic_load_explicit(&renderer->destroy_requested, memory_order_acquire)) return DOODLE_ERROR_INVALID_ARGUMENT;
    width = doodle_png_u32(bytes + 16);
    height = doodle_png_u32(bytes + 20);
    if (!width || !height || width > 32768 || height > 32768) return DOODLE_ERROR_INVALID_ARGUMENT;
    if ((uint64_t)width * (uint64_t)height * 4ULL > DOODLE_MAX_DECODED_IMAGE_BYTES) return DOODLE_ERROR_CAPACITY;
    if (!renderer->canvas_ops || !renderer->canvas_ops->create_png_image) return DOODLE_ERROR_UNAVAILABLE;
    image = calloc(1, sizeof(*image));
    if (!image) return DOODLE_ERROR_OUT_OF_MEMORY;
    image->encoded = malloc((size_t)length);
    if (!image->encoded) { free(image); return DOODLE_ERROR_OUT_OF_MEMORY; }
    memcpy(image->encoded, bytes, (size_t)length);
    image->encoded_length = length;
    image->renderer = renderer;
    image->info.struct_size = sizeof(DoodleImageInfo);
    image->info.abi_version = DOODLE_ABI_VERSION;
    atomic_init(&image->ref_count, 1U);
    doodle_renderer_retain_internal(renderer);
    result = renderer->canvas_ops->create_png_image(renderer->state, image->encoded, image->encoded_length,
        &image->native_image, &image->info.width, &image->info.height);
    if (result != DOODLE_OK || !image->native_image || image->info.width != width || image->info.height != height) {
        if (image->native_image && renderer->canvas_ops->destroy_image) renderer->canvas_ops->destroy_image(renderer->state, image->native_image);
        free(image->encoded);
        free(image);
        doodle_renderer_release_internal(renderer);
        return result == DOODLE_OK ? DOODLE_ERROR_RENDERER : result;
    }
    *out_image = image;
    return DOODLE_OK;
}

void doodle_image_retain(DoodleImage *image) {
    if (image) (void)atomic_fetch_add_explicit(&image->ref_count, 1U, memory_order_relaxed);
}

void doodle_image_release(DoodleImage *image) {
    DoodleRenderer *renderer;
    if (!image || atomic_fetch_sub_explicit(&image->ref_count, 1U, memory_order_acq_rel) != 1U) return;
    renderer = image->renderer;
    if (renderer->canvas_ops && renderer->canvas_ops->destroy_image) renderer->canvas_ops->destroy_image(renderer->state, image->native_image);
    free(image->encoded);
    free(image);
    doodle_renderer_release_internal(renderer);
}

DoodleResult doodle_image_query(DoodleImage *image, uint32_t version, DoodleImageInfo *out_info) {
    if (!image || !out_info || out_info->struct_size < sizeof(*out_info)) return DOODLE_ERROR_INVALID_ARGUMENT;
    if (version != DOODLE_ABI_VERSION) return DOODLE_ERROR_VERSION;
    *out_info = image->info;
    return DOODLE_OK;
}
