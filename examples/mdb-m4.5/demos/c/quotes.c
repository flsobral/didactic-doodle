/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include "demo.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define QUOTE_PAPER 0xFFF7F0E9U
#define QUOTE_INK 0xFF091538U
#define QUOTE_CARD 0xFFFBF7F2U

static void quotes_sheet_progress(MdbDemo *d, uint64_t now) {
    if (!d->sheet_animating)
        return;
    if (now <= d->sheet_started_ns)
        return;
    const float p = fminf(1.0f, (float)(now - d->sheet_started_ns) / (float)d->sheet_duration_ns);
    const float eased = d->sheet_target > d->sheet_from ? 1.0f - (1.0f - p) * (1.0f - p) : p * p;
    d->sheet_progress = d->sheet_from + (d->sheet_target - d->sheet_from) * eased;
    if (p >= 1.0f) {
        d->sheet_progress = d->sheet_target;
        d->sheet_animating = 0;
    }
}

static void quotes_sheet_request(MdbDemo *d, int open, uint64_t now) {
    quotes_sheet_progress(d, now);
    if (open && d->selected_product < 0)
        d->selected_product = d->focused_product;
    d->sheet_from = d->sheet_progress;
    d->sheet_target = open ? 1.0f : 0.0f;
    d->sheet_started_ns = now;
    d->sheet_duration_ns =
        (uint64_t)((open ? 280000000.0 : 220000000.0) * fabs(d->sheet_target - d->sheet_from));
    if (!d->sheet_duration_ns) {
        d->sheet_progress = d->sheet_target;
        d->sheet_animating = 0;
    } else
        d->sheet_animating = 1;
}

static int quotes_sheet_is_visible(const MdbDemo *d) {
    return d->sheet_progress > 0.001f || d->sheet_animating;
}

static float quotes_percent(const MdbProduct *p, int start) {
    const float base = p->points[start];
    return base == 0 ? 0 : (p->points[29] - base) * 100.0f / base;
}

static void quotes_money(char *out, size_t cap, float value) {
    const unsigned long cents = (unsigned long)lroundf(value * 100.0f), whole = cents / 100UL;
    const unsigned long fraction = cents % 100UL;
    if (whole >= 1000UL)
        (void)snprintf(out, cap, "R$%lu,%03lu.%02lu", whole / 1000UL, whole % 1000UL, fraction);
    else
        (void)snprintf(out, cap, "R$%lu.%02lu", whole, fraction);
}

typedef struct QuotesCurve {
    float x0, y0, x1, y1, x2, y2, x3, y3;
} QuotesCurve;

typedef struct QuotesShape {
    DoodlePoint points[72];
    uint32_t count;
} QuotesShape;

static const QuotesCurve quotes_leaf_curves[] = {
    {0.08f, 0.91f, 0.12f, 0.24f, 0.65f, -0.04f, 0.96f, 0.12f},
    {0.96f, 0.12f, 0.94f, 0.71f, 0.53f, 1.02f, 0.08f, 0.91f}};
static const QuotesCurve quotes_bean_curves[] = {
    {0.50f, 0.02f, 0.82f, 0.01f, 1.00f, 0.27f, 0.79f, 0.48f},
    {0.79f, 0.48f, 0.98f, 0.62f, 0.86f, 0.90f, 0.62f, 0.98f},
    {0.62f, 0.98f, 0.34f, 1.04f, 0.06f, 0.82f, 0.07f, 0.57f},
    {0.07f, 0.57f, -0.01f, 0.32f, 0.20f, 0.06f, 0.50f, 0.02f}};
static const QuotesCurve quotes_cocoa_curves[] = {
    {0.48f, 0.01f, 0.73f, 0.02f, 0.93f, 0.18f, 0.89f, 0.34f},
    {0.89f, 0.34f, 1.03f, 0.52f, 0.84f, 0.79f, 0.66f, 0.96f},
    {0.66f, 0.96f, 0.47f, 1.08f, 0.26f, 0.88f, 0.12f, 0.66f},
    {0.12f, 0.66f, -0.01f, 0.44f, 0.17f, 0.18f, 0.48f, 0.01f}};
static const QuotesCurve quotes_pod_curves[] = {
    {0.06f, 0.48f, 0.16f, 0.10f, 0.74f, -0.04f, 0.96f, 0.17f},
    {0.96f, 0.17f, 1.08f, 0.35f, 0.80f, 0.82f, 0.53f, 0.98f},
    {0.53f, 0.98f, 0.32f, 1.10f, 0.02f, 0.82f, 0.06f, 0.48f}};
