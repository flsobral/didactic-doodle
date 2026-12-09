/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#ifndef DOODLE_TEXT_H
#define DOODLE_TEXT_H
#include "doodle_renderer.h"
#ifdef __cplusplus
extern "C" {
#endif
DoodleResult doodle_text_layout_create(DoodleRenderer *renderer, const char *utf8, DoodleTextStyle style, DoodleTextLayout **out_layout);
DoodleResult doodle_text_layout_create_weighted(DoodleRenderer *renderer, const char *utf8, DoodleTextStyle style, uint32_t weight, DoodleTextLayout **out_layout);
void doodle_text_layout_retain(DoodleTextLayout *layout);
void doodle_text_layout_release(DoodleTextLayout *layout);
DoodleResult doodle_text_layout_query_metrics(DoodleTextLayout *layout, uint32_t abi_version, DoodleTextMetrics *out_metrics);
#ifdef __cplusplus
}
#endif
#endif
