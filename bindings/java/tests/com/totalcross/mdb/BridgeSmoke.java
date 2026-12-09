/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
package com.totalcross.mdb;

import com.totalcross.mdb.jvm.MdbRuntime;
import java.io.File;
import java.nio.file.Files;
import java.nio.file.Path;
import java.net.URL;
import java.net.URLClassLoader;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;

public final class BridgeSmoke {
    private BridgeSmoke() { }

    public static void main(String[] args) throws Exception {
        if (args.length != 2) throw new IllegalArgumentException("expected the desktop JAR and PNG fixture paths");
        byte[] png = Files.readAllBytes(Path.of(args[1]));
        MdbRuntime.open(MdbSession.CAP_OWNED_WINDOW).close();
        testRegistryAllocationStress();
        testOpenArgumentValidation();
        testArrayWritebackFailures(png);
        testFinishMetricsFailure();
        testErrorsAndIdempotentClose();
        testWeightedTextAndPolygon();
        testTextMetricParityAtScales();
        testConcavePolygonParity();
        testWrongThreadDoesNotConsumeFrame();
        testRequestFrameRaceWithClose();
        testStaleGenerationConsumesFrame();
        testDrawExceptionCleanup();
        testCallbackExceptionSurvivesCleanupFailure();
        testCloseFromCallback();
        testForeignAndClosedImage(png);
        testParentBeforeChildClose(png);
        testSharedParentLoader(new File(args[0]).toURI().toURL());
        System.out.println("MDB bridge smoke passed");
    }

    private static void testErrorsAndIdempotentClose() {
        long[] unchanged = {0x1234L};
        check(Internal.Native.open(MdbSession.BRIDGE_ABI_VERSION + 1, 0,
                                   new long[6]) == -2, "ABI mismatch");
        long[] unopened = {0x1234L, 0x1234L, 0x1234L, 0x1234L, 0x1234L, 0x1234L};
        check(Internal.Native.open(MdbSession.BRIDGE_ABI_VERSION, 1L << 40,
                                   unopened) == -3, "unavailable capability");
        check(unopened[0] == 0x1234L, "rejected open changed output");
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
        long staleSession = closed.token();
        closed.close();
        closed.close();
        check(Internal.Native.requestFrame(staleSession) == -5, "stale session handle");
        try {
            MdbRuntime.open(0, 0, 240, "invalid");
            throw new AssertionError("zero-width window accepted");
        } catch (IllegalArgumentException expected) { }
    }

    private static void testRegistryAllocationStress() throws InterruptedException {
        int threadCount = 8;
        java.util.concurrent.CountDownLatch start = new java.util.concurrent.CountDownLatch(1);
        AtomicReference<Throwable> failure = new AtomicReference<>();
        Thread[] workers = new Thread[threadCount];
        for (int i = 0; i < threadCount; ++i) {
            workers[i] = new Thread(() -> {
                try {
                    start.await();
                    int status = NativeTestHooks.registryStress(2048);
                    if (status != 0) throw new AssertionError("registry stress status " + status);
                } catch (Throwable error) {
                    failure.compareAndSet(null, error);
                }
            }, "mdb-registry-stress-" + i);
            workers[i].start();
        }
        start.countDown();
        for (Thread worker : workers) worker.join();
        check(failure.get() == null, "concurrent registry allocate/release: " + failure.get());
    }

    private static void testOpenArgumentValidation() {
        expectIllegalArgument(() -> MdbRuntime.open(-1L), "negative capabilities accepted");
        expectIllegalArgument(() -> MdbRuntime.open(-1L, 1, 1, "valid"),
                              "negative sized-open capabilities accepted");
        expectIllegalArgument(() -> MdbRuntime.open(0, 0, 1, "valid"),
                              "zero width accepted");
        expectIllegalArgument(() -> MdbRuntime.open(0, 1, 0, "valid"),
                              "zero height accepted");
        expectIllegalArgument(() -> MdbRuntime.open(0, 8193, 1, "valid"),
                              "width above the limit accepted");
        expectIllegalArgument(() -> MdbRuntime.open(0, 1, 8193, "valid"),
                              "height above the limit accepted");
        expectIllegalArgument(() -> MdbRuntime.open(0, 1, 1, null),
                              "null title accepted");
        expectIllegalArgument(() -> MdbRuntime.open(0, 1, 1, " \t\n"),
                              "blank title accepted");
        expectIllegalArgument(() -> MdbRuntime.open(0, 1, 1, "bad\0title"),
                              "NUL title accepted");
        expectIllegalArgument(() -> MdbRuntime.open(0, 1, 1, "bad\ud800title"),
                              "unpaired high surrogate title accepted");
        expectIllegalArgument(() -> MdbRuntime.open(0, 1, 1, "bad\udc00title"),
                              "unpaired low surrogate title accepted");

        long unsupported = 1L << 40;
        expectUnavailable(() -> MdbRuntime.open(unsupported, 1, 1, "Boundary \ud83d\ude80"),
                          "1×1 window arguments were rejected before capability negotiation");
        expectUnavailable(() -> MdbRuntime.open(unsupported, 8192, 8192, "Boundary \ud83d\ude80"),
                          "8192×8192 window arguments were rejected before capability negotiation");
    }

