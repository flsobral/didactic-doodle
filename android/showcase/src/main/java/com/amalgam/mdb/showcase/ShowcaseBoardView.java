/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
package com.amalgam.mdb.showcase;

import android.graphics.Color;
import android.graphics.SurfaceTexture;
import android.view.MotionEvent;
import android.view.Surface;
import android.view.TextureView;
import android.widget.FrameLayout;

/** Reusable Android host view for the Showcase's native Board backend. */
final class ShowcaseBoardView extends FrameLayout implements TextureView.SurfaceTextureListener {
    private ShowcaseActivity hostActivity;
    private final TextureView renderingSurface;
    private Surface nativeSurface;
    private long showcaseHandle;
    private boolean surfaceAttached;
    private boolean released;
    private android.content.res.AssetManager assets;
    private String filesDirectory;

    ShowcaseBoardView(ShowcaseActivity activity) {
        super(activity);
        hostActivity = activity;
        setBackgroundColor(Color.BLACK);
        renderingSurface = new TextureView(activity);
        renderingSurface.setOpaque(true);
        renderingSurface.setSurfaceTextureListener(this);
        renderingSurface.setOnTouchListener((view, event) -> onPointerEvent(event));
        addView(renderingSurface, new FrameLayout.LayoutParams(-1, -1));
    }

    void bind(long handle, android.content.res.AssetManager assetManager, String directory) {
        showcaseHandle = handle;
        assets = assetManager;
        filesDirectory = directory;
        if (renderingSurface.isAvailable()) {
            attachSurface(renderingSurface.getSurfaceTexture(), renderingSurface.getWidth(), renderingSurface.getHeight());
        }
    }

    private void attachSurface(SurfaceTexture texture, int width, int height) {
        if (released || surfaceAttached || showcaseHandle == 0 || width <= 0 || height <= 0) return;
        nativeSurface = new Surface(texture);
        surfaceAttached = hostActivity != null && nativeAttach(showcaseHandle, nativeSurface,
                width, height, assets, filesDirectory, hostActivity);
        if (!surfaceAttached) {
            nativeSurface.release();
            nativeSurface = null;
        }
    }

    private void detachSurface() {
        if (surfaceAttached && showcaseHandle != 0) nativeDetach(showcaseHandle);
        surfaceAttached = false;
        if (nativeSurface != null) nativeSurface.release();
        nativeSurface = null;
    }

    void release() {
        released = true;
        detachSurface();
        showcaseHandle = 0;
        hostActivity = null;
        assets = null;
        filesDirectory = null;
    }

    private boolean onPointerEvent(MotionEvent event) {
        if (!surfaceAttached || showcaseHandle == 0) return false;
        int action = event.getActionMasked();
        int pointerIndex;
        int boardAction;
        switch (action) {
            case MotionEvent.ACTION_DOWN:
                boardAction = 0;
                pointerIndex = event.getActionIndex();
                break;
            case MotionEvent.ACTION_POINTER_DOWN:
                boardAction = 0;
                pointerIndex = event.getActionIndex();
                break;
            case MotionEvent.ACTION_MOVE:
                for (int i = 0; i < event.getPointerCount(); ++i) {
                    nativePostPointer(showcaseHandle, event.getEventTime(), 1, event.getPointerId(i),
                            event.getX(i), event.getY(i));
                }
                return true;
            case MotionEvent.ACTION_UP:
            case MotionEvent.ACTION_POINTER_UP:
                boardAction = 2;
                pointerIndex = event.getActionIndex();
                break;
            case MotionEvent.ACTION_CANCEL:
                nativePostPointer(showcaseHandle, event.getEventTime(), 3, event.getPointerId(0),
                        event.getX(0), event.getY(0));
                return true;
            default:
                return false;
        }
        nativePostPointer(showcaseHandle, event.getEventTime(), boardAction, event.getPointerId(pointerIndex),
                event.getX(pointerIndex), event.getY(pointerIndex));
        return true;
    }

    @Override public void onSurfaceTextureAvailable(SurfaceTexture texture, int width, int height) {
        attachSurface(texture, width, height);
    }

    @Override public void onSurfaceTextureSizeChanged(SurfaceTexture texture, int width, int height) {
        if (surfaceAttached && showcaseHandle != 0) nativeResize(showcaseHandle);
    }

    @Override public boolean onSurfaceTextureDestroyed(SurfaceTexture texture) {
        detachSurface();
        return true;
    }

    @Override public void onSurfaceTextureUpdated(SurfaceTexture texture) { }

    private static native boolean nativeAttach(long showcaseHandle, Surface surface,
            int width, int height, android.content.res.AssetManager assets, String directory,
            ShowcaseActivity activity);
    private static native void nativeDetach(long showcaseHandle);
    private static native void nativeResize(long showcaseHandle);
    private static native void nativePostPointer(long showcaseHandle, long eventTimeMs, int action,
            int pointerId, float x, float y);
}