static const QuotesCurve quotes_field_curves[] = {
    {0.04f, 0.31f, 0.22f, 0.22f, 0.77f, 0.23f, 0.96f, 0.31f},
    {0.96f, 0.31f, 1.02f, 0.51f, 0.92f, 0.82f, 0.79f, 0.91f},
    {0.79f, 0.91f, 0.63f, 1.02f, 0.42f, 0.94f, 0.30f, 0.92f},
    {0.30f, 0.92f, 0.16f, 1.00f, -0.02f, 0.83f, 0.04f, 0.31f}};
static const QuotesCurve quotes_kernel_curves[] = {
    {0.50f, 0.02f, 0.82f, 0.03f, 0.98f, 0.35f, 0.83f, 0.67f},
    {0.83f, 0.67f, 0.68f, 0.97f, 0.35f, 1.02f, 0.15f, 0.75f},
    {0.15f, 0.75f, -0.02f, 0.48f, 0.13f, 0.08f, 0.50f, 0.02f}};
static QuotesShape quotes_leaf_shape, quotes_bean_shape, quotes_cocoa_shape;
static QuotesShape quotes_pod_shape, quotes_field_shape, quotes_kernel_shape;
static int quotes_shapes_ready;

static void quotes_cache_shape(QuotesShape *shape, const QuotesCurve *curves, size_t count) {
    shape->count = 0;
    for (size_t i = 0; i < count; i++)
        for (int step = 0; step < 12; step++) {
            const float t = (float)step / 12.0f, u = 1.0f - t;
            const float a = u * u * u, b = 3.0f * u * u * t, c = 3.0f * u * t * t, e = t * t * t;
            shape->points[shape->count++] =
                (DoodlePoint){a * curves[i].x0 + b * curves[i].x1 + c * curves[i].x2 + e * curves[i].x3,
                              a * curves[i].y0 + b * curves[i].y1 + c * curves[i].y2 + e * curves[i].y3};
        }
}

static void quotes_init_shapes(void) {
    if (quotes_shapes_ready)
        return;
    quotes_cache_shape(&quotes_leaf_shape, quotes_leaf_curves,
                       sizeof(quotes_leaf_curves) / sizeof(quotes_leaf_curves[0]));
    quotes_cache_shape(&quotes_bean_shape, quotes_bean_curves,
                       sizeof(quotes_bean_curves) / sizeof(quotes_bean_curves[0]));
    quotes_cache_shape(&quotes_cocoa_shape, quotes_cocoa_curves,
                       sizeof(quotes_cocoa_curves) / sizeof(quotes_cocoa_curves[0]));
    quotes_cache_shape(&quotes_pod_shape, quotes_pod_curves,
                       sizeof(quotes_pod_curves) / sizeof(quotes_pod_curves[0]));
    quotes_cache_shape(&quotes_field_shape, quotes_field_curves,
                       sizeof(quotes_field_curves) / sizeof(quotes_field_curves[0]));
    quotes_cache_shape(&quotes_kernel_shape, quotes_kernel_curves,
                       sizeof(quotes_kernel_curves) / sizeof(quotes_kernel_curves[0]));
    quotes_shapes_ready = 1;
}

static void quotes_fill_shape(MdbDemo *d, DoodleCanvas *c, const QuotesShape *shape, float x, float y,
                              float w, float h, float angle, uint32_t col) {
    doodle_canvas_save(c);
    doodle_canvas_translate(c, x + w * 0.5f, y + h * 0.5f);
    doodle_canvas_rotate(c, angle);
    doodle_canvas_scale(c, w, h);
    doodle_canvas_translate(c, -0.5f, -0.5f);
    if (doodle_canvas_fill_polygon(c, shape->points, shape->count, demo_color(col)) != DOODLE_OK)
        d->callback_error = 1;
    doodle_canvas_restore(c);
}

static void quotes_stroke_cubic(DoodleCanvas *c, const QuotesCurve *curve, float x, float y, float w,
                                float h, float angle, uint32_t color, float width) {
    const float radians = angle * 0.01745329252f, cs = cosf(radians), sn = sinf(radians);
    const float cx = x + w * 0.5f, cy = y + h * 0.5f;
    float px = cx + cs * (curve->x0 * w - w * 0.5f) - sn * (curve->y0 * h - h * 0.5f);
    float py = cy + sn * (curve->x0 * w - w * 0.5f) + cs * (curve->y0 * h - h * 0.5f);
    for (int step = 1; step <= 12; step++) {
        const float t = (float)step / 12.0f, u = 1.0f - t;
        const float a = u * u * u, b = 3.0f * u * u * t, q = 3.0f * u * t * t, e = t * t * t;
        const float nx = a * curve->x0 + b * curve->x1 + q * curve->x2 + e * curve->x3;
        const float ny = a * curve->y0 + b * curve->y1 + q * curve->y2 + e * curve->y3;
        const float tx = cx + cs * (nx * w - w * 0.5f) - sn * (ny * h - h * 0.5f);
        const float ty = cy + sn * (nx * w - w * 0.5f) + cs * (ny * h - h * 0.5f);
        line(c, px, py, tx, ty, width, color);
        px = tx;
        py = ty;
    }
}

