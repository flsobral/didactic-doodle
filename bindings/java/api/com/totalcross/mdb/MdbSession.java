/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
package com.totalcross.mdb;

import com.totalcross.mdb.Internal.Native;
import java.util.ArrayList;
import java.util.List;
import java.nio.charset.StandardCharsets;

public final class MdbSession implements AutoCloseable {
    public static final int BRIDGE_ABI_VERSION = 2;
    public static final long CAP_OFFSCREEN = 0x01;
    public static final long CAP_OWNED_WINDOW = 0x02;
    public static final long CAP_CPU = 0x04;
    public static final long CAP_SKIA = 0x08;
    public static final long CAP_PNG_IMAGE = 0x10;
    public static final long CAP_TEXT = 0x20;
    public static final long CAP_POINTER_INPUT = 0x40;
    public static final long CAP_FRAME_DISCARD = 0x80;
    public static final long CAP_WEIGHTED_TEXT = 0x100;
    public static final long CAP_FILL_POLYGON = 0x200;

    private volatile long token;
    private final int bridgeAbi;
    private final long capabilities;
    private final int boardAbi;
    private final int magicAbi;
    private final int doodleAbi;

    private MdbSession(long[] result) {
        token = result[0];
        bridgeAbi = (int)result[1];
        capabilities = result[2];
        boardAbi = (int)result[3];
        magicAbi = (int)result[4];
        doodleAbi = (int)result[5];
    }

    /** Checks that the native implementation loaded by the host matches this façade. */
    public static void verifyNativeBridge() {
        int actual;
        try {
            actual = Native.bridgeAbi();
        } catch (UnsatisfiedLinkError error) {
            MdbException mismatch = new MdbException(-2, "bridge ABI " + BRIDGE_ABI_VERSION + " probe");
            mismatch.initCause(error);
            throw mismatch;
        }
        if (actual != BRIDGE_ABI_VERSION)
            throw new MdbException(-2, "bridge ABI " + BRIDGE_ABI_VERSION + " (loaded " + actual + ")");
    }

    public static MdbSession open(long requiredCapabilities) {
        validateRequiredCapabilities(requiredCapabilities);
        verifyNativeBridge();
        long[] result = new long[6];
        check(Native.open(BRIDGE_ABI_VERSION, requiredCapabilities, result), "open");
        return adopt(result, requiredCapabilities);
    }

    public static MdbSession open(long requiredCapabilities, int width, int height, String title) {
        validateRequiredCapabilities(requiredCapabilities);
        if (width < 1 || height < 1 || width > 8192 || height > 8192 ||
            !isValidTitle(title))
            throw new IllegalArgumentException("window dimensions and title must be valid");
        verifyNativeBridge();
        long[] result = new long[6];
        check(Native.openWindow(BRIDGE_ABI_VERSION, requiredCapabilities, width, height, title, result), "openWindow");
        return adopt(result, requiredCapabilities);
    }

    private static void validateRequiredCapabilities(long requiredCapabilities) {
        if (requiredCapabilities < 0)
            throw new IllegalArgumentException("requiredCapabilities must be nonnegative");
    }

    private static boolean isValidTitle(String title) {
        if (title == null || title.isBlank()) return false;
        for (int i = 0; i < title.length(); i++) {
            char value = title.charAt(i);
            if (value == '\0') return false;
            if (Character.isHighSurrogate(value)) {
                if (i + 1 >= title.length() || !Character.isLowSurrogate(title.charAt(i + 1)))
                    return false;
                i++;
            } else if (Character.isLowSurrogate(value)) {
                return false;
            }
        }
        return true;
    }

    private static MdbSession adopt(long[] result, long requiredCapabilities) {
        if (result[0] <= 0) throw new MdbException(-9, "open returned no session");
        try {
            if (result[1] != BRIDGE_ABI_VERSION) throw new MdbException(-2, "open returned another bridge ABI");
            if ((result[2] & requiredCapabilities) != requiredCapabilities)
                throw new MdbException(-3, "open did not grant required capabilities");
            return new MdbSession(result);
        } catch (RuntimeException | Error error) {
            Native.close(result[0]);
            throw error;
        }
    }

    public int bridgeAbi() { return bridgeAbi; }
    public long capabilities() { return capabilities; }
    public int boardAbi() { return boardAbi; }
    public int magicAbi() { return magicAbi; }
    public int doodleAbi() { return doodleAbi; }

    public SurfaceMetrics surfaceMetrics() {
        float[] logical = new float[2];
        int[] drawable = new int[2];
        float[] scale = new float[1];
        long[] generation = new long[1];
        check(Native.surfaceMetrics(token(), logical, drawable, scale, generation), "surfaceMetrics");
        return new SurfaceMetrics(logical, drawable, scale[0], generation[0]);
    }

    public List<MdbEvent> drainEvents(int maxEvents) {
        if (maxEvents < 1 || maxEvents > 64) throw new IllegalArgumentException("maxEvents must be 1..64");
        int[] records = new int[Math.multiplyExact(maxEvents, 4)];
        float[] values = new float[Math.multiplyExact(maxEvents, 5)];
        long[] timestamps = new long[maxEvents];
        int[] count = new int[1];
        check(Native.drainEvents(token(), maxEvents, records, values, timestamps, count), "drainEvents");
        List<MdbEvent> result = new ArrayList<>(count[0]);
        for (int i = 0; i < count[0]; i++) {
            int[] record = new int[4];
            float[] value = new float[5];
            System.arraycopy(records, i * 4, record, 0, 4);
            System.arraycopy(values, i * 5, value, 0, 5);
            result.add(new MdbEvent(record, value, timestamps[i]));
        }
        return result;
    }

    public void requestFrame() { check(Native.requestFrame(token()), "requestFrame"); }

    public float measureText(String text, String family, float size, int weight) {
        validateFamily(family);
        float[] advance = new float[1];
        check(Native.measureTextStyled(token(), text, family, size, weight, advance),
              "measureTextStyled");
        return advance[0];
    }

    public MdbFrame acquireFrame() {
        long[] result = new long[3];
        check(Native.acquireFrame(token(), result), "acquireFrame");
        try {
            return new MdbFrame(this, result);
        } catch (Error error) {
            Native.discard(token(), result[0]);
            throw error;
        }
    }

    public MdbImage createPngImage(byte[] png, int offset, int length) {
        if (png == null) throw new NullPointerException("png");
        long[] result = new long[1];
        check(Native.createImage(token(), png, offset, length, result), "createImage");
        try {
            return new MdbImage(this, result[0]);
        } catch (Error error) {
            Native.releaseImage(token(), result[0]);
            throw error;
        }
    }

    public void runFrames(int maxFrames, Runnable frameCallback) {
        if (maxFrames < 1) throw new IllegalArgumentException("maxFrames must be positive");
        if (frameCallback == null) throw new NullPointerException("frameCallback");
        check(Native.run(token(), maxFrames, frameCallback), "run");
    }

    public synchronized void close() {
        if (token == 0) return;
        long value = token;
        check(Native.close(value), "close");
        token = 0;
    }

    boolean isClosed() { return token == 0; }

    long token() {
        if (token == 0) throw new MdbException(-5, "session");
        return token;
    }

    static void check(int status, String operation) {
        if (status != 0) throw new MdbException(status, operation);
    }

    static void validateFamily(String family) {
        if (family == null || family.isEmpty() || family.indexOf('\0') >= 0 ||
            family.getBytes(StandardCharsets.UTF_8).length > 255)
            throw new IllegalArgumentException("font family must contain 1..255 UTF-8 bytes without NUL");
    }
}
