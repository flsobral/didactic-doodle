/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include "demo.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define DASH_CORAL UINT32_C(0xFFFC7B6F)
#define DASH_GOLD UINT32_C(0xFFF9C05C)
#define DASH_MINT UINT32_C(0xFF6DE7BE)
#define DASH_SCALE_MINT UINT32_C(0xFF79FAC3)
#define DASH_SCALE_GOLD UINT32_C(0xFFFBBD20)
#define DASH_CARD UINT32_C(0xFF153150)
#define DASH_AREA UINT32_C(0xFF26646A)

static const float dashboard_temperatures[] = {22, 24, 26, 29, 27, 25, 23};
static const float dashboard_loads[] = {18, 34, 48, 62, 55, 30, 22};

static float dashboard_pressure_at(const MdbDemo *d, double t) {
    static const float normal[5] = {3.2f, 6.4f, 9.2f, 5.4f, 1.8f};
    static const float test[5] = {0.0f, 4.0f, 6.4f, 8.0f, 12.0f};
    const float *sequence = d->test_mode ? test : normal;
    t -= d->mode_start;
    if (t <= 0.0) return d->mode_pressure;

    const int step = (int)floor(t / 2.0);
    const float phase = (float)fmod(t, 2.0);
    const float target = sequence[step % 5];
    const float from = step == 0 ? d->mode_pressure : sequence[(step - 1) % 5];
    if (phase >= 0.65f) return target;
    return from + (target - from) * demo_ease(phase / 0.65f);
}

void dashboard_sample_pressure(MdbDemo *d) {
    const uint64_t current = (uint64_t)(d->seconds * 2.0);
    if (current <= d->last_sample) return;
    d->chart_count = 0;
    if (current - d->last_sample >= HISTORY_SAMPLES)
        d->last_sample = current - HISTORY_SAMPLES;
    while (d->last_sample < current) {
        const uint64_t sample = ++d->last_sample;
        d->history[sample % HISTORY_SAMPLES] = dashboard_pressure_at(d, (double)sample / 2.0);
    }
}

static void dashboard_toggle_mode(MdbDemo *d, uint64_t now) {
    demo_advance_clock(d, now);
    d->mode_pressure = dashboard_pressure_at(d, d->seconds);
    d->mode_start = d->seconds;
    d->test_mode = !d->test_mode;
}

static void dashboard_reset(MdbDemo *d, uint64_t now) {
    d->seconds = 0;
    d->last_timestamp_ns = now;
    d->mode_start = 0;
    d->mode_pressure = 0;
    d->last_sample = 0;
    d->chart_count = 0;
    memset(d->history, 0, sizeof(d->history));
}

static float dashboard_slow_value(double t, const float *values, int count) {
    const int step = (int)floor(t / 5.0);
    const float phase = (float)fmod(t, 5.0);
    const float a = values[step % count];
    const float b = values[(step + 1) % count];
    const float p = fminf(1.0f, phase / 1.0f);
    return a + (b - a) * demo_ease(p);
}

static int dashboard_pressure_tenths(float value) {
    return (int)floorf(fminf(12.0f, fmaxf(0.0f, value)) * 10.0f + 0.5f);
}

static const char *dashboard_integer_text(int value) {
    static char text[100][3];
    static int initialized;
    if (!initialized) {
        for (int i = 0; i < 100; ++i) (void)snprintf(text[i], sizeof(text[i]), "%d", i);
        initialized = 1;
    }
    if (value < 0) value = 0;
    if (value > 99) value = 99;
    return text[value];
}

static const char *dashboard_pressure_text(int tenths) {
    static char text[121][6];
    static int initialized;
    if (!initialized) {
        for (int i = 0; i <= 120; ++i)
            (void)snprintf(text[i], sizeof(text[i]), "%d.%d", i / 10, i % 10);
        initialized = 1;
    }
    if (tenths < 0) tenths = 0;
    if (tenths > 120) tenths = 120;
    return text[tenths];
}

static int dashboard_slow_integer(double t, const float *values, int count) {
    return (int)floorf(dashboard_slow_value(t, values, count) + 0.5f);
}