    private static void testArrayWritebackFailures(byte[] png) {
        NativeTestHooks.failNextArrayWriteback(1);
        expectInjectedWritebackFailure(() -> MdbRuntime.open(0),
                                       "session output copy did not fail");
        try (MdbSession reopened = MdbRuntime.open(0)) { }

        try (MdbSession session = MdbRuntime.open(0)) {
            NativeTestHooks.failNextArrayWriteback(1);
            expectInjectedWritebackFailure(
                () -> session.createPngImage(png, 0, png.length),
                "image output copy did not fail");
            try (MdbImage image = session.createPngImage(png, 0, png.length)) { }

            NativeTestHooks.failNextArrayWriteback(1);
            expectInjectedWritebackFailure(session::acquireFrame,
                                           "frame acquire output copy did not fail");
            try (MdbFrame recovered = session.acquireFrame()) { recovered.present(); }

            MdbFrame consumed = session.acquireFrame();
            NativeTestHooks.failNextArrayWriteback(2);
            expectInjectedWritebackFailure(consumed::present,
                                           "terminal output copy did not fail");
            try {
                consumed.present();
                throw new AssertionError("frame stayed active after terminal writeback failure");
            } catch (MdbException stale) {
                check(stale.status() == -5, "terminal writeback did not stale the frame");
            }
            try (MdbFrame next = session.acquireFrame()) { next.present(); }
        }
    }

    private static void testFinishMetricsFailure() {
        try (MdbSession session = MdbRuntime.open(0)) {
            MdbFrame consumed = session.acquireFrame();
            check(NativeTestHooks.failNextFinishMetricsQuery() == 0,
                  "could not arm metrics-query failure");
            try {
                consumed.present();
                throw new AssertionError("metrics-query failure was ignored");
            } catch (MdbException failure) {
                check(failure.status() == -9, "metrics-query status: " + failure.status());
            }
            try {
                consumed.present();
                throw new AssertionError("consumed frame was reusable after metrics failure");
            } catch (MdbException stale) {
                check(stale.status() == -5, "metrics failure left frame active");
            }
            try (MdbFrame next = session.acquireFrame()) { next.present(); }
        }
    }

