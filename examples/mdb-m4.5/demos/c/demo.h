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

enum { SCENE_GALLERY, SCENE_DASHBOARD, SCENE_QUOTES, SCENE_SELECTOR };

enum { HISTORY_SAMPLES = 61, HISTORY_POINTS = (HISTORY_SAMPLES - 1) * 4 + 1 };

enum { TARGET_NONE = 0 };

enum { QUOTE_TARGET_BASE = 20, QUOTE_TARGET_CLOSE = 30, QUOTE_TARGET_BACKDROP = 31 };

enum { DASH_TARGET_PAUSE = 1, DASH_TARGET_MODE = 2, DASH_TARGET_RESET = 3 };

enum { GALLERY_TARGET_CLIP = 1, GALLERY_TARGET_PAUSE = 2 };

enum {
    SELECTOR_TARGET_QUOTES = 60,
    SELECTOR_TARGET_DASHBOARD = 61,
    SELECTOR_TARGET_GALLERY = 62
};

enum {
    PAPER = 0xFFF6F2E9,
    NAVY = 0xFF203960,
    NAVY_DARK = 0xFF0E243D,
    MINT = 0xFF7FD8BB,
    GOLD = 0xFFF9C960,
    CORAL = 0xFFEC7964,
    WHITE = 0xFFFFFFFF,
    PALE = 0xFFE3EBF4,
    INK = 0xFF203960,
    CARD = 0xFFFFFCF5,
    MUTED = 0xFF8090A2,
    GREEN = 0xFF14815D,
    RED = 0xFFC84D3C
};

typedef struct MdbProduct {
    char name[24];
    float points[30];
} MdbProduct;

typedef struct MdbTextEntry {
    char text[80];
    const char *face;
    float size, advance;
    uint32_t ink;
    DoodleTextLayout *layout;
} MdbTextEntry;

typedef struct MdbTextCache {
    MdbTextEntry entries[128];
    unsigned next;
} MdbTextCache;

typedef struct MdbDemo {
    BoardBackend *backend;
    BoardApp *app;
    MagicContext *magic;
    DoodleRenderer *renderer;
    DoodleImage *image;
    int scene;
    int callback_error;
    int clip_enabled;
    int paused;
    int test_mode;
    int capture_freeze;
    MdbTextCache *text_cache;
    int menu_open, keyboard_focus, gallery_tab;
    int frame_limit, frame_index;
    int capture_sequence;
    int capture_sequence_step;
    int pressed_target;
    uint32_t pressed_pointer;
    int focused_product;
    int selected_product;
    float pointer_x, pointer_y;
    int pointer_valid;
    double seconds;
    uint64_t last_timestamp_ns, capture_sequence_started_ns;
    double mode_start;
    float mode_pressure;
    float history[HISTORY_SAMPLES];
    uint64_t last_sample;
    DoodlePoint chart_area[HISTORY_POINTS + 2], chart_stroke[HISTORY_POINTS * 2];
    int chart_count;
    float sheet_from, sheet_target, sheet_progress;
    uint64_t sheet_started_ns;
    uint64_t sheet_duration_ns;
    int sheet_animating;
    MdbProduct products[4];
} MdbDemo;

typedef struct DemoViewport {
    float scale, offset_x, offset_y;
} DemoViewport;

#ifdef __cplusplus
extern "C" {
#endif
DoodleColor demo_color(uint32_t value);
void rect(DoodleCanvas *, float, float, float, float, uint32_t);
void round_rect(DoodleCanvas *, float, float, float, float, float, uint32_t);
void line(DoodleCanvas *, float, float, float, float, float, uint32_t);
void circle(DoodleCanvas *, float, float, float, uint32_t);
void bold_label(MdbDemo *, DoodleCanvas *, const char *, float, float, float, uint32_t);
void centered_bold(MdbDemo *, DoodleCanvas *, const char *, float, float, float, uint32_t);
int demo_inside(float, float, float, float, float, float);
float demo_ease(float);
DemoViewport demo_viewport_fit(float, float, float, float);
void demo_viewport_to_design(const DemoViewport *, float *, float *);
void demo_advance_clock(MdbDemo *, uint64_t);
void dashboard_sample_pressure(MdbDemo *);
void dashboard_draw(MdbDemo *, DoodleCanvas *);
int dashboard_target_at(float, float);
void dashboard_activate(MdbDemo *, int, uint64_t);
int dashboard_key_down(MdbDemo *, int, uint64_t);
int dashboard_apply_capture_state(MdbDemo *, const char *);
int dashboard_verify_fixture(MdbDemo *);
int dashboard_verify(void);
void gallery_draw(MdbDemo *, DoodleCanvas *, uint64_t);
int gallery_target_at(float, float);
void gallery_activate(MdbDemo *, int, uint64_t);
int gallery_key_down(MdbDemo *, int, uint64_t);
int gallery_apply_capture_state(MdbDemo *, const char *);
int gallery_verify(void);
void quotes_draw(MdbDemo *, DoodleCanvas *, uint64_t);
int quotes_target_at(MdbDemo *, float, float, uint64_t);
void quotes_activate(MdbDemo *, int, uint64_t);
int quotes_key_down(MdbDemo *, int, uint64_t);
int quotes_apply_capture_state(MdbDemo *, const char *);
int quotes_verify_fixture(MdbDemo *);
int quotes_verify(void);
int demo_scene_target_at(MdbDemo *, float, float, uint64_t);
void demo_scene_activate_target(MdbDemo *, int, uint64_t);
int demo_scene_key_down(MdbDemo *, int, uint64_t);
void demo_scene_draw(MdbDemo *, DoodleCanvas *, uint64_t);
int demo_scene_apply_capture_state(MdbDemo *, const char *);
int demo_scene_verify(void);
void demo_reset_scene(MdbDemo *, int);
int demo_load_quotes(MdbDemo *, const uint8_t *, uint64_t);
void demo_release_text(MdbDemo *);
int demo_input(MdbDemo *, const BoardEvent *, float, float);
void demo_draw(MdbDemo *, DoodleCanvas *, uint64_t, float, float, float, uint32_t);
void demo_advance_capture_sequence(MdbDemo *, uint64_t);
void demo_advance_clock(MdbDemo *, uint64_t);
int demo_selector_scene_for_target(int);
int demo_verify_application(void);
#define DEMO_QUOTES_FILE "quotes-fixture.txt"
#define DEMO_GALLERY_FILE "pixel-landscape.png"
#define DEMO_FONT_FILES "MDB-Bold.ttf", "MDB-ExtraBold.ttf", "MDB-ExtraBoldItalic.ttf"
#define BOLD "MDB Bold"
#define HEAVY "MDB ExtraBold"
#define ITALIC "MDB ExtraBoldItalic"

enum { RING_POINTS = 106, QUOTE_TARGET_MENU = 32, GALLERY_TARGET_TAB = 40 };

void make_ring(DoodlePoint *, float, float, float, float);
float face_advance(MdbDemo *, const char *, const char *, float);
void face_label(MdbDemo *, DoodleCanvas *, const char *, float, float, float, uint32_t, const char *);
void heavy_label(MdbDemo *, DoodleCanvas *, const char *, float, float, float, uint32_t);
#ifdef __cplusplus
}
#endif
#endif
