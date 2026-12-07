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

    public void present() {
        ensureActive();
        finished = true;
        MdbSession.check(Native.present(session.token(), token), "present");
    }

    public void close() {
        if (finished) return;
        MdbSession.check(Native.discard(session.token(), token), "discard");
        finished = true;
    }

    private void ensureActive() {
        if (finished) throw new MdbException(-5, "frame");
    }
}
