/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include "demo.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __APPLE__
#include <CoreFoundation/CoreFoundation.h>
#include <CoreText/CoreText.h>
#endif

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

/* Retain immutable Doodle layouts on this renderer only. */
typedef struct TextEntry {
    char text[80];
    const char *face;
    float size, advance;
    uint32_t ink;
    DoodleTextLayout *layout;
} TextEntry;

struct TextCache {
    TextEntry entries[128];
    unsigned next;
};

static void release_text(MdbDemo *d) {
    if (!d->text_cache)
        return;
    for (unsigned i = 0; i < 128; ++i)
        if (d->text_cache->entries[i].layout)
            doodle_text_layout_release(d->text_cache->entries[i].layout);
    free(d->text_cache);
}

static TextEntry *text_entry(MdbDemo *d, const char *text, const char *face, float size, uint32_t ink) {
    if (!d->text_cache)
        d->text_cache = calloc(1, sizeof(*d->text_cache));
    if (!d->text_cache || strlen(text) >= sizeof(d->text_cache->entries[0].text)) {
        d->callback_error = 1;
        return NULL;
    }
    struct TextCache *cache = d->text_cache;
    for (unsigned i = 0; i < 128; ++i) {
        TextEntry *e = &cache->entries[i];
        if (!e->layout)
            break;
        if (e->size == size && e->ink == ink && !strcmp(e->face, face) && !strcmp(e->text, text))
            return e;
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
    TextEntry *e = &cache->entries[cache->next++ % 128];
    if (e->layout)
        doodle_text_layout_release(e->layout);
    strcpy(e->text, text);
    e->face = face;
    e->size = size;
    e->ink = ink;
    e->advance = metrics.advance;
    e->layout = layout;
    return e;
}

float face_advance(MdbDemo *d, const char *text, const char *face, float size) {
    TextEntry *e = text_entry(d, text, face, size, NAVY);
    return e ? e->advance : 0;
}

void face_label(MdbDemo *d, DoodleCanvas *c, const char *text, float x, float baseline, float size,
                uint32_t col, const char *face) {
    TextEntry *e = text_entry(d, text, face, size, col);
    if (!e || doodle_canvas_draw_text_layout(c, e->layout, x, baseline) != DOODLE_OK)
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
    TextEntry *e = text_entry(d, text, BOLD, size, col);
    if (!e || doodle_canvas_draw_text_layout(c, e->layout, cx - e->advance / 2, baseline) != DOODLE_OK)
        d->callback_error = 1;
}

// A retraced edge between two contours allows the interior to show through.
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

static int read_file(const char *path, uint8_t **bytes, uint64_t *length) {
    FILE *f = fopen(path, "rb");
    long n;
    uint8_t *p;
    if (!f)
        return 0;
    if (fseek(f, 0, SEEK_END) != 0 || (n = ftell(f)) <= 0 || fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        return 0;
    }
    p = (uint8_t *)malloc((size_t)n);
    if (!p) {
        fclose(f);
        return 0;
    }
    if (fread(p, 1, (size_t)n, f) != (size_t)n) {
        free(p);
        fclose(f);
        return 0;
    }
    fclose(f);
    *bytes = p;
    *length = (uint64_t)n;
    return 1;
}

static int load_quotes(MdbDemo *d, const char *path) {
    static const char *names[4] = {"Coffee", "Cocoa", "Corn", "Soybeans"};
    FILE *f = fopen(path, "r");
    char row[2048];
    int n = 0;
    if (!f)
        return 0;
    while (fgets(row, sizeof(row), f)) {
        if (row[0] == '#' || row[0] == '\n' || row[0] == '\r')
            continue;
        row[strcspn(row, "\r\n")] = 0;
        char *sep = strchr(row, '|');
        if (!sep || n >= 4)
            goto invalid;
        *sep++ = 0;
        if (strcmp(row, names[n]) != 0)
            goto invalid;
        for (int i = 0; i < 30; ++i) {
            char *end = NULL;
            float value = strtof(sep, &end);
            if (end == sep || !isfinite(value) || value <= 0 || value >= 1000000 ||
                *end != (i == 29 ? '\0' : ','))
                goto invalid;
            d->products[n].points[i] = value;
            sep = end + 1;
        }
        strcpy(d->products[n].name, names[n]);
        ++n;
    }
    int ok = n == 4 && !ferror(f);
    fclose(f);
    return ok;
invalid:
    fclose(f);
    return 0;
}

static int register_fonts(const char *assets) {
#ifdef __APPLE__
    const char *names[] = {"Roboto-Regular", "Roboto-Bold", "MDB-Bold", "MDB-ExtraBold",
                           "MDB-ExtraBoldItalic"};
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        char path[1024];
        if (snprintf(path, sizeof(path), "%s/%s.ttf", assets, names[i]) >= (int)sizeof(path))
            return 0;
        CFURLRef url = CFURLCreateFromFileSystemRepresentation(kCFAllocatorDefault, (const UInt8 *)path,
                                                               (CFIndex)strlen(path), false);
        if (!url)
            return 0;
        CFErrorRef error = NULL;
        Boolean registered = CTFontManagerRegisterFontsForURL(url, kCTFontManagerScopeProcess, &error);
        if (error)
            CFRelease(error);
        CFRelease(url);
        if (!registered)
            return 0;
    }
    return 1;
#else
    (void)assets;
    return 1;
#endif
}

