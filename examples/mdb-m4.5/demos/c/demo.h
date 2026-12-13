/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#ifndef MDB_M45_DEMO_H
#define MDB_M45_DEMO_H
#include <board/board_app.h>
#include <board/board_backend.h>
#include <doodle/doodle_canvas.h>
#include <doodle/doodle_image.h>
#include <doodle/doodle_renderer.h>
#include <doodle/doodle_renderer_provider.h>
#include <doodle/doodle_text.h>
#include <magic/magic_context.h>
#include <stdint.h>

enum { SCENE_GALLERY, SCENE_DASHBOARD, SCENE_QUOTES };
enum { HISTORY_SAMPLES = 61 };
enum { TARGET_NONE = 0 };
enum { DEMO_CAPTURE_DASH_PAUSE=1, DEMO_CAPTURE_DASH_RESET=2, DEMO_CAPTURE_QUOTE_DISMISS=3, DEMO_CAPTURE_QUOTE_COCOA=4 };
enum { PAPER = 0xFFF5F2EA, NAVY = 0xFF203960, NAVY_DARK = 0xFF142743,
       MINT = 0xFF83D5BF, GOLD = 0xFFF4C96D, CORAL = 0xFFF1806A,
       WHITE = 0xFFFFFFFF, PALE = 0xFFE3EBF4, INK = 0xFF203960,
       CARD = 0xFFFFFCF5, MUTED = 0xFF8090A2, GREEN = 0xFF14815D,
       RED = 0xFFC84D3C };
typedef struct MdbProduct { char name[24]; float points[30]; } MdbProduct;
typedef struct MdbDemo {
    BoardBackend *backend; BoardApp *app; MagicContext *magic;
    DoodleRenderer *renderer; DoodleImage *image;
    int scene; int callback_error; int clip_enabled; int paused; int test_mode; int capture_freeze;
    int frame_limit, frame_index;
    int capture_sequence; int capture_sequence_step;
    int pressed_target; uint32_t pressed_pointer; int focused_product; int selected_product;
    float pointer_x, pointer_y; int pointer_valid;
    double seconds; uint64_t last_timestamp_ns, capture_sequence_started_ns;
    double mode_start;
    float mode_pressure;
    float history[HISTORY_SAMPLES];
    uint64_t last_sample;
    float sheet_from, sheet_target, sheet_progress; uint64_t sheet_started_ns;
    uint64_t sheet_duration_ns; int sheet_animating;
    MdbProduct products[4];
} MdbDemo;
typedef struct DemoViewport { float scale, offset_x, offset_y; } DemoViewport;
DoodleColor demo_color(uint32_t value);
void rect(DoodleCanvas*,float,float,float,float,uint32_t);
void round_rect(DoodleCanvas*,float,float,float,float,float,uint32_t);
void line(DoodleCanvas*,float,float,float,float,float,uint32_t);
void circle(DoodleCanvas*,float,float,float,uint32_t);
void label(DoodleCanvas*,const char*,float,float,float,uint32_t);
void centered(MdbDemo*,DoodleCanvas*,const char*,float,float,float,uint32_t);
void weighted_label(MdbDemo*,DoodleCanvas*,const char*,float,float,float,uint32_t,uint32_t);
void bold_label(MdbDemo*,DoodleCanvas*,const char*,float,float,float,uint32_t);
float weighted_advance(MdbDemo*,const char*,float,uint32_t);
void centered_bold(MdbDemo*,DoodleCanvas*,const char*,float,float,float,uint32_t);
int demo_inside(float,float,float,float,float,float);
float demo_ease(float);
DemoViewport demo_viewport_fit(float,float,float,float);
void demo_viewport_to_design(const DemoViewport*,float*,float*);
void demo_advance_clock(MdbDemo*,uint64_t);
void dashboard_sample_pressure(MdbDemo*);
void dashboard_draw(MdbDemo*,DoodleCanvas*);
int dashboard_target_at(float,float);
void dashboard_activate(MdbDemo*,int,uint64_t);
int dashboard_key_down(MdbDemo*,int,uint64_t);
int dashboard_apply_capture_state(MdbDemo*,const char*);
void dashboard_capture_action(MdbDemo*,int,uint64_t);
int dashboard_verify_fixture(MdbDemo*);
int dashboard_verify(void);
void gallery_draw(MdbDemo*,DoodleCanvas*,uint64_t);
int gallery_target_at(float,float);
void gallery_activate(MdbDemo*,int,uint64_t);
int gallery_key_down(MdbDemo*,int,uint64_t);
int gallery_apply_capture_state(MdbDemo*,const char*);
int gallery_verify(void);
void quotes_draw(MdbDemo*,DoodleCanvas*,uint64_t);
int quotes_target_at(MdbDemo*,float,float,uint64_t);
void quotes_activate(MdbDemo*,int,uint64_t);
int quotes_key_down(MdbDemo*,int,uint64_t);
int quotes_apply_capture_state(MdbDemo*,const char*);
void quotes_capture_action(MdbDemo*,int,uint64_t);
int quotes_verify_fixture(MdbDemo*);
int quotes_verify(void);
int demo_scene_target_at(MdbDemo*,float,float,uint64_t);
void demo_scene_activate_target(MdbDemo*,int,uint64_t);
int demo_scene_key_down(MdbDemo*,int,uint64_t);
void demo_scene_draw(MdbDemo*,DoodleCanvas*,uint64_t);
int demo_scene_apply_capture_state(MdbDemo*,const char*);
void demo_scene_capture_action(MdbDemo*,int,uint64_t);
int demo_scene_verify(void);
#endif
