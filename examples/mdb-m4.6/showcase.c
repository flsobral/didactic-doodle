/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include "showcase.h"
#include "demo.h"
#include <magic/magic_interop.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <zlib.h>
#include <sys/resource.h>
#ifdef __APPLE__
#include <malloc/malloc.h>
#else
#include <malloc.h>
#endif

enum { SAMPLES = 360 };
typedef struct Sample {
    uint64_t update, acquire, draw, present, interval, cpu, rss;
    int64_t blocks, live;
} Sample;

struct Showcase {
    MdbDemo demo;
    int initialized, suspended, benchmark, movie, finished, index, settling;
    uint64_t launch, attached, context, submitted, last, now, down, prior_cpu;
    float down_x, down_y;
    uint32_t contact;
    int landscape;
    void *orientation_user;
    void (*orientation_changed)(void *user, int landscape);
    char directory[1024];
    const char *backend;
    Sample samples[SAMPLES];
    gzFile stream;
};

static uint64_t nanos(clockid_t clock) {
    struct timespec t;
    clock_gettime(clock, &t);
    return (uint64_t)t.tv_sec * 1000000000 + t.tv_nsec;
}

uint64_t showcase_now(void) { return nanos(CLOCK_MONOTONIC); }

static const char *const scenes[] = {"gallery", "dashboard", "quotes", "selector"};
const char *showcase_scene(Showcase *s) { return scenes[s->demo.scene]; }

static int scene_index(const char *name) {
    if (!name || !*name) return SCENE_SELECTOR;
    for (int i = 0; i <= SCENE_SELECTOR; ++i)
        if (!strcmp(name, scenes[i])) return i;
    return -1;
}

int showcase_prefers_landscape(const Showcase *s, const char *launch_scene) {
    const int scene = s && s->initialized ? s->demo.scene : scene_index(launch_scene);
    return scene == SCENE_DASHBOARD || scene == SCENE_GALLERY;
}

static void update_orientation(Showcase *s) {
    int landscape = showcase_prefers_landscape(s, NULL);
    if (s->landscape == landscape) return;
    s->landscape = landscape;
    if (s->orientation_changed) s->orientation_changed(s->orientation_user, landscape);
}

static FILE *output(Showcase *s, const char *name, const char *mode) {
    char path[1100];
    snprintf(path, sizeof(path), "%s/%s", s->directory, name);
    return fopen(path, mode);
}

static void trace(Showcase *s, const char *action) {
    MdbDemo *d = &s->demo;
    FILE *f = output(s, "showcase.log", "a");
    if (!f) return;
    fprintf(f, "%llu %s %s time=%.3f paused=%d test=%d clip=%d tab=%d product=%d menu=%d sheet=%.3f\n",
            (unsigned long long)showcase_now(), action, showcase_scene(s), d->seconds,
            d->paused, d->test_mode, d->clip_enabled, d->gallery_tab, d->selected_product,
            d->menu_open, d->sheet_progress);
    fclose(f);
}

static void fail(Showcase *s, const char *stage) {
    s->demo.callback_error = 1;
    trace(s, stage);
    fprintf(stderr, "MDB showcase failure at %s\n", stage);
    board_app_request_quit(s->demo.app);
}

static int resources(Showcase *s, const ShowcaseOptions *o) {
    static const char *const names[] = {DEMO_FONT_FILES, DEMO_QUOTES_FILE, DEMO_GALLERY_FILE};
    static const char *const families[] = {BOLD, HEAVY, ITALIC};
    MdbDemo *d = &s->demo;
    for (unsigned i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
        uint64_t n = 0;
        uint8_t *bytes = o->read(o->assets, names[i], &n);
        if (!bytes) return 0;
        int ok;
        if (i < 3)
            ok = doodle_renderer_register_font(d->renderer, families[i], bytes, n) == DOODLE_OK;
        else if (i == 3)
            ok = demo_load_quotes(d, bytes, n);
        else
            ok = doodle_image_create_png(d->renderer, bytes, n, &d->image) == DOODLE_OK;
        free(bytes);
        if (!ok) { trace(s, names[i]); return 0; }
    }
    return 1;
}

void showcase_pause(Showcase *s, int paused) {
    if (!s) return;
    s->suspended = paused;
    s->last = s->down = 0;
    s->demo.pressed_target = TARGET_NONE;
    if (s->initialized) trace(s, paused ? "pause" : "resume");
}

