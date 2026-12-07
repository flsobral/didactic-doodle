/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include <doodle/doodle_renderer.h>
#include <doodle/doodle_image.h>
#include <doodle/doodle_recorder.h>
#include <doodle/doodle_text.h>
#include <stddef.h>
typedef struct State { unsigned begins, ends, saves, restores, clears, rectangles; } State;
static State state;
static DoodleResult create(MagicContext *magic, const DoodleRendererConfig *config, void **out) { (void)magic; (void)config; *out = &state; return DOODLE_OK; }
static DoodleResult begin(void *value, MagicFrame *frame, DoodleCanvas **canvas) { (void)frame; ++((State *)value)->begins; *canvas = (DoodleCanvas *)value; return DOODLE_OK; }
static DoodleResult end(void *value, DoodleCanvas *canvas) { (void)canvas; ++((State *)value)->ends; return DOODLE_OK; }
static void canvas_save(DoodleCanvas *canvas) { ++((State *)canvas)->saves; }
static void canvas_restore(DoodleCanvas *canvas) { ++((State *)canvas)->restores; }
static void canvas_clear(DoodleCanvas *canvas, DoodleColor color) { (void)color; ++((State *)canvas)->clears; }
static void canvas_rect(DoodleCanvas *canvas, DoodleRect rect, DoodlePaint paint) { (void)rect; (void)paint; ++((State *)canvas)->rectangles; }
int main(void) {
 MagicContext *magic = (MagicContext *)1; MagicFrame *frame = (MagicFrame *)1; DoodleRenderer *renderer = 0; DoodleCanvas *canvas = 0;
 DoodleRendererConfig dc = {sizeof(dc), DOODLE_ABI_VERSION, 0};
 DoodleRendererProvider provider = {sizeof(provider), DOODLE_ABI_VERSION, "fake", create, 0, begin, end, canvas_save, canvas_restore, canvas_clear, canvas_rect, "test", 0};
 provider.struct_size = (uint32_t)offsetof(DoodleRendererProvider, canvas_ops);
 if (doodle_renderer_create(&provider, magic, &dc, &renderer) || !doodle_renderer_name(renderer) || !doodle_renderer_version(renderer) || doodle_renderer_begin_frame(renderer, frame, &canvas)) return 1;
 doodle_canvas_save(canvas); doodle_canvas_restore(canvas); doodle_canvas_clear(canvas, (DoodleColor){0,0,0,1}); doodle_canvas_draw_rect(canvas, (DoodleRect){0,0,1,1}, (DoodlePaint){{1,1,1,1},1,DOODLE_PAINT_FILL});
 if (state.begins != 1 || state.saves != 1 || state.restores != 1 || state.clears != 1 || state.rectangles != 1 || doodle_renderer_end_frame(renderer, canvas) || state.ends != 1) return 2;
 doodle_renderer_destroy(renderer);
 {
  DoodleRendererProvider extended = *doodle_recorder_provider();
  DoodleRendererCanvasOps ops = *extended.canvas_ops;
  DoodleRendererConfig config = {sizeof(config), DOODLE_ABI_VERSION, 0};
  renderer = NULL;
  ops.abi_version = DOODLE_ABI_VERSION + 1;
  extended.canvas_ops = &ops;
  if (doodle_renderer_create(&extended, magic, &config, &renderer) != DOODLE_ERROR_VERSION || renderer != NULL) return 3;
  ops = *doodle_recorder_provider()->canvas_ops;
  ops.create_png_image = NULL;
  ops.draw_image = NULL;
  ops.create_text_layout = NULL;
  ops.draw_text_layout = NULL;
  extended.canvas_ops = &ops;
  if (doodle_renderer_create(&extended, magic, &config, &renderer) != DOODLE_OK) return 4;
  uint8_t png[24] = {137, 80, 78, 71, 13, 10, 26, 10, 0, 0, 0, 13, 'I', 'H', 'D', 'R', 0, 0, 0, 1, 0, 0, 0, 1};
  DoodleImage *image = NULL;
  DoodleTextLayout *layout = NULL;
  if (doodle_image_create_png(renderer, png, sizeof(png), &image) != DOODLE_ERROR_UNAVAILABLE ||
      doodle_text_layout_create(renderer, "text", (DoodleTextStyle){{1, 1, 1, 1}, 12, NULL}, &layout) != DOODLE_ERROR_UNAVAILABLE) return 5;
  doodle_renderer_destroy(renderer);
 }
 return 0;
}