void demo_advance_clock(MdbDemo *d, uint64_t now) {
    if (d->last_timestamp_ns && now >= d->last_timestamp_ns && !d->paused && !d->capture_freeze)
        d->seconds += (double)(now - d->last_timestamp_ns) / 1000000000.0;
    d->last_timestamp_ns = now;
    if (d->scene == SCENE_DASHBOARD)
        dashboard_sample_pressure(d);
}

float demo_ease(float x) {
    return x * x * (3.0f - 2.0f * x);
}

int demo_scene_target_at(MdbDemo *d, float x, float y, uint64_t now) {
    if (d->scene == SCENE_GALLERY)
        return gallery_target_at(x, y);
    if (d->scene == SCENE_DASHBOARD)
        return dashboard_target_at(x, y);
    return quotes_target_at(d, x, y, now);
}

void demo_scene_activate_target(MdbDemo *d, int target, uint64_t now) {
    if (d->scene == SCENE_GALLERY)
        gallery_activate(d, target, now);
    else if (d->scene == SCENE_DASHBOARD)
        dashboard_activate(d, target, now);
    else
        quotes_activate(d, target, now);
}

int demo_scene_key_down(MdbDemo *d, int key, uint64_t now) {
    if (d->scene == SCENE_GALLERY)
        return gallery_key_down(d, key, now);
    if (d->scene == SCENE_DASHBOARD)
        return dashboard_key_down(d, key, now);
    return quotes_key_down(d, key, now);
}

void demo_scene_draw(MdbDemo *d, DoodleCanvas *c, uint64_t now) {
    if (d->scene == SCENE_GALLERY)
        gallery_draw(d, c, now);
    else if (d->scene == SCENE_DASHBOARD)
        dashboard_draw(d, c);
    else
        quotes_draw(d, c, now);
}

int demo_scene_apply_capture_state(MdbDemo *d, const char *state) {
    if (d->scene == SCENE_GALLERY)
        return gallery_apply_capture_state(d, state);
    if (d->scene == SCENE_DASHBOARD)
        return dashboard_apply_capture_state(d, state);
    return quotes_apply_capture_state(d, state);
}

int demo_scene_verify(void) {
    return gallery_verify() && dashboard_verify() && quotes_verify();
}

