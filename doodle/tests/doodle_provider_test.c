/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include <doodle/doodle_renderer.h>
#include <doodle/doodle_image.h>
#include <doodle/doodle_recorder.h>
#include <doodle/doodle_text.h>
#include <stddef.h>
static DoodleResult fail_save(void *state, void *canvas) { (void)state; (void)canvas; return DOODLE_ERROR_RENDERER; }
static DoodleResult fail_restore(void *state, void *canvas) { (void)state; (void)canvas; return DOODLE_ERROR_UNAVAILABLE; }
static DoodleResult fail_line(void *state, void *canvas, DoodlePoint a, DoodlePoint b, DoodlePaint paint) { (void)state; (void)canvas; (void)a; (void)b; (void)paint; return DOODLE_ERROR_OUT_OF_MEMORY; }
static DoodleResult fail_text(void *state, void *canvas, void *layout, float x, float y) { (void)state; (void)canvas; (void)layout; (void)x; (void)y; return DOODLE_ERROR_CAPACITY; }
static unsigned polygon_calls;
static unsigned begin_attempts;
static unsigned destroyed_images;
static unsigned end_attempts;
static DoodleResult fail_once_begin(void *state, MagicFrame *frame, DoodleCanvas **canvas) {
 if (begin_attempts++ == 0) return DOODLE_ERROR_RENDERER;
 return doodle_recorder_provider()->begin_frame(state, frame, canvas);
}
static DoodleResult fail_end_after_recorder(void *state, DoodleCanvas *canvas) {
 ++end_attempts;
 DoodleResult result = doodle_recorder_provider()->end_frame(state, canvas);
 return result == DOODLE_OK ? DOODLE_ERROR_RENDERER : result;
}
static void count_destroy_image(void *state, void *image) {
 ++destroyed_images;
 doodle_recorder_provider()->canvas_ops->destroy_image(state, image);
}
static DoodleResult register_face(void *state, const char *family, const uint8_t *bytes, uint64_t length) {
    (void)state;
    return family[0] == 'A' && length == 1 && *bytes == 9 ? DOODLE_OK : DOODLE_ERROR_RENDERER;
}

static DoodleResult weighted_text(void *state, const char *text, DoodleTextStyle style, uint32_t weight, void **layout, DoodleTextMetrics *metrics) {
 if (weight != 400U && weight != 700U) return DOODLE_ERROR_INVALID_ARGUMENT;
 return doodle_recorder_provider()->canvas_ops->create_text_layout(state, text, style, layout, metrics);
}
static DoodleResult fill_polygon(void *state, void *canvas, const DoodlePoint *points, uint32_t count, DoodleColor color) {
 (void)state; (void)canvas; (void)points; (void)color; ++polygon_calls;
 return count >= 3U ? DOODLE_OK : DOODLE_ERROR_INVALID_ARGUMENT;
}

