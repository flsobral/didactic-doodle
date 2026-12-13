/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include <magic/magic_context.h>
#include <magic/magic_interop.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <malloc/malloc.h>

MagicResult magic_probe_begin(MagicContext *, MagicFrame **);
MagicResult magic_probe_end(MagicContext *, MagicFrame *);
static uint64_t start;
static FILE *stream;
static const char *timing;

static uint64_t nanos(void) {
    return clock_gettime_nsec_np(CLOCK_MONOTONIC_RAW);
}

MagicResult magic_context_begin_frame(MagicContext *context, MagicFrame **frame) {
    timing = getenv("MDB_TIMING");
    start = nanos();
    return magic_probe_begin(context, frame);
}

MagicResult magic_context_end_frame(MagicContext *context, MagicFrame *frame) {
    uint64_t drawn = nanos();
    const char *path = getenv("MDB_PIXELS");
    static unsigned tick;
    ++tick;
    const char *snapshot = getenv("MDB_SNAPSHOT");
    if (path && (!snapshot || tick == strtoul(snapshot, NULL, 10))) {
        MagicCpuInterop cpu = {sizeof(cpu), MAGIC_ABI_VERSION};
        if (magic_frame_query_interop(frame, MAGIC_INTEROP_CPU, MAGIC_ABI_VERSION,
                                      &cpu, sizeof(cpu)) != MAGIC_OK) abort();
        if (!stream) {
            stream = fopen(path, "wb");
            if (!stream) abort();
            fprintf(stderr, "pixels %u %u %s\n", cpu.width, cpu.height,
                    cpu.format == MAGIC_PIXEL_FORMAT_BGRA8888 ? "bgra" : "rgba");
        }
        for (uint32_t row = 0; row < cpu.height; ++row)
            if (fwrite((uint8_t *)cpu.pixels + row * cpu.stride, 4, cpu.width, stream) != cpu.width)
                abort();
        if (fflush(stream)) abort();
    }
    MagicResult result = magic_probe_end(context, frame);
    if (timing && !path) {
        uint64_t presented = nanos();
        malloc_statistics_t stats;
        malloc_zone_statistics(NULL, &stats);
        fprintf(stderr, "timing %llu %llu %u %zu\n", drawn - start, presented - start,
                stats.blocks_in_use, stats.size_in_use);
    }
    return result;
}
