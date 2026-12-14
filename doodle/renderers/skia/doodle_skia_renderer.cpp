/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include <doodle/doodle_renderer.h>
#include <doodle/doodle_image.h>
#include <magic/magic_interop.h>
#include "include/core/SkCanvas.h"
#include "include/codec/SkCodec.h"
#include "include/core/SkBitmap.h"
#include "include/core/SkColor.h"
#include "include/core/SkData.h"
#include "include/core/SkFont.h"
#include "include/core/SkFontMetrics.h"
#include "include/core/SkFontMgr.h"
#include "include/core/SkImage.h"
#include "include/core/SkPaint.h"
#include "include/core/SkPath.h"
#include "include/core/SkSamplingOptions.h"
#include "include/core/SkSurface.h"
#include "include/core/SkStream.h"
#include "include/core/SkTypeface.h"
#include "include/gpu/GrBackendSurface.h"
#include "include/gpu/GrDirectContext.h"
#include "include/gpu/gl/GrGLInterface.h"
#include "include/gpu/gl/GrGLTypes.h"
#if defined(SK_VULKAN)
#include <vulkan/vulkan.h>
#include "include/gpu/GrBackendSemaphore.h"
#include "include/gpu/vk/GrVkBackendContext.h"
#include "include/gpu/vk/GrVkExtensions.h"
#endif
#if defined(SK_METAL)
#include "include/gpu/mtl/GrMtlTypes.h"
#endif
#include <memory>
#include <new>
#include <cctype>
#include <cstring>
#include <string>
#include <utility>
#include <unordered_map>

#ifndef DOODLE_SKIA_VERSION
#define DOODLE_SKIA_VERSION "external"
#endif

struct DoodleSkiaCanvas { SkCanvas *native; };
struct DoodleSkiaImage { sk_sp<SkImage> image; };
struct DoodleSkiaText { std::string text; SkFont font; SkPaint paint; };
struct DoodleSkiaState { sk_sp<SkSurface> surface; sk_sp<GrDirectContext> opengl;
#if defined(SK_METAL)
  sk_sp<GrDirectContext> metal;
#endif
#if defined(SK_VULKAN)
  sk_sp<GrDirectContext> vulkan; GrVkExtensions vulkan_extensions; std::unordered_map<uint64_t, sk_sp<SkSurface>> vulkan_surfaces; uint64_t vulkan_generation = 0; MagicVulkanInterop vulkan_frame{};
#endif
  std::unordered_map<std::string, sk_sp<SkTypeface>> faces;
  DoodleSkiaCanvas canvas; };
