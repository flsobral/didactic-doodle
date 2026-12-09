/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
package com.totalcross.mdb;

final class NativeTestHooks {
    private NativeTestHooks() { }

    static native int postResize(long session, int width, int height, float scale);
    static native void failNextArrayWriteback(int kind);
    static native int failNextFinishMetricsQuery();
    static native int failNextFrameCleanup();
    static native int frameCleanupFailures();
    static native int registryStress(int iterations);
    static native int measureCTextLayout(long session, String text, String family,
                                         float size, int weight, float[] advance);
    static native int fillPolygonC(long session, float[] xy, int offset,
                                   int pointCount, float translateX,
                                   float translateY, int argb);
    static native int compareSurfaceRegions(long session, int x1, int y1,
                                            int x2, int y2, int width,
                                            int height);
}