int showcase_back(Showcase *s) {
    if (!s || s->demo.scene == SCENE_SELECTOR) return 0;
    s->down = 0;
    s->demo.pressed_target = TARGET_NONE;
    if (s->demo.scene != SCENE_QUOTES || !demo_scene_key_down(&s->demo, 27, s->now)) {
        s->demo.capture_freeze = 0;
        demo_reset_scene(&s->demo, SCENE_SELECTOR);
    }
    trace(s, "back");
    update_orientation(s);
    return 1;
}

static void event(void *user, const BoardEvent *e) {
    Showcase *s = user;
    MdbDemo *d = &s->demo;
    if (e->type == BOARD_EVENT_RESIZE || e->type == BOARD_EVENT_SCALE_CHANGED) {
        d->pressed_target = TARGET_NONE;
        s->down = 0;
        if (magic_context_resize(d->magic, e->data.resize.width, e->data.resize.height,
                                 e->data.resize.scale) != MAGIC_OK) fail(s, "error-resize");
        else trace(s, "resize");
        return;
    }
    if (e->type == BOARD_EVENT_PAUSE || e->type == BOARD_EVENT_RESUME) {
        showcase_pause(s, e->type == BOARD_EVENT_PAUSE);
        return;
    }
    if (s->suspended || s->benchmark || s->movie) return;
    if (e->type == BOARD_EVENT_POINTER_DOWN) {
        s->down = e->timestamp_ns;
        s->contact = e->data.pointer.pointer_id;
        s->down_x = e->data.pointer.x;
        s->down_y = e->data.pointer.y;
    } else if (e->type == BOARD_EVENT_POINTER_CANCEL || e->type == BOARD_EVENT_FOCUS)
        s->down = 0;
    else if (e->type == BOARD_EVENT_POINTER_UP && s->contact == e->data.pointer.pointer_id) {
        if (s->down && e->timestamp_ns >= s->down + 650000000 &&
            hypotf(e->data.pointer.x - s->down_x, e->data.pointer.y - s->down_y) < 24 &&
            d->scene != SCENE_SELECTOR) {
            s->down = 0;
            d->capture_freeze = 0;
            demo_reset_scene(d, SCENE_SELECTOR);
            trace(s, "return");
            update_orientation(s);
            return;
        }
        s->down = 0;
    }
    BoardSurfaceMetrics m = {sizeof(m), BOARD_ABI_VERSION};
    if (board_surface_query_metrics(board_backend_surface(d->backend), BOARD_ABI_VERSION, &m) != BOARD_OK) {
        fail(s, "error-metrics");
        return;
    }
    BoardEvent input = *e;
    input.timestamp_ns = s->now;
    int previous = d->scene;
    if (demo_input(d, &input, m.logical_width, m.logical_height)) showcase_back(s);
    else if (previous != d->scene) update_orientation(s);
    if (e->type == BOARD_EVENT_POINTER_UP) trace(s, "tap");
}

static int save_samples(Showcase *s, unsigned width, unsigned height) {
    FILE *f = output(s, "benchmark.csv", "w");
    if (!f) return 0;
    fprintf(f, "backend,scene,width,height,frame,update_ns,acquire_ns,draw_ns,present_ns,"
               "interval_ns,cpu_ns,rss_bytes,blocks,live_bytes,startup_ns\n");
    for (int i = 0; i < SAMPLES; ++i) {
        Sample *r = &s->samples[i];
        fprintf(f, "%s,%s,%u,%u,%d,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld\n",
                s->backend, showcase_scene(s), width, height, i, (long long)r->update,
                (long long)r->acquire, (long long)r->draw, (long long)r->present,
                (long long)r->interval, (long long)r->cpu, (long long)r->rss,
                (long long)r->blocks, (long long)r->live, (long long)(s->submitted - s->launch));
    }
    int ok = !ferror(f);
    return fclose(f) == 0 && ok;
}

static void process_sample(Showcase *s, Sample *r) {
    uint64_t cpu = nanos(CLOCK_PROCESS_CPUTIME_ID);
    r->cpu = s->prior_cpu ? cpu - s->prior_cpu : 0;
    s->prior_cpu = cpu;
    if (s->index % 30) {
        r->rss = r[-1].rss;
        r->blocks = r[-1].blocks;
        r->live = r[-1].live;
        return;
    }
    struct rusage usage = {0};
    getrusage(RUSAGE_SELF, &usage);
#ifdef __APPLE__
    r->rss = usage.ru_maxrss;
    malloc_statistics_t stats = {0};
    malloc_zone_statistics(NULL, &stats);
    r->blocks = stats.blocks_in_use;
    r->live = stats.size_in_use;
#else
    r->rss = (uint64_t)usage.ru_maxrss * 1024;
    r->blocks = -1;
    r->live = mallinfo().uordblks;
#endif
}