static SkColor4f skia_color(DoodleColor color) { return { color.r, color.g, color.b, color.a }; }
static SkPaint skia_paint(DoodlePaint paint) { SkPaint result; result.setColor4f(skia_color(paint.color), nullptr); result.setStyle(paint.style == DOODLE_PAINT_STROKE ? SkPaint::kStroke_Style : SkPaint::kFill_Style); result.setStrokeWidth(paint.stroke_width); result.setAntiAlias(true); return result; }
static DoodleResult skia_create(MagicContext *, const DoodleRendererConfig *, void **out_state) { DoodleSkiaState *state = new (std::nothrow) DoodleSkiaState{}; if (!state) return DOODLE_ERROR_OUT_OF_MEMORY; *out_state = state; return DOODLE_OK; }
static void skia_destroy(void *state) { delete static_cast<DoodleSkiaState *>(state); }
static sk_sp<SkSurface> skia_gl_surface(DoodleSkiaState *state, uint32_t framebuffer, uint32_t width, uint32_t height) {
  GrGLFramebufferInfo info;
  GrBackendRenderTarget target;
  if (!state->opengl) state->opengl = GrDirectContext::MakeGL(GrGLMakeNativeInterface());
  if (!state->opengl) return nullptr;
  state->opengl->resetContext();
  info = { (GrGLuint)framebuffer, 0x8058 };
  target = GrBackendRenderTarget((int)width, (int)height, 0, 0, info);
  return SkSurface::MakeFromBackendRenderTarget(state->opengl.get(), target, kBottomLeft_GrSurfaceOrigin, kRGBA_8888_SkColorType, nullptr, nullptr);
}
#if defined(SK_VULKAN)
static PFN_vkVoidFunction skia_vk_get_proc(const char *name, VkInstance instance, VkDevice device) { return device != VK_NULL_HANDLE ? vkGetDeviceProcAddr(device, name) : vkGetInstanceProcAddr(instance, name); }
#endif
static DoodleResult skia_begin(void *value, MagicFrame *frame, DoodleCanvas **out_canvas) {
  MagicCpuInterop pixels{}; MagicOpenGLInterop opengl{}; MagicMetalInterop metal{}; MagicVulkanInterop vulkan{}; MagicWebInterop web{}; DoodleSkiaState *state = static_cast<DoodleSkiaState *>(value);
  if (!state) return DOODLE_ERROR_INVALID_ARGUMENT;
  if (magic_frame_query_interop(frame, MAGIC_INTEROP_CPU, MAGIC_ABI_VERSION, &pixels, sizeof(pixels)) == MAGIC_OK) {
    SkColorType format = pixels.format == MAGIC_PIXEL_FORMAT_BGRA8888 ? kBGRA_8888_SkColorType : kRGBA_8888_SkColorType;
    state->surface = SkSurface::MakeRasterDirect(SkImageInfo::Make((int)pixels.width, (int)pixels.height, format, kPremul_SkAlphaType), pixels.pixels, pixels.stride);
  } else if (magic_frame_query_interop(frame, MAGIC_INTEROP_OPENGL, MAGIC_ABI_VERSION, &opengl, sizeof(opengl)) == MAGIC_OK) {
    state->surface = skia_gl_surface(state, opengl.framebuffer, opengl.width, opengl.height);
  } else if (magic_frame_query_interop(frame, MAGIC_INTEROP_WEB, MAGIC_ABI_VERSION, &web, sizeof(web)) == MAGIC_OK) {
    state->surface = skia_gl_surface(state, web.framebuffer, web.width, web.height);
  } else if (magic_frame_query_interop(frame, MAGIC_INTEROP_METAL, MAGIC_ABI_VERSION, &metal, sizeof(metal)) == MAGIC_OK) {
#if defined(SK_METAL)
    if (!state->metal) state->metal = GrDirectContext::MakeMetal(metal.device, metal.command_queue);
    if (state->metal) state->surface = SkSurface::MakeFromCAMetalLayer(state->metal.get(), metal.layer, kTopLeft_GrSurfaceOrigin, 1, kBGRA_8888_SkColorType, nullptr, nullptr, metal.drawable_slot);
#else
    return DOODLE_ERROR_UNAVAILABLE;
#endif
  } else if (magic_frame_query_interop(frame, MAGIC_INTEROP_VULKAN, MAGIC_ABI_VERSION, &vulkan, sizeof(vulkan)) == MAGIC_OK) {
#if defined(SK_VULKAN)
    VkInstance instance = (VkInstance)(uintptr_t)vulkan.instance; VkPhysicalDevice physical_device = (VkPhysicalDevice)(uintptr_t)vulkan.physical_device; VkDevice device = (VkDevice)(uintptr_t)vulkan.device;
    if (!state->vulkan) {
      if (!vulkan.device_features || !vulkan.instance_extensions || !vulkan.instance_extension_count || !vulkan.device_extensions || !vulkan.device_extension_count) return DOODLE_ERROR_UNAVAILABLE;
      state->vulkan_extensions.init(skia_vk_get_proc, instance, physical_device, vulkan.instance_extension_count, vulkan.instance_extensions, vulkan.device_extension_count, vulkan.device_extensions);
      GrVkBackendContext backend{}; backend.fInstance = instance; backend.fPhysicalDevice = physical_device; backend.fDevice = device; backend.fQueue = (VkQueue)(uintptr_t)vulkan.queue; backend.fGraphicsQueueIndex = vulkan.queue_family; backend.fMaxAPIVersion = VK_API_VERSION_1_1; backend.fVkExtensions = &state->vulkan_extensions; backend.fDeviceFeatures2 = static_cast<VkPhysicalDeviceFeatures2 *>(vulkan.device_features); backend.fGetProc = skia_vk_get_proc;
      state->vulkan = GrDirectContext::MakeVulkan(backend);
    }
    if (state->vulkan) {
      if (state->vulkan_generation != vulkan.surface_generation) { state->vulkan_surfaces.clear(); state->vulkan_generation = vulkan.surface_generation; }
      auto found = state->vulkan_surfaces.find(vulkan.image);
      if (found == state->vulkan_surfaces.end()) { GrVkImageInfo image{}; image.fImage = (VkImage)vulkan.image; image.fImageLayout = VK_IMAGE_LAYOUT_UNDEFINED; image.fImageTiling = VK_IMAGE_TILING_OPTIMAL; image.fFormat = (VkFormat)vulkan.image_format; image.fImageUsageFlags = vulkan.image_usage; image.fSampleCount = 1; image.fLevelCount = 1; image.fCurrentQueueFamily = vulkan.queue_family;
        GrBackendRenderTarget target((int)vulkan.width, (int)vulkan.height, image); SkColorType color_type = (vulkan.image_format == VK_FORMAT_B8G8R8A8_UNORM || vulkan.image_format == VK_FORMAT_B8G8R8A8_SRGB) ? kBGRA_8888_SkColorType : kRGBA_8888_SkColorType;
        found = state->vulkan_surfaces.emplace(vulkan.image, SkSurface::MakeFromBackendRenderTarget(state->vulkan.get(), target, kTopLeft_GrSurfaceOrigin, color_type, nullptr, nullptr)).first; }
      state->surface = found->second;
      if (state->surface) { GrBackendSemaphore wait; wait.initVulkan((VkSemaphore)vulkan.acquire_semaphore); if (!state->surface->wait(1, &wait, false)) state->surface.reset(); }
      state->vulkan_frame = vulkan;
    }
#else
    return DOODLE_ERROR_UNAVAILABLE;
#endif
  } else return DOODLE_ERROR_UNAVAILABLE;
  if (!state->surface) return DOODLE_ERROR_RENDERER;
  state->canvas.native = state->surface->getCanvas(); *out_canvas = reinterpret_cast<DoodleCanvas *>(&state->canvas); return DOODLE_OK;
}
static DoodleResult skia_end(void *value, DoodleCanvas *canvas) { DoodleSkiaState *state = static_cast<DoodleSkiaState *>(value); if (!state || canvas != reinterpret_cast<DoodleCanvas *>(&state->canvas) || !state->surface) return DOODLE_ERROR_INVALID_ARGUMENT;
#if defined(SK_VULKAN)
  if (state->vulkan_frame.render_complete_semaphore) { GrBackendSemaphore signal; GrFlushInfo info{}; signal.initVulkan((VkSemaphore)state->vulkan_frame.render_complete_semaphore); info.fNumSemaphores = 1; info.fSignalSemaphores = &signal; state->surface->flush(SkSurface::BackendSurfaceAccess::kPresent, info); if (!state->vulkan || !state->vulkan->submit()) return DOODLE_ERROR_RENDERER; state->vulkan_frame = {}; }
  else
#endif
  state->surface->flushAndSubmit(); state->canvas.native = nullptr; state->surface.reset(); return DOODLE_OK; }