static void quotes_draw_plot(MdbDemo *d, DoodleCanvas *c, const MdbProduct *p, float x, float y, float w,
                             float h, int start, uint32_t color, uint32_t stroke_color, float stroke,
                             int bands) {
    float lo = p->points[start], hi = lo;
    for (int i = start + 1; i < 30; i++) {
        lo = fminf(lo, p->points[i]);
        hi = fmaxf(hi, p->points[i]);
    }
    if (hi - lo < 0.01f)
        hi = lo + 1.0f;
    const int values = 30 - start;
    DoodlePoint line_points[30], area[32];
    for (int i = 0; i < values; i++) {
        const float px = x + (float)i * w / (float)(values - 1);
        const float py = y + h - (p->points[start + i] - lo) * h / (hi - lo);
        line_points[i] = (DoodlePoint){px, py};
    }
    uint32_t count = 0;
    area[count++] = (DoodlePoint){x, y + h};
    for (int i = 0; i < values; i++)
        area[count++] = line_points[i];
    area[count++] = (DoodlePoint){x + w, y + h};
    for (int band = 0; band < bands; band++) {
        const float band_y = floorf(y + h - (float)(band + 1) * h / (float)bands);
        const float band_bottom = floorf(y + h - (float)band * h / (float)bands);
        const float band_h = band_bottom - band_y;
        const uint32_t alpha =
            (uint32_t)(h > 100.0f ? 24 + (88 * band) / (bands - 1) : 3 + (41 * band) / (bands - 1));
        doodle_canvas_save(c);
        doodle_canvas_clip_rect(c, (DoodleRect){x, band_y, w, band_h});
        if (doodle_canvas_fill_polygon(c, area, count,
                                       demo_color((alpha << 24U) | (color & 0x00FFFFFFU))) != DOODLE_OK)
            d->callback_error = 1;
        doodle_canvas_restore(c);
    }
    for (int i = 1; i < values; i++)
        line(c, line_points[i - 1].x, line_points[i - 1].y, line_points[i].x, line_points[i].y, stroke,
             stroke_color);
}

static float quotes_product_low(const MdbProduct *p) {
    float v = p->points[0];
    for (int i = 1; i < 30; i++)
        v = fminf(v, p->points[i]);
    return v;
}

static float quotes_product_high(const MdbProduct *p) {
    float v = p->points[0];
    for (int i = 1; i < 30; i++)
        v = fmaxf(v, p->points[i]);
    return v;
}

static void quotes_product_icon(MdbDemo *d, DoodleCanvas *c, int item, float x, float y) {
    static const uint32_t tile[] = {0xFFE2AB5D, 0xFFF1754D, 0xFFFACF72, 0xFF6DD8B4};
    quotes_init_shapes();
    round_rect(c, x, y, 56, 56, 13, tile[item]);
    if (item == 0) {
        quotes_fill_shape(d, c, &quotes_bean_shape, x + 10, y + 23, 19, 28, -43, 0xFF6B351C);
        quotes_fill_shape(d, c, &quotes_bean_shape, x + 28, y + 7, 18, 27, 42, 0xFF75401F);
        quotes_stroke_cubic(c, &(QuotesCurve){0.12f, 0.92f, 0.58f, 0.69f, 0.31f, 0.38f, 0.84f, 0.07f},
                            x + 10, y + 23, 19, 28, -43.0f, 0xFFE2AB5D, 1.6f);
        quotes_stroke_cubic(c, &(QuotesCurve){0.12f, 0.92f, 0.58f, 0.69f, 0.31f, 0.38f, 0.84f, 0.07f},
                            x + 28, y + 7, 18, 27, 42.0f, 0xFFE2AB5D, 1.5f);
    } else if (item == 1) {
        quotes_fill_shape(d, c, &quotes_cocoa_shape, x + 15, y + 5, 28, 46, 28, 0xFF793A20);
        for (int rib = 0; rib < 4; rib++) {
            const float u = 0.28f + (float)rib * 0.15f;
            quotes_stroke_cubic(
                c, &(QuotesCurve){u, 0.10f, u - 0.13f, 0.38f, u + 0.13f, 0.65f, u - 0.02f, 0.91f},
                x + 15, y + 5, 28, 46, 28.0f, 0xFFF5A273, 1.25f);
        }
        quotes_stroke_cubic(c, &(QuotesCurve){0.48f, 0.01f, 0.45f, 0.26f, 0.56f, 0.67f, 0.66f, 0.96f},
                            x + 15, y + 5, 28, 46, 28.0f, 0xFFFFB078, 1.7f);
    } else if (item == 2) {
        doodle_canvas_save(c);
        doodle_canvas_translate(c, x + 28, y + 28);
        doodle_canvas_rotate(c, 25);
        round_rect(c, -10, -20, 20, 36, 9, 0xFFE9A535);
        for (int row = 0; row < 5; row++)
            for (int col = 0; col < 3; col++) {
                const float cx = (float)(col - 1) * 5.6f, cy = -14.0f + (float)row * 5.7f;
                quotes_fill_shape(d, c, &quotes_kernel_shape, cx - 2.5f, cy - 2.5f, 5, 5, 0, 0xFFBD7414);
            }
        quotes_fill_shape(d, c, &quotes_leaf_shape, -20, 8, 24, 17, -15, 0xFF207552);
        quotes_fill_shape(d, c, &quotes_leaf_shape, -4, 10, 25, 16, 25, 0xFF247E51);
        doodle_canvas_restore(c);
    } else {
        quotes_fill_shape(d, c, &quotes_leaf_shape, x + 7, y + 13, 42, 31, -40, 0xFF217153);
        for (int i = 0; i < 3; i++) {
            const float bx = x + 18 + 9.0f * i, by = y + 37 - 9.0f * i;
            circle(c, bx, by, 6.1f, 0xFF185D43);
            circle(c, bx, by, 4.7f, 0xFFF1C632);
        }
    }
}

