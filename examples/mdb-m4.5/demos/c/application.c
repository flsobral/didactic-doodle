/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include "demo.h"

#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

enum { SELECTOR_ROW_X = 27, SELECTOR_ROW_W = 378, SELECTOR_ROW_H = 88 };

DoodleColor demo_color(uint32_t value) {
    return (DoodleColor){((value >> 16U) & 255U) / 255.0f, ((value >> 8U) & 255U) / 255.0f,
                         (value & 255U) / 255.0f, ((value >> 24U) & 255U) / 255.0f};
}

void rect(DoodleCanvas *c, float x, float y, float w, float h, uint32_t col) {
    doodle_canvas_draw_rect(c, (DoodleRect){x, y, w, h},
                            (DoodlePaint){demo_color(col), 1.0f, DOODLE_PAINT_FILL});
}

void round_rect(DoodleCanvas *c, float x, float y, float w, float h, float r, uint32_t col) {
    doodle_canvas_draw_round_rect(c, (DoodleRect){x, y, w, h}, r,
                                  (DoodlePaint){demo_color(col), 1.0f, DOODLE_PAINT_FILL});
}

void line(DoodleCanvas *c, float x1, float y1, float x2, float y2, float width, uint32_t col) {
    doodle_canvas_draw_line(c, (DoodlePoint){x1, y1}, (DoodlePoint){x2, y2},
                            (DoodlePaint){demo_color(col), width, DOODLE_PAINT_STROKE});
}

void circle(DoodleCanvas *c, float x, float y, float r, uint32_t col) {
    doodle_canvas_draw_circle(c, (DoodlePoint){x, y}, r,
                              (DoodlePaint){demo_color(col), 1.0f, DOODLE_PAINT_FILL});
}

static MdbTextEntry *text_entry(MdbDemo *d, const char *text, const char *face, float size,
                                uint32_t ink) {
    if (!d->text_cache)
        d->text_cache = (MdbTextCache *)calloc(1, sizeof(*d->text_cache));
    if (!d->text_cache || strlen(text) >= sizeof(d->text_cache->entries[0].text)) {
        d->callback_error = 1;
        return NULL;
    }
    MdbTextCache *cache = d->text_cache;
    for (unsigned i = 0; i < 128; ++i) {
        MdbTextEntry *entry = &cache->entries[i];
        if (!entry->layout)
            break;
        if (entry->size == size && entry->ink == ink && !strcmp(entry->face, face) &&
            !strcmp(entry->text, text))
            return entry;
    }
    DoodleTextLayout *layout = NULL;
    DoodleTextMetrics metrics = {sizeof(metrics), DOODLE_ABI_VERSION};
    DoodleTextStyle style = {demo_color(ink), size, face};
    if (doodle_text_layout_create_weighted(d->renderer, text, style, 700, &layout) != DOODLE_OK ||
        doodle_text_layout_query_metrics(layout, DOODLE_ABI_VERSION, &metrics) != DOODLE_OK) {
        if (layout)
            doodle_text_layout_release(layout);
        d->callback_error = 1;
        return NULL;
    }
    MdbTextEntry *entry = &cache->entries[cache->next++ % 128];
    if (entry->layout)
        doodle_text_layout_release(entry->layout);
    strcpy(entry->text, text);
    entry->face = face;
    entry->size = size;
    entry->ink = ink;
    entry->advance = metrics.advance;
    entry->layout = layout;
    return entry;
}

float face_advance(MdbDemo *d, const char *text, const char *face, float size) {
    MdbTextEntry *entry = text_entry(d, text, face, size, NAVY);
    return entry ? entry->advance : 0;
}

void face_label(MdbDemo *d, DoodleCanvas *c, const char *text, float x, float baseline, float size,
                uint32_t col, const char *face) {
    MdbTextEntry *entry = text_entry(d, text, face, size, col);
    if (!entry || doodle_canvas_draw_text_layout(c, entry->layout, x, baseline) != DOODLE_OK)
        d->callback_error = 1;
}