/* Presentation capture is opt-in and mutually exclusive with timing. */
static int record(Showcase *s, MagicFrame *frame) {
    MagicCpuInterop p = {sizeof(p), MAGIC_ABI_VERSION};
    if (magic_frame_query_interop(frame, MAGIC_INTEROP_CPU, MAGIC_ABI_VERSION, &p, sizeof(p)) != MAGIC_OK)
        return 0;
    if (!s->stream) {
        char path[1100];
        snprintf(path, sizeof(path), "%s/movie.gz", s->directory);
        s->stream = gzopen(path, "wb1");
        if (!s->stream || gzprintf(s->stream, "%u %u %s\n", p.width, p.height,
            p.format == MAGIC_PIXEL_FORMAT_BGRA8888 ? "bgra" : "rgba") <= 0) return 0;
    }
    for (unsigned y = 0; y < p.height; ++y)
        if (gzwrite(s->stream, (uint8_t *)p.pixels + y * p.stride, p.width * 4) != (int)p.width * 4)
            return 0;
    return 1;
}

static void frame(void *user, uint64_t timestamp, double delta) {
    Showcase *s = user;
    MdbDemo *d = &s->demo;
    (void)delta;
    if (s->suspended || s->finished || d->callback_error) return;
    /* UIKit can finish rotating after its first layout. Keep the initial
     * composition fixed until the drawable has settled before recording. */
    int settling = s->settling > 0;
    uint64_t start = showcase_now();
    uint64_t interval = s->last ? start - s->last : 0;
    s->last = start;
    if (s->movie || s->benchmark)
        s->now = 1000000000ULL + (uint64_t)s->index * 1000000000 / 30;
    else if (s->now && interval)
        s->now += interval;
    else if (!s->now)
        s->now = timestamp;
    demo_advance_clock(d, s->now);
    demo_advance_capture_sequence(d, s->now);
    if (s->movie && d->scene == SCENE_DASHBOARD && s->index == 330 && d->paused)
        dashboard_activate(d, DASH_TARGET_PAUSE, s->now);
    uint64_t updated = showcase_now();
    MagicFrame *mf = NULL;
    DoodleCanvas *c = NULL;
    if (magic_context_begin_frame(d->magic, &mf) != MAGIC_OK) {
        fail(s, "error-acquire");
        return;
    }
    uint64_t acquired = showcase_now();
    unsigned w = magic_frame_width(mf), h = magic_frame_height(mf);
    float scale = magic_frame_scale(mf);
    if (!w || !h || scale <= 0 || doodle_renderer_begin_frame(d->renderer, mf, &c) != DOODLE_OK) {
        magic_context_discard_frame(d->magic, mf);
        fail(s, "error-bind");
        return;
    }
    demo_draw(d, c, s->now, w / scale, h / scale, scale, 0xFF000000u);
    if (doodle_renderer_end_frame(d->renderer, c) != DOODLE_OK || d->callback_error ||
        (s->movie && !settling && !record(s, mf))) {
        magic_context_discard_frame(d->magic, mf);
        fail(s, "error-draw");
        return;
    }
    uint64_t drawn = showcase_now();
    if (magic_context_end_frame(d->magic, mf) != MAGIC_OK) {
        fail(s, "error-present");
        return;
    }
    uint64_t end = showcase_now();
    if (!s->submitted) {
        s->submitted = end;
        FILE *f = output(s, "runtime.txt", "w");
        if (f) {
            fprintf(f, "%s %s %s %u %u %.3f surface_ns=%llu context_ns=%llu first_ns=%llu "
                       "draw_ns=%llu present_ns=%llu\n", s->backend, doodle_renderer_name(d->renderer),
                    showcase_scene(s), w, h, scale, (unsigned long long)(s->attached - s->launch),
                    (unsigned long long)(s->context - s->attached), (unsigned long long)(end - s->launch),
                    (unsigned long long)(drawn - acquired), (unsigned long long)(end - drawn));
            fclose(f);
        }
        trace(s, "submitted");
    }
    if (settling) {
        --s->settling;
        return;
    }
    if (s->benchmark) {
        Sample *r = &s->samples[s->index];
        *r = (Sample){updated - start, acquired - updated, drawn - acquired, end - drawn, interval};
        process_sample(s, r);
    }
    if ((s->movie || s->benchmark) && ++s->index == SAMPLES) {
        s->finished = 1;
        int ok = s->movie ? gzclose(s->stream) == Z_OK : save_samples(s, w, h);
        s->stream = NULL;
        if (!ok) fail(s, "error-output");
        else trace(s, "complete");
    }
}

