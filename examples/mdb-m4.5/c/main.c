/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include <board/board_app.h>
#include <board/board_backend.h>
#include <doodle/doodle_image.h>
#include <doodle/doodle_renderer.h>
#include <doodle/doodle_renderer_provider.h>
#include <magic/magic_context.h>

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { VIEW_DRAWING = 0, VIEW_INTERACTION = 1 };
enum { TARGET_NONE = 0, TARGET_DRAWING = 1, TARGET_INTERACTION = 2, TARGET_BUTTON = 3 };

enum {
    COLOR_PAPER = 0xFFF4F1EA,
    COLOR_NAVY = 0xFF233B68,
    COLOR_TAB = 0xFF334D75,
    COLOR_INK = 0xFF233B68,
    COLOR_PANEL = 0xFFE8EAF0,
    COLOR_PANEL_INTERACTION = 0xFFE5EAF2,
    COLOR_WHITE = 0xFFFFFFFF,
    COLOR_PALE = 0xFFDCE6F5,
    COLOR_CORAL = 0xFFF27D63,
    COLOR_GOLD = 0xFFF3C766,
    COLOR_MINT = 0xFF80D4BA,
    COLOR_BUTTON = 0xFF355B9A,
    COLOR_BUTTON_HOVER = 0xFF5679BB,
    COLOR_BUTTON_PRESSED = 0xFF1C3155,
    COLOR_TRACK = 0xFFCBD4E1,
    COLOR_PROGRESS = 0xFFE4A94D,
    COLOR_SHADOW = 0xFF14253F
};

typedef struct MdbViewport {
    float input_scale;
    float input_offset_x;
    float input_offset_y;
    float render_scale;
    float render_offset_x;
    float render_offset_y;
} MdbViewport;

typedef struct MdbShowcase {
    BoardBackend *backend;
    BoardApp *app;
    MagicContext *magic;
    DoodleRenderer *renderer;
    DoodleImage *image;
    int view;
    int pressed_target;
    int keyboard_pressed;
    float pointer_x;
    float pointer_y;
    int pointer_valid;
    uint32_t activations;
    uint64_t transition_started_ns;
    int callback_error;
} MdbShowcase;

static DoodleColor mdb_color(uint32_t argb) {
    return (DoodleColor){
        (float)((argb >> 16U) & 0xffU) / 255.0f,
        (float)((argb >> 8U) & 0xffU) / 255.0f,
        (float)(argb & 0xffU) / 255.0f,
        (float)((argb >> 24U) & 0xffU) / 255.0f
    };
}

static void mdb_round_rect(DoodleCanvas *canvas, float x, float y, float width,
                           float height, float radius, uint32_t argb) {
    doodle_canvas_draw_round_rect(canvas, (DoodleRect){x, y, width, height}, radius,
        (DoodlePaint){mdb_color(argb), 1.0f, DOODLE_PAINT_FILL});
}

static void mdb_label(DoodleCanvas *canvas, const char *text, float x, float baseline_y,
                      float size, uint32_t argb) {
    doodle_canvas_draw_text(canvas, text, x, baseline_y,
        (DoodleTextStyle){mdb_color(argb), size, "Roboto"});
}

static MdbViewport mdb_viewport(MdbShowcase *showcase) {
    BoardSurfaceMetrics metrics = {sizeof(BoardSurfaceMetrics), BOARD_ABI_VERSION};
    float width = 320.0f;
    float height = 240.0f;
    float surface_scale = 1.0f;
    if (showcase && showcase->backend &&
        board_surface_query_metrics(board_backend_surface(showcase->backend),
                                    BOARD_ABI_VERSION, &metrics) == BOARD_OK &&
        metrics.logical_width > 0.0f && metrics.logical_height > 0.0f) {
        width = metrics.logical_width;
        height = metrics.logical_height;
        if (metrics.scale > 0.0f) surface_scale = metrics.scale;
    }
    const float input_scale = fminf(width / 320.0f, height / 240.0f);
    const float input_offset_x = (width - 320.0f * input_scale) * 0.5f;
    const float input_offset_y = (height - 240.0f * input_scale) * 0.5f;
    return (MdbViewport){input_scale, input_offset_x, input_offset_y,
        input_scale * surface_scale, input_offset_x * surface_scale,
        input_offset_y * surface_scale};
}