static void on_event(void *data, const BoardEvent *e) {
    MdbDemo *d = (MdbDemo *)data;
    if (!d || !e)
        return;
    if (e->type == BOARD_EVENT_RESIZE || e->type == BOARD_EVENT_SCALE_CHANGED) {
        if (!e->data.resize.width || !e->data.resize.height || e->data.resize.scale <= 0)
            return;
        if (magic_context_resize(d->magic, e->data.resize.width, e->data.resize.height,
                                 e->data.resize.scale) != MAGIC_OK) {
            d->callback_error = 1;
            board_app_request_quit(d->app);
        }
        return;
    }
    if (e->type == BOARD_EVENT_POINTER_MOVE || e->type == BOARD_EVENT_POINTER_DOWN ||
        e->type == BOARD_EVENT_POINTER_UP) {
        BoardSurfaceMetrics m = {sizeof(m), BOARD_ABI_VERSION};
        float sw = 960, sh = 600;
        if (board_surface_query_metrics(board_backend_surface(d->backend), BOARD_ABI_VERSION, &m) ==
            BOARD_OK) {
            sw = m.logical_width;
            sh = m.logical_height;
        }
        const float dw =
            d->scene == SCENE_GALLERY ? 960.0f : (d->scene == SCENE_DASHBOARD ? 800.0f : 432.0f);
        const float dh =
            d->scene == SCENE_GALLERY ? 600.0f : (d->scene == SCENE_DASHBOARD ? 480.0f : 768.0f);
        const DemoViewport viewport = demo_viewport_fit(sw, sh, dw, dh);
        if (viewport.scale <= 0) {
            d->pressed_target = TARGET_NONE;
            d->pointer_valid = 0;
            return;
        }
        d->pointer_x = e->data.pointer.x;
        d->pointer_y = e->data.pointer.y;
        demo_viewport_to_design(&viewport, &d->pointer_x, &d->pointer_y);
        d->pointer_valid = 1;
    }
    if (e->type == BOARD_EVENT_POINTER_CANCEL || e->type == BOARD_EVENT_FOCUS)
        d->pressed_target = TARGET_NONE;
    if (e->type == BOARD_EVENT_POINTER_DOWN && e->data.pointer.button == BOARD_POINTER_BUTTON_LEFT) {
        d->keyboard_focus = 0;
        d->pressed_target = demo_scene_target_at(d, d->pointer_x, d->pointer_y, e->timestamp_ns);
        d->pressed_pointer = e->data.pointer.pointer_id;
    }
    if (e->type == BOARD_EVENT_POINTER_UP && e->data.pointer.pointer_id == d->pressed_pointer) {
        int t = demo_scene_target_at(d, d->pointer_x, d->pointer_y, e->timestamp_ns);
        if (e->data.pointer.button == BOARD_POINTER_BUTTON_LEFT && t == d->pressed_target) {
            demo_scene_activate_target(d, t, e->timestamp_ns);
        }
        d->pressed_target = TARGET_NONE;
    }
    if (e->type == BOARD_EVENT_KEY_DOWN && !e->data.key.repeat) {
        int k = e->data.key.key;
        d->keyboard_focus = 1;
        if (k == 27) {
            if (!demo_scene_key_down(d, k, e->timestamp_ns))
                board_app_request_quit(d->app);
        } else
            (void)demo_scene_key_down(d, k, e->timestamp_ns);
    }
}

static void advance_capture_sequence(MdbDemo *d, uint64_t now) {
    if (!d || !d->capture_sequence)
        return;
    if (!d->capture_sequence_started_ns) {
        d->capture_sequence_started_ns = now;
        return;
    }
    const double elapsed = (double)(now - d->capture_sequence_started_ns) / 1000000000.0;

    // Seconds on the capture timeline. Dispatch the same actions as pointer input.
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

    int seq = d->capture_sequence, step = d->capture_sequence_step;
    if (actions[seq][step].target && elapsed >= actions[seq][step].at) {
        demo_scene_activate_target(d, actions[seq][step].target, now);
        d->capture_sequence_step++;
    }
}

static void on_frame(void *data, uint64_t now, double delta) {
    MdbDemo *d = (MdbDemo *)data;
    (void)delta;
    if (!d || !d->app)
        return;
    if (d->frame_limit)
        now = 1000000000ULL + (uint64_t)d->frame_index * 1000000000ULL / 30;
    demo_advance_clock(d, now);
    advance_capture_sequence(d, now);
    BoardSurfaceMetrics m = {sizeof(m), BOARD_ABI_VERSION};
    if (board_surface_query_metrics(board_backend_surface(d->backend), BOARD_ABI_VERSION, &m) !=
        BOARD_OK) {
        d->callback_error = 1;
        board_app_request_quit(d->app);
        return;
    }
    float sw = m.logical_width, sh = m.logical_height, surface_scale = m.scale;
    if (sw <= 0 || sh <= 0 || surface_scale <= 0)
        return;
    MagicFrame *mf = NULL;
    DoodleCanvas *c = NULL;
    if (magic_context_begin_frame(d->magic, &mf) != MAGIC_OK || !mf) {
        d->callback_error = 1;
        board_app_request_quit(d->app);
        return;
    }
    if (doodle_renderer_begin_frame(d->renderer, mf, &c) != DOODLE_OK || !c) {
        (void)magic_context_discard_frame(d->magic, mf);
        d->callback_error = 1;
        board_app_request_quit(d->app);
        return;
    }
    float design_w = d->scene == SCENE_GALLERY ? 960 : (d->scene == SCENE_DASHBOARD ? 800 : 432);
    float design_h = d->scene == SCENE_GALLERY ? 600 : (d->scene == SCENE_DASHBOARD ? 480 : 768);
    DemoViewport viewport = demo_viewport_fit(sw, sh, design_w, design_h);
    float fit = viewport.scale, ox = viewport.offset_x, oy = viewport.offset_y;
    doodle_canvas_clear(c, demo_color(d->scene == SCENE_DASHBOARD ? NAVY_DARK : PAPER));
    doodle_canvas_save(c);
    doodle_canvas_translate(c, ox * surface_scale, oy * surface_scale);
    doodle_canvas_scale(c, fit * surface_scale, fit * surface_scale);
    doodle_canvas_clip_rect(c, (DoodleRect){0, 0, design_w, design_h});
    demo_scene_draw(d, c, now);
    doodle_canvas_restore(c);
    DoodleResult draw_result = doodle_renderer_end_frame(d->renderer, c);
    if (d->callback_error || draw_result != DOODLE_OK) {
        (void)magic_context_discard_frame(d->magic, mf);
        d->callback_error = 1;
        board_app_request_quit(d->app);
        return;
    }
    if (magic_context_end_frame(d->magic, mf) != MAGIC_OK) {
        d->callback_error = 1;
        board_app_request_quit(d->app);
    }
    if (d->frame_limit && ++d->frame_index >= d->frame_limit)
        board_app_request_quit(d->app);
}

