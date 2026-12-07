/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include <board/board_backend.h>
#include <magic/magic_context.h>
#include <doodle/doodle_renderer.h>
int main(void) {
    if (BOARD_ABI_VERSION != MAGIC_ABI_VERSION || MAGIC_ABI_VERSION != DOODLE_ABI_VERSION) return 1;
    if (!board_backend_name(0) || !magic_context_backend_name(0) || !doodle_renderer_name(0)) return 2;
#if MDB_CONSUMER_LINK_SKIA
    if (!doodle_skia_provider()) return 3;
#endif
    return 0;
}
