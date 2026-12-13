/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include "demo.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

enum {
    GALLERY_TAB_COUNT = 5,
    GALLERY_ARC_STEPS = 48,
    GALLERY_ARC_POINTS = (GALLERY_ARC_STEPS + 1) * 2,
    GALLERY_SECTOR_POINTS = 42,
    GALLERY_DASH_COUNT = 20,
    GALLERY_CUTOUT_POINTS = 28
};

static const float gallery_tab_centers[GALLERY_TAB_COUNT] = {79, 185, 288, 397, 490};
static const float gallery_tab_widths[GALLERY_TAB_COUNT] = {98, 74, 96, 88, 60};
static const char *const gallery_tab_labels[GALLERY_TAB_COUNT] = {
    "Drawing", "Shapes", "Transforms", "Clipping", "Image"
};
static const char *const gallery_capture_phases[] = {
    "gallery-0", "gallery-0.5", "gallery-1", "gallery-1.5", "gallery-2",
    "gallery-2.5", "gallery-3", "gallery-3.5", "gallery-4"
};

static int gallery_geometry_ready;
static DoodlePoint white_square_ring[RING_POINTS];
static DoodlePoint gold_square_ring[RING_POINTS];
static DoodlePoint pill_ring[RING_POINTS];
static DoodlePoint card_rings[3][RING_POINTS];
static DoodlePoint card_focus_rings[3][RING_POINTS];
static DoodlePoint transform_focus_ring[RING_POINTS];
static DoodlePoint annular_bands[3][GALLERY_ARC_POINTS];
static DoodlePoint mint_sector[GALLERY_SECTOR_POINTS];
static DoodlePoint dashed_arc_segments[GALLERY_DASH_COUNT][2];
static DoodlePoint clipped_shape[GALLERY_CUTOUT_POINTS];

static const float card_x[3] = {26, 363, 660};
static const float card_y = 461;
static const float card_w[3] = {316, 275, 274};
static float gallery_smooth(float x) {
    return x*x*(3.0f-2.0f*x);
}

static float gallery_radius(double time) {
    float phase = (float)fmod(time, 4.0);
    if (phase < 0.0f) phase += 4.0f;
    float from, to, local;
    if (phase < 1.0f) { from = 0.50f; to = 0.22f; local = phase; }
    else if (phase < 2.0f) { from = 0.22f; to = 0.0f; local = phase - 1.0f; }
    else if (phase < 3.0f) { from = 0.0f; to = 0.22f; local = phase - 2.0f; }
    else { from = 0.22f; to = 0.50f; local = phase - 3.0f; }
    return from + (to - from) * gallery_smooth(local);
}