static void mdb_pointer_to_scene(MdbShowcase *showcase, float x, float y) {
    const MdbViewport viewport = mdb_viewport(showcase);
    showcase->pointer_x = (x - viewport.input_offset_x) / viewport.input_scale;
    showcase->pointer_y = (y - viewport.input_offset_y) / viewport.input_scale;
    showcase->pointer_valid = 1;
}

static int mdb_inside(float x, float y, float left, float top, float width, float height) {
    return x >= left && y >= top && x <= left + width && y <= top + height;
}

static int mdb_target_at(MdbShowcase *showcase, float x, float y) {
    if (mdb_inside(x, y, 14.0f, 27.0f, 141.0f, 23.0f)) return TARGET_DRAWING;
    if (mdb_inside(x, y, 165.0f, 27.0f, 141.0f, 23.0f)) return TARGET_INTERACTION;
    if (showcase->view == VIEW_INTERACTION &&
        mdb_inside(x, y, 76.0f, 108.0f, 168.0f, 48.0f)) return TARGET_BUTTON;
    return TARGET_NONE;
}

static void mdb_activate(MdbShowcase *showcase, uint64_t timestamp_ns) {
    ++showcase->activations;
    showcase->transition_started_ns = timestamp_ns;
}

static void mdb_draw_chrome(DoodleCanvas *canvas, const MdbShowcase *showcase) {
    mdb_round_rect(canvas, 0.0f, 0.0f, 320.0f, 54.0f, 0.0f, COLOR_NAVY);
    mdb_label(canvas, "MAGIC DOODLE BOARD", 16.0f, 17.0f, 9.0f, COLOR_PALE);
    mdb_label(canvas, "M4.5 \302\267 C", 258.0f, 17.0f, 9.0f, COLOR_PALE);

    mdb_round_rect(canvas, 14.0f, 27.0f, 141.0f, 23.0f, 8.0f,
                   showcase->view == VIEW_DRAWING ? COLOR_PAPER : COLOR_TAB);
    mdb_round_rect(canvas, 165.0f, 27.0f, 141.0f, 23.0f, 8.0f,
                   showcase->view == VIEW_INTERACTION ? COLOR_PAPER : COLOR_TAB);
    mdb_label(canvas, "Drawing", 56.0f, 43.0f, 10.0f,
              showcase->view == VIEW_DRAWING ? COLOR_NAVY : COLOR_WHITE);
    mdb_label(canvas, "Interaction", 202.0f, 43.0f, 10.0f,
              showcase->view == VIEW_INTERACTION ? COLOR_NAVY : COLOR_WHITE);

    mdb_round_rect(canvas, 16.0f, 60.0f, 288.0f, 146.0f, 15.0f,
                   showcase->view == VIEW_INTERACTION ? COLOR_PANEL_INTERACTION : COLOR_PANEL);
    mdb_label(canvas, "1 / 2 views  \302\267  Enter / Space activates  \302\267  Esc exits",
              16.0f, 228.0f, 8.0f, COLOR_INK);
}

static void mdb_draw_artwork(MdbShowcase *showcase, DoodleCanvas *canvas) {
    doodle_canvas_save(canvas);
    doodle_canvas_translate(canvas, 20.0f, 70.0f);
    doodle_canvas_scale(canvas, 0.92f, 0.92f);
    mdb_round_rect(canvas, 0.0f, 0.0f, 350.0f, 122.0f, 20.0f, COLOR_NAVY);
    mdb_round_rect(canvas, 16.0f, 12.0f, 8.0f, 88.0f, 4.0f, COLOR_CORAL);
    mdb_round_rect(canvas, 28.0f, 13.0f, 62.0f, 8.0f, 4.0f, COLOR_GOLD);
    mdb_round_rect(canvas, 28.0f, 24.0f, 62.0f, 52.0f, 9.0f, COLOR_PALE);
    if (doodle_canvas_draw_image(canvas, showcase->image,
            (DoodleRect){32.0f, 27.0f, 54.0f, 46.0f}, DOODLE_IMAGE_SAMPLING_NEAREST) != DOODLE_OK) {
        showcase->callback_error = 1;
    }
    mdb_round_rect(canvas, 110.0f, 14.0f, 129.0f, 8.0f, 4.0f, COLOR_MINT);
    mdb_label(canvas, "MDB Luna", 110.0f, 48.0f, 18.0f, COLOR_WHITE);
    mdb_label(canvas, "Clip \302\267 translate \302\267 scale", 110.0f, 69.0f, 10.0f, COLOR_PALE);
    mdb_label(canvas, "PNG \302\267 Roboto \302\267 M4.5", 110.0f, 88.0f, 10.0f, COLOR_PALE);
    mdb_round_rect(canvas, 28.0f, 91.0f, 183.0f, 13.0f, 6.0f, COLOR_MINT);
    mdb_round_rect(canvas, 284.0f, 96.0f, 92.0f, 38.0f, 13.0f, COLOR_CORAL);
    mdb_round_rect(canvas, 292.0f, 104.0f, 50.0f, 7.0f, 3.0f, COLOR_GOLD);
    doodle_canvas_restore(canvas);
}