static float quotes_row_y(int item) {
    return 194.0f + 107.0f * item;
}

static float quotes_sheet_top(float progress) {
    return 768.0f - 652.8f * progress;
}

static void quotes_draw_logo(MdbDemo *d, DoodleCanvas *c) {
    quotes_init_shapes();
    quotes_fill_shape(d, c, &quotes_field_shape, 26, 39, 66, 36, 0, 0xFFDC9D32);
    quotes_fill_shape(d, c, &quotes_leaf_shape, 28, 17, 28, 29, -20, 0xFF14815D);
    quotes_fill_shape(d, c, &quotes_leaf_shape, 51, 16, 31, 28, 21, 0xFF08794F);
    line(c, 49, 45, 47, 29, 2, 0xFF15734C);
    quotes_stroke_cubic(c, &(QuotesCurve){0.02f, 0.43f, 0.24f, 0.51f, 0.57f, 0.57f, 0.98f, 0.39f}, 26,
                        39, 66, 36, 0, QUOTE_PAPER, 2.4f);
    quotes_stroke_cubic(c, &(QuotesCurve){0.13f, 0.84f, 0.36f, 0.69f, 0.64f, 0.41f, 0.90f, 0.30f}, 26,
                        39, 66, 36, 0, QUOTE_PAPER, 2.4f);
    quotes_stroke_cubic(c, &(QuotesCurve){0.38f, 0.98f, 0.53f, 0.80f, 0.78f, 0.53f, 0.98f, 0.48f}, 26,
                        39, 66, 36, 0, QUOTE_PAPER, 2.4f);
}

static void quotes_draw_menu_button(DoodleCanvas *c) {
    for (int i = 0; i < 3; i++)
        line(c, 373, 34 + (float)i * 10, 405, 34 + (float)i * 10, 4, QUOTE_INK);
}

static void quotes_draw_menu(MdbDemo *d, DoodleCanvas *c) {
    if (!d->menu_open)
        return;
    static const uint32_t swatches[] = {0xFFDC9D32, 0xFFF1754D, 0xFFFACF72, 0xFF6DD8B4};
    round_rect(c, 233, 70, 187, 178, 13, 0xFFE8DED0);
    round_rect(c, 230, 67, 187, 178, 13, QUOTE_CARD);
    for (int i = 0; i < 4; i++) {
        const float y = 67 + (float)i * 43;
        if (i)
            line(c, 243, y, 404, y, 0.7f, 0xFFEAE2D7);
        circle(c, 250, y + 21.5f, 5.5f, swatches[i]);
        bold_label(d, c, d->products[i].name, 264, y + 26, 14, QUOTE_INK);
        char price[32];
        quotes_money(price, sizeof(price), d->products[i].points[29]);
        const float size = 12.0f;
        bold_label(d, c, price, 410 - face_advance(d, price, BOLD, size), y + 26, size, MUTED);
    }
}

static void quotes_price(MdbDemo *d, DoodleCanvas *c, const char *text, float right, float baseline,
                         float size) {
    bold_label(d, c, text, right - face_advance(d, text, BOLD, size), baseline, size, QUOTE_INK);
}

static void quotes_change(MdbDemo *d, DoodleCanvas *c, float value, float right, float y, float height,
                          float size) {
    char text[32];
    (void)snprintf(text, sizeof(text), "%+.2f%%", value);
    float advance = face_advance(d, text, BOLD, size);
    const float pill_width = height >= 40.0f ? 120.0f : advance + 20.0f;
    round_rect(c, right - pill_width, y, pill_width, height, height * 0.5f,
               value >= 0 ? 0xFFDDF4E8 : 0xFFFCE2D9);
    bold_label(d, c, text, right - pill_width + (pill_width - advance) * 0.5f,
               y + (height + size) * 0.5f - 2, size, value >= 0 ? GREEN : RED);
}