static void gallery_initialize_geometry(void) {
    if (gallery_geometry_ready) return;
    make_ring(white_square_ring, 128, 128, 18, 7);
    make_ring(gold_square_ring, 69, 69, 0, 5);
    make_ring(pill_ring, 82, 30, 15, 2.5f);
    for (int i = 0; i < 3; ++i) make_ring(card_rings[i], card_w[i], 122, 12, 1.5f);
    for (int i = 0; i < 3; ++i) make_ring(card_focus_rings[i], card_w[i], 122, 12, 3);
    make_ring(transform_focus_ring, 196, 196, 20, 3);

    static const float outer_radius[3] = {188, 144, 100};
    for (int band = 0; band < 3; ++band) {
        const float inner_radius = outer_radius[band] - 32.0f;
        for (int i = 0; i <= GALLERY_ARC_STEPS; ++i) {
            const double angle = (3.14159265358979323846 +
                3.14159265358979323846 * (double)i / GALLERY_ARC_STEPS);
            const int reverse = GALLERY_ARC_STEPS - i;
            const double reverse_angle = (3.14159265358979323846 +
                3.14159265358979323846 * (double)reverse / GALLERY_ARC_STEPS);
            annular_bands[band][i] = (DoodlePoint){
                864.0f + (float)cos(angle) * outer_radius[band],
                474.0f + (float)sin(angle) * outer_radius[band]
            };
            annular_bands[band][GALLERY_ARC_STEPS + 1 + i] = (DoodlePoint){
                864.0f + (float)cos(reverse_angle) * inner_radius,
                474.0f + (float)sin(reverse_angle) * inner_radius
            };
        }
    }

    mint_sector[0] = (DoodlePoint){503,317};
    for (int i=0; i<=40; ++i) {
        double angle = (-11.0 + 113.0 * i / 40) * 3.141592653589793 / 180;
        mint_sector[1+i] = (DoodlePoint){534 + 85*cos(angle), 304 + 85*sin(angle)};
    }
    // A rectangular sample with a quarter-circle removed at its top right.
    clipped_shape[0] = (DoodlePoint){515,499};
    for (int i=0; i<=24; ++i) {
        double angle = i * 3.141592653589793 / 48;
        clipped_shape[i+1] = (DoodlePoint){606 - 31*cos(angle), 499 + 31*sin(angle)};
    }
    clipped_shape[26] = (DoodlePoint){606,563};
    clipped_shape[27] = (DoodlePoint){515,563};

    for (int i = 0; i < GALLERY_DASH_COUNT; ++i) {
        const float start = (-33.0f + 8.7f * (float)i) * 0.01745329251994329577f;
        const float end = fminf(-33.0f + 8.7f * (float)i + 4.5f, 143.0f) *
                          0.01745329251994329577f;
        dashed_arc_segments[i][0] = (DoodlePoint){533 + cosf(start) * 123, 283 + sinf(start) * 123};
        dashed_arc_segments[i][1] = (DoodlePoint){533 + cosf(end) * 123, 283 + sinf(end) * 123};
    }

    gallery_geometry_ready = 1;
}

static void gallery_polygon(MdbDemo *d, DoodleCanvas *c,
                            const DoodlePoint *points, uint32_t count, uint32_t color) {
    if (doodle_canvas_fill_polygon(c, points, count, demo_color(color)) != DOODLE_OK)
        d->callback_error = 1;
}

static void gallery_ring(MdbDemo *d, DoodleCanvas *c, const DoodlePoint *points,
                         float x, float y, float degrees, uint32_t color) {
    doodle_canvas_save(c);
    doodle_canvas_translate(c, x, y);
    if (degrees != 0.0f) doodle_canvas_rotate(c, degrees);
    gallery_polygon(d, c, points, RING_POINTS, color);
    doodle_canvas_restore(c);
}

static void gallery_draw_annular_bands(MdbDemo *d, DoodleCanvas *c) {
    static const uint32_t colors[3] = {MINT, GOLD, CORAL};
    doodle_canvas_save(c);
    doodle_canvas_clip_rect(c, (DoodleRect){26, 85, d->clip_enabled ? 847 : 908, 357});
    for (int band = 0; band < 3; ++band)
        gallery_polygon(d, c, annular_bands[band], GALLERY_ARC_POINTS, colors[band]);
    doodle_canvas_restore(c);
}

static void gallery_draw_tabs(MdbDemo *d, DoodleCanvas *c) {
    line(c, 26, 70, 934, 70, 1.2f, 0xFFD5CFC3);
    for (int i = 0; i < GALLERY_TAB_COUNT; ++i) {
        const float center_x = gallery_tab_centers[i];
        const int active = d->gallery_tab == i;
        if (active) round_rect(c, center_x - gallery_tab_widths[i] / 2.0f, 37,
                               gallery_tab_widths[i], 28, 14, NAVY);
        const uint32_t ink = active ? WHITE : NAVY;
        const float width = face_advance(d, gallery_tab_labels[i], BOLD, 15);
        face_label(d, c, gallery_tab_labels[i], center_x - width / 2.0f,
                   56, 15, ink, BOLD);
    }
}

static void gallery_draw_arc(DoodleCanvas *c) {
    for (int i = 0; i < GALLERY_DASH_COUNT; ++i)
        line(c, dashed_arc_segments[i][0].x, dashed_arc_segments[i][0].y,
             dashed_arc_segments[i][1].x, dashed_arc_segments[i][1].y, 3.5f, PAPER);
}