static float mdb_transition_progress(const MdbShowcase *showcase, uint64_t now_ns) {
    if (!showcase->transition_started_ns || now_ns <= showcase->transition_started_ns) return 0.0f;
    const uint64_t elapsed = now_ns - showcase->transition_started_ns;
    return elapsed >= 600000000ULL ? 1.0f : (float)elapsed / 600000000.0f;
}

static void mdb_draw_interaction(MdbShowcase *showcase, DoodleCanvas *canvas,
                                uint64_t now_ns) {
    const int hovered = showcase->pointer_valid &&
        mdb_target_at(showcase, showcase->pointer_x, showcase->pointer_y) == TARGET_BUTTON;
    const int pressed = showcase->pressed_target == TARGET_BUTTON || showcase->keyboard_pressed;
    const float progress = mdb_transition_progress(showcase, now_ns);
    const float pulse = pressed ? 0.96f : 0.96f + 0.04f * progress;
    const float center_x = 160.0f;
    const float center_y = 132.0f;
    const uint8_t alpha[6] = {7U, 10U, 14U, 19U, 25U, 32U};

    mdb_label(canvas, "CLICK THE CARD OR USE ENTER / SPACE", 42.0f, 88.0f,
              9.0f, COLOR_INK);

    doodle_canvas_save(canvas);
    doodle_canvas_translate(canvas, center_x, center_y);
    doodle_canvas_scale(canvas, pulse, pulse);
    doodle_canvas_translate(canvas, -center_x, -center_y);
    for (uint32_t i = 0; i < 6U; ++i) {
        const uint32_t shade = ((uint32_t)alpha[i] << 24U) | (COLOR_SHADOW & 0x00ffffffU);
        mdb_round_rect(canvas, 76.0f, 108.0f + (float)(12U - i), 168.0f,
                       48.0f, 15.0f, shade);
    }
    const uint32_t button_color = pressed ? COLOR_BUTTON_PRESSED :
        (hovered ? COLOR_BUTTON_HOVER : COLOR_BUTTON);
    mdb_round_rect(canvas, 76.0f, 108.0f, 168.0f, 48.0f, 15.0f, button_color);
    mdb_round_rect(canvas, 84.0f, 114.0f, 6.0f, 36.0f, 3.0f, COLOR_GOLD);
    mdb_label(canvas, "Activate", 131.0f, 137.0f, 14.0f, COLOR_WHITE);
    doodle_canvas_restore(canvas);

    char count[32];
    (void)snprintf(count, sizeof(count), "Activated %02u", showcase->activations % 100U);
    mdb_label(canvas, count, 123.0f, 174.0f, 10.0f, COLOR_INK);
    mdb_round_rect(canvas, 104.0f, 183.0f, 112.0f, 6.0f, 3.0f, COLOR_TRACK);
    if (progress > 0.0f) {
        mdb_round_rect(canvas, 104.0f, 183.0f, 112.0f * progress, 6.0f, 3.0f, COLOR_PROGRESS);
    }
}