static int canvas_latch_case(unsigned operation, DoodleResult expected) {
 MagicContext *magic = (MagicContext *)1; MagicFrame *frame = (MagicFrame *)1;
 DoodleRenderer *renderer = NULL; DoodleCanvas *canvas = NULL; DoodleTextLayout *layout = NULL;
 DoodleRendererConfig config = {sizeof(config), DOODLE_ABI_VERSION, 0};
 DoodleRendererProvider provider = *doodle_recorder_provider();
 DoodleRendererCanvasOps ops = *provider.canvas_ops;
 DoodleTextStyle style = {{1, 1, 1, 1}, 12, NULL};
 if (operation == 0) ops.save = fail_save;
 if (operation == 1) ops.restore = fail_restore;
 if (operation == 2) ops.draw_line = fail_line;
 if (operation == 3) ops.draw_text_layout = fail_text;
 provider.canvas_ops = &ops;
 if (doodle_renderer_create(&provider, magic, &config, &renderer) != DOODLE_OK) return 0;
 if (operation == 3 && doodle_text_layout_create(renderer, "failure", style, &layout) != DOODLE_OK) { doodle_renderer_destroy(renderer); return 0; }
 if (doodle_renderer_begin_frame(renderer, frame, &canvas) != DOODLE_OK) { doodle_text_layout_release(layout); doodle_renderer_destroy(renderer); return 0; }
 if (operation == 0) doodle_canvas_save(canvas);
 if (operation == 1) doodle_canvas_restore(canvas);
 if (operation == 2) doodle_canvas_draw_line(canvas, (DoodlePoint){0, 0}, (DoodlePoint){1, 1}, (DoodlePaint){{1,1,1,1},1,DOODLE_PAINT_STROKE});
 if (operation == 3 && doodle_canvas_draw_text_layout(canvas, layout, 0, 12) != expected) { doodle_text_layout_release(layout); doodle_renderer_destroy(renderer); return 0; }
 if (doodle_renderer_end_frame(renderer, canvas) != expected) { doodle_text_layout_release(layout); doodle_renderer_destroy(renderer); return 0; }
 if (doodle_renderer_begin_frame(renderer, frame, &canvas) != DOODLE_OK || doodle_renderer_end_frame(renderer, canvas) != DOODLE_OK) { doodle_text_layout_release(layout); doodle_renderer_destroy(renderer); return 0; }
 doodle_text_layout_release(layout);
 doodle_renderer_destroy(renderer);
 return 1;
}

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
 if (!canvas_latch_case(0, DOODLE_ERROR_RENDERER) ||
     !canvas_latch_case(1, DOODLE_ERROR_UNAVAILABLE) ||
     !canvas_latch_case(2, DOODLE_ERROR_OUT_OF_MEMORY) ||
     !canvas_latch_case(3, DOODLE_ERROR_CAPACITY)) return 6;
 {
  static const uint8_t png[24] = {
   137,80,78,71,13,10,26,10, 0,0,0,13,'I','H','D','R',
   0,0,0,1, 0,0,0,1
  };
  DoodleRendererProvider provider = *doodle_recorder_provider();
  DoodleRendererCanvasOps ops = *provider.canvas_ops;
  DoodleRendererConfig config = {sizeof(config), DOODLE_ABI_VERSION, 0};
  DoodleRenderer *renderer = NULL; DoodleCanvas *canvas = NULL;
  DoodleImage *image = NULL;
  destroyed_images = 0; end_attempts = 0;
  ops.draw_line = fail_line;
  ops.destroy_image = count_destroy_image;
  provider.canvas_ops = &ops;
  provider.end_frame = fail_end_after_recorder;
  if (doodle_renderer_create(&provider, (MagicContext *)1, &config, &renderer) != DOODLE_OK ||
      doodle_image_create_png(renderer, png, sizeof(png), &image) != DOODLE_OK ||
      doodle_renderer_begin_frame(renderer, (MagicFrame *)1, &canvas) != DOODLE_OK ||
      doodle_canvas_draw_image(canvas, image, (DoodleRect){0,0,1,1}, DOODLE_IMAGE_SAMPLING_NEAREST) != DOODLE_OK) return 14;
  doodle_image_release(image);
  if (destroyed_images != 0) return 15;
  doodle_canvas_draw_line(canvas, (DoodlePoint){0,0}, (DoodlePoint){1,1},
                          (DoodlePaint){{1,1,1,1},1,DOODLE_PAINT_STROKE});
  if (doodle_renderer_end_frame(renderer, canvas) != DOODLE_ERROR_OUT_OF_MEMORY ||
      destroyed_images != 1 || end_attempts != 1) return 16;
  if (doodle_renderer_begin_frame(renderer, (MagicFrame *)1, &canvas) != DOODLE_OK ||
      doodle_renderer_end_frame(renderer, canvas) != DOODLE_ERROR_RENDERER ||
      destroyed_images != 1 || end_attempts != 2) return 17;
  doodle_renderer_destroy(renderer);
 }
 {
  DoodleRendererProvider old = *doodle_recorder_provider();
  DoodleRendererConfig config = {sizeof(config), DOODLE_ABI_VERSION, 0};
  DoodleRenderer *legacy = NULL; DoodleTextLayout *layout = NULL;
  DoodleTextStyle style = {{1,1,1,1}, 16, "Roboto"};
  old.struct_size = (uint32_t)offsetof(DoodleRendererProvider, extensions);
  if (doodle_renderer_create(&old, (MagicContext *)1, &config, &legacy) != DOODLE_OK ||
      doodle_renderer_capabilities(legacy) != 0 ||
      doodle_text_layout_create_weighted(legacy, "regular", style, 400, &layout) != DOODLE_OK) return 7;
  doodle_text_layout_release(layout); layout = NULL;
  if (doodle_text_layout_create_weighted(legacy, "bold", style, 700, &layout) != DOODLE_ERROR_UNAVAILABLE ||
      doodle_text_layout_create_weighted(legacy, "bad", style, 500, &layout) != DOODLE_ERROR_INVALID_ARGUMENT) return 8;
  doodle_renderer_destroy(legacy);
 }
 {
  DoodleRendererProvider provider = *doodle_recorder_provider();
  DoodleRendererConfig config = {sizeof(config), DOODLE_ABI_VERSION, 0};
  DoodleRenderer *renderer = NULL; DoodleCanvas *canvas = (DoodleCanvas *)1;
  begin_attempts = 0;
  provider.begin_frame = fail_once_begin;
  if (doodle_renderer_create(&provider, (MagicContext *)1, &config, &renderer) != DOODLE_OK) return 11;
  if (doodle_renderer_begin_frame(renderer, (MagicFrame *)1, &canvas) != DOODLE_ERROR_RENDERER ||
      canvas != NULL || begin_attempts != 1) return 12;
  if (doodle_renderer_begin_frame(renderer, (MagicFrame *)1, &canvas) != DOODLE_OK || !canvas ||
      doodle_renderer_end_frame(renderer, canvas) != DOODLE_OK) return 13;
  doodle_renderer_destroy(renderer);
 }
 {
  DoodleRendererProvider provider = *doodle_recorder_provider();
  DoodleRendererExtensions extensions = {sizeof(extensions), DOODLE_ABI_VERSION,
                                            weighted_text, fill_polygon};
  DoodleRendererConfig config = {sizeof(config), DOODLE_ABI_VERSION, 0};
  DoodleRenderer *renderer = NULL; DoodleTextLayout *layout = NULL;
  DoodleCanvas *canvas = NULL; MagicFrame *frame = (MagicFrame *)1;
  DoodleTextStyle style = {{1,1,1,1}, 16, "Roboto"};
  DoodlePoint triangle[3] = {{0,0},{4,0},{2,3}};
  provider.extensions = &extensions;
  polygon_calls = 0;
  if (doodle_renderer_create(&provider, (MagicContext *)1, &config, &renderer) != DOODLE_OK ||
      doodle_renderer_capabilities(renderer) != (DOODLE_RENDERER_CAP_WEIGHTED_TEXT | DOODLE_RENDERER_CAP_FILL_POLYGON) ||
      doodle_text_layout_create_weighted(renderer, "bold", style, 700, &layout) != DOODLE_OK ||
      doodle_renderer_begin_frame(renderer, frame, &canvas) != DOODLE_OK ||
      doodle_canvas_fill_polygon(canvas, triangle, 3, (DoodleColor){1,0,0,1}) != DOODLE_OK ||
      doodle_canvas_fill_polygon(canvas, triangle, 2, (DoodleColor){1,0,0,1}) != DOODLE_ERROR_INVALID_ARGUMENT ||
      polygon_calls != 1 || doodle_renderer_end_frame(renderer, canvas) != DOODLE_OK) return 9;
  doodle_text_layout_release(layout); doodle_renderer_destroy(renderer);
  if (doodle_renderer_capabilities(NULL) != 0) return 10;
 }
 {
  DoodleRendererProvider provider = *doodle_recorder_provider();
  DoodleRendererConfig config = {sizeof(config), DOODLE_ABI_VERSION, 0};
  DoodleRendererExtensions ext = {offsetof(DoodleRendererExtensions, register_font),
                                  DOODLE_ABI_VERSION, NULL, NULL, register_face};
  DoodleRenderer *r = NULL;
  const uint8_t data = 9;
  provider.extensions = &ext;
  if (doodle_renderer_create(&provider, (MagicContext *)1, &config, &r) != DOODLE_OK ||
      doodle_renderer_register_font(r, "A", &data, 1) != DOODLE_ERROR_UNAVAILABLE) return 20;
  doodle_renderer_destroy(r);
  ext.struct_size = sizeof(ext);
  ext.abi_version++;
  if (doodle_renderer_create(&provider, (MagicContext *)1, &config, &r) != DOODLE_ERROR_VERSION) return 21;
  ext.abi_version--;
  if (doodle_renderer_create(&provider, (MagicContext *)1, &config, &r) != DOODLE_OK ||
      doodle_renderer_capabilities(r) != DOODLE_RENDERER_CAP_FONT_DATA ||
      doodle_renderer_register_font(r, "", &data, 1) != DOODLE_ERROR_INVALID_ARGUMENT ||
      doodle_renderer_register_font(r, "A", &data, 1) != DOODLE_OK) return 22;
  doodle_renderer_destroy(r);
 }
 {
  static const char *invalid_utf8[] = {
   "\x80",                 /* isolated continuation */
   "\xc0\xaf",             /* overlong two-byte sequence */
   "\xe2\x28\xa1",         /* invalid continuation */
   "\xe2\x82",             /* truncated three-byte sequence */
   "\xed\xa0\x80",         /* UTF-16 surrogate */
   "\xf4\x90\x80\x80",     /* above U+10FFFF */
   "\xf5\x80\x80\x80"     /* invalid leading byte */
  };
  DoodleRendererProvider provider = *doodle_recorder_provider();
  DoodleRendererConfig config = {sizeof(config), DOODLE_ABI_VERSION, 0};
  DoodleTextStyle style = {{1,1,1,1}, 12, "Roboto"};
  DoodleRenderer *renderer = NULL;
  if (doodle_renderer_create(&provider, (MagicContext *)1, &config,
                             &renderer) != DOODLE_OK) return 18;
  for (size_t i = 0; i < sizeof(invalid_utf8) / sizeof(invalid_utf8[0]); ++i) {
   DoodleTextLayout *layout = NULL;
   if (doodle_text_layout_create(renderer, invalid_utf8[i], style, &layout) !=
       DOODLE_ERROR_INVALID_ARGUMENT || layout != NULL) {
    doodle_text_layout_release(layout);
    doodle_renderer_destroy(renderer);
    return 19;
   }
  }
  doodle_renderer_destroy(renderer);
 }
 return 0;
}