static void quotes_draw_list(MdbDemo *d, DoodleCanvas *c, float visible_bottom) {
    rect(c, 0, 0, 432, 768, QUOTE_PAPER);
    quotes_draw_logo(d, c);
    quotes_draw_menu_button(c);
    bold_label(d, c, "Quotes", 24, 131, 46, QUOTE_INK);
    bold_label(d, c, "Last 7 days", 24, 169, 28, QUOTE_INK);
    for (int i = 0; i < 4; ++i) {
        const MdbProduct *p = &d->products[i];
        float y = quotes_row_y(i);
        if (y >= visible_bottom - 25.0f)
            continue;
        float change = quotes_percent(p, 23);
        char price[48];
        quotes_money(price, sizeof(price), p->points[29]);
        if (d->keyboard_focus && d->focused_product == i)
            round_rect(c, 12, y, 408, 94, 13, QUOTE_INK);
        round_rect(c, 14, y + 2, 404, 90, 11, QUOTE_CARD);
        quotes_product_icon(d, c, i, 24, y + 19);
        float name_size = 25.0f;
        const float name_limit = 185.0f - 93.0f;
        while (name_size > 17.0f && face_advance(d, p->name, BOLD, name_size) > name_limit)
            name_size -= 0.5f;
        bold_label(d, c, p->name, 93, y + 57, name_size, QUOTE_INK);
        quotes_draw_plot(d, c, p, 192, y + 29, 83, 34, 23, change >= 0 ? 0xFF36EA93 : 0xFFF95837,
                         change >= 0 ? 0xFF00B77E : 0xFFF95837, 2.5f, 17);
        quotes_price(d, c, price, 408, y + 34, 21);
        quotes_change(d, c, change, 408, y + 44, 32, 16);
    }
    if (visible_bottom > 740.0f)
        bold_label(d, c, "Simulated data", 19, 740, 16, QUOTE_INK);
    quotes_draw_menu(d, c);
}

static void quotes_draw_sheet(MdbDemo *d, DoodleCanvas *c, uint64_t now) {
    quotes_sheet_progress(d, now);
    const float p = d->sheet_progress;
    if (p <= 0)
        return;
    const float top = quotes_sheet_top(p);
    rect(c, 0, 0, 432, 768, ((uint32_t)lroundf(107 * p) << 24U) | 0x00142743U);
    doodle_canvas_save(c);
    doodle_canvas_clip_rect(c, (DoodleRect){0, top - 7.0f, 432, 32.0f});
    for (int layer = 6; layer > 0; --layer) {
        uint32_t alpha = (uint32_t)lroundf(p * (5 + layer * 4));
        round_rect(c, 0, top - layer, 432, 676.8f, 24, (alpha << 24U) | 0x00142743U);
    }
    doodle_canvas_restore(c);

    const int product = d->selected_product;
    const MdbProduct *item = &d->products[product];
    const float change = quotes_percent(item, 0);
    char price[48], low[48], high[48], change_text[32];
    quotes_money(price, sizeof(price), item->points[29]);
    quotes_money(low, sizeof(low), quotes_product_low(item));
    quotes_money(high, sizeof(high), quotes_product_high(item));
    (void)snprintf(change_text, sizeof(change_text), "%+.2f%%", change);

    doodle_canvas_save(c);
    doodle_canvas_clip_rect(c, (DoodleRect){0, top, 432, 768 - top});
    doodle_canvas_translate(c, 0, top);
    round_rect(c, 0, 0, 432, 676.8f, 24, QUOTE_PAPER);
    round_rect(c, 183, 16, 66, 6, 3, 0xFFBDB7AD);
    circle(c, 396, 42, 20, 0xFFECE6DB);
    line(c, 389, 35, 403, 49, 2, QUOTE_INK);
    line(c, 403, 35, 389, 49, 2, QUOTE_INK);
    quotes_product_icon(d, c, product, 24, 58);
    bold_label(d, c, item->name, 96, 103, 36, QUOTE_INK);
    const float price_right = 275.0f;
    float price_size = 44.0f;
    while (price_size > 27.0f && face_advance(d, price, BOLD, price_size) > price_right - 24.0f)
        price_size -= 0.5f;
    bold_label(d, c, price, 24, 178, price_size, QUOTE_INK);
    quotes_change(d, c, change, 408, 140, 43, 24);
    bold_label(d, c, "Last 30 days", 24, 236, 25, QUOTE_INK);
    quotes_draw_plot(d, c, item, 20, 250, 392, 196, 0, change >= 0 ? 0xFF36EA93 : 0xFFF95837, QUOTE_INK,
                     3.4f, 49);
    round_rect(c, 14, 473, 404, 80, 12, 0xFFEDE6D9);
    line(c, 153, 484, 153, 541, 1.2f, MUTED);
    line(c, 296, 484, 296, 541, 1.2f, MUTED);
    bold_label(d, c, "Low", 26, 495, 16, QUOTE_INK);
    bold_label(d, c, "High", 167, 495, 16, QUOTE_INK);
    bold_label(d, c, "Change", 310, 495, 16, QUOTE_INK);
    bold_label(d, c, low, 26, 538, 20, QUOTE_INK);
    bold_label(d, c, high, 167, 538, 20, QUOTE_INK);
    bold_label(d, c, change_text, 310, 538, 20, change >= 0 ? GREEN : RED);
    bold_label(d, c, "Simulated data", 19, 625, 16, QUOTE_INK);
    doodle_canvas_restore(c);
}