static void gallery_draw_stripes(MdbDemo *d, DoodleCanvas *c) {
    // Establish diagonal clips, then restore the drawing axes inside each
    // clip. Both silhouettes determine the exact ends of every stripe.
    circle(c, 448, 531, 35.5f, WHITE);
    gallery_polygon(d, c, clipped_shape, GALLERY_CUTOUT_POINTS, WHITE);
    for (int i=-3; i<=3; ++i) {
        doodle_canvas_save(c);
        doodle_canvas_translate(c, 448, 531);
        doodle_canvas_rotate(c, 45);
        doodle_canvas_clip_rect(c, (DoodleRect){i*13.0f-3.25f,-40,6.5f,80});
        circle(c, 0, 0, 35.5f, 0xFF39B89D);
        doodle_canvas_restore(c);
    }
    for (int i=-5; i<=5; ++i) {
        doodle_canvas_save(c);
        doodle_canvas_translate(c, 560, 531);
        doodle_canvas_rotate(c, 45);
        doodle_canvas_clip_rect(c, (DoodleRect){i*11.5f-3,-60,6,120});
        doodle_canvas_rotate(c, -45);
        doodle_canvas_translate(c, -560, -531);
        gallery_polygon(d, c, clipped_shape, GALLERY_CUTOUT_POINTS, NAVY);
        doodle_canvas_restore(c);
    }
}

static void gallery_draw_card(MdbDemo *d, DoodleCanvas *c, int index,
                              float x, float y, float w, const char *title) {
    const int selected_tab = index == 0 ? 1 : index == 1 ? 3 : 4;
    const int selected = d->gallery_tab == selected_tab;
    round_rect(c, x, y, w, 122, 12, selected ? 0xFFFFF2DB : CARD);
    gallery_ring(d, c, selected ? card_focus_rings[index] : card_rings[index],
                 x + w / 2, y + 61, 0, selected ? NAVY : 0xFFCDC7BA);
    bold_label(d, c, title, x + 16, y + 26, 18, NAVY);
}

