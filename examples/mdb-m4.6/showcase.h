/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#ifndef MDB_SHOWCASE_H
#define MDB_SHOWCASE_H
#include <board/board_app.h>
#include <magic/magic_context.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct Showcase Showcase;
/* Return malloc-owned bytes. The loader and option strings are borrowed
 * only during attachment. directory is an app-private writable directory. */
typedef struct ShowcaseOptions {
    const char *scene, *state, *directory;
    int benchmark, movie;
    uint64_t launch_ns;
    void *assets;
    uint8_t *(*read)(void *assets, const char *name, uint64_t *length);
    /* Borrowed until detach. Called only on transitions between orientations. */
    void *orientation_user;
    void (*orientation_changed)(void *user, int landscape);
} ShowcaseOptions;

/* Before the first attachment, use the optional direct-launch scene. */
int showcase_prefers_landscape(const Showcase *s, const char *launch_scene);
uint64_t showcase_now(void);
Showcase *showcase_create(void);
/* The host owns the attached Board backend. Detach before destroying it.
 * Reattach the same Showcase to restore the current scene on a new view. */
int showcase_attach(Showcase *, BoardBackend *, MagicBackend, const ShowcaseOptions *);
void showcase_detach(Showcase *);
void showcase_destroy(Showcase *);
void showcase_pause(Showcase *, int paused);
int showcase_back(Showcase *);
const char *showcase_scene(Showcase *);
#ifdef __cplusplus
}
#endif
#endif