void quotes_draw(MdbDemo *d, DoodleCanvas *c, uint64_t now) {
    if (d->sheet_animating)
        quotes_sheet_progress(d, now);
    const int sheet = quotes_sheet_is_visible(d);
    if (sheet) {
        const float top = quotes_sheet_top(d->sheet_progress);
        doodle_canvas_save(c);
        doodle_canvas_clip_rect(c, (DoodleRect){0, 0, 432, top + 25.0f});
        quotes_draw_list(d, c, top + 25.0f);
        doodle_canvas_restore(c);
    } else
        quotes_draw_list(d, c, 768.0f);
    if (sheet)
        quotes_draw_sheet(d, c, now);
}

int quotes_target_at(MdbDemo *d, float x, float y, uint64_t now) {
    if (d->sheet_animating)
        quotes_sheet_progress(d, now);
    if (!demo_inside(x, y, 0, 0, 432, 768))
        return TARGET_NONE;
    if (quotes_sheet_is_visible(d)) {
        const float top = quotes_sheet_top(d->sheet_progress);
        if (y < top)
            return QUOTE_TARGET_BACKDROP;
        if (demo_inside(x, y, 372, top + 18, 48, 48))
            return QUOTE_TARGET_CLOSE;
        return TARGET_NONE;
    }
    if (d->menu_open) {
        if (demo_inside(x, y, 361, 22, 56, 44))
            return QUOTE_TARGET_MENU;
        for (int i = 0; i < 4; i++)
            if (demo_inside(x, y, 230, 67 + (float)i * 43, 187, 43))
                return QUOTE_TARGET_BASE + i;
        return QUOTE_TARGET_MENU;
    }
    if (demo_inside(x, y, 361, 22, 56, 44))
        return QUOTE_TARGET_MENU;
    for (int i = 0; i < 4; i++)
        if (demo_inside(x, y, 12, quotes_row_y(i), 408, 94))
            return QUOTE_TARGET_BASE + i;
    return TARGET_NONE;
}

void quotes_activate(MdbDemo *d, int target, uint64_t now) {
    if (target == QUOTE_TARGET_MENU) {
        d->menu_open = !d->menu_open;
        return;
    }
    if (target >= QUOTE_TARGET_BASE && target < QUOTE_TARGET_BASE + 4) {
        d->menu_open = 0;
        d->selected_product = target - QUOTE_TARGET_BASE;
        d->focused_product = d->selected_product;
        quotes_sheet_request(d, 1, now);
    } else if (target == QUOTE_TARGET_CLOSE || target == QUOTE_TARGET_BACKDROP) {
        d->menu_open = 0;
        d->focused_product = d->selected_product;
        quotes_sheet_request(d, 0, now);
    }
}

int quotes_key_down(MdbDemo *d, int key, uint64_t now) {
    if (d->menu_open && key == 27) {
        d->menu_open = 0;
        return 1;
    }
    if (d->menu_open && (key == 13 || key == 32)) {
        d->menu_open = 0;
        d->selected_product = d->focused_product;
        quotes_sheet_request(d, 1, now);
        return 1;
    }
    if (key == 27) {
        if (quotes_sheet_is_visible(d)) {
            d->focused_product = d->selected_product;
            quotes_sheet_request(d, 0, now);
            return 1;
        }
        return 0;
    }
    if (!quotes_sheet_is_visible(d) && (key == 38 || key == 1073741906)) {
        d->focused_product = (d->focused_product + 3) % 4;
        return 1;
    }
    if (!quotes_sheet_is_visible(d) && (key == 40 || key == 1073741905)) {
        d->focused_product = (d->focused_product + 1) % 4;
        return 1;
    }
    if ((key == 13 || key == 32) && !quotes_sheet_is_visible(d)) {
        d->selected_product = d->focused_product;
        quotes_sheet_request(d, 1, now);
        return 1;
    }
    if (key == 13 && quotes_sheet_is_visible(d)) {
        d->focused_product = d->selected_product;
        quotes_sheet_request(d, 0, now);
        return 1;
    }
    return 0;
}