void gallery_draw(MdbDemo *d, DoodleCanvas *c, uint64_t now) {
    const float phase = (float)fmod(d->seconds, 4.0);
    const float corner_fraction = gallery_radius(d->seconds);
    (void)now;
    gallery_initialize_geometry();

    rect(c, 0, 0, 960, 600, PAPER);
    bold_label(d, c, "Magic Doodle Board", 26, 21, 14, NAVY);
    gallery_draw_tabs(d, c);
    round_rect(c, 686, 8, 128, 28, 14, d->clip_enabled ? NAVY : MUTED);
    const char *clip_label = d->clip_enabled ? "Clip: On" : "Clip: Off";
    face_label(d, c, clip_label, 750 - face_advance(d, clip_label, BOLD, 16) / 2,
               28, 16, WHITE, BOLD);
    round_rect(c, 826, 8, 108, 28, 14, d->paused ? GOLD : CORAL);
    const char *pause_label = d->paused ? "Resume" : "Pause";
    face_label(d, c, pause_label, 880 - face_advance(d, pause_label, BOLD, 16) / 2,
               28, 16, NAVY, BOLD);

    round_rect(c, 26, 85, 908, 357, 13, NAVY);
    doodle_canvas_save(c);
    doodle_canvas_clip_rect(c, (DoodleRect){26, 85, 908, 357});
    gallery_draw_annular_bands(d, c);

    heavy_label(d, c, "Magic", 60, 158, 60, WHITE);
    face_label(d, c, "Doodle", 60, 217, 60, GOLD, ITALIC);
    heavy_label(d, c, "Board", 60, 275, 60, WHITE);
    round_rect(c, 61, 300, 253, 39, 19.5f, CORAL);
    round_rect(c, 65, 357, 213, 18, 9, MINT);
    round_rect(c, 65, 389, 178, 18, 9, MINT);
    line(c, 307, 159, 367, 99, 5, GOLD);
    line(c, 319, 171, 379, 111, 5, GOLD);

    doodle_canvas_save(c);
    doodle_canvas_translate(c, 458, 218);
    doodle_canvas_rotate(c, 16.0f + phase * 90.0f);
    round_rect(c, -88, -88, 176, 176, corner_fraction * 176, GOLD);
    doodle_canvas_restore(c);
    doodle_canvas_save(c);
    doodle_canvas_translate(c, 560, 183);
    doodle_canvas_rotate(c, 26);
    round_rect(c, -62, -62, 124, 124, 0, 0xDDF1806A);
    doodle_canvas_restore(c);
    gallery_polygon(d, c, mint_sector, GALLERY_SECTOR_POINTS, MINT);

    gallery_ring(d, c, white_square_ring, 398, 246, -15, WHITE);
    gallery_ring(d, c, gold_square_ring, 512, 311, 20, 0xFFDA9D33);
    gallery_draw_arc(c);
    if (d->gallery_tab == 2)
        gallery_ring(d, c, transform_focus_ring, 458, 218, 16.0f + phase * 90.0f, 0xFFDA9D33);

    DoodlePoint triangle[3] = {{314, 417}, {362, 335}, {392, 394}};
    gallery_polygon(d, c, triangle, 3, CORAL);
    circle(c, 437, 399, 20, MINT);
    if (d->image && doodle_canvas_draw_image(c, d->image,
            (DoodleRect){686, 112, 148, 148}, DOODLE_IMAGE_SAMPLING_NEAREST) != DOODLE_OK)
        d->callback_error = 1;
    for (int i = 0; i <= 8; ++i) {
        const float step = 148.0f / 8.0f;
        line(c, 686 + i * step, 112, 686 + i * step, 260, 1, 0xAA203960);
        line(c, 686, 112 + i * step, 834, 112 + i * step, 1, 0xAA203960);
    }
    doodle_canvas_restore(c);
    if (d->clip_enabled) rect(c, 873, 180, 61, 178, PAPER);

    gallery_draw_card(d, c, 0, card_x[0], card_y, card_w[0], "Shapes");
    round_rect(c, 43, 505, 56, 56, 10, CORAL);
    circle(c, 133, 533, 28, GOLD);
    DoodlePoint triangle_icon[3] = {{177, 560}, {205, 506}, {233, 560}};
    gallery_polygon(d, c, triangle_icon, 3, MINT);
    gallery_ring(d, c, pill_ring, 290, 533, 0, NAVY);

    gallery_draw_card(d, c, 1, card_x[1], card_y, card_w[1], "Clipping");
    gallery_draw_stripes(d, c);

    gallery_draw_card(d, c, 2, card_x[2], card_y, card_w[2], "Image");
    if (d->image && doodle_canvas_draw_image(c, d->image,
            (DoodleRect){741, 488, 84, 84}, DOODLE_IMAGE_SAMPLING_NEAREST) != DOODLE_OK)
        d->callback_error = 1;
    for (int i = 0; i <= 8; ++i) {
        const float step = 84.0f / 8.0f;
        line(c, 741 + i * step, 488, 741 + i * step, 572, 1, 0xAA203960);
        line(c, 741, 488 + i * step, 825, 488 + i * step, 1, 0xAA203960);
    }
}

int gallery_target_at(float x, float y) {
    for (int i = 0; i < GALLERY_TAB_COUNT; ++i)
        if (demo_inside(x, y, gallery_tab_centers[i] - gallery_tab_widths[i] / 2.0f,
                        35, gallery_tab_widths[i], 34))
            return GALLERY_TARGET_TAB + i;
    if (demo_inside(x, y, 686, 4, 128, 40)) return GALLERY_TARGET_CLIP;
    if (demo_inside(x, y, 826, 4, 108, 40)) return GALLERY_TARGET_PAUSE;
    return TARGET_NONE;
}

void gallery_activate(MdbDemo *d, int target, uint64_t now) {
    if (target >= GALLERY_TARGET_TAB && target < GALLERY_TARGET_TAB + GALLERY_TAB_COUNT)
        d->gallery_tab = target - GALLERY_TARGET_TAB;
    else if (target == GALLERY_TARGET_CLIP)
        d->clip_enabled = !d->clip_enabled;
    else if (target == GALLERY_TARGET_PAUSE) {
        demo_advance_clock(d, now);
        d->paused = !d->paused;
    }
}

int gallery_key_down(MdbDemo *d, int key, uint64_t now) {
    if (key == 'c' || key == 'C') { d->clip_enabled = !d->clip_enabled; return 1; }
    if (key == 32) { demo_advance_clock(d, now); d->paused = !d->paused; return 1; }
    return 0;
}