void bold_label(MdbDemo *d, DoodleCanvas *c, const char *text, float x, float baseline, float size,
                uint32_t col) {
    face_label(d, c, text, x, baseline, size, col, BOLD);
}

void heavy_label(MdbDemo *d, DoodleCanvas *c, const char *text, float x, float baseline, float size,
                 uint32_t col) {
    face_label(d, c, text, x, baseline, size, col, HEAVY);
}

void centered_bold(MdbDemo *d, DoodleCanvas *c, const char *text, float cx, float baseline, float size,
                   uint32_t col) {
    MdbTextEntry *entry = text_entry(d, text, BOLD, size, col);
    if (!entry || doodle_canvas_draw_text_layout(c, entry->layout, cx - entry->advance / 2, baseline) !=
                      DOODLE_OK)
        d->callback_error = 1;
}

void make_ring(DoodlePoint *points, float w, float h, float radius, float stroke) {
    for (int side = 0; side < 2; ++side) {
        DoodlePoint *first = points;
        float offset = side == 0 ? stroke / 2 : -stroke / 2, r = fmaxf(0, radius + offset);
        for (int corner = 0; corner < 4; ++corner) {
            float cx = (corner == 0 || corner == 3 ? 1 : -1) * (w / 2 + offset - r);
            float cy = (corner < 2 ? 1 : -1) * (h / 2 + offset - r);
            for (int i = 0; i <= 12; ++i) {
                double a = (corner * 12 + i) * 3.141592653589793 / 24;
                *points++ = (DoodlePoint){cx + r * (float)cos(a), cy + r * (float)sin(a)};
            }
        }
        *points++ = *first;
    }
}

int demo_inside(float x, float y, float left, float top, float w, float h) {
    return x >= left && y >= top && x <= left + w && y <= top + h;
}

DemoViewport demo_viewport_fit(float sw, float sh, float dw, float dh) {
    const float scale = fminf(sw / dw, sh / dh);
    return (DemoViewport){scale, (sw - dw * scale) * 0.5f, (sh - dh * scale) * 0.5f};
}

void demo_viewport_to_design(const DemoViewport *v, float *x, float *y) {
    *x = (*x - v->offset_x) / v->scale;
    *y = (*y - v->offset_y) / v->scale;
}

static void scene_design_size(int scene, float *width, float *height) {
    if (scene == SCENE_GALLERY) {
        *width = 960.0f;
        *height = 600.0f;
    } else if (scene == SCENE_DASHBOARD) {
        *width = 800.0f;
        *height = 480.0f;
    } else {
        *width = 432.0f;
        *height = 768.0f;
    }
}

void demo_reset_scene(MdbDemo *d, int scene) {
    if (!d || scene < SCENE_GALLERY || scene > SCENE_SELECTOR)
        return;

    BoardBackend *backend = d->backend;
    BoardApp *app = d->app;
    MagicContext *magic = d->magic;
    DoodleRenderer *renderer = d->renderer;
    DoodleImage *image = d->image;
    MdbTextCache *text_cache = d->text_cache;
    MdbProduct products[4];
    memcpy(products, d->products, sizeof(products));
    const int callback_error = d->callback_error;
    const int capture_freeze = d->capture_freeze;
    const int frame_limit = d->frame_limit;
    const int frame_index = d->frame_index;

    memset(d, 0, sizeof(*d));
    d->backend = backend;
    d->app = app;
    d->magic = magic;
    d->renderer = renderer;
    d->image = image;
    d->text_cache = text_cache;
    memcpy(d->products, products, sizeof(products));
    d->callback_error = callback_error;
    d->capture_freeze = capture_freeze;
    d->frame_limit = frame_limit;
    d->frame_index = frame_index;
    d->scene = scene;
    d->clip_enabled = 1;
    d->selected_product = -1;
    d->focused_product = 0;
    d->pressed_target = TARGET_NONE;
}

