/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
package com.totalcross.mdb.showcase;

import com.totalcross.mdb.MdbEvent;
import com.totalcross.mdb.MdbFrame;
import com.totalcross.mdb.MdbImage;
import com.totalcross.mdb.MdbSession;
import com.totalcross.mdb.SurfaceMetrics;
import com.totalcross.mdb.jvm.MdbRuntime;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.List;

/** Standalone JVM version of the paired M4.5 Canvas showcase. */
public final class MdbShowcase {
    private static final int VIEW_DRAWING = 0;
    private static final int VIEW_INTERACTION = 1;
    private static final int TARGET_NONE = 0;
    private static final int TARGET_DRAWING = 1;
    private static final int TARGET_INTERACTION = 2;
    private static final int TARGET_BUTTON = 3;

    private static final int COLOR_PAPER = 0xFFF4F1EA;
    private static final int COLOR_NAVY = 0xFF233B68;
    private static final int COLOR_TAB = 0xFF334D75;
    private static final int COLOR_INK = 0xFF233B68;
    private static final int COLOR_PANEL = 0xFFE8EAF0;
    private static final int COLOR_PANEL_INTERACTION = 0xFFE5EAF2;
    private static final int COLOR_WHITE = 0xFFFFFFFF;
    private static final int COLOR_PALE = 0xFFDCE6F5;
    private static final int COLOR_CORAL = 0xFFF27D63;
    private static final int COLOR_GOLD = 0xFFF3C766;
    private static final int COLOR_MINT = 0xFF80D4BA;
    private static final int COLOR_BUTTON = 0xFF355B9A;
    private static final int COLOR_BUTTON_HOVER = 0xFF5679BB;
    private static final int COLOR_BUTTON_PRESSED = 0xFF1C3155;
    private static final int COLOR_TRACK = 0xFFCBD4E1;
    private static final int COLOR_PROGRESS = 0xFFE4A94D;
    private static final int COLOR_SHADOW = 0xFF14253F;
    private static final long TRANSITION_NS = 600_000_000L;

    private final MdbSession session;
    private final MdbImage image;
    private int view = VIEW_DRAWING;
    private int pressedTarget;
    private boolean keyboardPressed;
    private float pointerX;
    private float pointerY;
    private boolean pointerValid;
    private int activations;
    private long transitionStartedNs;
    private boolean closed;

    private MdbShowcase(MdbSession session, MdbImage image) {
        this.session = session;
        this.image = image;
    }

    public static void main(String[] args) throws Exception {
        if (args.length != 1) {
            System.err.println("usage: MdbShowcase <alpha-gradient.png>");
            System.exit(2);
        }
        byte[] png = Files.readAllBytes(Path.of(args[0]));
        long capabilities = MdbSession.CAP_OWNED_WINDOW | MdbSession.CAP_CPU |
            MdbSession.CAP_SKIA | MdbSession.CAP_PNG_IMAGE | MdbSession.CAP_TEXT |
            MdbSession.CAP_POINTER_INPUT | MdbSession.CAP_FRAME_DISCARD;
        try (MdbSession session = MdbRuntime.open(capabilities);
             MdbImage image = session.createPngImage(png, 0, png.length)) {
            System.out.printf("MDB bridge=%d C-ABI=%d/%d/%d caps=0x%x%n",
                session.bridgeAbi(), session.boardAbi(), session.magicAbi(),
                session.doodleAbi(), session.capabilities());
            MdbShowcase showcase = new MdbShowcase(session, image);
            session.runFrames(Integer.MAX_VALUE, showcase::frame);
        }
    }

    private void frame() {
        if (closed) return;
        SurfaceMetrics metrics = session.surfaceMetrics();
        Affine inputViewport = Affine.fit(metrics.logicalWidth(), metrics.logicalHeight());
        Affine viewport = Affine.toPixels(inputViewport, metrics.scale());
        List<MdbEvent> events = session.drainEvents(64);
        for (MdbEvent event : events) {
            handle(event, inputViewport);
            if (closed) return;
        }

        long now = System.nanoTime();
        float progress = transitionProgress(now);
        try (MdbFrame current = session.acquireFrame()) {
            current.clear(COLOR_PAPER);
            drawChrome(current, viewport);
            current.clipRect(viewport.x(24.0f), viewport.y(68.0f),
                viewport.width(272.0f), viewport.height(128.0f));
            if (view == VIEW_DRAWING) drawArtwork(current, viewport);
            else drawInteraction(current, viewport, progress);
            current.present();
        }
    }