int quotes_apply_capture_state(MdbDemo *d, const char *state) {
    if (!strcmp(state, "quotes-corn-open") || !strcmp(state, "quotes-soybeans-open")) {
        d->focused_product = d->selected_product = !strcmp(state, "quotes-corn-open") ? 2 : 3;
        d->sheet_progress = 1;
        return 1;
    }
    if (!strncmp(state, "quotes-", 7)) {
        if (!strcmp(state, "quotes-list")) {
            d->focused_product = 0;
            d->selected_product = -1;
        } else if (!strcmp(state, "quotes-coffee-mid")) {
            d->focused_product = 0;
            d->selected_product = 0;
            d->sheet_progress = .75f;
        } else if (!strcmp(state, "quotes-coffee-open")) {
            d->focused_product = 0;
            d->selected_product = 0;
            d->sheet_progress = 1;
        } else if (!strcmp(state, "quotes-cocoa-open")) {
            d->focused_product = 1;
            d->selected_product = 1;
            d->sheet_progress = 1;
        } else
            return 0;
        return 1;
    }
    return 0;
}

int quotes_verify_fixture(MdbDemo *d) {
    const float finals[4] = {1248.0f, 542.3f, 87.4f, 136.8f};
    const float list_changes[4] = {2.34f, -1.27f, 1.15f, -0.62f};
    const float lows[4] = {1200.0f, 542.3f, 80.2f, 133.0f};
    const float highs[4] = {1248.0f, 594.0f, 87.4f, 146.0f};
    char price[48];
    for (int i = 0; i < 4; i++) {
        if (fabsf(d->products[i].points[29] - finals[i]) > 0.01f)
            return 0;
        if (fabsf(quotes_percent(&d->products[i], 23) - list_changes[i]) > 0.015f)
            return 0;
        if (fabsf(quotes_product_low(&d->products[i]) - lows[i]) > 0.01f)
            return 0;
        if (fabsf(quotes_product_high(&d->products[i]) - highs[i]) > 0.01f)
            return 0;
    }
    quotes_money(price, sizeof(price), d->products[0].points[29]);
    return !strcmp(price, "R$1,248.00");
}

