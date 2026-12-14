/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#ifndef DOODLE_RENDERER_H
#define DOODLE_RENDERER_H
#include "doodle_renderer_provider.h"
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define DOODLE_RENDERER_CAP_WEIGHTED_TEXT (UINT64_C(1) << 0)
#define DOODLE_RENDERER_CAP_FILL_POLYGON (UINT64_C(1) << 1)
#define DOODLE_RENDERER_CAP_FONT_DATA (UINT64_C(1) << 2)
/* Register one physical face per exact family for subsequent weighted layouts.
 * Call on the renderer thread outside frames. Bytes are copied on success.
 * A duplicate family or mismatched intrinsic name is invalid. Renderer-owned
 * faces take precedence over system lookup and live until renderer teardown. */
DoodleResult doodle_renderer_register_font(DoodleRenderer *renderer, const char *family,
                                           const uint8_t *bytes, uint64_t length);
DoodleResult doodle_renderer_create(const DoodleRendererProvider *provider, MagicContext *magic, const DoodleRendererConfig *config, DoodleRenderer **out_renderer);
void doodle_renderer_destroy(DoodleRenderer *renderer);
/* A successful begin lends the caller a canvas for this frame. End releases
 * the borrow and frame resources even if the provider reports an error
 * after accepting the canvas. Finish the Magic frame separately. */
DoodleResult doodle_renderer_begin_frame(DoodleRenderer *renderer, MagicFrame *frame, DoodleCanvas **out_canvas);
DoodleResult doodle_renderer_end_frame(DoodleRenderer *renderer, DoodleCanvas *canvas);
const char *doodle_renderer_name(const DoodleRenderer *renderer);
const char *doodle_renderer_version(const DoodleRenderer *renderer);
uint64_t doodle_renderer_capabilities(const DoodleRenderer *renderer);
#ifdef __cplusplus
}
#endif
#endif
