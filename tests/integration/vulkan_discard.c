/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include <board/board_backend.h>
#include <magic/magic_context.h>

int main(void) {
    BoardBackend *backend = NULL;
    MagicContext *magic = NULL;
    MagicFrame *frame = NULL;
    BoardBackendConfig board = { sizeof(board), BOARD_ABI_VERSION, BOARD_BACKEND_SDL3, "Vulkan discard", 320, 240, 1.0f, 0, BOARD_HOST_MODE_FULLSCREEN_OWNED };
    MagicConfig config = { sizeof(config), MAGIC_ABI_VERSION, MAGIC_BACKEND_VULKAN, 1 };
    int result = 1;

    if (board_backend_create(&board, &backend) != BOARD_OK ||
        magic_context_create(board_backend_surface(backend), &config, &magic) != MAGIC_OK) goto cleanup;
    for (unsigned i = 0; i < 2; ++i) {
        if (magic_context_begin_frame(magic, &frame) != MAGIC_OK) goto cleanup;
        MagicResult discard_result = magic_context_discard_frame(magic, frame);
        frame = NULL;
        if (discard_result != MAGIC_OK) goto cleanup;
    }
    result = 0;

cleanup:
    if (frame && magic) (void)magic_context_discard_frame(magic, frame);
    if (magic) magic_context_destroy(magic);
    if (backend) board_backend_destroy(backend);
    return result;
}
