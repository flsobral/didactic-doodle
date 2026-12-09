/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
package com.totalcross.mdb;

import com.totalcross.mdb.Internal.Native;

public final class MdbImage implements AutoCloseable {
    private final MdbSession session;
    private long token;

    MdbImage(MdbSession session, long token) {
        this.session = session;
        this.token = token;
    }

    public synchronized void close() {
        if (token == 0) return;
        if (session.isClosed()) {
            token = 0;
            return;
        }
        long value = token;
        MdbSession.check(Native.releaseImage(session.token(), value), "releaseImage");
        token = 0;
    }

    long token() {
        if (token == 0) throw new MdbException(-5, "image");
        return token;
    }
}