static DoodleSkiaCanvas *skia_canvas(void *value) { return static_cast<DoodleSkiaCanvas *>(value); }
static DoodleResult skia_save(void *, void *canvas) { auto *c=skia_canvas(canvas); if(!c||!c->native)return DOODLE_ERROR_INVALID_ARGUMENT; c->native->save(); return DOODLE_OK; }
static DoodleResult skia_restore(void *, void *canvas) { auto *c=skia_canvas(canvas); if(!c||!c->native)return DOODLE_ERROR_INVALID_ARGUMENT; c->native->restore(); return DOODLE_OK; }
static DoodleResult skia_translate(void *, void *canvas, float x, float y) { auto *c=skia_canvas(canvas); if(!c||!c->native)return DOODLE_ERROR_INVALID_ARGUMENT; c->native->translate(x,y); return DOODLE_OK; }
static DoodleResult skia_scale(void *, void *canvas, float x, float y) { auto *c=skia_canvas(canvas); if(!c||!c->native)return DOODLE_ERROR_INVALID_ARGUMENT; c->native->scale(x,y); return DOODLE_OK; }
static DoodleResult skia_rotate(void *, void *canvas, float degrees) { auto *c=skia_canvas(canvas); if(!c||!c->native)return DOODLE_ERROR_INVALID_ARGUMENT; c->native->rotate(degrees); return DOODLE_OK; }
static DoodleResult skia_clip(void *, void *canvas, DoodleRect rect) { auto *c=skia_canvas(canvas); if(!c||!c->native)return DOODLE_ERROR_INVALID_ARGUMENT; c->native->clipRect(SkRect::MakeXYWH(rect.x,rect.y,rect.width,rect.height)); return DOODLE_OK; }
static DoodleResult skia_clear(void *, void *canvas, DoodleColor color) { auto *c=skia_canvas(canvas); if(!c||!c->native)return DOODLE_ERROR_INVALID_ARGUMENT; c->native->clear(skia_color(color)); return DOODLE_OK; }
static DoodleResult skia_rect(void *, void *canvas, DoodleRect rect, DoodlePaint paint) { auto *c=skia_canvas(canvas); if(!c||!c->native)return DOODLE_ERROR_INVALID_ARGUMENT; c->native->drawRect(SkRect::MakeXYWH(rect.x,rect.y,rect.width,rect.height),skia_paint(paint)); return DOODLE_OK; }
static DoodleResult skia_round_rect(void *, void *canvas, DoodleRect rect, float radius, DoodlePaint paint) { auto *c=skia_canvas(canvas); if(!c||!c->native)return DOODLE_ERROR_INVALID_ARGUMENT; c->native->drawRoundRect(SkRect::MakeXYWH(rect.x,rect.y,rect.width,rect.height),radius,radius,skia_paint(paint)); return DOODLE_OK; }
static DoodleResult skia_line(void *, void *canvas, DoodlePoint a, DoodlePoint b, DoodlePaint paint) { auto *c=skia_canvas(canvas); if(!c||!c->native)return DOODLE_ERROR_INVALID_ARGUMENT; c->native->drawLine(a.x,a.y,b.x,b.y,skia_paint(paint)); return DOODLE_OK; }
static DoodleResult skia_circle(void *, void *canvas, DoodlePoint center, float radius, DoodlePaint paint) { auto *c=skia_canvas(canvas); if(!c||!c->native)return DOODLE_ERROR_INVALID_ARGUMENT; c->native->drawCircle(center.x,center.y,radius,skia_paint(paint)); return DOODLE_OK; }
static DoodleResult skia_image_create(void *, const uint8_t *bytes, uint64_t length, void **out_image, uint32_t *out_width, uint32_t *out_height) {
  if(!bytes||!out_image||!out_width||!out_height||length>SIZE_MAX)return DOODLE_ERROR_INVALID_ARGUMENT;
  auto data=SkData::MakeWithCopy(bytes,(size_t)length); if(!data)return DOODLE_ERROR_OUT_OF_MEMORY;
  auto codec=SkCodec::MakeFromData(std::move(data)); if(!codec)return DOODLE_ERROR_RENDERER;
  const SkImageInfo decoded_info=SkImageInfo::Make(codec->getInfo().width(),codec->getInfo().height(),kRGBA_8888_SkColorType,kPremul_SkAlphaType);
  SkBitmap decoded; if(!decoded.tryAllocPixels(decoded_info))return DOODLE_ERROR_OUT_OF_MEMORY;
  if(codec->getPixels(decoded_info,decoded.getPixels(),decoded.rowBytes())!=SkCodec::kSuccess)return DOODLE_ERROR_RENDERER;
  decoded.setImmutable();
  auto *image=new(std::nothrow) DoodleSkiaImage{}; if(!image)return DOODLE_ERROR_OUT_OF_MEMORY;
  image->image=SkImage::MakeFromBitmap(decoded);
  if(!image->image){delete image;return DOODLE_ERROR_RENDERER;}
  *out_width=(uint32_t)image->image->width(); *out_height=(uint32_t)image->image->height(); *out_image=image; return DOODLE_OK;
}
static void skia_image_destroy(void *, void *image) { delete static_cast<DoodleSkiaImage *>(image); }
static DoodleResult skia_draw_image(void *, void *canvas, void *image_value, DoodleRect destination, uint32_t sampling) {
  auto *c=skia_canvas(canvas); auto *image=static_cast<DoodleSkiaImage *>(image_value); if(!c||!c->native||!image||!image->image)return DOODLE_ERROR_INVALID_ARGUMENT;
  SkPaint paint; paint.setFilterQuality(sampling == DOODLE_IMAGE_SAMPLING_NEAREST ? kNone_SkFilterQuality : kLow_SkFilterQuality);
  c->native->drawImageRect(image->image,SkRect::MakeXYWH(destination.x,destination.y,destination.width,destination.height),&paint); return DOODLE_OK;
}
static DoodleResult skia_text_create(void *, const char *text, DoodleTextStyle style, void **out_layout, DoodleTextMetrics *out_metrics) {
  if(!text||!out_layout||!out_metrics)return DOODLE_ERROR_INVALID_ARGUMENT;
  auto *layout=new(std::nothrow) DoodleSkiaText{}; if(!layout)return DOODLE_ERROR_OUT_OF_MEMORY;
  try { layout->text=text; } catch (...) { delete layout; return DOODLE_ERROR_OUT_OF_MEMORY; }
  if(style.family&&style.family[0]) layout->font.setTypeface(SkTypeface::MakeFromName(style.family,SkFontStyle::Normal()));
  layout->font.setSize(style.size); layout->paint.setColor4f(skia_color(style.color),nullptr); layout->paint.setAntiAlias(true);
  SkRect bounds=SkRect::MakeEmpty(); SkFontMetrics font_metrics{};
  float advance=layout->font.measureText(layout->text.c_str(),layout->text.size(),SkTextEncoding::kUTF8,&bounds);
  layout->font.getMetrics(&font_metrics);
  *out_metrics=DoodleTextMetrics{sizeof(DoodleTextMetrics),DOODLE_ABI_VERSION,advance,-font_metrics.fAscent,font_metrics.fDescent,font_metrics.fLeading,{bounds.left(),bounds.top(),bounds.width(),bounds.height()}};
  *out_layout=layout; return DOODLE_OK;
}
static void skia_text_destroy(void *, void *layout) { delete static_cast<DoodleSkiaText *>(layout); }
static DoodleResult skia_draw_text(void *, void *canvas, void *layout_value, float x, float baseline_y) {
  auto *c=skia_canvas(canvas); auto *layout=static_cast<DoodleSkiaText *>(layout_value); if(!c||!c->native||!layout)return DOODLE_ERROR_INVALID_ARGUMENT;
  c->native->drawSimpleText(layout->text.c_str(),layout->text.size(),SkTextEncoding::kUTF8,x,baseline_y,layout->font,layout->paint); return DOODLE_OK;
}

