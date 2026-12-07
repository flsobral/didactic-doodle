/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#ifndef DOODLE_RECORDER_H
#define DOODLE_RECORDER_H
#include <stdint.h>
#include "doodle_renderer.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum DoodleRecordedCommandType {
    DOODLE_RECORDED_SAVE = 1,
    DOODLE_RECORDED_RESTORE,
    DOODLE_RECORDED_TRANSLATE,
    DOODLE_RECORDED_SCALE,
    DOODLE_RECORDED_ROTATE,
    DOODLE_RECORDED_CLIP_RECT,
    DOODLE_RECORDED_CLEAR,
    DOODLE_RECORDED_DRAW_RECT,
    DOODLE_RECORDED_DRAW_ROUND_RECT,
    DOODLE_RECORDED_DRAW_LINE,
    DOODLE_RECORDED_DRAW_CIRCLE,
    DOODLE_RECORDED_DRAW_IMAGE,
    DOODLE_RECORDED_DRAW_TEXT
} DoodleRecordedCommandType;
typedef struct DoodleRecordedCommand {
    uint32_t struct_size;
    uint32_t abi_version;
    DoodleRecordedCommandType type;
    uint32_t sampling;
    DoodleRect rect;
    DoodlePoint point_a;
    DoodlePoint point_b;
    DoodlePaint paint;
    DoodleColor color;
    float x;
    float y;
    float radius;
    uint32_t image_width;
    uint32_t image_height;
    char text[128];
} DoodleRecordedCommand;
DoodleResult doodle_recorder_copy_commands(DoodleRenderer *renderer, uint32_t capacity, DoodleRecordedCommand *out_commands, uint32_t *out_count);
#ifdef __cplusplus
}
#endif
#endif
