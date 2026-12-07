/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include "doodle_internal.h"
#include <doodle/doodle_recorder.h>
#include <stdlib.h>
#include <string.h>

#define DOODLE_RECORDER_CAPACITY 1024U

typedef struct DoodleRecorderState DoodleRecorderState;
typedef struct DoodleRecorderCanvas { DoodleRecorderState *state; } DoodleRecorderCanvas;
typedef struct DoodleRecorderImage { uint32_t width, height; } DoodleRecorderImage;
typedef struct DoodleRecorderText { char *text; float size; DoodleTextMetrics metrics; } DoodleRecorderText;
struct DoodleRecorderState { DoodleRecordedCommand commands[DOODLE_RECORDER_CAPACITY]; uint32_t command_count; unsigned active : 1; DoodleRecorderCanvas canvas; };

static DoodleResult doodle_recorder_append(DoodleRecorderState *state, DoodleRecordedCommandType type, DoodleRecordedCommand **out_command) {
    DoodleRecordedCommand *command;
    if (!state || !state->active || state->command_count == DOODLE_RECORDER_CAPACITY) return state && state->active ? DOODLE_ERROR_CAPACITY : DOODLE_ERROR_INVALID_ARGUMENT;
    command = &state->commands[state->command_count++];
    memset(command, 0, sizeof(*command));
    command->struct_size = sizeof(*command);
    command->abi_version = DOODLE_ABI_VERSION;
    command->type = type;
    *out_command = command;
    return DOODLE_OK;
}

static DoodleResult doodle_recorder_create(MagicContext *magic, const DoodleRendererConfig *config, void **out_state) {
    DoodleRecorderState *state;
    (void)magic; (void)config;
    state = calloc(1, sizeof(*state));
    if (!state) return DOODLE_ERROR_OUT_OF_MEMORY;
    state->canvas.state = state;
    *out_state = state;
    return DOODLE_OK;
}

static void doodle_recorder_destroy(void *value) { free(value); }

static DoodleResult doodle_recorder_begin(void *value, MagicFrame *frame, DoodleCanvas **out_canvas) {
    DoodleRecorderState *state = value;
    (void)frame;
    if (!state || !out_canvas || state->active) return DOODLE_ERROR_INVALID_ARGUMENT;
    state->command_count = 0;
    state->active = 1;
    *out_canvas = (DoodleCanvas *)&state->canvas;
    return DOODLE_OK;
}

static DoodleResult doodle_recorder_end(void *value, DoodleCanvas *canvas) {
    DoodleRecorderState *state = value;
    if (!state || canvas != (DoodleCanvas *)&state->canvas || !state->active) return DOODLE_ERROR_INVALID_ARGUMENT;
    state->active = 0;
    return DOODLE_OK;
}

static DoodleRecorderState *doodle_recorder_canvas_state(void *canvas) {
    DoodleRecorderCanvas *recorder_canvas = canvas;
    return recorder_canvas ? recorder_canvas->state : NULL;
}

#define DOODLE_RECORDER_SIMPLE(name, command_type) \
static DoodleResult name(void *state, void *canvas) { \
    DoodleRecorderState *recorder = doodle_recorder_canvas_state(canvas); DoodleRecordedCommand *command; \
    if (recorder != state) return DOODLE_ERROR_INVALID_ARGUMENT; \
    return doodle_recorder_append(recorder, command_type, &command); \
}

DOODLE_RECORDER_SIMPLE(doodle_recorder_save, DOODLE_RECORDED_SAVE)
DOODLE_RECORDER_SIMPLE(doodle_recorder_restore, DOODLE_RECORDED_RESTORE)