    private static void testWeightedTextAndPolygon() {
        long caps = MdbSession.CAP_OWNED_WINDOW | MdbSession.CAP_CPU |
            MdbSession.CAP_SKIA | MdbSession.CAP_WEIGHTED_TEXT |
            MdbSession.CAP_FILL_POLYGON;
        try (MdbSession session = MdbRuntime.open(caps)) {
            check((session.capabilities() & (MdbSession.CAP_WEIGHTED_TEXT |
                  MdbSession.CAP_FILL_POLYGON)) == (MdbSession.CAP_WEIGHTED_TEXT |
                  MdbSession.CAP_FILL_POLYGON), "renderer extension capabilities");
            float regular = session.measureText("Roboto", "Roboto", 28, 400);
            float bold = session.measureText("Roboto", "Roboto", 28, 700);
            check(regular > 0 && bold > 0 && Math.abs(regular-bold) > 0.1f,
                  "regular and bold faces have distinct metrics");
            float empty = session.measureText("", "Roboto", 16, 400);
            check(Float.isFinite(empty) && empty >= 0, "empty text measurement");
            float supplementary = session.measureText("A\ud83d\ude00B", "Roboto", 16, 400);
            check(Float.isFinite(supplementary) && supplementary > 0,
                  "supplementary Unicode measurement");
            try {
                session.measureText("\ud800", "Roboto", 16, 400);
                throw new AssertionError("unpaired UTF-16 surrogate measured");
            } catch (MdbException invalid) {
                check(invalid.status() == -1, "malformed UTF-16 measurement status");
            }
            try {
                session.measureText("Roboto", "MDB Missing Face", 16, 700);
                throw new AssertionError("missing family was substituted");
            } catch (MdbException unavailable) {
                check(unavailable.status() == -3, "missing font family status");
            }
            try {
                session.measureText("Roboto", "Roboto", 16, 500);
                throw new AssertionError("unsupported font weight accepted");
            } catch (MdbException invalid) {
                check(invalid.status() == -1, "invalid font weight status");
            }
            try (MdbFrame frame = session.acquireFrame()) {
                frame.clear(0xff142743);
                frame.drawText("Roboto Bold", 8, 28, "Roboto", 20, 700, 0xffffffff);
                frame.fillPolygon(new float[]{99,99, 6,42, 48,42, 48,20, 22,20},
                                  2, 4, 0xff83d5bf);
                try {
                    frame.fillPolygon(new float[]{0,0, 1,1, 2,2}, 5, 2, 0xffffffff);
                    throw new AssertionError("invalid polygon slice accepted");
                } catch (IllegalArgumentException expected) { }
                try {
                    frame.fillPolygon(new float[]{0,0, 1,1, 2,2}, 0, 2, 0xffffffff);
                    throw new AssertionError("polygon with too few points accepted");
                } catch (IllegalArgumentException expected) { }
                try {
                    frame.fillPolygon(new float[8194], 0, 4097, 0xffffffff);
                    throw new AssertionError("polygon capacity limit exceeded");
                } catch (IllegalArgumentException expected) { }
                try {
                    frame.fillPolygon(new float[]{0,0, Float.NaN,1, 2,2}, 0, 3, 0xffffffff);
                    throw new AssertionError("nonfinite polygon accepted");
                } catch (MdbException invalid) {
                    check(invalid.status() == -1, "nonfinite polygon status");
                }
                frame.present();
            }
        }
    }

    private static void testTextMetricParityAtScales() {
        long capabilities = MdbSession.CAP_OWNED_WINDOW | MdbSession.CAP_CPU |
            MdbSession.CAP_SKIA | MdbSession.CAP_WEIGHTED_TEXT;
        try (MdbSession session = MdbRuntime.open(capabilities, 640, 480,
                                                   "MDB text metric parity")) {
            String[] samples = {"Hamburgefontsiv AVATAR", "Éléphant jQ"};
            for (float scale : new float[]{1.0f, 2.0f}) {
                check(NativeTestHooks.postResize(session.token(), 640, 480, scale) == 0,
                      "set text parity scale " + scale);
                SurfaceMetrics metrics = session.surfaceMetrics();
                check(Math.abs(metrics.scale() - scale) <= 0.001f,
                      "surface reports text parity scale " + scale + ": " + metrics.scale());
                for (int weight : new int[]{400, 700}) {
                    for (String text : samples) {
                        float[] cAdvance = new float[1];
                        check(NativeTestHooks.measureCTextLayout(session.token(), text,
                            "Roboto", 32.0f, weight, cAdvance) == 0,
                            "C Doodle layout measurement at scale " + scale);
                        float javaAdvance = session.measureText(text, "Roboto", 32.0f, weight);
                        float delta = Math.abs(cAdvance[0] - javaAdvance);
                        check(delta <= 0.5f,
                            "C/Java advance parity at " + scale + "x weight " + weight +
                            " for " + text + ": " + cAdvance[0] + " vs " + javaAdvance);
                        System.out.printf(java.util.Locale.ROOT,
                            "text parity scale=%.1fx weight=%d C=%.4f Java=%.4f delta=%.4f text=%s%n",
                            scale, weight, cAdvance[0], javaAdvance, delta, text);
                    }
                }
            }
        }
    }