int quotes_verify(void) {
#define CHECK(condition, message)                                                                       \
    do {                                                                                                \
        if (!(condition)) {                                                                             \
            fprintf(stderr, "interaction verification failed: %s\n", message);                          \
            return 0;                                                                                   \
        }                                                                                               \
    } while (0)
    const uint64_t start = 1000000000ULL;
    char price[48];
    quotes_money(price, sizeof(price), 1248.0f);
    CHECK(!strcmp(price, "R$1,248.00"), "formatted coffee closing price");
    quotes_money(price, sizeof(price), 542.3f);
    CHECK(!strcmp(price, "R$542.30"), "formatted cocoa closing price");
    quotes_money(price, sizeof(price), 1.995f);
    CHECK(!strcmp(price, "R$2.00"), "currency rounds cents after combining value");
    MdbDemo menu = {0};
    menu.scene = SCENE_QUOTES;
    menu.selected_product = -1;
    CHECK(quotes_target_at(&menu, 388, 42, start) == QUOTE_TARGET_MENU, "hamburger hit test");
    quotes_activate(&menu, QUOTE_TARGET_MENU, start);
    CHECK(menu.menu_open, "hamburger opens product menu");
    CHECK(quotes_target_at(&menu, 300, 84, start) == QUOTE_TARGET_BASE, "menu product hit test");
    CHECK(quotes_target_at(&menu, 120, 330, start) == QUOTE_TARGET_MENU,
          "outside menu click is consumed");
    quotes_activate(&menu, QUOTE_TARGET_MENU, start);
    CHECK(!menu.menu_open && menu.selected_product < 0,
          "outside menu click dismisses without selecting");
    quotes_activate(&menu, QUOTE_TARGET_MENU, start);
    quotes_activate(&menu, quotes_target_at(&menu, 300, 84, start), start);
    CHECK(!menu.menu_open && menu.selected_product == 0 && menu.sheet_target == 1.0f,
          "menu row closes menu and opens product");

    MdbDemo quotes = {0};
    quotes.scene = SCENE_QUOTES;
    quotes.focused_product = 0;
    quotes.selected_product = -1;
    CHECK(quotes_target_at(&quotes, 50, 220, start) == QUOTE_TARGET_BASE, "Coffee row hit test");
    quotes_activate(&quotes, QUOTE_TARGET_BASE, start);
    CHECK(quotes.selected_product == 0 && quotes.focused_product == 0,
          "opening a product selects and focuses it");
    quotes_sheet_progress(&quotes, start + 140000000ULL);
    CHECK(fabsf(quotes.sheet_progress - 0.75f) < 0.001f, "Quotes opening midpoint");
    CHECK(fabsf(quotes_sheet_top(quotes.sheet_progress) - 278.4f) < 0.1f, "Quotes midpoint sheet top");
    CHECK((int)lroundf(107.0f * quotes.sheet_progress) == 80, "Quotes midpoint backdrop opacity");
    CHECK(quotes_target_at(&quotes, 100, 220, start + 140000000ULL) == QUOTE_TARGET_BACKDROP,
          "outside tap targets backdrop");
    CHECK(quotes_target_at(&quotes, 50, 220, start + 140000000ULL) == QUOTE_TARGET_BACKDROP &&
              quotes.selected_product == 0,
          "opening sheet blocks click-through to quote rows");
    CHECK(quotes_target_at(&quotes, 200, 420, start + 140000000ULL) == TARGET_NONE &&
              quotes_sheet_is_visible(&quotes),
          "chart tap leaves the sheet open");
    quotes_sheet_progress(&quotes, start + 280000000ULL);
    CHECK(fabsf(quotes_sheet_top(quotes.sheet_progress) - 115.2f) < 0.1f, "settled sheet top");
    CHECK(quotes_target_at(&quotes, 396, quotes_sheet_top(quotes.sheet_progress) + 42,
                           start + 280000000ULL) == QUOTE_TARGET_CLOSE,
          "X control hit test");
    quotes_activate(&quotes, QUOTE_TARGET_CLOSE, start + 280000000ULL);
    CHECK(quotes.focused_product == quotes.selected_product && quotes.sheet_target == 0.0f,
          "X dismissal restores product focus");
    CHECK(quotes_target_at(&quotes, 50, 220, start + 300000000ULL) == TARGET_NONE,
          "closing sheet still blocks click-through");
    quotes_sheet_progress(&quotes, start + 500000000ULL);
    CHECK(!quotes_sheet_is_visible(&quotes) &&
              quotes_target_at(&quotes, 50, 220, start + 500000000ULL) == QUOTE_TARGET_BASE,
          "dismissed sheet reveals list hit targets");

    MdbDemo escape = {0};
    escape.scene = SCENE_QUOTES;
    escape.selected_product = 1;
    escape.focused_product = 1;
    escape.sheet_progress = 1.0f;
    CHECK(quotes_key_down(&escape, 27, start) && escape.focused_product == 1 &&
              escape.sheet_target == 0.0f,
          "Escape dismisses and returns focus");
    MdbDemo menu_escape = {0};
    menu_escape.scene = SCENE_QUOTES;
    menu_escape.menu_open = 1;
    CHECK(quotes_key_down(&menu_escape, 27, start) && !menu_escape.menu_open,
          "Escape dismisses product menu");
    MdbDemo backdrop = {0};
    backdrop.scene = SCENE_QUOTES;
    backdrop.selected_product = 2;
    backdrop.focused_product = 2;
    backdrop.sheet_progress = 1.0f;
    CHECK(quotes_target_at(&backdrop, 150, 80, start) == QUOTE_TARGET_BACKDROP,
          "outside tap hits exposed backdrop");
    quotes_activate(&backdrop, QUOTE_TARGET_BACKDROP, start);
    CHECK(backdrop.focused_product == 2 && backdrop.sheet_target == 0.0f,
          "backdrop dismissal returns focus");

    MdbDemo reversed = {0};
    reversed.scene = SCENE_QUOTES;
    reversed.focused_product = 2;
    reversed.selected_product = -1;
    quotes_sheet_request(&reversed, 1, start);
    quotes_sheet_progress(&reversed, start + 140000000ULL);
    quotes_sheet_request(&reversed, 0, start + 140000000ULL);
    quotes_sheet_progress(&reversed, start + 222500000ULL);
    CHECK(fabsf(reversed.sheet_progress - 0.5625f) < 0.002f, "closing midpoint before reversal");
    quotes_sheet_request(&reversed, 1, start + 222500000ULL);
    quotes_sheet_progress(&reversed, start + 283750000ULL);
    CHECK(reversed.sheet_progress > 0.56f && reversed.sheet_progress < 1.0f &&
              reversed.sheet_target == 1.0f,
          "mid-animation reversal continues from current progress");

    DemoViewport quotes_view = demo_viewport_fit(1000, 768, 432, 768);
    float qx = 50.0f * quotes_view.scale + quotes_view.offset_x;
    float qy = 220.0f * quotes_view.scale + quotes_view.offset_y;
    demo_viewport_to_design(&quotes_view, &qx, &qy);
    CHECK(fabsf(qx - 50.0f) < 0.001f && fabsf(qy - 220.0f) < 0.001f &&
              quotes_target_at(&quotes, qx, qy, start + 500000000ULL) == QUOTE_TARGET_BASE,
          "Quotes resize round-trip preserves hit geometry");
#undef CHECK
    return 1;
}