static void dashboard_draw_reading(MdbDemo *d, DoodleCanvas *c, int value,
                                   const char *unit, float baseline, uint32_t color,
                                   uint32_t unit_color) {
    const float number_size = 50.0f;
    const float unit_size = 30.0f;
    const char *number = dashboard_integer_text(value);
    const float number_width = face_advance(d, number, BOLD, number_size);
    const float unit_width = face_advance(d, unit, BOLD, unit_size);
    const float x = 770.0f - number_width - 6.0f - unit_width;
    bold_label(d, c, number, x, baseline, number_size, color);
    bold_label(d, c, unit, x + number_width + 6.0f, baseline - 6.0f,
               unit_size, unit_color);
}

static void dashboard_draw_gauge(MdbDemo *d, DoodleCanvas *c, float value) {
    const float cx = 201.0f;
    const float cy = 233.0f;
    const float radius = 155.0f;
    const int tenths = dashboard_pressure_tenths(value);
    const int lit = tenths / 4;

    for (int i = 0; i < 30; ++i) {
        const float degrees = 135.0f + (float)i * 270.0f / 29.0f;
        const uint32_t active = i < 10 ? DASH_SCALE_MINT :
                                i < 20 ? DASH_SCALE_GOLD : DASH_CORAL;
        const uint32_t dim = i < 10 ? 0xFF3D716C :
                             i < 20 ? 0xFF76643E : 0xFFB05958;
        doodle_canvas_save(c);
        doodle_canvas_translate(c, cx, cy);
        doodle_canvas_rotate(c, degrees);
        round_rect(c, radius - 14.0f, -6.0f, 28.0f, 12.0f, 4.0f,
                   i < lit ? active : dim);
        doodle_canvas_restore(c);
    }

    for (int k = 0; k <= 6; ++k) {
        const float angle = (135.0f + (float)k * 45.0f) * 0.01745329252f;
        const float label_x = cx + cosf(angle) * 112.0f;
        const float label_y = cy + sinf(angle) * 112.0f + 7.0f;
        centered_bold(d, c, dashboard_integer_text(k * 2), label_x, label_y,
                      20.5f, WHITE);
    }

    const char *pressure = dashboard_pressure_text(tenths);
    float value_size = 82.0f;
    const float value_width = face_advance(d, pressure, BOLD, value_size);
    if (value_width > 130.0f) value_size *= 130.0f / value_width;
    centered_bold(d, c, pressure, cx, 251.0f, value_size, DASH_MINT);
    centered_bold(d, c, "bar", cx, 284.0f, 28.0f, WHITE);
}

static float dashboard_history_value(const MdbDemo *d, uint64_t tick) {
    return d->history[tick % HISTORY_SAMPLES];
}

