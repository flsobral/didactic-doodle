/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include "demo.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __APPLE__
#include <CoreFoundation/CoreFoundation.h>
#include <CoreText/CoreText.h>
#endif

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

static int register_fonts(const char *assets) {
#ifdef __APPLE__
    const char *names[] = {"Roboto-Regular.ttf", "Roboto-Bold.ttf", DEMO_FONT_FILES};
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        char path[1024];
        if (snprintf(path, sizeof(path), "%s/%s", assets, names[i]) >= (int)sizeof(path))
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
    BoardSurfaceMetrics m = {sizeof(m), BOARD_ABI_VERSION};
    float sw = 960, sh = 600;
    if (board_surface_query_metrics(board_backend_surface(d->backend), BOARD_ABI_VERSION, &m) == BOARD_OK) {
        sw = m.logical_width;
        sh = m.logical_height;
    }
    if (demo_input(d, e, sw, sh))
        board_app_request_quit(d->app);
}

static void on_frame(void *data, uint64_t now, double delta) {
    MdbDemo *d = (MdbDemo *)data;
    (void)delta;
    if (!d || !d->app)
        return;
    if (d->frame_limit)
        now = 1000000000ULL + (uint64_t)d->frame_index * 1000000000ULL / 30;
    demo_advance_clock(d, now);
    demo_advance_capture_sequence(d, now);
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
    demo_draw(d, c, now, sw, sh, surface_scale, d->scene == SCENE_DASHBOARD ? NAVY_DARK : PAPER);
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
    if (scene == SCENE_GALLERY)
        return "Drawing Gallery";
    if (scene == SCENE_DASHBOARD)
        return "Embedded Dashboard";
    if (scene == SCENE_QUOTES)
        return "Quotes";
    return "Native mobile showcase";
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
        const char *file = "examples/mdb-m4.5/demos/assets/" DEMO_QUOTES_FILE;
        uint8_t *fixture = NULL;
        uint64_t fixture_size = 0;
        if (!read_file(file, &fixture, &fixture_size) ||
            !demo_load_quotes(&sample, fixture, fixture_size)) {
            fprintf(stderr, "quote fixture rejected\n");
            free(fixture);
            return 1;
        }
        int fixture_ok = dashboard_verify_fixture(&sample) && quotes_verify_fixture(&sample) &&
                         demo_scene_verify();
        free(fixture);
        if (!fixture_ok)
            return 1;
        puts("fixture: quote values; dashboard steps, history, mode and hit testing; Quotes "
             "dismissal/reversal; Gallery pause/clip/morph; selector mapping and touch input passed");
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
    uint8_t *png = NULL, *fixture = NULL;
    uint64_t png_size = 0, fixture_size = 0;
    int code = 1;
    int scene;
    if (strcmp(argv[1], "gallery") == 0)
        scene = SCENE_GALLERY;
    else if (strcmp(argv[1], "dashboard") == 0)
        scene = SCENE_DASHBOARD;
    else if (strcmp(argv[1], "quotes") == 0)
        scene = SCENE_QUOTES;
    else {
        fprintf(stderr, "unknown demo: %s\n", argv[1]);
        return 2;
    }
    demo_reset_scene(&d, scene);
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
    (void)snprintf(png_path, sizeof(png_path), "%s/" DEMO_GALLERY_FILE, assets);
    (void)snprintf(fixture_path, sizeof(fixture_path), "%s/" DEMO_QUOTES_FILE, assets);
    if (d.scene == SCENE_GALLERY && !read_file(png_path, &png, &png_size)) {
        fprintf(stderr, "cannot read %s\n", png_path);
        goto done;
    }
    if (d.scene == SCENE_QUOTES) {
        if (!read_file(fixture_path, &fixture, &fixture_size) ||
            !demo_load_quotes(&d, fixture, fixture_size)) {
            fprintf(stderr, "cannot load 4x30 quote fixture: %s\n", fixture_path);
            goto done;
        }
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
    demo_release_text(&d);
    if (d.renderer)
        doodle_renderer_destroy(d.renderer);
    if (d.magic)
        magic_context_destroy(d.magic);
    if (d.backend)
        board_backend_destroy(d.backend);
    free(png);
    free(fixture);
    return code;
}
