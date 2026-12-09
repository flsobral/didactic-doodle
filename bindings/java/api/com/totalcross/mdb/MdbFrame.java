/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
package com.totalcross.mdb;

import com.totalcross.mdb.Internal.Native;

public final class MdbFrame implements AutoCloseable {
    private final MdbSession session;
    private final long token;
    private final long surfaceGeneration;
    private final long sequence;
    private boolean finished;

    MdbFrame(MdbSession session, long[] result) {
        this.session = session;
        token = result[0];
        surfaceGeneration = result[1];
        sequence = result[2];
    }

    public long surfaceGeneration() { return surfaceGeneration; }
    public long sequence() { return sequence; }

    public void clear(int argb) {
        ensureActive();
        MdbSession.check(Native.clear(session.token(), token, argb), "clear");
    }

    public void save() { ensureActive(); MdbSession.check(Native.save(session.token(), token), "save"); }
    public void restore() { ensureActive(); MdbSession.check(Native.restore(session.token(), token), "restore"); }
    public void translate(float x, float y) { ensureActive(); MdbSession.check(Native.translate(session.token(), token, x, y), "translate"); }
    public void scale(float x, float y) { ensureActive(); MdbSession.check(Native.scale(session.token(), token, x, y), "scale"); }
    public void rotate(float degrees) { ensureActive(); MdbSession.check(Native.rotate(session.token(), token, degrees), "rotate"); }

    public void clipRect(float x, float y, float width, float height) {
        ensureActive();
        MdbSession.check(Native.clipRect(session.token(), token, x, y, width, height), "clipRect");
    }

    public void drawRoundRect(float x, float y, float width, float height,
                              float radius, int argb) {
        ensureActive();
        MdbSession.check(Native.roundRect(session.token(), token, x, y, width,
                                           height, radius, argb), "roundRect");
    }

    public void drawLine(float x1, float y1, float x2, float y2, float strokeWidth, int argb) {
        ensureActive();
        MdbSession.check(Native.drawLine(session.token(), token, x1, y1, x2, y2, strokeWidth, argb), "drawLine");
    }

    public void drawImage(MdbImage image, float x, float y, float width, float height) {
        ensureActive();
        MdbSession.check(Native.drawImage(session.token(), token, image.token(),
                                           x, y, width, height), "drawImage");
    }

    public void drawLabel(String text, float x, float baselineY, float size, int argb) {
        ensureActive();
        MdbSession.check(Native.drawLabel(session.token(), token, text, x,
                                           baselineY, size, argb), "drawLabel");
    }

    public void drawText(String text, float x, float baselineY, String family,
                         float size, int weight, int argb) {
        ensureActive();
        MdbSession.validateFamily(family);
        MdbSession.check(Native.drawTextStyled(session.token(), token, text, x,
            baselineY, family, size, weight, argb), "drawTextStyled");
    }

    public void fillPolygon(float[] xy, int offset, int pointCount, int argb) {
        ensureActive();
        if (xy == null) throw new NullPointerException("xy");
        if (offset < 0 || offset > xy.length || pointCount < 3 || pointCount > 4096 ||
            pointCount > (xy.length - offset) / 2)
            throw new IllegalArgumentException("polygon slice must contain 3..4096 points");
        MdbSession.check(Native.fillPolygon(session.token(), token, xy, offset,
            pointCount, argb), "fillPolygon");
    }

    public float measureText(String text, float size) {
        ensureActive();
        float[] advance = new float[1];
        MdbSession.check(Native.measureText(session.token(), text, size, advance), "measureText");
        return advance[0];
    }

    public void present() {
        ensureActive();
        finish(true);
    }

    public void close() {
        if (finished) return;
        if (session.isClosed()) {
            finished = true;
            return;
        }
        finish(false);
    }

    private void finish(boolean present) {
        int[] consumed = new int[1];
        int status;
        try {
            status = Native.finish(session.token(), token, present, consumed);
        } catch (RuntimeException | Error failure) {
            // JNI write-back can fail after native code has consumed this frame.
            finished = true;
            throw failure;
        }
        if (consumed[0] != 0 || status == -5) finished = true;
        MdbSession.check(status, present ? "present" : "discard");
    }

    private void ensureActive() {
        if (finished) throw new MdbException(-5, "frame");
    }
}