// Recreating an Android surface also recreates its renderer. Avoid assigning
// a fresh typeface ID (and fresh glyph strikes) to identical in-memory data
// still held by Skia. Keep family registration strictly renderer-local.
static sk_sp<SkTypeface> skia_data_face(const uint8_t *bytes, size_t length) {
#if defined(__ANDROID__)
  struct ReleaseWeak {
    void operator()(SkTypeface *face) const { face->weak_unref(); }
  };
  static thread_local std::unique_ptr<SkTypeface, ReleaseWeak> recent[4];
  static thread_local unsigned next = 0;
  for (const auto &weak : recent) {
    if (!weak || !weak->try_ref()) continue;
    sk_sp<SkTypeface> live(weak.get());
    auto stream = live->openStream(nullptr);
    if (stream && stream->getLength() == length && stream->getMemoryBase() &&
        std::memcmp(stream->getMemoryBase(), bytes, length) == 0)
      return live;
  }
#endif
  auto data = SkData::MakeWithCopy(bytes, length);
  if (!data) throw std::bad_alloc();
  auto face = SkTypeface::MakeFromData(std::move(data));
#if defined(__ANDROID__)
  if (face) {
    face->weak_ref();
    recent[next++ % 4].reset(face.get());
  }
#endif
  return face;
}

