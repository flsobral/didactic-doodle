/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include "magic_context_private.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

static void magic_context_set_backend_identity(MagicContext *context) {
    const char *version = NULL;
    if (context->backend == MAGIC_BACKEND_CPU) { context->backend_name = "CPU"; snprintf(context->backend_version, sizeof(context->backend_version), "%u.%u.%u", MAGIC_VERSION_MAJOR, MAGIC_VERSION_MINOR, MAGIC_VERSION_PATCH); return; }
    if (context->backend == MAGIC_BACKEND_OPENGL) { context->backend_name = "OpenGL";
#if MAGIC_BUILD_OPENGL
        version = magic_opengl_backend_version(context);
#endif
    } else if (context->backend == MAGIC_BACKEND_METAL) { context->backend_name = "Metal";
#if MAGIC_BUILD_METAL
        version = magic_metal_backend_version(context);
#endif
    } else if (context->backend == MAGIC_BACKEND_VULKAN) { context->backend_name = "Vulkan";
#if MAGIC_BUILD_VULKAN
        version = magic_vulkan_backend_version(context);
#endif
    } else if (context->backend == MAGIC_BACKEND_WEB) { context->backend_name = "WebGL";
#if MAGIC_BUILD_WEB
        version = magic_web_backend_version(context);
#endif
    } else context->backend_name = "unknown";
    snprintf(context->backend_version, sizeof(context->backend_version), "%s", version && version[0] ? version : "unknown");
}