static const char *scene_name(int scene) {
    return scene == SCENE_GALLERY ? "Drawing Gallery"
                                  : (scene == SCENE_DASHBOARD ? "Embedded Dashboard" : "Quotes");
}

static void apply_capture_state(MdbDemo *d) {
    const char *state = getenv("MDB_CAPTURE_STATE");
    if (!state)
        return;
    const char *live = getenv("MDB_CAPTURE_LIVE");
    d->capture_freeze = !(live && strcmp(live, "1") == 0);
    const char *sequence = getenv("MDB_CAPTURE_SEQUENCE");
    if (sequence && strcmp(sequence, "dashboard") == 0 && d->scene == SCENE_DASHBOARD)
        d->capture_sequence = 1;
    else if (sequence && strcmp(sequence, "quotes") == 0 && d->scene == SCENE_QUOTES)
        d->capture_sequence = 2;
    else if (sequence && strcmp(sequence, "gallery") == 0 && d->scene == SCENE_GALLERY)
        d->capture_sequence = 3;
    else if (sequence) {
        fprintf(stderr, "unsupported MDB_CAPTURE_SEQUENCE=%s for scene %d\n", sequence, d->scene);
        d->callback_error = 1;
    }
    if (!demo_scene_apply_capture_state(d, state)) {
        fprintf(stderr, "unknown MDB_CAPTURE_STATE=%s\n", state);
        d->callback_error = 1;
    }
}