int gallery_apply_capture_state(MdbDemo *d, const char *state) {
    if (!strcmp(state, "gallery")) state = "gallery-0";
    for (int i = 0; i <= 8; ++i)
        if (!strcmp(state, gallery_capture_phases[i])) { d->seconds = i * 0.5; return 1; }
    if (!strcmp(state, "gallery-clip-off")) { d->seconds = 2; d->clip_enabled = 0; return 1; }
    return 0;
}

int gallery_verify(void) {
#define CHECK(condition, message) do { if (!(condition)) { fprintf(stderr, "interaction verification failed: %s\n", message); return 0; } } while (0)
    const uint64_t start = 1000000000ULL;
    MdbDemo gallery = {0};
    gallery.scene = SCENE_GALLERY;
    gallery.clip_enabled = 1;
    gallery.seconds = 1.75;
    gallery.last_timestamp_ns = start;
    CHECK(gallery.gallery_tab == 0, "Drawing is the default Gallery tab");
    for (int i = 0; i < GALLERY_TAB_COUNT; ++i) {
        const int target = gallery_target_at(gallery_tab_centers[i], 51);
        CHECK(target == GALLERY_TARGET_TAB + i, "each Gallery tab has its own hit target");
        gallery_activate(&gallery, target, start);
        CHECK(gallery.gallery_tab == i, "Gallery tab selection updates the focused component");
    }
    const int clip_on = gallery_target_at(700, 20);
    const int pause_on = gallery_target_at(850, 20);
    gallery.clip_enabled = 0;
    CHECK(clip_on == GALLERY_TARGET_CLIP && pause_on == GALLERY_TARGET_PAUSE &&
          gallery_target_at(700, 20) == clip_on && gallery_target_at(850, 20) == pause_on &&
          gallery_target_at(700, 35) == clip_on && gallery_target_at(850, 35) == pause_on,
          "clip-off leaves Gallery controls in place");
    gallery.clip_enabled = 1;
    gallery_activate(&gallery, GALLERY_TARGET_CLIP, start);
    CHECK(!gallery.clip_enabled, "Gallery clip target disables the artwork mask");
    gallery_activate(&gallery, GALLERY_TARGET_CLIP, start);
    CHECK(gallery.clip_enabled, "Gallery clip target restores the artwork mask");

    gallery_activate(&gallery, GALLERY_TARGET_PAUSE, start);
    CHECK(gallery.paused && fabs(gallery.seconds - 1.75) < 0.001,
          "Gallery pause freezes current phase");
    demo_advance_clock(&gallery, start + 4000000000ULL);
    CHECK(fabs(gallery.seconds - 1.75) < 0.001, "Gallery remains frozen while paused");
    gallery_activate(&gallery, GALLERY_TARGET_PAUSE, start + 4000000000ULL);
    demo_advance_clock(&gallery, start + 4500000000ULL);
    CHECK(!gallery.paused && fabs(gallery.seconds - 2.25) < 0.001,
          "Gallery resumes from frozen phase");

    const DemoViewport resized = demo_viewport_fit(1280, 1024, 960, 600);
    float resized_x = resized.offset_x + gallery_tab_centers[2] * resized.scale;
    float resized_y = resized.offset_y + 51 * resized.scale;
    demo_viewport_to_design(&resized, &resized_x, &resized_y);
    CHECK(resized.scale > 0 && gallery_target_at(resized_x, resized_y) == GALLERY_TARGET_TAB + 2,
          "resized viewport keeps Gallery navigation aligned");

    CHECK(fabsf(gallery_radius(0.0) - 0.5f) < 0.001f &&
          fabsf(gallery_radius(1.0) - 0.22f) < 0.001f &&
          fabsf(gallery_radius(2.0)) < 0.001f &&
          fabsf(gallery_radius(3.0) - 0.22f) < 0.001f &&
          fabsf(gallery_radius(4.0) - 0.5f) < 0.001f &&
          fabsf(gallery_radius(0.5) - gallery_radius(4.5)) < 0.001f,
          "Gallery square cycle eases smoothly and repeats every four seconds");
#undef CHECK
    return 1;
}