Showcase *showcase_create(void) { return calloc(1, sizeof(Showcase)); }

void showcase_detach(Showcase *s) {
    if (!s || !s->demo.backend) return;
    MdbDemo *d = &s->demo;
    trace(s, "detach");
    s->orientation_changed = NULL;
    s->orientation_user = NULL;
    if (d->app) board_app_destroy(d->app);
    if (s->stream) gzclose(s->stream);
    s->stream = NULL;
    if (d->image) doodle_image_release(d->image);
    demo_release_text(d);
    if (d->renderer) doodle_renderer_destroy(d->renderer);
    if (d->magic) magic_context_destroy(d->magic);
    d->app = NULL;
    d->image = NULL;
    d->renderer = NULL;
    d->magic = NULL;
    d->backend = NULL;
    d->pressed_target = TARGET_NONE;
    s->down = s->last = s->submitted = 0;
}

void showcase_destroy(Showcase *s) {
    showcase_detach(s);
    free(s);
}

int showcase_attach(Showcase *s, BoardBackend *board, MagicBackend backend, const ShowcaseOptions *o) {
    if (!s || !o || !o->directory || !o->read || !board || s->demo.backend ||
        strlen(o->directory) >= sizeof(s->directory) || (o->movie && o->benchmark)) return 0;
    MdbDemo *d = &s->demo;
    strcpy(s->directory, o->directory);
    s->attached = showcase_now();
    s->launch = o->launch_ns ? o->launch_ns : s->attached;
    d->backend = board;
    MagicConfig mc = {sizeof(mc), MAGIC_ABI_VERSION, backend, 1};
    DoodleRendererConfig dc = {sizeof(dc), DOODLE_ABI_VERSION, 0};
    if (magic_context_create(board_backend_surface(board), &mc, &d->magic) != MAGIC_OK ||
        magic_context_backend(d->magic) != backend ||
        doodle_renderer_create(doodle_skia_provider(), d->magic, &dc, &d->renderer) != DOODLE_OK)
        goto failure;
    s->context = showcase_now();
    switch (magic_context_backend(d->magic)) {
        case MAGIC_BACKEND_CPU: s->backend = "cpu"; break;
        case MAGIC_BACKEND_OPENGL: s->backend = "opengl"; break;
        case MAGIC_BACKEND_METAL: s->backend = "metal"; break;
        case MAGIC_BACKEND_VULKAN: s->backend = "vulkan"; break;
        default: goto failure;
    }
    if (!resources(s, o)) goto failure;
    if (!s->initialized || o->movie || o->benchmark) {
        int selected = scene_index(o->scene);
        if (selected < 0) goto failure;
        if ((o->movie || o->benchmark) && selected == SCENE_SELECTOR) goto failure;
        demo_reset_scene(d, selected);
        s->movie = o->movie;
        s->benchmark = o->benchmark;
        s->finished = s->index = 0;
        s->settling = (s->movie || s->benchmark) ? 30 : 0;
        const char *state = o->state;
        if (s->benchmark || s->movie)
            state = selected == SCENE_DASHBOARD ? "dashboard-33" :
                    selected == SCENE_GALLERY ? "gallery-0" : "quotes-list";
        if (state && *state) {
            if (!demo_scene_apply_capture_state(d, state)) goto failure;
            d->capture_freeze = !s->movie && !s->benchmark;
        }
        if (s->movie) d->capture_sequence = selected == SCENE_QUOTES ? 2 :
                                           selected == SCENE_DASHBOARD ? 1 : 3;
    }
    BoardAppCallbacks callbacks = {sizeof(callbacks), BOARD_ABI_VERSION, NULL, event, NULL, frame, NULL};
    BoardAppConfig ac = {sizeof(ac), BOARD_ABI_VERSION, board, callbacks, s};
    if (board_app_create(&ac, &d->app) != BOARD_OK || board_app_start(d->app) != BOARD_OK) goto failure;
    s->initialized = 1;
    s->landscape = showcase_prefers_landscape(s, NULL);
    s->orientation_user = o->orientation_user;
    s->orientation_changed = o->orientation_changed;
    trace(s, "attach");
    return 1;
failure:
    trace(s, "error-attach");
    showcase_detach(s);
    return 0;
}