static void mdb_on_event(void *user_data, const BoardEvent *event) {
    MdbShowcase *showcase = (MdbShowcase *)user_data;
    if (!showcase || !event) return;
    switch (event->type) {
        case BOARD_EVENT_RESIZE:
        case BOARD_EVENT_SCALE_CHANGED:
            if (magic_context_resize(showcase->magic, event->data.resize.width,
                                     event->data.resize.height, event->data.resize.scale) != MAGIC_OK) {
                showcase->callback_error = 1;
                if (showcase->app) board_app_request_quit(showcase->app);
            }
            break;
        case BOARD_EVENT_POINTER_MOVE:
            mdb_pointer_to_scene(showcase, event->data.pointer.x, event->data.pointer.y);
            break;
        case BOARD_EVENT_POINTER_DOWN:
            mdb_pointer_to_scene(showcase, event->data.pointer.x, event->data.pointer.y);
            if (event->data.pointer.button == BOARD_POINTER_BUTTON_LEFT) {
                showcase->pressed_target = mdb_target_at(showcase, showcase->pointer_x,
                                                         showcase->pointer_y);
            }
            break;
        case BOARD_EVENT_POINTER_UP: {
            mdb_pointer_to_scene(showcase, event->data.pointer.x, event->data.pointer.y);
            const int released_target = mdb_target_at(showcase, showcase->pointer_x,
                                                      showcase->pointer_y);
            if (event->data.pointer.button == BOARD_POINTER_BUTTON_LEFT &&
                showcase->pressed_target == released_target) {
                if (released_target == TARGET_DRAWING) showcase->view = VIEW_DRAWING;
                else if (released_target == TARGET_INTERACTION) showcase->view = VIEW_INTERACTION;
                else if (released_target == TARGET_BUTTON) mdb_activate(showcase, event->timestamp_ns);
            }
            showcase->pressed_target = TARGET_NONE;
            break;
        }
        case BOARD_EVENT_POINTER_CANCEL:
        case BOARD_EVENT_FOCUS:
            showcase->pressed_target = TARGET_NONE;
            showcase->keyboard_pressed = 0;
            break;
        case BOARD_EVENT_KEY_DOWN:
            if (event->data.key.repeat) break;
            if (event->data.key.key == '1') showcase->view = VIEW_DRAWING;
            else if (event->data.key.key == '2') showcase->view = VIEW_INTERACTION;
            else if (event->data.key.key == 27) {
                if (showcase->app) board_app_request_quit(showcase->app);
            } else if (showcase->view == VIEW_INTERACTION &&
                       (event->data.key.key == 13 || event->data.key.key == 32)) {
                showcase->keyboard_pressed = 1;
            }
            break;
        case BOARD_EVENT_KEY_UP:
            if (showcase->keyboard_pressed &&
                (event->data.key.key == 13 || event->data.key.key == 32)) {
                showcase->keyboard_pressed = 0;
                mdb_activate(showcase, event->timestamp_ns);
            }
            break;
        default:
            break;
    }
}

static void mdb_on_frame(void *user_data, uint64_t timestamp_ns, double delta_seconds) {
    MdbShowcase *showcase = (MdbShowcase *)user_data;
    (void)delta_seconds;
    if (!showcase || !showcase->app) return;
    MagicFrame *magic_frame = NULL;
    DoodleCanvas *canvas = NULL;
    if (magic_context_begin_frame(showcase->magic, &magic_frame) != MAGIC_OK || !magic_frame) {
        showcase->callback_error = 1;
        board_app_request_quit(showcase->app);
        return;
    }
    if (doodle_renderer_begin_frame(showcase->renderer, magic_frame, &canvas) != DOODLE_OK || !canvas) {
        (void)magic_context_discard_frame(showcase->magic, magic_frame);
        showcase->callback_error = 1;
        board_app_request_quit(showcase->app);
        return;
    }

    const MdbViewport viewport = mdb_viewport(showcase);
    doodle_canvas_clear(canvas, mdb_color(COLOR_PAPER));
    doodle_canvas_save(canvas);
    doodle_canvas_translate(canvas, viewport.render_offset_x, viewport.render_offset_y);
    doodle_canvas_scale(canvas, viewport.render_scale, viewport.render_scale);
    mdb_draw_chrome(canvas, showcase);
    doodle_canvas_save(canvas);
    doodle_canvas_clip_rect(canvas, (DoodleRect){24.0f, 68.0f, 272.0f, 128.0f});
    if (showcase->view == VIEW_DRAWING) mdb_draw_artwork(showcase, canvas);
    else mdb_draw_interaction(showcase, canvas, timestamp_ns);
    doodle_canvas_restore(canvas);
    doodle_canvas_restore(canvas);

    const DoodleResult draw_result = doodle_renderer_end_frame(showcase->renderer, canvas);
    const MagicResult present_result = magic_context_end_frame(showcase->magic, magic_frame);
    if (draw_result != DOODLE_OK || present_result != MAGIC_OK || showcase->callback_error) {
        showcase->callback_error = 1;
        board_app_request_quit(showcase->app);
        return;
    }
}