int demo_load_quotes(MdbDemo *d, const uint8_t *bytes, uint64_t length) {
    static const char *names[4] = {"Coffee", "Cocoa", "Corn", "Soybeans"};
    MdbProduct products[4] = {0};
    uint64_t offset = 0;
    int product_count = 0;

    if (!d || !bytes || !length)
        return 0;

    while (offset < length) {
        char row[2048];
        uint64_t end = offset;
        size_t row_length;
        while (end < length && bytes[end] != '\n')
            ++end;
        row_length = (size_t)(end - offset);
        if (row_length && bytes[offset + row_length - 1] == '\r')
            --row_length;
        if (row_length >= sizeof(row) || memchr(bytes + offset, 0, row_length))
            return 0;
        memcpy(row, bytes + offset, row_length);
        row[row_length] = '\0';
        offset = end < length ? end + 1 : end;

        if (row[0] == '#' || row[0] == '\0')
            continue;
        if (product_count >= 4)
            return 0;

        char *separator = strchr(row, '|');
        if (!separator)
            return 0;
        *separator++ = '\0';
        if (strcmp(row, names[product_count]) != 0)
            return 0;

        for (int i = 0; i < 30; ++i) {
            char *value_end = NULL;
            float value = strtof(separator, &value_end);
            if (value_end == separator || !isfinite(value) || value <= 0.0f || value >= 1000000.0f ||
                *value_end != (i == 29 ? '\0' : ','))
                return 0;
            products[product_count].points[i] = value;
            separator = i == 29 ? value_end : value_end + 1;
        }
        memcpy(products[product_count].name, names[product_count], strlen(names[product_count]) + 1);
        ++product_count;
    }

    if (product_count != 4)
        return 0;
    memcpy(d->products, products, sizeof(products));
    return 1;
}

void demo_release_text(MdbDemo *d) {
    if (!d || !d->text_cache)
        return;
    for (unsigned i = 0; i < 128; ++i)
        if (d->text_cache->entries[i].layout) {
            doodle_text_layout_release(d->text_cache->entries[i].layout);
            d->text_cache->entries[i].layout = NULL;
        }
    free(d->text_cache);
    d->text_cache = NULL;
}

void demo_advance_clock(MdbDemo *d, uint64_t now) {
    if (!d)
        return;
    if (d->last_timestamp_ns && now >= d->last_timestamp_ns && !d->paused && !d->capture_freeze)
        d->seconds += (double)(now - d->last_timestamp_ns) / 1000000000.0;
    d->last_timestamp_ns = now;
    if (d->scene == SCENE_DASHBOARD)
        dashboard_sample_pressure(d);
}

float demo_ease(float x) {
    return x * x * (3.0f - 2.0f * x);
}

int demo_selector_scene_for_target(int target) {
    switch (target) {
    case SELECTOR_TARGET_QUOTES:
        return SCENE_QUOTES;
    case SELECTOR_TARGET_DASHBOARD:
        return SCENE_DASHBOARD;
    case SELECTOR_TARGET_GALLERY:
        return SCENE_GALLERY;
    default:
        return -1;
    }
}

static int selector_target_at(float x, float y) {
    static const int targets[] = {
        SELECTOR_TARGET_QUOTES, SELECTOR_TARGET_DASHBOARD, SELECTOR_TARGET_GALLERY};
    for (int i = 0; i < 3; ++i) {
        const float top = 267.0f + i * 112.0f;
        if (demo_inside(x, y, SELECTOR_ROW_X, top, SELECTOR_ROW_W, SELECTOR_ROW_H))
            return targets[i];
    }
    return TARGET_NONE;
}