    private static void testConcavePolygonParity() {
        final int color = 0xff83d5bf;
        long capabilities = MdbSession.CAP_OWNED_WINDOW | MdbSession.CAP_CPU |
            MdbSession.CAP_SKIA | MdbSession.CAP_FILL_POLYGON;
        float[] points = {777, 777, 4, 4, 86, 17, 61, 36, 80, 78,
                          39, 62, 15, 87, 26, 43};
        try (MdbSession session = MdbRuntime.open(capabilities, 360, 200,
                                                   "MDB concave polygon parity");
             MdbFrame frame = session.acquireFrame()) {
            frame.clear(0xff142743);
            frame.save();
            frame.translate(24, 32);
            frame.fillPolygon(points, 2, 7, color);
            frame.restore();
            check(NativeTestHooks.fillPolygonC(session.token(), points, 2, 7,
                164, 32, color) == 0, "C Doodle concave polygon fill");
            frame.present();
            int compare = NativeTestHooks.compareSurfaceRegions(session.token(),
                24, 32, 164, 32, 100, 100);
            check(compare == 0,
                "C and Java concave polygon interior and antialiased edges match");
            System.out.printf(java.util.Locale.ROOT,
                "concave polygon C/Java regions byte-identical; backing scale=%.1fx%n",
                session.surfaceMetrics().scale());
        }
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

    private static void testRequestFrameRaceWithClose() throws InterruptedException {
        MdbSession session = MdbRuntime.open(0);
        long sessionToken = session.token();
        AtomicBoolean keepRequesting = new AtomicBoolean(true);
        AtomicBoolean closedFromCallback = new AtomicBoolean();
        AtomicInteger accepted = new AtomicInteger();
        AtomicReference<Throwable> failure = new AtomicReference<>();
        Thread[] worker = new Thread[1];
        session.runFrames(300, () -> {
            if (worker[0] == null) {
                worker[0] = new Thread(() -> {
                    while (keepRequesting.get()) {
                        try {
                            session.requestFrame();
                            accepted.incrementAndGet();
                        } catch (MdbException error) {
                            if (error.status() != -5) failure.compareAndSet(null, error);
                            break;
                        } catch (Throwable error) {
                            failure.compareAndSet(null, error);
                            break;
                        }
                    }
                }, "mdb-request-frame-race");
                worker[0].start();
            }
            if (accepted.get() >= 64) {
                closedFromCallback.set(true);
                session.close();
            }
        });
        keepRequesting.set(false);
        if (worker[0] != null) worker[0].join();
        check(closedFromCallback.get(), "callback did not close while worker requests were active");
        check(accepted.get() >= 64, "worker requests did not overlap callback close");
        check(failure.get() == null, "request/close race: " + failure.get());
        check(session.isClosed(), "callback close must clear the raced session token");
        check(Internal.Native.requestFrame(sessionToken) == -5, "closed session rejects later requests");
    }

    private static void testStaleGenerationConsumesFrame() {
        try (MdbSession session = MdbRuntime.open(MdbSession.CAP_OWNED_WINDOW |
                MdbSession.CAP_CPU | MdbSession.CAP_SKIA | MdbSession.CAP_FRAME_DISCARD)) {
            MdbFrame frame = session.acquireFrame();
            long originalGeneration = frame.surfaceGeneration();
            check(NativeTestHooks.postResize(session.token(), 511, 377, 1.25f) == 0,
                  "test resize event dispatch");
            try {
                frame.present();
                throw new AssertionError("stale-generation frame presented");
            } catch (MdbException stale) {
                check(stale.status() == -6, "stale-generation status");
            }
            frame.close();
            SurfaceMetrics metrics = session.surfaceMetrics();
            check(metrics.generation() > originalGeneration &&
                  metrics.drawableWidth() == 511 && metrics.drawableHeight() == 377,
                  "resize updates surface metrics");
            check(session.drainEvents(8).stream().anyMatch(event ->
                  event.type == MdbEvent.RESIZE && event.width == 511 && event.height == 377),
                  "resize delivered to session");
            try (MdbFrame next = session.acquireFrame()) {
                check(next.sequence() > frame.sequence(), "stale frame consumed before next acquire");
                next.close();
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

    private static void testCallbackExceptionSurvivesCleanupFailure() {
        MdbSession session = MdbRuntime.open(MdbSession.CAP_OWNED_WINDOW |
            MdbSession.CAP_CPU | MdbSession.CAP_SKIA | MdbSession.CAP_FRAME_DISCARD);
        RuntimeException expected = new IllegalStateException("callback with cleanup failure");
        try {
            session.runFrames(3, () -> {
                session.acquireFrame();
                check(NativeTestHooks.failNextFrameCleanup() == 0,
                      "arm frame cleanup failure");
                throw expected;
            });
            throw new AssertionError("callback exception did not escape cleanup failure");
        } catch (RuntimeException actual) {
            check(actual == expected, "callback exception identity after cleanup failure");
        } finally {
            check(NativeTestHooks.frameCleanupFailures() == 1,
                  "frame cleanup failure injection was consumed");
            try (MdbFrame next = session.acquireFrame()) { next.present(); }
            session.close();
        }
    }

    private static void testCloseFromCallback() {
        MdbSession session = MdbRuntime.open(MdbSession.CAP_OWNED_WINDOW);
        long staleSession = session.token();
        session.runFrames(5, session::close);
        check(session.isClosed(), "callback close must clear the Java token");
        session.close();
        check(Internal.Native.requestFrame(staleSession) == -5, "callback close must destroy the native session");
    }

    private static void testParentBeforeChildClose(byte[] png) {
        MdbSession session = MdbRuntime.open(MdbSession.CAP_OWNED_WINDOW |
            MdbSession.CAP_CPU | MdbSession.CAP_SKIA | MdbSession.CAP_PNG_IMAGE |
            MdbSession.CAP_FRAME_DISCARD);
        long sessionToken = session.token();
        MdbImage retained = session.createPngImage(png, 0, png.length);
        try (MdbFrame frame = session.acquireFrame()) {
            frame.drawImage(retained, 0, 0, 32, 32);
            retained.close();
            frame.present();
        }

        MdbImage child = session.createPngImage(png, 0, png.length);
        long childToken = child.token();
        long[] frameValues = new long[3];
        check(Internal.Native.acquireFrame(sessionToken, frameValues) == 0,
              "direct child frame acquire");
        MdbFrame frame = new MdbFrame(session, frameValues);
        session.close();
        frame.close();
        frame.close();
        child.close();
        child.close();
        check(Internal.Native.requestFrame(sessionToken) == -5, "parent close invalidates session");
        check(Internal.Native.releaseImage(sessionToken, childToken) == -5,
              "parent close invalidates image generation");
        int[] consumed = {-1};
        check(Internal.Native.finish(sessionToken, frameValues[0], true, consumed) == -5 &&
              consumed[0] == 0, "parent close invalidates active child frame without consuming it twice");
    }

    private static void testForeignAndClosedImage(byte[] png) {
        long caps = MdbSession.CAP_OWNED_WINDOW | MdbSession.CAP_CPU |
            MdbSession.CAP_SKIA | MdbSession.CAP_PNG_IMAGE |
            MdbSession.CAP_FRAME_DISCARD;
        try (MdbSession owner = MdbRuntime.open(caps);
             MdbSession foreign = MdbRuntime.open(caps)) {
            MdbImage image = owner.createPngImage(png, 0, png.length);
            try (MdbFrame frame = foreign.acquireFrame()) {
                try {
                    frame.drawImage(image, 0, 0, 16, 16);
                    throw new AssertionError("image from a different session was accepted");
                } catch (MdbException stale) {
                    check(stale.status() == -5, "foreign image status");
                }
            }

            image.close();
            image.close();
            try (MdbFrame frame = owner.acquireFrame()) {
                try {
                    frame.drawImage(image, 0, 0, 16, 16);
                    throw new AssertionError("closed image was accepted");
                } catch (MdbException stale) {
                    check(stale.status() == -5, "closed image status");
                }
            }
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

    private static void expectIllegalArgument(Runnable action, String message) {
        try {
            action.run();
            throw new AssertionError(message);
        } catch (IllegalArgumentException expected) { }
    }

    private static void expectUnavailable(Runnable action, String message) {
        try {
            action.run();
            throw new AssertionError(message);
        } catch (MdbException expected) {
            check(expected.status() == -3, message + "; got " + expected.status());
        }
    }

    private static void expectInjectedWritebackFailure(Runnable action, String message) {
        try {
            action.run();
            throw new AssertionError(message);
        } catch (IllegalStateException expected) {
            check(expected.getMessage().contains("injected JNI array writeback failure"),
                  "unexpected writeback failure: " + expected);
        }
    }
}
