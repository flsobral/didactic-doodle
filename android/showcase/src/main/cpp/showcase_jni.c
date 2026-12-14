/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include "showcase.h"
#include <board/board_android.h>
#include <android/asset_manager.h>
#include <android/asset_manager_jni.h>
#include <android/native_window.h>
#include <android/native_window_jni.h>
#include <android/log.h>
#include <jni.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define MDB_LOG_TAG "MdbShowcase"
#define MDB_LOG_ERROR(...) __android_log_print(ANDROID_LOG_ERROR, MDB_LOG_TAG, __VA_ARGS__)

typedef struct ShowcaseHost {
    Showcase *showcase;
    BoardBackend *backend;
    char *scene;
    char *state;
    int benchmark;
    int movie;
    uint64_t launch_ns;
    JavaVM *vm;
    jmethodID orientation_method;
    jobject orientation_target;
} ShowcaseHost;

static void showcase_jni_orientation_changed(void *user_data, int landscape) {
    ShowcaseHost *host = (ShowcaseHost *)user_data;
    JNIEnv *env = NULL;
    int attached = 0;
    if (!host || !host->orientation_target) return;
    jint status = (*host->vm)->GetEnv(host->vm, (void **)&env, JNI_VERSION_1_6);
    if (status == JNI_EDETACHED) {
        if ((*host->vm)->AttachCurrentThread(host->vm, &env, NULL) != JNI_OK) return;
        attached = 1;
    } else if (status != JNI_OK) {
        return;
    }
    (*env)->CallVoidMethod(env, host->orientation_target, host->orientation_method,
            landscape ? JNI_TRUE : JNI_FALSE);
    if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionDescribe(env);
        (*env)->ExceptionClear(env);
        MDB_LOG_ERROR("failed to dispatch scene orientation to the Android host");
    }
    if (attached) (*host->vm)->DetachCurrentThread(host->vm);
}

static char *showcase_jni_copy(JNIEnv *env, jstring value) {
    const char *utf;
    char *copy;
    size_t length;
    if (!value) return NULL;
    utf = (*env)->GetStringUTFChars(env, value, NULL);
    if (!utf) return NULL;
    length = strlen(utf);
    copy = (char *)malloc(length + 1);
    if (copy) memcpy(copy, utf, length + 1);
    (*env)->ReleaseStringUTFChars(env, value, utf);
    return copy;
}

static ShowcaseHost *showcase_host(jlong handle) {
    return (ShowcaseHost *)(intptr_t)handle;
}

static void showcase_host_detach(JNIEnv *env, ShowcaseHost *host) {
    if (!host) return;
    if (host->backend) {
        showcase_detach(host->showcase);
        board_backend_destroy(host->backend);
        host->backend = NULL;
    }
    if (host->orientation_target) {
        (*env)->DeleteGlobalRef(env, host->orientation_target);
        host->orientation_target = NULL;
    }
}

static uint8_t *showcase_asset_read(void *user_data, const char *name, uint64_t *length) {
    AAssetManager *manager = (AAssetManager *)user_data;
    AAsset *asset;
    off64_t asset_length;
    uint8_t *bytes;
    size_t offset = 0;
    if (!manager || !name || !length) return NULL;
    asset = AAssetManager_open(manager, name, AASSET_MODE_BUFFER);
    if (!asset) return NULL;
    asset_length = AAsset_getLength64(asset);
    if (asset_length < 0 || (uint64_t)asset_length > (uint64_t)SIZE_MAX) {
        AAsset_close(asset);
        return NULL;
    }
    bytes = (uint8_t *)malloc(asset_length ? (size_t)asset_length : 1);
    if (!bytes) {
        AAsset_close(asset);
        return NULL;
    }
    while (offset < (size_t)asset_length) {
        int count = AAsset_read(asset, bytes + offset, (size_t)asset_length - offset);
        if (count <= 0) {
            free(bytes);
            AAsset_close(asset);
            return NULL;
        }
        offset += (size_t)count;
    }
    AAsset_close(asset);
    *length = (uint64_t)asset_length;
    return bytes;
}

