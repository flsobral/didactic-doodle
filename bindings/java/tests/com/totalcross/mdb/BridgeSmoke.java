/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
package com.totalcross.mdb;

import com.totalcross.mdb.jvm.MdbRuntime;
import java.io.File;
import java.net.URL;
import java.net.URLClassLoader;

public final class BridgeSmoke {
    private BridgeSmoke() { }

    public static void main(String[] args) throws Exception {
        if (args.length != 1) throw new IllegalArgumentException("expected the desktop JAR path");
        MdbRuntime.open(MdbSession.CAP_OWNED_WINDOW).close();
        testErrorsAndIdempotentClose();
        testWrongThreadDoesNotConsumeFrame();
        testDrawExceptionCleanup();
        testSharedParentLoader(new File(args[0]).toURI().toURL());
        System.out.println("MDB bridge smoke passed");
    }

    private static void testErrorsAndIdempotentClose() {
        long[] unchanged = {0x1234L};
        check(Internal.Native.open(MdbSession.BRIDGE_ABI_VERSION + 1, 0,
                                   new long[6]) == -2, "ABI mismatch");
        check(Internal.Native.requestFrame(1L) == -5, "bad session handle");
        check(Internal.Native.acquireFrame(1L, new long[2]) == -1, "short frame output");
        try (MdbSession session = MdbRuntime.open(MdbSession.CAP_OWNED_WINDOW |
                MdbSession.CAP_CPU | MdbSession.CAP_SKIA)) {
            SurfaceMetrics metrics = session.surfaceMetrics();
            check(metrics.logicalWidth() > 0 && metrics.logicalHeight() > 0,
                  "surface metrics");
            check(Internal.Native.createImage(session.token(), new byte[4], 3, 2,
                                               unchanged) == -1, "PNG bounds");
            int[] consumed = {-1};
            check(Internal.Native.finish(session.token(), 1L, true, consumed) == -5 &&
                  consumed[0] == 0, "bad frame handle");
            check(unchanged[0] == 0x1234L, "error changed output array");
        }
        MdbSession closed = MdbRuntime.open(0);
        closed.close();
        closed.close();
    }

    private static void testWrongThreadDoesNotConsumeFrame() throws InterruptedException {
        try (MdbSession session = MdbRuntime.open(0);
             MdbFrame frame = session.acquireFrame()) {
            java.util.concurrent.atomic.AtomicReference<Throwable> failure =
                new java.util.concurrent.atomic.AtomicReference<>();
            Thread other = new Thread(() -> {
                try {
                    frame.present();
                } catch (Throwable error) {
                    failure.set(error);
                }
            });
            other.start();
            other.join();
            check(failure.get() instanceof MdbException &&
                  ((MdbException) failure.get()).status() == -4, "wrong-thread present");
            frame.close();
            try (MdbFrame next = session.acquireFrame()) {
                check(next.sequence() > frame.sequence(), "owner can acquire after cleanup");
            }
        }
    }

    private static void testDrawExceptionCleanup() {
        MdbSession session = MdbRuntime.open(MdbSession.CAP_OWNED_WINDOW |
            MdbSession.CAP_CPU | MdbSession.CAP_SKIA | MdbSession.CAP_FRAME_DISCARD);
        RuntimeException expected = new IllegalStateException("fixture draw failure");
        try {
            session.runFrames(3, () -> {
                try (MdbFrame frame = session.acquireFrame()) {
                    try {
                        frame.drawLabel("\ud800", 1, 1, 12, 0xffffffff);
                        throw new AssertionError("unpaired UTF-16 surrogate was accepted");
                    } catch (MdbException invalidText) {
                        check(invalidText.status() == -1, "UTF-16 validation status");
                    }
                    if (frame.surfaceGeneration() < 1) throw new AssertionError("frame generation");
                }
                session.acquireFrame();
                throw expected;
            });
            throw new AssertionError("callback exception did not escape run loop");
        } catch (RuntimeException actual) {
            check(actual == expected, "callback exception identity");
        } finally {
            session.close();
        }
    }

    private static void testSharedParentLoader(URL jar) throws Exception {
        ClassLoader parent = BridgeSmoke.class.getClassLoader();
        try (URLClassLoader first = new URLClassLoader(new URL[]{jar}, parent);
             URLClassLoader second = new URLClassLoader(new URL[]{jar}, parent)) {
            Class<?> firstSession = Class.forName("com.totalcross.mdb.MdbSession", true, first);
            Class<?> secondSession = Class.forName("com.totalcross.mdb.MdbSession", true, second);
            check(firstSession == secondSession, "session class must come from shared parent");
            check(firstSession.getClassLoader() == parent, "unexpected session class loader");
            MdbRuntime.open(0).close();
        }
    }

    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }
}
