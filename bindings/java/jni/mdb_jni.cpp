/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include "com_totalcross_mdb_Internal_Native.h"
#include "../../native/mdb_session.h"

#include <jni.h>
#include <atomic>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <new>
#include <vector>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#elif defined(__APPLE__)
#include <CoreFoundation/CoreFoundation.h>
#include <CoreText/CoreText.h>
#elif defined(__linux__)
#include <fontconfig/fontconfig.h>
#endif

static int mdb_jni_long_array(JNIEnv *env, jlongArray array, jsize minimum) {
    return array && env->GetArrayLength(array) >= minimum;
}

static int mdb_jni_int_array(JNIEnv *env, jintArray array, jsize minimum) {
    return array && env->GetArrayLength(array) >= minimum;
}

static int mdb_jni_float_array(JNIEnv *env, jfloatArray array, jsize minimum) {
    return array && env->GetArrayLength(array) >= minimum;
}

#if defined(MDB_JNI_TEST_HOOKS)
static std::atomic<int> mdb_jni_test_fail_array_writeback{0};

static int mdb_jni_test_fail_array_writeback_now(JNIEnv *env, int kind) {
    int expected = kind;
    if (!mdb_jni_test_fail_array_writeback.compare_exchange_strong(
            expected, 0, std::memory_order_acq_rel)) return 0;
    jclass exception = env->FindClass("java/lang/IllegalStateException");
    if (exception) {
        env->ThrowNew(exception, "injected JNI array writeback failure");
        env->DeleteLocalRef(exception);
    }
    return 1;
}
#endif

static void mdb_jni_set_long_array_region(JNIEnv *env, jlongArray array,
                                           jsize start, jsize length,
                                           const jlong *values) {
#if defined(MDB_JNI_TEST_HOOKS)
    if (mdb_jni_test_fail_array_writeback_now(env, 1)) return;
#endif
    env->SetLongArrayRegion(array, start, length, values);
}

static void mdb_jni_set_int_array_region(JNIEnv *env, jintArray array,
                                          jsize start, jsize length,
                                          const jint *values) {
#if defined(MDB_JNI_TEST_HOOKS)
    if (mdb_jni_test_fail_array_writeback_now(env, 2)) return;
#endif
    env->SetIntArrayRegion(array, start, length, values);
}

static int mdb_jni_string_utf8(JNIEnv *env, jstring text, char **out_text);

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_bridgeAbi(
    JNIEnv *, jclass) {
    return (jint)mdb_native_bridge_abi();
}