int main(int argc, char **argv) {
    if (argc == 2 && strcmp(argv[1], "--verify-fixture") == 0) {
        MdbDemo sample = {0};
        const char *file = "examples/mdb-m4.5/demos/assets/quotes-fixture.txt";
        if (!load_quotes(&sample, file)) {
            fprintf(stderr, "quote fixture rejected\n");
            return 1;
        }
        if (!dashboard_verify_fixture(&sample) || !quotes_verify_fixture(&sample) ||
            !demo_scene_verify())
            return 1;
        puts("fixture: quote values; dashboard steps, history, mode and hit testing; Quotes "
             "dismissal/reversal; Gallery pause/clip/morph passed");
        return 0;
    }
    if (argc < 2 || argc > 3) {
        fprintf(stderr,
                "usage: %s gallery|dashboard|quotes [assets-directory]\n       %s --verify-fixture\n",
                argv[0], argv[0]);
        return 2;
    }
    MdbDemo d = {0};
    const char *assets = argc == 3 ? argv[2] : "examples/mdb-m4.5/demos/assets";
    char png_path[1024], fixture_path[1024], title[96];
    uint8_t *png = NULL;
    uint64_t png_size = 0;
    int code = 1;
    if (strcmp(argv[1], "gallery") == 0)
        d.scene = SCENE_GALLERY;
    else if (strcmp(argv[1], "dashboard") == 0)
        d.scene = SCENE_DASHBOARD;
    else if (strcmp(argv[1], "quotes") == 0)
        d.scene = SCENE_QUOTES;
    else {
        fprintf(stderr, "unknown demo: %s\n", argv[1]);
        return 2;
    }
    d.clip_enabled = 1;
    d.selected_product = -1;
    d.focused_product = 0;
    const char *limit = getenv("MDB_FRAME_LIMIT");
    if (limit) {
        char *end = NULL;
        long count = strtol(limit, &end, 10);
        if (*end || count < 1 || count > 1000000)
            return 2;
        d.frame_limit = (int)count;
    }
    apply_capture_state(&d);
    if (d.callback_error)
        return 2;
    (void)snprintf(png_path, sizeof(png_path), "%s/pixel-landscape.png", assets);
    (void)snprintf(fixture_path, sizeof(fixture_path), "%s/quotes-fixture.txt", assets);
    if (d.scene == SCENE_GALLERY && !read_file(png_path, &png, &png_size)) {
        fprintf(stderr, "cannot read %s\n", png_path);
        goto done;
    }
    if (d.scene == SCENE_QUOTES && !load_quotes(&d, fixture_path)) {
        fprintf(stderr, "cannot load 4x30 quote fixture: %s\n", fixture_path);
        goto done;
    }
    if (!register_fonts(assets)) {
        fprintf(stderr, "Display font registration failed\n");
        goto done;
    }
    (void)snprintf(title, sizeof(title), "MDB %s · C", scene_name(d.scene));
    BoardBackendConfig bc = {
        sizeof(bc),
        BOARD_ABI_VERSION,
        BOARD_BACKEND_SDL2,
        title,
        (uint32_t)(d.scene == SCENE_GALLERY ? 960 : (d.scene == SCENE_DASHBOARD ? 800 : 432)),
        (uint32_t)(d.scene == SCENE_GALLERY ? 600 : (d.scene == SCENE_DASHBOARD ? 480 : 768)),
        1.0f,
        1U,
        BOARD_HOST_MODE_FULLSCREEN_OWNED};
    MagicConfig mc = {sizeof(mc), MAGIC_ABI_VERSION, MAGIC_BACKEND_CPU, 1U};
    DoodleRendererConfig dc = {sizeof(dc), DOODLE_ABI_VERSION, 0};
    if (board_backend_create(&bc, &d.backend) != BOARD_OK ||
        magic_context_create(board_backend_surface(d.backend), &mc, &d.magic) != MAGIC_OK ||
        doodle_renderer_create(doodle_skia_provider(), d.magic, &dc, &d.renderer) != DOODLE_OK ||
        (png && doodle_image_create_png(d.renderer, png, png_size, &d.image) != DOODLE_OK)) {
        fprintf(stderr, "MDB setup failed\n");
        goto done;
    }
    if ((doodle_renderer_capabilities(d.renderer) &
         (DOODLE_RENDERER_CAP_WEIGHTED_TEXT | DOODLE_RENDERER_CAP_FILL_POLYGON)) !=
        (DOODLE_RENDERER_CAP_WEIGHTED_TEXT | DOODLE_RENDERER_CAP_FILL_POLYGON)) {
        fprintf(stderr, "Skia provider lacks M4.5 refinement capabilities\n");
        goto done;
    }
    free(png);
    png = NULL;
    BoardAppCallbacks callbacks = {0};
    callbacks.struct_size = sizeof(callbacks);
    callbacks.abi_version = BOARD_ABI_VERSION;
    callbacks.on_event = on_event;
    callbacks.on_frame = on_frame;
    BoardAppConfig ac = {0};
    ac.struct_size = sizeof(ac);
    ac.abi_version = BOARD_ABI_VERSION;
    ac.backend = d.backend;
    ac.callbacks = callbacks;
    ac.user_data = &d;
    if (board_app_create(&ac, &d.app) != BOARD_OK || board_app_start(d.app) != BOARD_OK) {
        fprintf(stderr, "Board app start failed\n");
        goto done;
    }
    printf("%s — Esc exits\n", title);
    if (board_app_run(d.app) != BOARD_OK || d.callback_error) {
        fprintf(stderr, "MDB render failed\n");
        goto done;
    }
    code = 0;
done:
    if (d.app)
        board_app_destroy(d.app);
    if (d.image)
        doodle_image_release(d.image);
    release_text(&d);
    if (d.renderer)
        doodle_renderer_destroy(d.renderer);
    if (d.magic)
        magic_context_destroy(d.magic);
    if (d.backend)
        board_backend_destroy(d.backend);
    free(png);
    return code;
}
