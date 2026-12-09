/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#ifndef MDB_NATIVE_SESSION_H
#define MDB_NATIVE_SESSION_H

#include <stdint.h>
#include <doodle/doodle_types.h>

typedef struct MdbNativeSession MdbNativeSession;
typedef int (*MdbNativeFrameCallback)(void *user_data);

typedef struct MdbNativeEvent {
    int32_t record[4];
    float values[5];
    uint64_t timestamp_ns;
} MdbNativeEvent;

#ifdef __cplusplus
extern "C" {
#endif

uint32_t mdb_native_bridge_abi(void);
int mdb_native_open(uint32_t bridge_abi, uint64_t required_caps,
                    uint64_t *out_token, uint64_t out_values[6]);
int mdb_native_open_window(uint32_t bridge_abi, uint64_t required_caps,
                           uint32_t width, uint32_t height, const char *title,
                           uint64_t *out_token, uint64_t out_values[6]);
int mdb_native_surface_metrics(uint64_t session, float logical[2],
                               int32_t drawable[2], float *scale,
                               uint64_t *generation);
int mdb_native_drain_events(uint64_t session, uint32_t max_events,
                            MdbNativeEvent *events, uint32_t *out_count);
int mdb_native_request_frame(uint64_t session);
int mdb_native_acquire_frame(uint64_t session, uint64_t out_values[3]);
int mdb_native_finish(uint64_t session, uint64_t frame, int present, int32_t *out_consumed);
int mdb_native_discard(uint64_t session, uint64_t frame);
int mdb_native_clear(uint64_t session, uint64_t frame, uint32_t argb);
int mdb_native_save(uint64_t session, uint64_t frame);
int mdb_native_restore(uint64_t session, uint64_t frame);
int mdb_native_translate(uint64_t session, uint64_t frame, float x, float y);
int mdb_native_scale(uint64_t session, uint64_t frame, float x, float y);
int mdb_native_rotate(uint64_t session, uint64_t frame, float degrees);
int mdb_native_clip_rect(uint64_t session, uint64_t frame, float x, float y,
                         float width, float height);
int mdb_native_draw_line(uint64_t session, uint64_t frame, float x1, float y1,
                         float x2, float y2, float stroke_width, uint32_t argb);
int mdb_native_round_rect(uint64_t session, uint64_t frame, float x, float y,
                          float width, float height, float radius, uint32_t argb);
int mdb_native_create_image(uint64_t session, const uint8_t *png,
                            uint64_t length, uint64_t *out_image);
int mdb_native_draw_image(uint64_t session, uint64_t frame, uint64_t image,
                          float x, float y, float width, float height);
int mdb_native_release_image(uint64_t session, uint64_t image);
int mdb_native_draw_label(uint64_t session, uint64_t frame, const char *utf8,
                          float x, float baseline_y, float size, uint32_t argb);
int mdb_native_measure_text(uint64_t session, const char *utf8, float size,
                            float *out_advance);
int mdb_native_draw_text_styled(uint64_t session, uint64_t frame,
    const char *utf8, float x, float baseline_y, const char *family,
    float size, uint32_t weight, uint32_t argb);
int mdb_native_measure_text_styled(uint64_t session, const char *utf8,
    const char *family, float size, uint32_t weight, float *out_advance);
int mdb_native_fill_polygon(uint64_t session, uint64_t frame,
    const DoodlePoint *points, uint32_t count, uint32_t argb);
int mdb_native_close(uint64_t session);
int mdb_native_run(uint64_t session, uint32_t max_frames,
                   MdbNativeFrameCallback callback, void *user_data);
#if defined(MDB_JNI_TEST_HOOKS)
int mdb_native_test_post_resize(uint64_t session, uint32_t width,
                                uint32_t height, float scale);
int mdb_native_test_fail_next_finish_metrics_query(void);
int mdb_native_test_fail_next_frame_cleanup(void);
int mdb_native_test_frame_cleanup_failures(void);
int mdb_native_test_registry_stress(uint32_t iterations);
int mdb_native_test_measure_c_layout(uint64_t session, const char *utf8,
    const char *family, float size, uint32_t weight, float *out_advance);
int mdb_native_test_fill_polygon_c(uint64_t session, const float *xy,
    uint32_t offset, uint32_t point_count, float translate_x,
    float translate_y, uint32_t argb);
int mdb_native_test_compare_surface_regions(uint64_t session,
    int32_t x1, int32_t y1, int32_t x2, int32_t y2,
    uint32_t pixel_width, uint32_t pixel_height);
#endif

#ifdef __cplusplus
}
#endif

#endif