static DoodleResult skia_register_font(void *opaque, const char *family,
                                       const uint8_t *bytes, uint64_t length) {
  auto &faces = static_cast<DoodleSkiaState *>(opaque)->faces;
  try {
    auto face = skia_data_face(bytes, static_cast<size_t>(length));
    if (!face) return DOODLE_ERROR_INVALID_ARGUMENT;
    SkString actual;
    face->getFamilyName(&actual);
    if (std::strcmp(actual.c_str(), family) || !faces.emplace(family, std::move(face)).second)
      return DOODLE_ERROR_INVALID_ARGUMENT;
    return DOODLE_OK;
  } catch (...) { return DOODLE_ERROR_OUT_OF_MEMORY; }
}

static DoodleResult skia_weighted_text_create(void *opaque, const char *text,
    DoodleTextStyle style, uint32_t weight, void **out_layout,
    DoodleTextMetrics *out_metrics) {
  if(!text||!style.family||!style.family[0]||!out_layout||!out_metrics||
     (weight!=400U&&weight!=700U)) return DOODLE_ERROR_INVALID_ARGUMENT;
  const auto &faces = static_cast<DoodleSkiaState *>(opaque)->faces;
  SkFontStyle font_style(weight==700U?SkFontStyle::kBold_Weight:SkFontStyle::kNormal_Weight,
                         SkFontStyle::kNormal_Width,SkFontStyle::kUpright_Slant);
  sk_sp<SkTypeface> face;
  try {
    auto found = faces.find(style.family);
    if (found != faces.end()) face = found->second;
    else {
      auto manager = SkFontMgr::RefDefault();
      if (!manager) return DOODLE_ERROR_UNAVAILABLE;
      face.reset(manager->matchFamilyStyle(style.family, font_style));
    }
  } catch (...) { return DOODLE_ERROR_OUT_OF_MEMORY; }
  if(!face) return DOODLE_ERROR_UNAVAILABLE;
  SkString actual_family;face->getFamilyName(&actual_family);
  const size_t requested_size=std::strlen(style.family);
  if(requested_size!=static_cast<size_t>(actual_family.size()))return DOODLE_ERROR_UNAVAILABLE;
  for(size_t i=0;i<requested_size;i++)
    if(std::tolower(static_cast<unsigned char>(style.family[i]))!=
       std::tolower(static_cast<unsigned char>(actual_family[i])))return DOODLE_ERROR_UNAVAILABLE;
  auto *layout=new(std::nothrow) DoodleSkiaText{};
  if(!layout) return DOODLE_ERROR_OUT_OF_MEMORY;
  try { layout->text=text; } catch (...) { delete layout; return DOODLE_ERROR_OUT_OF_MEMORY; }
  layout->font.setTypeface(std::move(face));
  layout->font.setSize(style.size); layout->paint.setColor4f(skia_color(style.color),nullptr); layout->paint.setAntiAlias(true);
  SkRect bounds=SkRect::MakeEmpty(); SkFontMetrics metrics{};
  float advance=layout->font.measureText(layout->text.c_str(),layout->text.size(),SkTextEncoding::kUTF8,&bounds);
  layout->font.getMetrics(&metrics);
  *out_metrics=DoodleTextMetrics{sizeof(DoodleTextMetrics),DOODLE_ABI_VERSION,advance,-metrics.fAscent,metrics.fDescent,metrics.fLeading,{bounds.left(),bounds.top(),bounds.width(),bounds.height()}};
  *out_layout=layout; return DOODLE_OK;
}