static DoodleResult doodle_recorder_translate(void *state, void *canvas, float x, float y) { DoodleRecorderState *r=doodle_recorder_canvas_state(canvas); DoodleRecordedCommand *c; if (r!=state) return DOODLE_ERROR_INVALID_ARGUMENT; DoodleResult v=doodle_recorder_append(r,DOODLE_RECORDED_TRANSLATE,&c); if(v==DOODLE_OK){c->x=x;c->y=y;} return v; }
static DoodleResult doodle_recorder_scale(void *state, void *canvas, float x, float y) { DoodleRecorderState *r=doodle_recorder_canvas_state(canvas); DoodleRecordedCommand *c; if (r!=state) return DOODLE_ERROR_INVALID_ARGUMENT; DoodleResult v=doodle_recorder_append(r,DOODLE_RECORDED_SCALE,&c); if(v==DOODLE_OK){c->x=x;c->y=y;} return v; }
static DoodleResult doodle_recorder_rotate(void *state, void *canvas, float degrees) { DoodleRecorderState *r=doodle_recorder_canvas_state(canvas); DoodleRecordedCommand *c; if (r!=state) return DOODLE_ERROR_INVALID_ARGUMENT; DoodleResult v=doodle_recorder_append(r,DOODLE_RECORDED_ROTATE,&c); if(v==DOODLE_OK)c->x=degrees; return v; }
static DoodleResult doodle_recorder_clip(void *state, void *canvas, DoodleRect rect) { DoodleRecorderState *r=doodle_recorder_canvas_state(canvas); DoodleRecordedCommand *c; if (r!=state) return DOODLE_ERROR_INVALID_ARGUMENT; DoodleResult v=doodle_recorder_append(r,DOODLE_RECORDED_CLIP_RECT,&c); if(v==DOODLE_OK)c->rect=rect; return v; }
static DoodleResult doodle_recorder_clear(void *state, void *canvas, DoodleColor color) { DoodleRecorderState *r=doodle_recorder_canvas_state(canvas); DoodleRecordedCommand *c; if (r!=state) return DOODLE_ERROR_INVALID_ARGUMENT; DoodleResult v=doodle_recorder_append(r,DOODLE_RECORDED_CLEAR,&c); if(v==DOODLE_OK)c->color=color; return v; }
static DoodleResult doodle_recorder_rect(void *state, void *canvas, DoodleRect rect, DoodlePaint paint) { DoodleRecorderState *r=doodle_recorder_canvas_state(canvas); DoodleRecordedCommand *c; if (r!=state) return DOODLE_ERROR_INVALID_ARGUMENT; DoodleResult v=doodle_recorder_append(r,DOODLE_RECORDED_DRAW_RECT,&c); if(v==DOODLE_OK){c->rect=rect;c->paint=paint;} return v; }
static DoodleResult doodle_recorder_round_rect(void *state, void *canvas, DoodleRect rect, float radius, DoodlePaint paint) { DoodleRecorderState *r=doodle_recorder_canvas_state(canvas); DoodleRecordedCommand *c; if (r!=state) return DOODLE_ERROR_INVALID_ARGUMENT; DoodleResult v=doodle_recorder_append(r,DOODLE_RECORDED_DRAW_ROUND_RECT,&c); if(v==DOODLE_OK){c->rect=rect;c->radius=radius;c->paint=paint;} return v; }
static DoodleResult doodle_recorder_line(void *state, void *canvas, DoodlePoint a, DoodlePoint b, DoodlePaint paint) { DoodleRecorderState *r=doodle_recorder_canvas_state(canvas); DoodleRecordedCommand *c; if (r!=state) return DOODLE_ERROR_INVALID_ARGUMENT; DoodleResult v=doodle_recorder_append(r,DOODLE_RECORDED_DRAW_LINE,&c); if(v==DOODLE_OK){c->point_a=a;c->point_b=b;c->paint=paint;} return v; }
static DoodleResult doodle_recorder_circle(void *state, void *canvas, DoodlePoint center, float radius, DoodlePaint paint) { DoodleRecorderState *r=doodle_recorder_canvas_state(canvas); DoodleRecordedCommand *c; if (r!=state) return DOODLE_ERROR_INVALID_ARGUMENT; DoodleResult v=doodle_recorder_append(r,DOODLE_RECORDED_DRAW_CIRCLE,&c); if(v==DOODLE_OK){c->point_a=center;c->radius=radius;c->paint=paint;} return v; }

static DoodleResult doodle_recorder_image(void *state, const uint8_t *bytes, uint64_t length, void **out_image, uint32_t *out_width, uint32_t *out_height) {
    DoodleRecorderImage *image;
    if (!state || !bytes || length < 24 || !out_image || !out_width || !out_height || memcmp(bytes + 12, "IHDR", 4) != 0) return DOODLE_ERROR_INVALID_ARGUMENT;
    image = malloc(sizeof(*image));
    if (!image) return DOODLE_ERROR_OUT_OF_MEMORY;
    image->width = ((uint32_t)bytes[16] << 24) | ((uint32_t)bytes[17] << 16) | ((uint32_t)bytes[18] << 8) | bytes[19];
    image->height = ((uint32_t)bytes[20] << 24) | ((uint32_t)bytes[21] << 16) | ((uint32_t)bytes[22] << 8) | bytes[23];
    if (!image->width || !image->height) { free(image); return DOODLE_ERROR_INVALID_ARGUMENT; }
    *out_width = image->width; *out_height = image->height; *out_image = image;
    return DOODLE_OK;
}