static void selector_draw(MdbDemo *d, DoodleCanvas *c) {
    static const char *titles[] = {"Quotes", "Embedded Dashboard", "Drawing Gallery"};
    static const char *descriptions[] = {"Follow four sample markets", "Explore a live data display",
                                         "Shapes, color and motion"};
    static const uint32_t accents[] = {CORAL, MINT, GOLD};
    rect(c, 0, 0, 432, 768, PAPER);
    circle(c, 420, 72, 62, PALE);
    circle(c, 22, 741, 74, 0xFFEDE2CF);

    round_rect(c, 24, 26, 384, 205, 24, NAVY_DARK);
    circle(c, 366, 54, 12, GOLD);
    circle(c, 389, 78, 7, MINT);
    bold_label(d, c, "MAGIC DOODLE BOARD", 48, 66, 14, MINT);
    heavy_label(d, c, "Native mobile", 44, 121, 32, WHITE);
    heavy_label(d, c, "showcase", 44, 158, 32, WHITE);
    bold_label(d, c, "Tap a scene to explore", 46, 197, 15, 0xFFCFD9E6);

    for (int i = 0; i < 3; ++i) {
        const float y = 267.0f + i * 112.0f;
        round_rect(c, SELECTOR_ROW_X, y, SELECTOR_ROW_W, SELECTOR_ROW_H, 18, CARD);
        round_rect(c, 39, y + 15, 58, 58, 16, accents[i]);
        char number[3] = {'0', (char)('1' + i), '\0'};
        centered_bold(d, c, number, 68, y + 52, 19, NAVY_DARK);
        bold_label(d, c, titles[i], 116, y + 39, i == 1 ? 18 : 20, NAVY_DARK);
        bold_label(d, c, descriptions[i], 116, y + 64, 12, MUTED);
        line(c, 373, y + 34, 382, y + 44, 2.5f, NAVY);
        line(c, 382, y + 44, 373, y + 54, 2.5f, NAVY);
    }
    centered_bold(d, c, "Long press to return to this menu", 216, 641, 14, MUTED);
}

int demo_scene_target_at(MdbDemo *d, float x, float y, uint64_t now) {
    if (d->scene == SCENE_SELECTOR)
        return selector_target_at(x, y);
    if (d->scene == SCENE_GALLERY)
        return gallery_target_at(x, y);
    if (d->scene == SCENE_DASHBOARD)
        return dashboard_target_at(x, y);
    return quotes_target_at(d, x, y, now);
}

void demo_scene_activate_target(MdbDemo *d, int target, uint64_t now) {
    if (d->scene == SCENE_SELECTOR) {
        int scene = demo_selector_scene_for_target(target);
        if (scene >= 0)
            demo_reset_scene(d, scene);
    } else if (d->scene == SCENE_GALLERY)
        gallery_activate(d, target, now);
    else if (d->scene == SCENE_DASHBOARD)
        dashboard_activate(d, target, now);
    else
        quotes_activate(d, target, now);
}

int demo_scene_key_down(MdbDemo *d, int key, uint64_t now) {
    if (d->scene == SCENE_SELECTOR)
        return 0;
    if (d->scene == SCENE_GALLERY)
        return gallery_key_down(d, key, now);
    if (d->scene == SCENE_DASHBOARD)
        return dashboard_key_down(d, key, now);
    return quotes_key_down(d, key, now);
}

void demo_scene_draw(MdbDemo *d, DoodleCanvas *c, uint64_t now) {
    if (d->scene == SCENE_SELECTOR)
        selector_draw(d, c);
    else if (d->scene == SCENE_GALLERY)
        gallery_draw(d, c, now);
    else if (d->scene == SCENE_DASHBOARD)
        dashboard_draw(d, c);
    else
        quotes_draw(d, c, now);
}

int demo_scene_apply_capture_state(MdbDemo *d, const char *state) {
    if (d->scene == SCENE_SELECTOR)
        return 0;
    if (d->scene == SCENE_GALLERY)
        return gallery_apply_capture_state(d, state);
    if (d->scene == SCENE_DASHBOARD)
        return dashboard_apply_capture_state(d, state);
    return quotes_apply_capture_state(d, state);
}

int demo_scene_verify(void) {
    return gallery_verify() && dashboard_verify() && quotes_verify() && demo_verify_application();
}

