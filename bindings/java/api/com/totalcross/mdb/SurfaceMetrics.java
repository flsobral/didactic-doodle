/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
package com.totalcross.mdb;

public final class SurfaceMetrics {
    private final float logicalWidth;
    private final float logicalHeight;
    private final int drawableWidth;
    private final int drawableHeight;
    private final float scale;
    private final long generation;

    SurfaceMetrics(float[] logical, int[] drawable, float scale, long generation) {
        this.logicalWidth = logical[0];
        this.logicalHeight = logical[1];
        this.drawableWidth = drawable[0];
        this.drawableHeight = drawable[1];
        this.scale = scale;
        this.generation = generation;
    }

    public float logicalWidth() { return logicalWidth; }
    public float logicalHeight() { return logicalHeight; }
    public int drawableWidth() { return drawableWidth; }
    public int drawableHeight() { return drawableHeight; }
    public float scale() { return scale; }
    public long generation() { return generation; }
}
