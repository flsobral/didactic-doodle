/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
package com.amalgam.mdb.showcase;

import android.app.Activity;
import android.content.Intent;
import android.content.pm.ActivityInfo;
import android.graphics.Color;
import android.graphics.drawable.ColorDrawable;
import android.os.Build;
import android.os.Bundle;
import android.view.View;
import android.view.WindowInsets;
import android.window.OnBackInvokedCallback;
import android.window.OnBackInvokedDispatcher;
import android.widget.FrameLayout;

public final class ShowcaseActivity extends Activity {
    static { System.loadLibrary("mdb_showcase_android"); }

    private static final class RetainedSession {
        final long handle;
        RetainedSession(long nativeHandle) { handle = nativeHandle; }
    }

    private RetainedSession session;
    private ShowcaseBoardView boardView;
    private OnBackInvokedCallback backCallback;
    private String orientationOverride;
    private volatile boolean orientationCallbacksActive;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        configureBlackWindow();
        orientationOverride = requestedOrientationOverride(getIntent());
        Object retained = getLastNonConfigurationInstance();
        if (retained instanceof RetainedSession) {
            session = (RetainedSession) retained;
        } else {
            Intent intent = getIntent();
            session = new RetainedSession(nativeCreateShowcase(
                    intent.getStringExtra("scene"), intent.getStringExtra("state"),
                    "1".equals(intent.getStringExtra("benchmark")),
                    "1".equals(intent.getStringExtra("movie"))));
        }
        if (orientationOverride != null) applyExplicitOrientation(orientationOverride);
        else if (session.handle != 0) applySceneOrientation(nativePrefersLandscape(session.handle));

        boardView = new ShowcaseBoardView(this);
        boardView.bind(session.handle, getAssets(), getFilesDir().getAbsolutePath());
        setContentView(boardView, new FrameLayout.LayoutParams(-1, -1));
        installSafeAreaInsets(boardView);
        if (Build.VERSION.SDK_INT >= 33) {
            backCallback = this::handleBack;
            getOnBackInvokedDispatcher().registerOnBackInvokedCallback(
                    OnBackInvokedDispatcher.PRIORITY_DEFAULT, backCallback);
        }
    }

    private void configureBlackWindow() {
        getWindow().setBackgroundDrawable(new ColorDrawable(Color.BLACK));
        getWindow().setStatusBarColor(Color.BLACK);
        getWindow().setNavigationBarColor(Color.BLACK);
        if (Build.VERSION.SDK_INT >= 29) {
            getWindow().setStatusBarContrastEnforced(false);
            getWindow().setNavigationBarContrastEnforced(false);
        }
        View decor = getWindow().getDecorView();
        int systemUi = decor.getSystemUiVisibility() & ~View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR;
        if (Build.VERSION.SDK_INT >= 26) systemUi &= ~View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR;
        decor.setSystemUiVisibility(systemUi);
    }

    private static String requestedOrientationOverride(Intent intent) {
        String value = intent.getStringExtra("orientation");
        if (value == null) return null;
        if ("portrait".equalsIgnoreCase(value) || "landscape".equalsIgnoreCase(value) ||
                "free".equalsIgnoreCase(value)) return value.toLowerCase(java.util.Locale.ROOT);
        return null;
    }

    private void applyExplicitOrientation(String orientation) {
        int requested;
        if ("portrait".equals(orientation)) requested = ActivityInfo.SCREEN_ORIENTATION_PORTRAIT;
        else if ("landscape".equals(orientation)) requested = ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE;
        else requested = ActivityInfo.SCREEN_ORIENTATION_UNSPECIFIED;
        requestOrientationIfNeeded(requested);
    }

    private void applySceneOrientation(boolean landscape) {
        if (orientationOverride != null) return;
        int requested = landscape ? ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE :
                ActivityInfo.SCREEN_ORIENTATION_PORTRAIT;
        requestOrientationIfNeeded(requested);
    }

    private void requestOrientationIfNeeded(int requested) {
        if (getRequestedOrientation() != requested) setRequestedOrientation(requested);
    }

    private void dispatchNativeSceneOrientation(boolean landscape) {
        runOnUiThread(() -> {
            if (!orientationCallbacksActive || isFinishing() || session == null ||
                    session.handle == 0) return;
            applySceneOrientation(landscape);
        });
    }

    private void installSafeAreaInsets(View root) {
        if (Build.VERSION.SDK_INT < 30) {
            root.setFitsSystemWindows(true);
            return;
        }
        getWindow().setDecorFitsSystemWindows(false);
        root.setOnApplyWindowInsetsListener((view, insets) -> {
            android.graphics.Insets safe = insets.getInsets(
                    WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout());
            view.setPadding(safe.left, safe.top, safe.right, safe.bottom);
            return insets;
        });
        root.requestApplyInsets();
    }

    @Override protected void onResume() {
        super.onResume();
        orientationCallbacksActive = true;
        configureBlackWindow();
        if (session != null && session.handle != 0) {
            nativePause(session.handle, false);
            if (orientationOverride == null) applySceneOrientation(nativePrefersLandscape(session.handle));
        }
    }

    @Override protected void onPause() {
        orientationCallbacksActive = false;
        if (session != null && session.handle != 0) nativePause(session.handle, true);
        super.onPause();
    }

    @Override public Object onRetainNonConfigurationInstance() {
        return session;
    }

    private void handleBack() {
        if (session == null || session.handle == 0 || !nativeBack(session.handle)) {
            finish();
        } else if (orientationOverride == null) {
            applySceneOrientation(nativePrefersLandscape(session.handle));
        }
    }

    @Override @SuppressWarnings("deprecation") public void onBackPressed() {
        if (Build.VERSION.SDK_INT < 33) handleBack();
        else super.onBackPressed();
    }

    @Override protected void onDestroy() {
        orientationCallbacksActive = false;
        if (Build.VERSION.SDK_INT >= 33 && backCallback != null) {
            getOnBackInvokedDispatcher().unregisterOnBackInvokedCallback(backCallback);
            backCallback = null;
        }
        if (boardView != null) {
            boardView.release();
            boardView = null;
        }
        if (!isChangingConfigurations() && session != null && session.handle != 0) {
            nativeDestroyShowcase(session.handle);
            session = null;
        }
        super.onDestroy();
    }

    private static native long nativeCreateShowcase(String scene, String state, boolean benchmark, boolean movie);
    private static native boolean nativePrefersLandscape(long showcaseHandle);
    private static native void nativePause(long showcaseHandle, boolean paused);
    private static native boolean nativeBack(long showcaseHandle);
    private static native void nativeDestroyShowcase(long showcaseHandle);
}