int demo_input(MdbDemo *d, const BoardEvent *e, float sw, float sh) {
    if (!d || !e)
        return 0;
    if (e->type == BOARD_EVENT_POINTER_MOVE || e->type == BOARD_EVENT_POINTER_DOWN ||
        e->type == BOARD_EVENT_POINTER_UP) {
        float design_w, design_h;
        scene_design_size(d->scene, &design_w, &design_h);
        const DemoViewport viewport = demo_viewport_fit(sw, sh, design_w, design_h);
        if (viewport.scale <= 0) {
            d->pressed_target = TARGET_NONE;
            d->pointer_valid = 0;
            return 0;
        }
        d->pointer_x = e->data.pointer.x;
        d->pointer_y = e->data.pointer.y;
        demo_viewport_to_design(&viewport, &d->pointer_x, &d->pointer_y);
        d->pointer_valid = 1;
    }
    if (e->type == BOARD_EVENT_POINTER_CANCEL || e->type == BOARD_EVENT_FOCUS)
        d->pressed_target = TARGET_NONE;
    if (e->type == BOARD_EVENT_POINTER_DOWN &&
        (e->data.pointer.button == BOARD_POINTER_BUTTON_LEFT ||
         e->data.pointer.button == BOARD_POINTER_BUTTON_NONE)) {
        d->keyboard_focus = 0;
        d->pressed_target = demo_scene_target_at(d, d->pointer_x, d->pointer_y, e->timestamp_ns);
        d->pressed_pointer = e->data.pointer.pointer_id;
    }
    if (e->type == BOARD_EVENT_POINTER_UP && e->data.pointer.pointer_id == d->pressed_pointer) {
        int target = demo_scene_target_at(d, d->pointer_x, d->pointer_y, e->timestamp_ns);
        if ((e->data.pointer.button == BOARD_POINTER_BUTTON_LEFT ||
             e->data.pointer.button == BOARD_POINTER_BUTTON_NONE) &&
            target == d->pressed_target)
            demo_scene_activate_target(d, target, e->timestamp_ns);
        d->pressed_target = TARGET_NONE;
    }
    if (e->type == BOARD_EVENT_KEY_DOWN && !e->data.key.repeat) {
        int key = e->data.key.key;
        d->keyboard_focus = 1;
        if (key == 27 && !demo_scene_key_down(d, key, e->timestamp_ns))
            return 1;
        if (key != 27)
            (void)demo_scene_key_down(d, key, e->timestamp_ns);
    }
    return 0;
}

void demo_draw(MdbDemo *d, DoodleCanvas *c, uint64_t now, float sw, float sh, float surface_scale,
               uint32_t surround) {
    if (!d || !c || sw <= 0 || sh <= 0 || surface_scale <= 0)
        return;
    float design_w, design_h;
    scene_design_size(d->scene, &design_w, &design_h);
    DemoViewport viewport = demo_viewport_fit(sw, sh, design_w, design_h);
    /* Each scene paints its own opaque design rectangle inside the clip. */
    doodle_canvas_clear(c, demo_color(surround));
    doodle_canvas_save(c);
    doodle_canvas_translate(c, viewport.offset_x * surface_scale, viewport.offset_y * surface_scale);
    doodle_canvas_scale(c, viewport.scale * surface_scale, viewport.scale * surface_scale);
    doodle_canvas_clip_rect(c, (DoodleRect){0, 0, design_w, design_h});
    demo_scene_draw(d, c, now);
    doodle_canvas_restore(c);
}