static void doodle_recorder_image_destroy(void *state, void *image) { (void)state; free(image); }
static DoodleResult doodle_recorder_draw_image(void *state, void *canvas, void *image_value, DoodleRect destination, uint32_t sampling) { DoodleRecorderState *r=doodle_recorder_canvas_state(canvas); DoodleRecorderImage *image=image_value; DoodleRecordedCommand *c; if (r!=state || !image) return DOODLE_ERROR_INVALID_ARGUMENT; DoodleResult v=doodle_recorder_append(r,DOODLE_RECORDED_DRAW_IMAGE,&c); if(v==DOODLE_OK){c->rect=destination;c->sampling=sampling;c->image_width=image->width;c->image_height=image->height;} return v; }

static DoodleResult doodle_recorder_text_create(void *state, const char *text, DoodleTextStyle style, void **out_layout, DoodleTextMetrics *out_metrics) {
    DoodleRecorderText *layout;
    uint32_t codepoints = 0;
    if (!state || !text || !out_layout || !out_metrics) return DOODLE_ERROR_INVALID_ARGUMENT;
    layout = calloc(1, sizeof(*layout));
    if (!layout) return DOODLE_ERROR_OUT_OF_MEMORY;
    layout->text = malloc(strlen(text) + 1U);
    if (!layout->text) { free(layout); return DOODLE_ERROR_OUT_OF_MEMORY; }
    memcpy(layout->text, text, strlen(text) + 1U);
    layout->size = style.size;
    for (const unsigned char *p = (const unsigned char *)text; *p; ++p) if ((*p & 0xc0U) != 0x80U) ++codepoints;
    layout->metrics = (DoodleTextMetrics){ sizeof(DoodleTextMetrics), DOODLE_ABI_VERSION, (float)codepoints * style.size * 0.6f, style.size * 0.8f, style.size * 0.2f, 0.0f, {0.0f, -style.size * 0.8f, (float)codepoints * style.size * 0.6f, style.size} };
    *out_metrics = layout->metrics;
    *out_layout = layout;
    return DOODLE_OK;
}

static void doodle_recorder_text_destroy(void *state, void *value) { DoodleRecorderText *layout=value; (void)state; if (layout) { free(layout->text); free(layout); } }
static DoodleResult doodle_recorder_draw_text(void *state, void *canvas, void *layout_value, float x, float y) { DoodleRecorderState *r=doodle_recorder_canvas_state(canvas); DoodleRecorderText *layout=layout_value; DoodleRecordedCommand *c; if (r!=state || !layout) return DOODLE_ERROR_INVALID_ARGUMENT; DoodleResult v=doodle_recorder_append(r,DOODLE_RECORDED_DRAW_TEXT,&c); if(v==DOODLE_OK){c->x=x;c->y=y;strncpy(c->text,layout->text,sizeof(c->text)-1U);} return v; }

static const DoodleRendererCanvasOps doodle_recorder_canvas_ops = {
    sizeof(DoodleRendererCanvasOps), DOODLE_ABI_VERSION,
    doodle_recorder_save, doodle_recorder_restore, doodle_recorder_translate, doodle_recorder_scale,
    doodle_recorder_rotate, doodle_recorder_clip, doodle_recorder_clear, doodle_recorder_rect,
    doodle_recorder_round_rect, doodle_recorder_line, doodle_recorder_circle, doodle_recorder_image,
    doodle_recorder_image_destroy, doodle_recorder_draw_image, doodle_recorder_text_create,
    doodle_recorder_text_destroy, doodle_recorder_draw_text
};

static const DoodleRendererProvider doodle_recorder_provider_instance = {
    sizeof(DoodleRendererProvider), DOODLE_ABI_VERSION, "Recorder", doodle_recorder_create,
    doodle_recorder_destroy, doodle_recorder_begin, doodle_recorder_end, NULL, NULL, NULL, NULL,
    "1", &doodle_recorder_canvas_ops
};

const DoodleRendererProvider *doodle_recorder_provider(void) { return &doodle_recorder_provider_instance; }

DoodleResult doodle_recorder_copy_commands(DoodleRenderer *renderer, uint32_t capacity, DoodleRecordedCommand *out_commands, uint32_t *out_count) {
    DoodleRecorderState *state;
    if (!renderer || renderer->provider != &doodle_recorder_provider_instance || !out_count || (capacity && !out_commands)) return DOODLE_ERROR_INVALID_ARGUMENT;
    state = renderer->state;
    if (capacity < state->command_count) return DOODLE_ERROR_CAPACITY;
    if (state->command_count) memcpy(out_commands, state->commands, (size_t)state->command_count * sizeof(*out_commands));
    *out_count = state->command_count;
    return DOODLE_OK;
}
