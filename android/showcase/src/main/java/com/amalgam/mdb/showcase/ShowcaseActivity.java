/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
package com.amalgam.mdb.showcase;

import android.app.Activity;
import android.content.Intent;
import android.content.pm.ActivityInfo;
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

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        applyRequestedOrientation(getIntent());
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

    private void applyRequestedOrientation(Intent intent) {
        String orientation = intent.getStringExtra("orientation");
        if ("portrait".equals(orientation)) {
            setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_PORTRAIT);
        } else if ("landscape".equals(orientation)) {
            setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE);
        }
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
        if (session != null && session.handle != 0) nativePause(session.handle, false);
    }

    @Override protected void onPause() {
        if (session != null && session.handle != 0) nativePause(session.handle, true);
        super.onPause();
    }

    @Override public Object onRetainNonConfigurationInstance() {
        return session;
    }

    private void handleBack() {
        if (session == null || session.handle == 0 || !nativeBack(session.handle)) finish();
    }

    @Override @SuppressWarnings("deprecation") public void onBackPressed() {
        if (Build.VERSION.SDK_INT < 33) handleBack();
        else super.onBackPressed();
    }

    @Override protected void onDestroy() {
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
    private static native void nativePause(long showcaseHandle, boolean paused);
    private static native boolean nativeBack(long showcaseHandle);
    private static native void nativeDestroyShowcase(long showcaseHandle);
}