static const MagicBackendOps magic_cpu_ops = { magic_cpu_backend_create, magic_cpu_backend_destroy, magic_cpu_backend_resize, magic_cpu_backend_begin_frame, magic_cpu_backend_end_frame, magic_cpu_backend_discard_frame };
#if MAGIC_BUILD_OPENGL
static const MagicBackendOps magic_opengl_ops = { magic_opengl_backend_create, magic_opengl_backend_destroy, magic_opengl_backend_resize, magic_opengl_backend_begin_frame, magic_opengl_backend_end_frame, magic_opengl_backend_discard_frame };
#endif
#if MAGIC_BUILD_METAL
static const MagicBackendOps magic_metal_ops = { magic_metal_backend_create, magic_metal_backend_destroy, magic_metal_backend_resize, magic_metal_backend_begin_frame, magic_metal_backend_end_frame, magic_metal_backend_discard_frame };
#endif
#if MAGIC_BUILD_VULKAN
static const MagicBackendOps magic_vulkan_ops = { magic_vulkan_backend_create, magic_vulkan_backend_destroy, magic_vulkan_backend_resize, magic_vulkan_backend_begin_frame, magic_vulkan_backend_end_frame, magic_vulkan_backend_discard_frame };
#endif
#if MAGIC_BUILD_WEB
static const MagicBackendOps magic_web_ops = { magic_web_backend_create, magic_web_backend_destroy, magic_web_backend_resize, magic_web_backend_begin_frame, magic_web_backend_end_frame, magic_web_backend_discard_frame };
#endif
MagicResult magic_context_create(BoardNativeSurface *surface, const MagicConfig *config, MagicContext **out_context) {
    MagicContext *context;
    if (!surface || !config || !out_context || config->struct_size < sizeof(*config) || config->abi_version != MAGIC_ABI_VERSION) return MAGIC_ERROR_INVALID_ARGUMENT;
    if (config->backend != MAGIC_BACKEND_CPU && config->backend != MAGIC_BACKEND_AUTO
#if MAGIC_BUILD_OPENGL
        && config->backend != MAGIC_BACKEND_OPENGL
#endif
#if MAGIC_BUILD_METAL
        && config->backend != MAGIC_BACKEND_METAL
#endif
#if MAGIC_BUILD_VULKAN
        && config->backend != MAGIC_BACKEND_VULKAN
#endif
#if MAGIC_BUILD_WEB
        && config->backend != MAGIC_BACKEND_WEB
#endif
    ) return MAGIC_ERROR_UNAVAILABLE;
    context = calloc(1, sizeof(*context)); if (!context) return MAGIC_ERROR_OUT_OF_MEMORY;
    if (config->backend == MAGIC_BACKEND_OPENGL) {
#if MAGIC_BUILD_OPENGL
        context->backend = MAGIC_BACKEND_OPENGL; context->ops = &magic_opengl_ops;
#else
        free(context); return MAGIC_ERROR_UNAVAILABLE;
#endif
    } else if (config->backend == MAGIC_BACKEND_METAL) {
#if MAGIC_BUILD_METAL
        context->backend = MAGIC_BACKEND_METAL; context->ops = &magic_metal_ops;
#else
        free(context); return MAGIC_ERROR_UNAVAILABLE;
#endif
    } else if (config->backend == MAGIC_BACKEND_VULKAN) {
#if MAGIC_BUILD_VULKAN
        context->backend = MAGIC_BACKEND_VULKAN; context->ops = &magic_vulkan_ops;
#else
        free(context); return MAGIC_ERROR_UNAVAILABLE;
#endif
    } else if (config->backend == MAGIC_BACKEND_WEB) {
#if MAGIC_BUILD_WEB
        context->backend = MAGIC_BACKEND_WEB; context->ops = &magic_web_ops;
#else
        free(context); return MAGIC_ERROR_UNAVAILABLE;
#endif
    } else { context->backend = MAGIC_BACKEND_CPU; context->ops = &magic_cpu_ops; }
    context->surface = surface;
    { MagicResult result = context->ops->create(context, surface); if (result != MAGIC_OK) { free(context); return result; } }
    magic_context_set_backend_identity(context);
    *out_context = context; return MAGIC_OK;
}
void magic_context_destroy(MagicContext *context) { if (context) { if (context->active) (void)magic_context_discard_frame(context, context->active); context->ops->destroy(context); free(context); } }
MagicResult magic_context_resize(MagicContext *context, uint32_t width, uint32_t height, float scale) { return context ? context->ops->resize(context, width, height, scale) : MAGIC_ERROR_INVALID_ARGUMENT; }
MagicResult magic_context_begin_frame(MagicContext *context, MagicFrame **out_frame) {
    MagicFrame *frame; MagicResult result; BoardSurfaceMetrics metrics = { sizeof(metrics), BOARD_ABI_VERSION, 0, 0, 0, 0, 0, 0 };
    if (!context || !out_frame || context->active) return MAGIC_ERROR_INVALID_ARGUMENT;
    *out_frame = NULL;
    if (board_surface_query_metrics(context->surface, BOARD_ABI_VERSION, &metrics) != BOARD_OK) return MAGIC_ERROR_SURFACE;
    frame = calloc(1, sizeof(*frame)); if (!frame) return MAGIC_ERROR_OUT_OF_MEMORY;
    frame->context = context; frame->sequence = ++context->sequence; frame->surface_generation = metrics.generation; frame->valid = 1;
    result = context->ops->begin_frame(context, frame); if (result != MAGIC_OK) { free(frame); return result; }
    context->active = frame; *out_frame = frame; return MAGIC_OK;
}
MagicResult magic_context_end_frame(MagicContext *context, MagicFrame *frame) { MagicResult result; if (!context || !frame || context->active != frame || !frame->valid) return MAGIC_ERROR_INVALID_ARGUMENT; result = context->ops->end_frame(context, frame); frame->valid = 0; context->active = 0; free(frame); return result; }
MagicResult magic_context_discard_frame(MagicContext *context, MagicFrame *frame) { MagicResult result; if (!context || !frame || context->active != frame || !frame->valid) return MAGIC_ERROR_INVALID_ARGUMENT; result = context->ops->discard_frame(context, frame); frame->valid = 0; context->active = 0; free(frame); return result; }
MagicBackend magic_context_backend(const MagicContext *context) { return context ? context->backend : MAGIC_BACKEND_AUTO; }
const char *magic_context_backend_name(const MagicContext *context) { return context && context->backend_name ? context->backend_name : "unknown"; }
const char *magic_context_backend_version(const MagicContext *context) { return context && context->backend_version[0] ? context->backend_version : "unknown"; }
int magic_context_is_device_lost(const MagicContext *context) { (void)context; return 0; }
uint32_t magic_frame_width(const MagicFrame *frame) { return frame ? (frame->context->backend == MAGIC_BACKEND_OPENGL ? frame->opengl.width : frame->context->backend == MAGIC_BACKEND_METAL ? frame->metal.width : frame->context->backend == MAGIC_BACKEND_VULKAN ? frame->vulkan.width : frame->context->backend == MAGIC_BACKEND_WEB ? frame->web.width : frame->cpu.width) : 0; }
uint32_t magic_frame_height(const MagicFrame *frame) { return frame ? (frame->context->backend == MAGIC_BACKEND_OPENGL ? frame->opengl.height : frame->context->backend == MAGIC_BACKEND_METAL ? frame->metal.height : frame->context->backend == MAGIC_BACKEND_VULKAN ? frame->vulkan.height : frame->context->backend == MAGIC_BACKEND_WEB ? frame->web.height : frame->cpu.height) : 0; }
uint32_t magic_frame_stride(const MagicFrame *frame) { return frame ? frame->cpu.stride : 0; }
float magic_frame_scale(const MagicFrame *frame) { return frame ? (frame->context->backend == MAGIC_BACKEND_OPENGL ? frame->opengl.scale : frame->context->backend == MAGIC_BACKEND_METAL ? frame->metal.scale : frame->context->backend == MAGIC_BACKEND_VULKAN ? frame->vulkan.scale : frame->context->backend == MAGIC_BACKEND_WEB ? frame->web.scale : frame->cpu.scale) : 0; }
uint64_t magic_frame_sequence(const MagicFrame *frame) { return frame ? frame->sequence : 0; }
uint64_t magic_frame_surface_generation(const MagicFrame *frame) { return frame ? frame->surface_generation : 0; }
int magic_frame_is_valid(const MagicFrame *frame) { return frame && frame->valid; }
MagicResult magic_frame_query_interop(MagicFrame *frame, MagicInteropId id, uint32_t version, void *out, size_t size) { if (!frame || !out || !frame->valid) return MAGIC_ERROR_INVALID_ARGUMENT; if (version != MAGIC_ABI_VERSION) return MAGIC_ERROR_VERSION; if (id == MAGIC_INTEROP_CPU && frame->context->backend == MAGIC_BACKEND_CPU) { if (size < sizeof(MagicCpuInterop)) return MAGIC_ERROR_INVALID_ARGUMENT; memcpy(out, &frame->cpu, sizeof(frame->cpu)); return MAGIC_OK; } if (id == MAGIC_INTEROP_OPENGL && frame->context->backend == MAGIC_BACKEND_OPENGL) { if (size < sizeof(MagicOpenGLInterop)) return MAGIC_ERROR_INVALID_ARGUMENT; memcpy(out, &frame->opengl, sizeof(frame->opengl)); return MAGIC_OK; } if (id == MAGIC_INTEROP_METAL && frame->context->backend == MAGIC_BACKEND_METAL) { if (size < sizeof(MagicMetalInterop)) return MAGIC_ERROR_INVALID_ARGUMENT; memcpy(out, &frame->metal, sizeof(frame->metal)); return MAGIC_OK; } if (id == MAGIC_INTEROP_VULKAN && frame->context->backend == MAGIC_BACKEND_VULKAN) { if (size < sizeof(MagicVulkanInterop)) return MAGIC_ERROR_INVALID_ARGUMENT; memcpy(out, &frame->vulkan, sizeof(frame->vulkan)); return MAGIC_OK; } if (id == MAGIC_INTEROP_WEB && frame->context->backend == MAGIC_BACKEND_WEB) { if (size < sizeof(MagicWebInterop)) return MAGIC_ERROR_INVALID_ARGUMENT; memcpy(out, &frame->web, sizeof(frame->web)); return MAGIC_OK; } return MAGIC_ERROR_UNAVAILABLE; }