static int mdb_read_file(const char *path, uint8_t **out_bytes, uint64_t *out_length) {
    FILE *file = fopen(path, "rb");
    long length;
    uint8_t *bytes;
    if (!file) return 0;
    if (fseek(file, 0, SEEK_END) != 0 || (length = ftell(file)) <= 0 ||
        fseek(file, 0, SEEK_SET) != 0) {
        (void)fclose(file);
        return 0;
    }
    bytes = (uint8_t *)malloc((size_t)length);
    if (!bytes) { (void)fclose(file); return 0; }
    if (fread(bytes, 1U, (size_t)length, file) != (size_t)length) {
        free(bytes);
        (void)fclose(file);
        return 0;
    }
    (void)fclose(file);
    *out_bytes = bytes;
    *out_length = (uint64_t)length;
    return 1;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        (void)fprintf(stderr, "usage: %s <alpha-gradient.png>\n", argv[0]);
        return 2;
    }
    MdbShowcase showcase = {0};
    uint8_t *png_bytes = NULL;
    uint64_t png_length = 0;
    BoardBackendConfig backend_config = {
        sizeof(BoardBackendConfig), BOARD_ABI_VERSION, BOARD_BACKEND_SDL2,
        "MDB Showcase C", 320U, 240U, 1.0f, 1U, BOARD_HOST_MODE_FULLSCREEN_OWNED
    };
    MagicConfig magic_config = {sizeof(MagicConfig), MAGIC_ABI_VERSION, MAGIC_BACKEND_CPU, 1U};
    DoodleRendererConfig doodle_config = {sizeof(DoodleRendererConfig), DOODLE_ABI_VERSION, 0U};
    BoardAppCallbacks callbacks = {0};
    BoardAppConfig app_config = {0};
    BoardResult board_result = BOARD_OK;
    int exit_code = 1;

    if (!mdb_read_file(argv[1], &png_bytes, &png_length)) {
        (void)fprintf(stderr, "could not read PNG: %s\n", argv[1]);
        goto cleanup;
    }
    board_result = board_backend_create(&backend_config, &showcase.backend);
    if (board_result != BOARD_OK) {
        (void)fprintf(stderr, "board_backend_create failed: %d\n", (int)board_result);
        goto cleanup;
    }
    if (magic_context_create(board_backend_surface(showcase.backend), &magic_config,
                             &showcase.magic) != MAGIC_OK) {
        (void)fprintf(stderr, "magic_context_create failed\n");
        goto cleanup;
    }
    if (doodle_renderer_create(doodle_skia_provider(), showcase.magic, &doodle_config,
                               &showcase.renderer) != DOODLE_OK) {
        (void)fprintf(stderr, "doodle_renderer_create failed\n");
        goto cleanup;
    }
    if (doodle_image_create_png(showcase.renderer, png_bytes, png_length,
                                &showcase.image) != DOODLE_OK) {
        (void)fprintf(stderr, "doodle_image_create_png failed\n");
        goto cleanup;
    }
    free(png_bytes);
    png_bytes = NULL;

    callbacks.struct_size = sizeof(callbacks);
    callbacks.abi_version = BOARD_ABI_VERSION;
    callbacks.on_event = mdb_on_event;
    callbacks.on_frame = mdb_on_frame;
    app_config.struct_size = sizeof(app_config);
    app_config.abi_version = BOARD_ABI_VERSION;
    app_config.backend = showcase.backend;
    app_config.callbacks = callbacks;
    app_config.user_data = &showcase;
    board_result = board_app_create(&app_config, &showcase.app);
    if (board_result != BOARD_OK) {
        (void)fprintf(stderr, "board_app_create failed: %d\n", (int)board_result);
        goto cleanup;
    }
    board_result = board_app_start(showcase.app);
    if (board_result != BOARD_OK) {
        (void)fprintf(stderr, "board_app_start failed: %d\n", (int)board_result);
        goto cleanup;
    }
    (void)printf("MDB C showcase: 1/2 switches views, click or Enter/Space activates, Esc exits\n");
    board_result = board_app_run(showcase.app);
    if (board_result != BOARD_OK || showcase.callback_error) {
        (void)fprintf(stderr, "showcase stopped with Board result %d%s\n", (int)board_result,
                      showcase.callback_error ? " and a render callback error" : "");
        goto cleanup;
    }
    exit_code = 0;

cleanup:
    if (showcase.app) board_app_destroy(showcase.app);
    if (showcase.image) doodle_image_release(showcase.image);
    if (showcase.renderer) doodle_renderer_destroy(showcase.renderer);
    if (showcase.magic) magic_context_destroy(showcase.magic);
    if (showcase.backend) board_backend_destroy(showcase.backend);
    free(png_bytes);
    return exit_code;
}