JNIEXPORT jlong JNICALL
Java_com_amalgam_mdb_showcase_ShowcaseActivity_nativeCreateShowcase(
    JNIEnv *env, jclass type, jstring scene, jstring state, jboolean benchmark,
    jboolean movie) {
    ShowcaseHost *host;
    host = (ShowcaseHost *)calloc(1, sizeof(*host));
    if (!host) return 0;
    host->orientation_method = (*env)->GetMethodID(env, type, "dispatchNativeSceneOrientation", "(Z)V");
    if (!host->orientation_method || (*env)->GetJavaVM(env, &host->vm) != JNI_OK) {
        free(host);
        return 0;
    }
    host->scene = showcase_jni_copy(env, scene);
    host->state = showcase_jni_copy(env, state);
    host->benchmark = benchmark == JNI_TRUE;
    host->movie = movie == JNI_TRUE;
    host->launch_ns = showcase_now();
    host->showcase = showcase_create();
    if (!host->showcase || (scene && !host->scene) || (state && !host->state)) {
        showcase_destroy(host->showcase);
        free(host->scene);
        free(host->state);
        free(host);
        return 0;
    }
    return (jlong)(intptr_t)host;
}

JNIEXPORT jboolean JNICALL
Java_com_amalgam_mdb_showcase_ShowcaseActivity_nativePrefersLandscape(
    JNIEnv *env, jclass type, jlong handle) {
    ShowcaseHost *host = showcase_host(handle);
    (void)env;
    (void)type;
    if (!host || !host->showcase) return JNI_FALSE;
    return showcase_prefers_landscape(host->showcase, host->scene) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL
Java_com_amalgam_mdb_showcase_ShowcaseBoardView_nativeAttach(
    JNIEnv *env, jclass type, jlong handle, jobject surface, jint width,
    jint height, jobject java_assets, jstring directory, jobject activity) {
    ShowcaseHost *host = showcase_host(handle);
    AAssetManager *assets;
    ANativeWindow *window;
    const char *directory_utf;
    BoardBackendConfig config;
    BoardBackend *backend = NULL;
    ShowcaseOptions options;
    BoardResult result;
    (void)type;
    if (!host || host->backend || !surface || width <= 0 || height <= 0 ||
        !java_assets || !directory || !activity) return JNI_FALSE;
    assets = AAssetManager_fromJava(env, java_assets);
    window = ANativeWindow_fromSurface(env, surface);
    if (!assets || !window) {
        if (window) ANativeWindow_release(window);
        return JNI_FALSE;
    }
    memset(&config, 0, sizeof(config));
    config.struct_size = sizeof(config);
    config.abi_version = BOARD_ABI_VERSION;
    config.kind = BOARD_BACKEND_ANDROID;
    config.title = "Magic Doodle Showcase";
    config.width = (uint32_t)width;
    config.height = (uint32_t)height;
    config.scale = 1.0f;
    config.resizable = 1;
    config.host_mode = BOARD_HOST_MODE_EMBEDDED;
    result = board_backend_create(&config, &backend);
    if (result != BOARD_OK) {
        ANativeWindow_release(window);
        MDB_LOG_ERROR("board_backend_create failed: %d", (int)result);
        return JNI_FALSE;
    }
    host->orientation_target = (*env)->NewGlobalRef(env, activity);
    if (!host->orientation_target) {
        board_backend_destroy(backend);
        ANativeWindow_release(window);
        return JNI_FALSE;
    }
    host->backend = backend;
    result = board_android_attach_window(backend, window);
    /* attach_window takes ownership before attempting resize, even on error. */
    if (result != BOARD_OK) {
        MDB_LOG_ERROR("board_android_attach_window failed: %d", (int)result);
        showcase_host_detach(env, host);
        return JNI_FALSE;
    }
    directory_utf = (*env)->GetStringUTFChars(env, directory, NULL);
    if (!directory_utf) {
        showcase_host_detach(env, host);
        return JNI_FALSE;
    }
    memset(&options, 0, sizeof(options));
    options.scene = host->scene;
    options.state = host->state;
    options.directory = directory_utf;
    options.benchmark = host->benchmark;
    options.movie = host->movie;
    options.launch_ns = host->launch_ns;
    options.assets = assets;
    options.read = showcase_asset_read;
    options.orientation_user = host;
    options.orientation_changed = showcase_jni_orientation_changed;
#if MDB_ANDROID_OPENGL
    const MagicBackend magic_backend = MAGIC_BACKEND_OPENGL;
#elif MDB_ANDROID_VULKAN
    const MagicBackend magic_backend = MAGIC_BACKEND_VULKAN;
#else
    const MagicBackend magic_backend = MAGIC_BACKEND_CPU;
#endif
    int attached = showcase_attach(host->showcase, backend, magic_backend, &options);
    (*env)->ReleaseStringUTFChars(env, directory, directory_utf);
    if (!attached) {
        MDB_LOG_ERROR("showcase_attach failed");
        showcase_host_detach(env, host);
        return JNI_FALSE;
    }
    return JNI_TRUE;
}

JNIEXPORT void JNICALL
Java_com_amalgam_mdb_showcase_ShowcaseBoardView_nativeDetach(
    JNIEnv *env, jclass type, jlong handle) {
    (void)type;
    showcase_host_detach(env, showcase_host(handle));
}

JNIEXPORT void JNICALL
Java_com_amalgam_mdb_showcase_ShowcaseBoardView_nativeResize(
    JNIEnv *env, jclass type, jlong handle) {
    ShowcaseHost *host = showcase_host(handle);
    (void)env;
    (void)type;
    if (host && host->backend) {
        BoardResult result = board_android_resize_window(host->backend);
        if (result != BOARD_OK && result != BOARD_ERROR_UNAVAILABLE)
            MDB_LOG_ERROR("board_android_resize_window failed: %d", (int)result);
    }
}

JNIEXPORT void JNICALL
Java_com_amalgam_mdb_showcase_ShowcaseBoardView_nativePostPointer(
    JNIEnv *env, jclass type, jlong handle, jlong event_time_ms,
    jint action, jint pointer_id, jfloat x, jfloat y) {
    ShowcaseHost *host = showcase_host(handle);
    BoardEvent event;
    (void)env;
    (void)type;
    if (!host || !host->backend) return;
    memset(&event, 0, sizeof(event));
    event.struct_size = sizeof(event);
    event.abi_version = BOARD_ABI_VERSION;
    /* Gesture duration must exclude UI-thread and rendering delays. */
    event.timestamp_ns = (uint64_t)event_time_ms * 1000000ULL;
    if (action == 0) event.type = BOARD_EVENT_POINTER_DOWN;
    else if (action == 1) event.type = BOARD_EVENT_POINTER_MOVE;
    else if (action == 2) event.type = BOARD_EVENT_POINTER_UP;
    else if (action == 3) event.type = BOARD_EVENT_POINTER_CANCEL;
    else return;
    event.data.pointer.x = x;
    event.data.pointer.y = y;
    event.data.pointer.pointer_id = (uint32_t)pointer_id;
    event.data.pointer.button = BOARD_POINTER_BUTTON_LEFT;
    BoardResult result = board_backend_post_event(host->backend, &event);
    if (result != BOARD_OK)
        MDB_LOG_ERROR("board_backend_post_event failed: %d", (int)result);
}

JNIEXPORT void JNICALL
Java_com_amalgam_mdb_showcase_ShowcaseActivity_nativePause(
    JNIEnv *env, jclass type, jlong handle, jboolean paused) {
    ShowcaseHost *host = showcase_host(handle);
    (void)env;
    (void)type;
    if (host) showcase_pause(host->showcase, paused == JNI_TRUE);
}

JNIEXPORT jboolean JNICALL
Java_com_amalgam_mdb_showcase_ShowcaseActivity_nativeBack(
    JNIEnv *env, jclass type, jlong handle) {
    ShowcaseHost *host = showcase_host(handle);
    (void)env;
    (void)type;
    return host && showcase_back(host->showcase) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_amalgam_mdb_showcase_ShowcaseActivity_nativeDestroyShowcase(
    JNIEnv *env, jclass type, jlong handle) {
    ShowcaseHost *host = showcase_host(handle);
    (void)type;
    if (!host) return;
    showcase_host_detach(env, host);
    showcase_destroy(host->showcase);
    free(host->scene);
    free(host->state);
    free(host);
}
