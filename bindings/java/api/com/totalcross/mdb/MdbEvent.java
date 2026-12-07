/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
package com.totalcross.mdb;

public final class MdbEvent {
    public static final int NONE = 0;
    public static final int QUIT = 1;
    public static final int RESIZE = 2;
    public static final int SCALE_CHANGED = 3;
    public static final int POINTER_DOWN = 4;
    public static final int POINTER_MOVE = 5;
    public static final int POINTER_UP = 6;
    public static final int POINTER_CANCEL = 7;
    public static final int SCROLL = 8;
    public static final int KEY_DOWN = 9;
    public static final int KEY_UP = 10;
    public static final int TEXT_INPUT = 11;
    public static final int COMPOSITION = 12;
    public static final int FOCUS = 13;
    public static final int PAUSE = 14;
    public static final int RESUME = 15;
    public static final int LOW_MEMORY = 16;

    public final int type;
    public final int pointerId;
    public final int button;
    public final int keyCode;
    public final float x;
    public final float y;
    public final float width;
    public final float height;
    public final float scale;
    public final long timestampNs;

    MdbEvent(int[] record, float[] values, long timestampNs) {
        type = record[0];
        pointerId = record[1];
        button = record[2];
        keyCode = record[3];
        x = values[0];
        y = values[1];
        width = values[2];
        height = values[3];
        scale = values[4];
        this.timestampNs = timestampNs;
    }
}
