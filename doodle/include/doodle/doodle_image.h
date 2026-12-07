/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#ifndef DOODLE_IMAGE_H
#define DOODLE_IMAGE_H
#include <stdint.h>
#include "doodle_canvas.h"
#include "doodle_renderer.h"
#ifdef __cplusplus
extern "C" {
#endif
#define DOODLE_MAX_ENCODED_IMAGE_BYTES (64ULL * 1024ULL * 1024ULL)
#define DOODLE_MAX_DECODED_IMAGE_BYTES (256ULL * 1024ULL * 1024ULL)
typedef struct DoodleImageInfo { uint32_t struct_size; uint32_t abi_version; uint32_t width; uint32_t height; } DoodleImageInfo;
DoodleResult doodle_image_create_png(DoodleRenderer *renderer, const uint8_t *bytes, uint64_t length, DoodleImage **out_image);
void doodle_image_retain(DoodleImage *image);
void doodle_image_release(DoodleImage *image);
DoodleResult doodle_image_query(DoodleImage *image, uint32_t abi_version, DoodleImageInfo *out_info);
#ifdef __cplusplus
}
#endif
#endif
