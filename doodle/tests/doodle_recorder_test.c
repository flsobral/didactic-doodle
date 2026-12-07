/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include <doodle/doodle_image.h>
#include <doodle/doodle_recorder.h>
#include <doodle/doodle_text.h>
#include <string.h>

int main(void) {
    DoodleRenderer *renderer = NULL;
    DoodleCanvas *canvas = NULL;
    DoodleImage *image = NULL;
    DoodleTextLayout *layout = NULL;
    DoodleTextMetrics metrics = { sizeof(metrics), DOODLE_ABI_VERSION, 0, 0, 0, 0, {0} };
    DoodleImageInfo image_info = { sizeof(image_info), DOODLE_ABI_VERSION, 0, 0 };
    DoodleRecordedCommand commands[8];
    DoodleRendererConfig config = { sizeof(config), DOODLE_ABI_VERSION, 0 };
    uint8_t png[24] = { 137, 80, 78, 71, 13, 10, 26, 10, 0, 0, 0, 13, 'I', 'H', 'D', 'R', 0, 0, 0, 8, 0, 0, 0, 6 };
    char text[] = "Luna";
    uint32_t command_count = 77;

    if (doodle_renderer_create(doodle_recorder_provider(), (MagicContext *)1, &config, &renderer) != DOODLE_OK) return 1;
    if (doodle_renderer_begin_frame(renderer, (MagicFrame *)1, &canvas) != DOODLE_OK) return 2;
    doodle_canvas_clear(canvas, (DoodleColor){ 0.1f, 0.2f, 0.3f, 1.0f });
    doodle_canvas_clip_rect(canvas, (DoodleRect){ 1, 2, 30, 40 });
    doodle_canvas_draw_round_rect(canvas, (DoodleRect){ 3, 4, 20, 10 }, 2, (DoodlePaint){ {1, 0, 0, 1}, 1, DOODLE_PAINT_FILL });
    if (doodle_image_create_png(renderer, png, sizeof(png), &image) != DOODLE_OK) return 3;
    png[19] = 1;
    if (doodle_image_query(image, DOODLE_ABI_VERSION, &image_info) != DOODLE_OK || image_info.width != 8 || image_info.height != 6) return 4;
    if (doodle_image_query(image, DOODLE_ABI_VERSION + 1, &image_info) != DOODLE_ERROR_VERSION) return 5;
    if (doodle_canvas_draw_image(canvas, image, (DoodleRect){ 40, 64, 64, 48 }, DOODLE_IMAGE_SAMPLING_NEAREST) != DOODLE_OK) return 6;
    if (doodle_text_layout_create(renderer, text, (DoodleTextStyle){ {1, 1, 1, 1}, 18, "Roboto" }, &layout) != DOODLE_OK) return 7;
    memcpy(text, "xxxx", 4);
    if (doodle_text_layout_query_metrics(layout, DOODLE_ABI_VERSION, &metrics) != DOODLE_OK || metrics.advance < 43.19f || metrics.advance > 43.21f) return 8;
    if (doodle_canvas_draw_text_layout(canvas, layout, 120, 80) != DOODLE_OK) return 9;
    doodle_image_release(image);
    doodle_text_layout_release(layout);
    if (doodle_renderer_end_frame(renderer, canvas) != DOODLE_OK) return 10;
    if (doodle_recorder_copy_commands(renderer, 1, commands, &command_count) != DOODLE_ERROR_CAPACITY || command_count != 77) return 11;
    if (doodle_recorder_copy_commands(renderer, 8, commands, &command_count) != DOODLE_OK || command_count != 5) return 12;
    if (commands[0].type != DOODLE_RECORDED_CLEAR || commands[1].type != DOODLE_RECORDED_CLIP_RECT ||
        commands[2].type != DOODLE_RECORDED_DRAW_ROUND_RECT || commands[3].type != DOODLE_RECORDED_DRAW_IMAGE ||
        commands[3].image_width != 8 || commands[3].image_height != 6 || commands[3].sampling != DOODLE_IMAGE_SAMPLING_NEAREST ||
        commands[4].type != DOODLE_RECORDED_DRAW_TEXT || strcmp(commands[4].text, "Luna") != 0) return 13;
    png[18] = 0x40; png[19] = 0; png[22] = 0x40; png[23] = 0;
    image = NULL;
    if (doodle_image_create_png(renderer, png, sizeof(png), &image) != DOODLE_ERROR_CAPACITY || image != NULL) return 14;
    doodle_renderer_destroy(renderer);
    return 0;
}