static DoodleResult skia_fill_polygon(void *, void *canvas,
    const DoodlePoint *points, uint32_t count, DoodleColor color) {
  auto *c=skia_canvas(canvas);
  if(!c||!c->native||!points||count<3U||count>4096U) return DOODLE_ERROR_INVALID_ARGUMENT;
  SkPath path;
  path.setFillType(SkPathFillType::kEvenOdd);
  path.moveTo(points[0].x,points[0].y);
  for(uint32_t i=1;i<count;i++) path.lineTo(points[i].x,points[i].y);
  path.close();
  SkPaint paint; paint.setColor4f(skia_color(color),nullptr); paint.setStyle(SkPaint::kFill_Style); paint.setAntiAlias(true);
  c->native->drawPath(path,paint);
  return DOODLE_OK;
}

static const DoodleRendererExtensions extensions = {
  sizeof(DoodleRendererExtensions), DOODLE_ABI_VERSION,
  skia_weighted_text_create, skia_fill_polygon, skia_register_font
};

static const DoodleRendererCanvasOps canvas_ops = {
  sizeof(DoodleRendererCanvasOps), DOODLE_ABI_VERSION, skia_save, skia_restore, skia_translate, skia_scale,
  skia_rotate, skia_clip, skia_clear, skia_rect, skia_round_rect, skia_line, skia_circle,
  skia_image_create, skia_image_destroy, skia_draw_image, skia_text_create, skia_text_destroy, skia_draw_text
};
static const DoodleRendererProvider provider = { sizeof(DoodleRendererProvider), DOODLE_ABI_VERSION, "Skia", skia_create, skia_destroy, skia_begin, skia_end, nullptr, nullptr, nullptr, nullptr, DOODLE_SKIA_VERSION, &canvas_ops, &extensions };
extern "C" const DoodleRendererProvider *doodle_skia_provider(void) { return &provider; }