#if defined(MDB_JNI_TEST_HOOKS)
extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_NativeTestHooks_postResize(
    JNIEnv *, jclass, jlong session, jint width, jint height, jfloat scale) {
    return mdb_native_test_post_resize((uint64_t)session, (uint32_t)width,
                                       (uint32_t)height, scale);
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_NativeTestHooks_failNextFinishMetricsQuery(
    JNIEnv *, jclass) {
    return mdb_native_test_fail_next_finish_metrics_query();
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_NativeTestHooks_failNextFrameCleanup(
    JNIEnv *, jclass) {
    return mdb_native_test_fail_next_frame_cleanup();
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_NativeTestHooks_frameCleanupFailures(
    JNIEnv *, jclass) {
    return mdb_native_test_frame_cleanup_failures();
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_NativeTestHooks_registryStress(
    JNIEnv *, jclass, jint iterations) {
    if (iterations < 0) return -1;
    return mdb_native_test_registry_stress((uint32_t)iterations);
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_NativeTestHooks_measureCTextLayout(
    JNIEnv *env, jclass, jlong session, jstring text, jstring family,
    jfloat size, jint weight, jfloatArray output) {
    if (!output || env->GetArrayLength(output) < 1) return -1;
    char *utf8 = nullptr, *family_utf8 = nullptr;
    int conversion = mdb_jni_string_utf8(env, text, &utf8);
    if (conversion) return conversion;
    conversion = mdb_jni_string_utf8(env, family, &family_utf8);
    if (conversion) { free(utf8); return conversion; }
    float advance = 0.0f;
    const int status = mdb_native_test_measure_c_layout((uint64_t)session,
        utf8, family_utf8, size, (uint32_t)weight, &advance);
    free(utf8); free(family_utf8);
    if (status) return status;
    env->SetFloatArrayRegion(output, 0, 1, &advance);
    return env->ExceptionCheck() ? -8 : 0;
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_NativeTestHooks_fillPolygonC(
    JNIEnv *env, jclass, jlong session, jfloatArray input, jint offset,
    jint point_count, jfloat translate_x, jfloat translate_y, jint argb) {
    if (!input || offset < 0 || point_count < 3 || point_count > 4096) return -1;
    const jsize length = env->GetArrayLength(input);
    if (length > 8192 || offset > length || point_count > (length - offset) / 2)
        return -1;
    std::vector<float> xy((size_t)length);
    if (length) env->GetFloatArrayRegion(input, 0, length, xy.data());
    if (env->ExceptionCheck()) return -1;
    return mdb_native_test_fill_polygon_c((uint64_t)session, xy.data(),
        (uint32_t)offset, (uint32_t)point_count, translate_x, translate_y,
        (uint32_t)argb);
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_NativeTestHooks_compareSurfaceRegions(
    JNIEnv *, jclass, jlong session, jint x1, jint y1, jint x2, jint y2,
    jint width, jint height) {
    if (width < 1 || height < 1) return -1;
    return mdb_native_test_compare_surface_regions((uint64_t)session,
        x1, y1, x2, y2, (uint32_t)width, (uint32_t)height);
}

extern "C" JNIEXPORT void JNICALL Java_com_totalcross_mdb_NativeTestHooks_failNextArrayWriteback(
    JNIEnv *env, jclass, jint kind) {
    if (kind != 1 && kind != 2) {
        jclass exception = env->FindClass("java/lang/IllegalArgumentException");
        if (exception) {
            env->ThrowNew(exception, "array kind must be 1 (long) or 2 (int)");
            env->DeleteLocalRef(exception);
        }
        return;
    }
    mdb_jni_test_fail_array_writeback.store(kind, std::memory_order_release);
}
#endif

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_open(
    JNIEnv *env, jclass, jint bridge_abi, jlong required_caps, jlongArray result) {
    uint64_t token = 0;
    uint64_t values[6] = {};
    if ((uint32_t)bridge_abi != mdb_native_bridge_abi()) return -2;
    if (!result || env->GetArrayLength(result) < 6 || required_caps < 0) return -1;
    const int status = mdb_native_open((uint32_t)bridge_abi, (uint64_t)required_caps,
                                       &token, values);
    if (status != 0) return status;
    jlong output[6];
    for (int i = 0; i < 6; ++i) output[i] = (jlong)values[i];
    mdb_jni_set_long_array_region(env, result, 0, 6, output);
    if (env->ExceptionCheck()) {
        (void)mdb_native_close(token);
        return -8;
    }
    return 0;
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_openWindow(
    JNIEnv *env, jclass, jint bridge_abi, jlong required_caps, jint width,
    jint height, jstring title, jlongArray result) {
    if ((uint32_t)bridge_abi != mdb_native_bridge_abi()) return -2;
    if (!result || env->GetArrayLength(result)<6 || required_caps<0 || width<1 || height<1) return -1;
    char *utf8=nullptr; const int converted=mdb_jni_string_utf8(env,title,&utf8);
    if(converted)return converted;
    uint64_t token=0,values[6]={};
    const int status=mdb_native_open_window((uint32_t)bridge_abi,(uint64_t)required_caps,
        (uint32_t)width,(uint32_t)height,utf8,&token,values);
    free(utf8); if(status)return status;
    jlong output[6];for(int i=0;i<6;i++)output[i]=(jlong)values[i];
    mdb_jni_set_long_array_region(env,result,0,6,output);
    if(env->ExceptionCheck()){(void)mdb_native_close(token);return -8;}
    return 0;
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_surfaceMetrics(
    JNIEnv *env, jclass, jlong session, jfloatArray logical, jintArray drawable,
    jfloatArray scale, jlongArray generation) {
    if (!mdb_jni_float_array(env, logical, 2) || !mdb_jni_int_array(env, drawable, 2) ||
        !mdb_jni_float_array(env, scale, 1) || !mdb_jni_long_array(env, generation, 1)) return -1;
    float logical_values[2];
    int32_t drawable_values[2];
    float scale_value;
    uint64_t generation_value;
    const int status = mdb_native_surface_metrics((uint64_t)session, logical_values,
        drawable_values, &scale_value, &generation_value);
    if (status) return status;
    const jint drawable_output[2] = {(jint)drawable_values[0], (jint)drawable_values[1]};
    const jlong generation_output = (jlong)generation_value;
    env->SetFloatArrayRegion(logical, 0, 2, logical_values);
    env->SetIntArrayRegion(drawable, 0, 2, drawable_output);
    env->SetFloatArrayRegion(scale, 0, 1, &scale_value);
    env->SetLongArrayRegion(generation, 0, 1, &generation_output);
    return env->ExceptionCheck() ? -8 : 0;
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_drainEvents(
    JNIEnv *env, jclass, jlong session, jint max_events, jintArray records,
    jfloatArray values, jlongArray timestamps, jintArray count) {
    if (max_events < 1 || max_events > 64 || !records || !values || !timestamps || !count) return -1;
    const jsize record_count = (jsize)max_events * 4;
    const jsize value_count = (jsize)max_events * 5;
    if (env->GetArrayLength(records) < record_count || env->GetArrayLength(values) < value_count ||
        env->GetArrayLength(timestamps) < max_events || env->GetArrayLength(count) < 1) return -1;
    MdbNativeEvent *events = (MdbNativeEvent *)calloc((size_t)max_events, sizeof(*events));
    jint *record_output = (jint *)calloc((size_t)max_events * 4U, sizeof(jint));
    jfloat *value_output = (jfloat *)calloc((size_t)max_events * 5U, sizeof(jfloat));
    jlong *timestamp_output = (jlong *)calloc((size_t)max_events, sizeof(jlong));
    if (!events || !record_output || !value_output || !timestamp_output) {
        free(events); free(record_output); free(value_output); free(timestamp_output); return -8;
    }
    uint32_t received = 0;
    const int status = mdb_native_drain_events((uint64_t)session, (uint32_t)max_events,
                                               events, &received);
    if (status) {
        free(events); free(record_output); free(value_output); free(timestamp_output); return status;
    }
    for (uint32_t i = 0; i < received; ++i) {
        for (int j = 0; j < 4; ++j) record_output[i * 4U + (uint32_t)j] = events[i].record[j];
        for (int j = 0; j < 5; ++j) value_output[i * 5U + (uint32_t)j] = events[i].values[j];
        timestamp_output[i] = (jlong)events[i].timestamp_ns;
    }
    free(events);
    if (received) {
        env->SetIntArrayRegion(records, 0, (jsize)(received * 4U), record_output);
        env->SetFloatArrayRegion(values, 0, (jsize)(received * 5U), value_output);
        env->SetLongArrayRegion(timestamps, 0, (jsize)received, timestamp_output);
    }
    const jint count_output = (jint)received;
    env->SetIntArrayRegion(count, 0, 1, &count_output);
    free(record_output); free(value_output); free(timestamp_output);
    return env->ExceptionCheck() ? -8 : 0;
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_requestFrame(
    JNIEnv *, jclass, jlong session) {
    return mdb_native_request_frame((uint64_t)session);
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_acquireFrame(
    JNIEnv *env, jclass, jlong session, jlongArray result) {
    if (!mdb_jni_long_array(env, result, 3)) return -1;
    uint64_t values[3] = {};
    const int status = mdb_native_acquire_frame((uint64_t)session, values);
    if (status) return status;
    const jlong output[3] = {(jlong)values[0], (jlong)values[1], (jlong)values[2]};
    mdb_jni_set_long_array_region(env, result, 0, 3, output);
    if (env->ExceptionCheck()) {
        (void)mdb_native_discard((uint64_t)session, values[0]);
        return -8;
    }
    return 0;
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_finish(
    JNIEnv *env, jclass, jlong session, jlong frame, jboolean present, jintArray output) {
    if (!mdb_jni_int_array(env, output, 1)) return -1;
    int32_t consumed = 0;
    const int status = mdb_native_finish((uint64_t)session, (uint64_t)frame,
        present == JNI_TRUE, &consumed);
    const jint disposition = (jint)consumed;
    mdb_jni_set_int_array_region(env, output, 0, 1, &disposition);
    return status;
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_discard(
    JNIEnv *, jclass, jlong session, jlong frame) {
    return mdb_native_discard((uint64_t)session, (uint64_t)frame);
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_clear(
    JNIEnv *, jclass, jlong session, jlong frame, jint argb) {
    return mdb_native_clear((uint64_t)session, (uint64_t)frame, (uint32_t)argb);
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_save(
    JNIEnv *, jclass, jlong session, jlong frame) {
    return mdb_native_save((uint64_t)session, (uint64_t)frame);
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_restore(
    JNIEnv *, jclass, jlong session, jlong frame) {
    return mdb_native_restore((uint64_t)session, (uint64_t)frame);
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_translate(
    JNIEnv *, jclass, jlong session, jlong frame, jfloat x, jfloat y) {
    return mdb_native_translate((uint64_t)session, (uint64_t)frame, x, y);
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_scale(
    JNIEnv *, jclass, jlong session, jlong frame, jfloat x, jfloat y) {
    return mdb_native_scale((uint64_t)session, (uint64_t)frame, x, y);
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_rotate(
    JNIEnv *, jclass, jlong session, jlong frame, jfloat degrees) {
    return mdb_native_rotate((uint64_t)session, (uint64_t)frame, degrees);
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_clipRect(
    JNIEnv *, jclass, jlong session, jlong frame, jfloat x, jfloat y,
    jfloat width, jfloat height) {
    return mdb_native_clip_rect((uint64_t)session, (uint64_t)frame, x, y, width, height);
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_drawLine(
    JNIEnv *, jclass, jlong session, jlong frame, jfloat x1, jfloat y1,
    jfloat x2, jfloat y2, jfloat stroke_width, jint argb) {
    return mdb_native_draw_line((uint64_t)session, (uint64_t)frame, x1, y1,
        x2, y2, stroke_width, (uint32_t)argb);
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_roundRect(
    JNIEnv *, jclass, jlong session, jlong frame, jfloat x, jfloat y,
    jfloat width, jfloat height, jfloat radius, jint argb) {
    return mdb_native_round_rect((uint64_t)session, (uint64_t)frame, x, y,
                                 width, height, radius, (uint32_t)argb);
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_createImage(
    JNIEnv *env, jclass, jlong session, jbyteArray png, jint offset, jint length,
    jlongArray result) {
    if (!png || !mdb_jni_long_array(env, result, 1) || offset < 0 || length < 0) return -1;
    const jsize array_length = env->GetArrayLength(png);
    if ((int64_t)offset > (int64_t)array_length - (int64_t)length ||
        (uint64_t)length > 64ULL * 1024ULL * 1024ULL) return -1;
    uint8_t *copy = (uint8_t *)malloc((size_t)length ? (size_t)length : 1U);
    if (!copy) return -8;
    if (length) env->GetByteArrayRegion(png, offset, length, (jbyte *)copy);
    if (env->ExceptionCheck()) { free(copy); return -1; }
    uint64_t token = 0;
    const int status = mdb_native_create_image((uint64_t)session, copy, (uint64_t)length, &token);
    free(copy);
    if (status) return status;
    const jlong output = (jlong)token;
    mdb_jni_set_long_array_region(env, result, 0, 1, &output);
    if (env->ExceptionCheck()) {
        (void)mdb_native_release_image((uint64_t)session, token);
        return -8;
    }
    return 0;
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_drawImage(
    JNIEnv *, jclass, jlong session, jlong frame, jlong image, jfloat x,
    jfloat y, jfloat width, jfloat height) {
    return mdb_native_draw_image((uint64_t)session, (uint64_t)frame, (uint64_t)image,
                                 x, y, width, height);
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_releaseImage(
    JNIEnv *, jclass, jlong session, jlong image) {
    return mdb_native_release_image((uint64_t)session, (uint64_t)image);
}

static int mdb_jni_string_utf8(JNIEnv *env, jstring text, char **out_text) {
    if (!text || !out_text) return -1;
    const jsize length = env->GetStringLength(text);
    if (length < 0 || length > 1024 * 1024) return -1;
    const jchar *chars = env->GetStringChars(text, nullptr);
    if (!chars) return -8;
    const size_t capacity = (size_t)length * 3U + 1U;
    char *output = (char *)malloc(capacity);
    if (!output) { env->ReleaseStringChars(text, chars); return -8; }
    size_t used = 0;
    int status = 0;
    for (jsize i = 0; i < length; ++i) {
        uint32_t cp = chars[i];
        if (cp == 0) { status = -1; break; }
        if (cp >= 0xd800U && cp <= 0xdbffU) {
            if (i + 1 >= length || chars[i + 1] < 0xdc00U || chars[i + 1] > 0xdfffU) { status = -1; break; }
            cp = 0x10000U + (((cp - 0xd800U) << 10U) | ((uint32_t)chars[++i] - 0xdc00U));
        } else if (cp >= 0xdc00U && cp <= 0xdfffU) {
            status = -1; break;
        }
        if (cp < 0x80U) output[used++] = (char)cp;
        else if (cp < 0x800U) {
            output[used++] = (char)(0xc0U | (cp >> 6U));
            output[used++] = (char)(0x80U | (cp & 0x3fU));
        } else if (cp < 0x10000U) {
            output[used++] = (char)(0xe0U | (cp >> 12U));
            output[used++] = (char)(0x80U | ((cp >> 6U) & 0x3fU));
            output[used++] = (char)(0x80U | (cp & 0x3fU));
        } else {
            output[used++] = (char)(0xf0U | (cp >> 18U));
            output[used++] = (char)(0x80U | ((cp >> 12U) & 0x3fU));
            output[used++] = (char)(0x80U | ((cp >> 6U) & 0x3fU));
            output[used++] = (char)(0x80U | (cp & 0x3fU));
        }
    }
    env->ReleaseStringChars(text, chars);
    if (status) { free(output); return status; }
    output[used] = '\0';
    *out_text = output;
    return 0;
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_registerFont(
    JNIEnv *env, jclass, jstring absolute_path) {
    char *utf8_path = nullptr;
    const int conversion = mdb_jni_string_utf8(env, absolute_path, &utf8_path);
    if (conversion) return conversion;
    int status = -3;
#if defined(_WIN32)
    const int wide_length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8_path,
                                                 -1, nullptr, 0);
    if (wide_length > 0) {
        wchar_t *wide_path = (wchar_t *)calloc((size_t)wide_length, sizeof(wchar_t));
        if (!wide_path) status = -8;
        else {
            if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8_path, -1,
                                    wide_path, wide_length) > 0) {
                status = AddFontResourceExW(wide_path, FR_PRIVATE, nullptr) > 0 ? 0 : -9;
            } else status = -1;
            free(wide_path);
        }
    } else status = -1;
#elif defined(__APPLE__)
    CFURLRef url = CFURLCreateFromFileSystemRepresentation(kCFAllocatorDefault,
        (const UInt8 *)utf8_path, (CFIndex)strlen(utf8_path), false);
    if (url) {
        CFErrorRef error = nullptr;
        const Boolean registered = CTFontManagerRegisterFontsForURL(url,
            kCTFontManagerScopeProcess, &error);
        if (error) CFRelease(error);
        CFRelease(url);
        status = registered ? 0 : -9;
    } else status = -1;
#elif defined(__linux__)
    FcConfig *config = FcConfigGetCurrent();
    if (!config && FcInit()) config = FcConfigGetCurrent();
    if (config && FcConfigAppFontAddFile(config, (const FcChar8 *)utf8_path)) {
        status = FcConfigBuildFonts(config) ? 0 : -9;
    } else status = -9;
#else
    status = -3;
#endif
    free(utf8_path);
    return status;
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_drawLabel(
    JNIEnv *env, jclass, jlong session, jlong frame, jstring text, jfloat x,
    jfloat baseline_y, jfloat size, jint argb) {
    char *utf8 = nullptr;
    const int conversion = mdb_jni_string_utf8(env, text, &utf8);
    if (conversion) return conversion;
    const int status = mdb_native_draw_label((uint64_t)session, (uint64_t)frame,
        utf8, x, baseline_y, size, (uint32_t)argb);
    free(utf8);
    return status;
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_measureText(
    JNIEnv *env, jclass, jlong session, jstring text, jfloat size,
    jfloatArray output) {
    if (!output || env->GetArrayLength(output) < 1) return -1;
    char *utf8 = nullptr;
    const int conversion = mdb_jni_string_utf8(env, text, &utf8);
    if (conversion) return conversion;
    float advance = 0.0f;
    const int status = mdb_native_measure_text((uint64_t)session, utf8, size, &advance);
    free(utf8);
    if (status) return status;
    env->SetFloatArrayRegion(output, 0, 1, &advance);
    return env->ExceptionCheck() ? -1 : 0;
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_measureTextStyled(
    JNIEnv *env, jclass, jlong session, jstring text, jstring family,
    jfloat size, jint weight, jfloatArray output) {
    if (!output || env->GetArrayLength(output) < 1) return -1;
    char *utf8 = nullptr, *family_utf8 = nullptr;
    int conversion = mdb_jni_string_utf8(env, text, &utf8);
    if (conversion) return conversion;
    conversion = mdb_jni_string_utf8(env, family, &family_utf8);
    if (conversion) { free(utf8); return conversion; }
    float advance = 0.0f;
    const int status = mdb_native_measure_text_styled((uint64_t)session,
        utf8, family_utf8, size, (uint32_t)weight, &advance);
    free(utf8); free(family_utf8);
    if (status) return status;
    env->SetFloatArrayRegion(output, 0, 1, &advance);
    return env->ExceptionCheck() ? -8 : 0;
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_drawTextStyled(
    JNIEnv *env, jclass, jlong session, jlong frame, jstring text, jfloat x,
    jfloat baseline_y, jstring family, jfloat size, jint weight, jint argb) {
    char *utf8 = nullptr, *family_utf8 = nullptr;
    int conversion = mdb_jni_string_utf8(env, text, &utf8);
    if (conversion) return conversion;
    conversion = mdb_jni_string_utf8(env, family, &family_utf8);
    if (conversion) { free(utf8); return conversion; }
    const int status = mdb_native_draw_text_styled((uint64_t)session,
        (uint64_t)frame, utf8, x, baseline_y, family_utf8, size,
        (uint32_t)weight, (uint32_t)argb);
    free(utf8); free(family_utf8);
    return status;
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_fillPolygon(
    JNIEnv *env, jclass, jlong session, jlong frame, jfloatArray xy,
    jint offset, jint point_count, jint argb) {
    if (!xy || offset < 0 || point_count < 3 || point_count > 4096) return -1;
    const jsize length = env->GetArrayLength(xy);
    if (offset > length || point_count > (length - offset) / 2) return -1;
    const jsize float_count = point_count * 2;
    std::vector<jfloat> coordinates;
    std::vector<DoodlePoint> points;
    try {
        coordinates.resize((size_t)float_count);
        points.resize((size_t)point_count);
    } catch (const std::bad_alloc &) {
        return -8;
    }
    env->GetFloatArrayRegion(xy, offset, float_count, coordinates.data());
    if (env->ExceptionCheck()) return -8;
    for (jint i = 0; i < point_count; ++i)
        points[(size_t)i] = {coordinates[(size_t)i * 2U], coordinates[(size_t)i * 2U + 1U]};
    return mdb_native_fill_polygon((uint64_t)session, (uint64_t)frame,
        points.data(), (uint32_t)point_count, (uint32_t)argb);
}

typedef struct MdbJniCallback {
    JNIEnv *env;
    jobject callback;
    jmethodID run;
    jthrowable exception;
} MdbJniCallback;

static int mdb_jni_run_frame(void *user_data) {
    MdbJniCallback *context = (MdbJniCallback *)user_data;
    context->env->CallVoidMethod(context->callback, context->run);
    if (!context->env->ExceptionCheck()) return 0;
    jthrowable local = context->env->ExceptionOccurred();
    context->env->ExceptionClear();
    context->exception = (jthrowable)context->env->NewGlobalRef(local);
    context->env->DeleteLocalRef(local);
    return 1;
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_run(
    JNIEnv *env, jclass, jlong session, jint max_frames, jobject callback) {
    if (max_frames < 1 || !callback) return -1;
    jclass callback_class = env->GetObjectClass(callback);
    if (!callback_class) return -1;
    jmethodID run_method = env->GetMethodID(callback_class, "run", "()V");
    env->DeleteLocalRef(callback_class);
    if (!run_method) return -1;
    MdbJniCallback context = {env, callback, run_method, nullptr};
    const int status = mdb_native_run((uint64_t)session, (uint32_t)max_frames,
                                      mdb_jni_run_frame, &context);
    if (context.exception) {
        env->Throw(context.exception);
        env->DeleteGlobalRef(context.exception);
        return 0;
    }
    return status;
}

extern "C" JNIEXPORT jint JNICALL Java_com_totalcross_mdb_Internal_00024Native_close(
    JNIEnv *, jclass, jlong session) {
    return mdb_native_close((uint64_t)session);
}
