/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
package com.totalcross.mdb;

/** Package-private namespace for the stable native method declarations. */
final class Internal {
    static final class Native {
        static native int bridgeAbi();
        static native int open(int bridgeAbi, long requiredCapabilities, long[] result);
        static native int openWindow(int bridgeAbi, long requiredCapabilities,
                                     int width, int height, String title, long[] result);
        static native int surfaceMetrics(long session, float[] logical, int[] drawable,
                                        float[] scale, long[] generation);
        static native int drainEvents(long session, int maxEvents, int[] records,
                                      float[] values, long[] timestamps, int[] count);
        static native int requestFrame(long session);
        static native int acquireFrame(long session, long[] result);
        static native int finish(long session, long frame, boolean present, int[] consumed);
        static native int discard(long session, long frame);
        static native int clear(long session, long frame, int argb);
        static native int save(long session, long frame);
        static native int restore(long session, long frame);
        static native int translate(long session, long frame, float x, float y);
        static native int scale(long session, long frame, float x, float y);
        static native int rotate(long session, long frame, float degrees);
        static native int clipRect(long session, long frame, float x, float y,
                                   float width, float height);
        static native int drawLine(long session, long frame, float x1, float y1,
                                   float x2, float y2, float strokeWidth, int argb);
        static native int roundRect(long session, long frame, float x, float y,
                                    float width, float height, float radius, int argb);
        static native int createImage(long session, byte[] png, int offset, int length,
                                      long[] result);
        static native int drawImage(long session, long frame, long image, float x,
                                    float y, float width, float height);
        static native int releaseImage(long session, long image);
        static native int drawLabel(long session, long frame, String text, float x,
                                    float baselineY, float size, int argb);
        static native int measureText(long session, String text, float size, float[] advance);
        static native int measureTextStyled(long session, String text, String family,
                                            float size, int weight, float[] advance);
        static native int drawTextStyled(long session, long frame, String text, float x,
                                         float baselineY, String family, float size,
                                         int weight, int argb);
        static native int fillPolygon(long session, long frame, float[] xy, int offset,
                                      int pointCount, int argb);
        static native int close(long session);
        static native int registerFont(String absolutePath);

        /* JVM bootstrap only: Board runs and pumps its private native loop here. */
        static native int run(long session, int maxFrames, Runnable frameCallback);

        private Native() { }
    }

    private Internal() { }
}