void demo_advance_capture_sequence(MdbDemo *d, uint64_t now) {
    static const struct {
        double at;
        int target;
    } actions[][9] = {{{0, 0}},
                      {{3.8, DASH_TARGET_PAUSE},
                       {4.9, DASH_TARGET_PAUSE},
                       {6.0, DASH_TARGET_MODE},
                       {8.9, DASH_TARGET_MODE},
                       {10.0, DASH_TARGET_PAUSE},
                       {10.6, DASH_TARGET_RESET}},
                      {{1.2, QUOTE_TARGET_BASE},
                       {3.6, QUOTE_TARGET_BACKDROP},
                       {4.2, QUOTE_TARGET_BASE + 1},
                       {6.4, QUOTE_TARGET_CLOSE},
                       {7.0, QUOTE_TARGET_BASE + 2},
                       {8.7, QUOTE_TARGET_BACKDROP},
                       {9.3, QUOTE_TARGET_BASE + 3},
                       {11.2, QUOTE_TARGET_CLOSE}},
                      {{8.1, GALLERY_TARGET_PAUSE},
                       {8.6, GALLERY_TARGET_CLIP},
                       {10.0, GALLERY_TARGET_CLIP},
                       {10.5, GALLERY_TARGET_PAUSE}}};

    if (!d || d->capture_sequence < 1 || d->capture_sequence > 3)
        return;
    if (!d->capture_sequence_started_ns) {
        d->capture_sequence_started_ns = now;
        return;
    }
    if (now < d->capture_sequence_started_ns)
        return;
    const double elapsed = (double)(now - d->capture_sequence_started_ns) / 1000000000.0;
    int sequence = d->capture_sequence;
    int step = d->capture_sequence_step;
    if (step < 0 || step >= 9)
        return;
    if (actions[sequence][step].target && elapsed >= actions[sequence][step].at) {
        demo_scene_activate_target(d, actions[sequence][step].target, now);
        d->capture_sequence_step++;
    }
}

int demo_verify_application(void) {
    if (demo_selector_scene_for_target(SELECTOR_TARGET_QUOTES) != SCENE_QUOTES ||
        demo_selector_scene_for_target(SELECTOR_TARGET_DASHBOARD) != SCENE_DASHBOARD ||
        demo_selector_scene_for_target(SELECTOR_TARGET_GALLERY) != SCENE_GALLERY ||
        demo_selector_scene_for_target(TARGET_NONE) != -1 || selector_target_at(30, 300) != SELECTOR_TARGET_QUOTES ||
        selector_target_at(30, 410) != SELECTOR_TARGET_DASHBOARD ||
        selector_target_at(30, 525) != SELECTOR_TARGET_GALLERY || selector_target_at(10, 300) != TARGET_NONE)
        return 0;

    MdbDemo d = {0};
    max_align_t resource_tokens[2] = {0};
    MdbTextCache cache_token_storage = {0};
    MdbTextCache *cache_token = &cache_token_storage;
    d.renderer = (DoodleRenderer *)(void *)&resource_tokens[0];
    d.image = (DoodleImage *)(void *)&resource_tokens[1];
    d.text_cache = cache_token;
    d.products[0].points[0] = 12.5f;
    demo_reset_scene(&d, SCENE_SELECTOR);
    if (d.scene != SCENE_SELECTOR ||
        d.renderer != (DoodleRenderer *)(void *)&resource_tokens[0] ||
        d.image != (DoodleImage *)(void *)&resource_tokens[1] ||
        d.text_cache != cache_token || d.products[0].points[0] != 12.5f || !d.clip_enabled ||
        d.selected_product != -1)
        return 0;

    BoardEvent event = {0};
    event.struct_size = sizeof(event);
    event.abi_version = BOARD_ABI_VERSION;
    event.type = BOARD_EVENT_POINTER_DOWN;
    event.data.pointer.x = 432.0f;
    event.data.pointer.y = 1050.0f;
    event.data.pointer.button = BOARD_POINTER_BUTTON_NONE;
    event.data.pointer.pointer_id = 9;
    if (demo_input(&d, &event, 864.0f, 1536.0f) != 0 || d.scene != SCENE_SELECTOR)
        return 0;
    event.type = BOARD_EVENT_POINTER_UP;
    if (demo_input(&d, &event, 864.0f, 1536.0f) != 0 || d.scene != SCENE_GALLERY ||
        d.renderer != (DoodleRenderer *)(void *)&resource_tokens[0] ||
        d.image != (DoodleImage *)(void *)&resource_tokens[1] || d.text_cache != cache_token)
        return 0;
    return 1;
}