static float dashboard_catmull_rom(float p0, float p1, float p2, float p3, float t) {
    const float t2 = t * t;
    const float t3 = t2 * t;
    return 0.5f * ((2.0f * p1) + (-p0 + p2) * t +
                   (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t2 +
                   (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t3);
}

static float dashboard_smooth_pressure(float p0, float p1, float p2, float p3, float t) {
    const float low = fminf(p1, p2);
    const float high = fmaxf(p1, p2);
    return fminf(high, fmaxf(low, dashboard_catmull_rom(p0, p1, p2, p3, t)));
}

static DoodlePoint dashboard_chart_point(float sample, float pressure) {
    return (DoodlePoint){422.0f + sample * 348.0f / 60.0f,
                         355.0f - pressure * 6.5f};
}

static void dashboard_build_history(MdbDemo *d) {
    const uint64_t last = d->last_sample;
    const uint64_t first = last >= HISTORY_SAMPLES - 1 ?
                           last - (HISTORY_SAMPLES - 1) : 0;
    DoodlePoint *area = d->chart_area, *stroke = d->chart_stroke;
    int count = 0;
    area[count++] = (DoodlePoint){422.0f, 355.0f};

    DoodlePoint point = dashboard_chart_point(0.0f, dashboard_history_value(d, first));
    area[count++] = point;
    for (uint64_t tick = first; tick < last; ++tick) {
        const float p0 = tick > first ? dashboard_history_value(d, tick - 1) :
                         dashboard_history_value(d, tick);
        const float p1 = dashboard_history_value(d, tick);
        const float p2 = dashboard_history_value(d, tick + 1);
        const float p3 = tick + 2 <= last ? dashboard_history_value(d, tick + 2) : p2;
        for (int step = 1; step <= 4; ++step) {
            const float t = (float)step / 4.0f;
            const float sample = (float)(tick - first) + t;
            const float pressure = dashboard_smooth_pressure(p0, p1, p2, p3, t);
            point = dashboard_chart_point(sample, pressure);
            area[count++] = point;
        }
    }
    area[count++] = (DoodlePoint){422.0f + (float)(last - first) * 348.0f / 60.0f,
                                   355.0f};

    d->chart_count = count;
    const int curve_count = count - 2;
    for (int i = 0; i < curve_count; ++i) {
        const DoodlePoint point = area[i + 1];
        const DoodlePoint before = area[i == 0 ? 1 : i];
        const DoodlePoint after = area[i + 1 == curve_count ? i + 1 : i + 2];
        const float dx = after.x - before.x;
        const float dy = after.y - before.y;
        const float length = fmaxf(0.001f, hypotf(dx, dy));
        const float nx = -dy * 1.5f / length;
        const float ny = dx * 1.5f / length;
        stroke[i] = (DoodlePoint){point.x + nx, point.y + ny};
        stroke[curve_count * 2 - 1 - i] = (DoodlePoint){point.x - nx, point.y - ny};
    }
}

// Rebuild only on a new 500 ms sample. Resize changes the canvas transform.
static void dashboard_draw_history(MdbDemo *d, DoodleCanvas *c) {
    if (d->last_sample == 0) return;
    if (!d->chart_count) dashboard_build_history(d);
    doodle_canvas_save(c);
    doodle_canvas_clip_rect(c, (DoodleRect){422.0f, 277.0f, 348.0f, 78.0f});
    const uint32_t count = (uint32_t)d->chart_count;
    if (doodle_canvas_fill_polygon(c, d->chart_area, count, demo_color(DASH_AREA)) != DOODLE_OK ||
        doodle_canvas_fill_polygon(c, d->chart_stroke, (count - 2) * 2,
                                   demo_color(DASH_MINT)) != DOODLE_OK)
        d->callback_error = 1;
    doodle_canvas_restore(c);
}

void dashboard_draw(MdbDemo *d, DoodleCanvas *c) {
    const float value = dashboard_pressure_at(d, d->seconds);
    const int temperature = dashboard_slow_integer(d->seconds, dashboard_temperatures,
                                                    (int)(sizeof(dashboard_temperatures) /
                                                          sizeof(dashboard_temperatures[0])));
    const int load = dashboard_slow_integer(d->seconds, dashboard_loads,
                                            (int)(sizeof(dashboard_loads) /
                                                  sizeof(dashboard_loads[0])));

    rect(c, 0, 0, 800, 480, NAVY_DARK);
    centered_bold(d, c, "Embedded Dashboard", 400.0f, 36.0f, 33.5f, WHITE);
    rect(c, 0, 49, 800, 4, DASH_CORAL);

    round_rect(c, 404, 68, 384, 73, 12, DASH_CARD);
    bold_label(d, c, "Temperature", 422, 114, 24, WHITE);
    line(c, 624, 82, 624, 127, 2, 0xFF8BC4E8);
    dashboard_draw_reading(d, c, temperature, "°C", 121, DASH_SCALE_GOLD, WHITE);

    round_rect(c, 404, 151, 384, 73, 12, DASH_CARD);
    bold_label(d, c, "Load", 422, 197, 24, WHITE);
    line(c, 624, 165, 624, 210, 2, 0xFF8BC4E8);
    dashboard_draw_reading(d, c, load, "%", 204, DASH_SCALE_MINT, DASH_SCALE_MINT);

    round_rect(c, 404, 235, 384, 137, 12, DASH_CARD);
    bold_label(d, c, "Last 30 s", 422, 263, 21, WHITE);
    const char *mode = d->test_mode ? "TEST MODE" : "NORMAL MODE";
    bold_label(d, c, mode, 770 - face_advance(d, mode, BOLD, 12.5f),
               263, 12.5f, DASH_MINT);
    dashboard_draw_history(d, c);
    line(c, 422, 355, 770, 355, 2, PALE);
    line(c, 422, 277, 422, 355, 2, PALE);

    dashboard_draw_gauge(d, c, value);
    round_rect(c, 12, 398, 252, 68, 12, DASH_CORAL);
    round_rect(c, 274, 398, 252, 68, 12, DASH_GOLD);
    round_rect(c, 536, 398, 252, 68, 12, DASH_MINT);
    centered_bold(d, c, d->paused ? "Resume" : "Pause", 138, 445, 37, WHITE);
    centered_bold(d, c, "Mode", 400, 445, 37, NAVY_DARK);
    centered_bold(d, c, "Reset", 662, 445, 37, NAVY_DARK);
}

int dashboard_target_at(float x, float y) {
    if (demo_inside(x, y, 12, 398, 252, 68)) return DASH_TARGET_PAUSE;
    if (demo_inside(x, y, 274, 398, 252, 68)) return DASH_TARGET_MODE;
    if (demo_inside(x, y, 536, 398, 252, 68)) return DASH_TARGET_RESET;
    return TARGET_NONE;
}

void dashboard_activate(MdbDemo *d, int target, uint64_t now) {
    if (target == DASH_TARGET_PAUSE) {
        demo_advance_clock(d, now);
        d->paused = !d->paused;
    } else if (target == DASH_TARGET_MODE) {
        dashboard_toggle_mode(d, now);
    } else if (target == DASH_TARGET_RESET) {
        dashboard_reset(d, now);
    }
}

int dashboard_key_down(MdbDemo *d, int key, uint64_t now) {
    if (key == 32 || key == 'm' || key == 'M' || key == 'r' || key == 'R') {
        if (key == 32) {
            demo_advance_clock(d, now);
            d->paused = !d->paused;
        } else if (key == 'm' || key == 'M') {
            dashboard_toggle_mode(d, now);
        } else {
            dashboard_reset(d, now);
        }
        return 1;
    }
    return 0;
}

static void dashboard_set_capture_time(MdbDemo *d, double seconds, int paused) {
    dashboard_reset(d, 0);
    d->seconds = seconds;
    d->paused = paused;
    d->test_mode = 0;
}

int dashboard_apply_capture_state(MdbDemo *d, const char *state) {
    if (strcmp(state, "dashboard-0") == 0) {
        dashboard_set_capture_time(d, 0, 0);
    } else if (strcmp(state, "dashboard-33") == 0) {
        dashboard_set_capture_time(d, 33, 0);
    } else if (strcmp(state, "dashboard-red") == 0) {
        dashboard_set_capture_time(d, 35, 0);
    } else if (strcmp(state, "dashboard-paused") == 0) {
        dashboard_set_capture_time(d, 33, 1);
    } else if (strcmp(state, "dashboard-reset-paused") == 0) {
        dashboard_set_capture_time(d, 0, 1);
    } else {
        return 0;
    }
    return 1;
}

int dashboard_verify_fixture(MdbDemo *d) {
    static const float expected[5] = {0, 4, 6.4f, 8, 12};
    for (int i = 0; i < 5; ++i) {
        d->test_mode = 1;
        const float got = dashboard_pressure_at(d, 0.65 + 2.0 * i);
        const int lit = dashboard_pressure_tenths(got) / 4;
        const int want = (int)(expected[i] * 2.5f);
        if (fabsf(got - expected[i]) > 0.001f || lit != want) return 0;
    }
    if (fabsf(dashboard_smooth_pressure(0, 5, 5, 0, 0.25f) - 5.0f) > 0.001f ||
        fabsf(dashboard_smooth_pressure(0, 5, 5, 0, 0.5f) - 5.0f) > 0.001f ||
        fabsf(dashboard_smooth_pressure(0, 5, 5, 0, 0.75f) - 5.0f) > 0.001f)
        return 0;
    return dashboard_pressure_tenths(6.34f) / 4 == 15 &&
           dashboard_pressure_tenths(6.36f) == 64 &&
           dashboard_pressure_tenths(6.36f) / 4 == 16;
}

int dashboard_verify(void) {
#define CHECK(condition, message) do { \
    if (!(condition)) { \
        fprintf(stderr, "interaction verification failed: %s\n", message); \
        return 0; \
    } \
} while (0)
    const uint64_t start = 1000000000ULL;
    MdbDemo startup = {0};
    startup.scene = SCENE_DASHBOARD;
    CHECK(!startup.paused && !startup.test_mode &&
          fabsf(dashboard_pressure_at(&startup, 0) - 0.0f) < 0.001f,
          "Dashboard starts in truthful normal mode");
    CHECK(dashboard_target_at(138, 432) == DASH_TARGET_PAUSE &&
          dashboard_target_at(400, 432) == DASH_TARGET_MODE &&
          dashboard_target_at(662, 432) == DASH_TARGET_RESET &&
          dashboard_target_at(270, 432) == TARGET_NONE,
          "Dashboard button hit areas remain distinct");

    MdbDemo dashboard = {0};
    dashboard.scene = SCENE_DASHBOARD;
    CHECK(fabsf(dashboard_pressure_at(&dashboard, 4.65) - 9.2f) < 0.001f &&
          dashboard_pressure_tenths(dashboard_pressure_at(&dashboard, 4.65)) / 4 > 20,
          "Dashboard enters red band");
    CHECK(fabsf(dashboard_pressure_at(&dashboard, 6.65) - 5.4f) < 0.001f &&
          dashboard_pressure_at(&dashboard, 6.65) < dashboard_pressure_at(&dashboard, 4.65),
          "Dashboard red-band value falls");
    CHECK(dashboard_pressure_tenths(6.34f) / 4 == 15 &&
          dashboard_pressure_tenths(6.36f) == 64 &&
          dashboard_pressure_tenths(6.36f) / 4 == 16,
          "Dashboard display rounding and mark threshold agree");

    const float normal = dashboard_pressure_at(&dashboard, 4.65);
    dashboard.seconds = 4.65;
    dashboard.last_timestamp_ns = start;
    dashboard_toggle_mode(&dashboard, start);
    CHECK(dashboard.test_mode &&
          fabsf(dashboard_pressure_at(&dashboard, dashboard.seconds) - normal) < 0.001f,
          "Mode toggle preserves current pressure");
    CHECK(fabsf(dashboard_pressure_at(&dashboard, 6.65) - 0.0f) < 0.001f,
          "Test mode follows its deterministic sequence");

    const DemoViewport dash_view = demo_viewport_fit(1000, 700, 800, 480);
    const float design_x[] = {138, 400, 662};
    const int targets[] = {DASH_TARGET_PAUSE, DASH_TARGET_MODE, DASH_TARGET_RESET};
    for (int i = 0; i < 3; ++i) {
        float dx = design_x[i] * dash_view.scale + dash_view.offset_x;
        float dy = 432 * dash_view.scale + dash_view.offset_y;
        demo_viewport_to_design(&dash_view, &dx, &dy);
        CHECK(dashboard_target_at(dx, dy) == targets[i],
              "Dashboard resized button hit geometry");
    }

    MdbDemo history = {0};
    history.scene = SCENE_DASHBOARD;
    demo_advance_clock(&history, start);
    demo_advance_clock(&history, 31000000000ULL);
    CHECK(fabs(history.seconds - 30.0) < 0.001, "Dashboard clock advances to history window");
    dashboard_build_history(&history);
    CHECK(history.chart_count == HISTORY_POINTS + 2, "Complete history geometry");
    float saved_history[HISTORY_SAMPLES];
    memcpy(saved_history, history.history, sizeof(saved_history));
    history.paused = 1;
    demo_advance_clock(&history, 32000000000ULL);
    CHECK(fabs(history.seconds - 30.0) < 0.001 &&
          memcmp(saved_history, history.history, sizeof(saved_history)) == 0,
          "Pause stops dashboard clock and history");
    dashboard_activate(&history, DASH_TARGET_PAUSE, 32000000000ULL);
    demo_advance_clock(&history, 32500000000ULL);
    CHECK(!history.paused && fabs(history.seconds - 30.5) < 0.001,
          "Resume continues dashboard time");

    CHECK(!history.chart_count, "A new sample invalidates the trace");
    dashboard_build_history(&history);
    history.paused = 1;
    history.test_mode = 1;
    dashboard_activate(&history, DASH_TARGET_RESET, 33000000000ULL);
    CHECK(history.paused && history.test_mode && history.seconds == 0 &&
          history.last_sample == 0 && !history.chart_count,
          "Reset clears paused history while preserving mode");
    for (int i = 0; i < HISTORY_SAMPLES; ++i)
        CHECK(history.history[i] == 0, "Reset clears every history sample");
    demo_advance_clock(&history, 34000000000ULL);
    CHECK(history.seconds == 0 && history.last_sample == 0,
          "Paused reset keeps time stopped");
    dashboard_activate(&history, DASH_TARGET_PAUSE, 34000000000ULL);
    demo_advance_clock(&history, 34500000000ULL);
    CHECK(!history.paused && fabs(history.seconds - 0.5) < 0.001,
          "Resume continues after paused reset");

    MdbDemo captured = {0};
    captured.scene = SCENE_DASHBOARD;
    CHECK(dashboard_apply_capture_state(&captured, "dashboard-reset-paused") &&
          captured.seconds == 0 && captured.paused && !captured.test_mode &&
          captured.last_sample == 0,
          "Reset paused capture represents the reset state");
#undef CHECK
    return 1;
}