    private void handle(MdbEvent event, Affine viewport) {
        switch (event.type) {
            case MdbEvent.QUIT -> requestClose();
            case MdbEvent.POINTER_MOVE -> setPointer(event.x, event.y, viewport);
            case MdbEvent.POINTER_DOWN -> {
                setPointer(event.x, event.y, viewport);
                if (event.button == 1) pressedTarget = targetAt(pointerX, pointerY);
            }
            case MdbEvent.POINTER_UP -> {
                setPointer(event.x, event.y, viewport);
                int releasedTarget = targetAt(pointerX, pointerY);
                if (event.button == 1 && pressedTarget == releasedTarget) {
                    if (releasedTarget == TARGET_DRAWING) view = VIEW_DRAWING;
                    else if (releasedTarget == TARGET_INTERACTION) view = VIEW_INTERACTION;
                    else if (releasedTarget == TARGET_BUTTON) activate(System.nanoTime());
                }
                pressedTarget = TARGET_NONE;
            }
            case MdbEvent.POINTER_CANCEL, MdbEvent.FOCUS -> {
                pressedTarget = TARGET_NONE;
                keyboardPressed = false;
            }
            case MdbEvent.KEY_DOWN -> keyDown(event.keyCode);
            case MdbEvent.KEY_UP -> keyUp(event.keyCode);
            default -> { }
        }
    }

    private void keyDown(int keyCode) {
        if (keyCode == '1') view = VIEW_DRAWING;
        else if (keyCode == '2') view = VIEW_INTERACTION;
        else if (keyCode == 27) requestClose();
        else if (view == VIEW_INTERACTION && (keyCode == 13 || keyCode == 32)) keyboardPressed = true;
    }

    private void keyUp(int keyCode) {
        if (keyboardPressed && (keyCode == 13 || keyCode == 32)) {
            keyboardPressed = false;
            activate(System.nanoTime());
        }
    }

    private void requestClose() {
        if (closed) return;
        image.close();
        session.close();
        closed = true;
    }

    private void setPointer(float x, float y, Affine viewport) {
        pointerX = (x - viewport.tx) / viewport.sx;
        pointerY = (y - viewport.ty) / viewport.sy;
        pointerValid = true;
    }

    private int targetAt(float x, float y) {
        if (inside(x, y, 14.0f, 27.0f, 141.0f, 23.0f)) return TARGET_DRAWING;
        if (inside(x, y, 165.0f, 27.0f, 141.0f, 23.0f)) return TARGET_INTERACTION;
        if (view == VIEW_INTERACTION && inside(x, y, 76.0f, 108.0f, 168.0f, 48.0f)) return TARGET_BUTTON;
        return TARGET_NONE;
    }

    private static boolean inside(float x, float y, float left, float top,
                                  float width, float height) {
        return x >= left && y >= top && x <= left + width && y <= top + height;
    }

    private void activate(long now) {
        ++activations;
        transitionStartedNs = now;
    }

    private float transitionProgress(long now) {
        if (transitionStartedNs == 0 || now <= transitionStartedNs) return 0.0f;
        return Math.min(1.0f, (float)(now - transitionStartedNs) / TRANSITION_NS);
    }

    private void drawChrome(MdbFrame frame, Affine v) {
        roundRect(frame, v, 0.0f, 0.0f, 320.0f, 54.0f, 0.0f, COLOR_NAVY);
        label(frame, v, "MAGIC DOODLE BOARD", 16.0f, 17.0f, 9.0f, COLOR_PALE);
        label(frame, v, "M4.5 \u00b7 Java", 258.0f, 17.0f, 9.0f, COLOR_PALE);
        roundRect(frame, v, 14.0f, 27.0f, 141.0f, 23.0f, 8.0f,
            view == VIEW_DRAWING ? COLOR_PAPER : COLOR_TAB);
        roundRect(frame, v, 165.0f, 27.0f, 141.0f, 23.0f, 8.0f,
            view == VIEW_INTERACTION ? COLOR_PAPER : COLOR_TAB);
        label(frame, v, "Drawing", 56.0f, 43.0f, 10.0f,
            view == VIEW_DRAWING ? COLOR_NAVY : COLOR_WHITE);
        label(frame, v, "Interaction", 202.0f, 43.0f, 10.0f,
            view == VIEW_INTERACTION ? COLOR_NAVY : COLOR_WHITE);
        roundRect(frame, v, 16.0f, 60.0f, 288.0f, 146.0f, 15.0f,
            view == VIEW_INTERACTION ? COLOR_PANEL_INTERACTION : COLOR_PANEL);
        label(frame, v, "1 / 2 views  \u00b7  Enter / Space activates  \u00b7  Esc exits",
            16.0f, 228.0f, 8.0f, COLOR_INK);
    }

    private void drawArtwork(MdbFrame frame, Affine viewport) {
        Affine art = viewport.compose(new Affine(0.92f, 0.92f, 20.0f, 70.0f));
        roundRect(frame, art, 0.0f, 0.0f, 350.0f, 122.0f, 20.0f, COLOR_NAVY);
        roundRect(frame, art, 16.0f, 12.0f, 8.0f, 88.0f, 4.0f, COLOR_CORAL);
        roundRect(frame, art, 28.0f, 13.0f, 62.0f, 8.0f, 4.0f, COLOR_GOLD);
        roundRect(frame, art, 28.0f, 24.0f, 62.0f, 52.0f, 9.0f, COLOR_PALE);
        frame.drawImage(image, art.x(32.0f), art.y(27.0f), art.width(54.0f), art.height(46.0f));
        roundRect(frame, art, 110.0f, 14.0f, 129.0f, 8.0f, 4.0f, COLOR_MINT);
        label(frame, art, "MDB Luna", 110.0f, 48.0f, 18.0f, COLOR_WHITE);
        label(frame, art, "Clip \u00b7 translate \u00b7 scale", 110.0f, 69.0f, 10.0f, COLOR_PALE);
        label(frame, art, "PNG \u00b7 Roboto \u00b7 M4.5", 110.0f, 88.0f, 10.0f, COLOR_PALE);
        roundRect(frame, art, 28.0f, 91.0f, 183.0f, 13.0f, 6.0f, COLOR_MINT);
        roundRect(frame, art, 284.0f, 96.0f, 92.0f, 38.0f, 13.0f, COLOR_CORAL);
        roundRect(frame, art, 292.0f, 104.0f, 50.0f, 7.0f, 3.0f, COLOR_GOLD);
    }

    private void drawInteraction(MdbFrame frame, Affine viewport, float progress) {
        boolean hovered = pointerValid && targetAt(pointerX, pointerY) == TARGET_BUTTON;
        boolean pressed = pressedTarget == TARGET_BUTTON || keyboardPressed;
        float pulse = pressed ? 0.96f : 0.96f + 0.04f * progress;
        Affine button = viewport.compose(Affine.around(160.0f, 132.0f, pulse));
        int[] alpha = {7, 10, 14, 19, 25, 32};

        label(frame, viewport, "CLICK THE CARD OR USE ENTER / SPACE", 42.0f, 88.0f,
            9.0f, COLOR_INK);
        for (int i = 0; i < alpha.length; ++i) {
            int shade = (alpha[i] << 24) | (COLOR_SHADOW & 0x00FFFFFF);
            roundRect(frame, button, 76.0f, 108.0f + (12 - i), 168.0f, 48.0f,
                15.0f, shade);
        }
        int buttonColor = pressed ? COLOR_BUTTON_PRESSED :
            (hovered ? COLOR_BUTTON_HOVER : COLOR_BUTTON);
        roundRect(frame, button, 76.0f, 108.0f, 168.0f, 48.0f, 15.0f, buttonColor);
        roundRect(frame, button, 84.0f, 114.0f, 6.0f, 36.0f, 3.0f, COLOR_GOLD);
        label(frame, button, "Activate", 131.0f, 137.0f, 14.0f, COLOR_WHITE);
        label(frame, viewport, String.format("Activated %02d", activations % 100),
            123.0f, 174.0f, 10.0f, COLOR_INK);
        roundRect(frame, viewport, 104.0f, 183.0f, 112.0f, 6.0f, 3.0f, COLOR_TRACK);
        if (progress > 0.0f) {
            roundRect(frame, viewport, 104.0f, 183.0f, 112.0f * progress,
                6.0f, 3.0f, COLOR_PROGRESS);
        }
    }

    private static void roundRect(MdbFrame frame, Affine transform, float x, float y,
                                  float width, float height, float radius, int argb) {
        frame.drawRoundRect(transform.x(x), transform.y(y), transform.width(width),
            transform.height(height), transform.radius(radius), argb);
    }

    private static void label(MdbFrame frame, Affine transform, String text,
                              float x, float baseline, float size, int argb) {
        frame.drawLabel(text, transform.x(x), transform.y(baseline),
            transform.fontSize(size), argb);
    }

    /** Sample-owned affine math replaces the Java API's missing Canvas transforms. */
    private static final class Affine {
        final float sx;
        final float sy;
        final float tx;
        final float ty;

        Affine(float sx, float sy, float tx, float ty) {
            this.sx = sx;
            this.sy = sy;
            this.tx = tx;
            this.ty = ty;
        }

        static Affine fit(float width, float height) {
            float scale = Math.min(width / 320.0f, height / 240.0f);
            return new Affine(scale, scale, (width - 320.0f * scale) / 2.0f,
                (height - 240.0f * scale) / 2.0f);
        }

        static Affine around(float x, float y, float scale) {
            return new Affine(scale, scale, x * (1.0f - scale), y * (1.0f - scale));
        }

        static Affine toPixels(Affine logical, float surfaceScale) {
            return new Affine(logical.sx * surfaceScale, logical.sy * surfaceScale,
                logical.tx * surfaceScale, logical.ty * surfaceScale);
        }

        Affine compose(Affine child) {
            return new Affine(sx * child.sx, sy * child.sy,
                tx + sx * child.tx, ty + sy * child.ty);
        }

        float x(float value) { return tx + sx * value; }
        float y(float value) { return ty + sy * value; }
        float width(float value) { return sx * value; }
        float height(float value) { return sy * value; }
        float radius(float value) { return Math.min(sx, sy) * value; }
        float fontSize(float value) { return sx * value; }
    }
}
