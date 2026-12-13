/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
package com.totalcross.mdb.demo;

import com.totalcross.mdb.MdbEvent;
import com.totalcross.mdb.MdbFrame;
import com.totalcross.mdb.MdbImage;
import com.totalcross.mdb.MdbSession;
import com.totalcross.mdb.SurfaceMetrics;
import com.totalcross.mdb.jvm.MdbRuntime;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.List;

/** Three independently runnable C/Java showcase scenes driven only by MDB APIs. */
public final class MdbDemos {
    static final int GALLERY = 0, DASHBOARD = 1, QUOTES = 2;
    static final int NONE = 0, G_CLIP = 1, G_PAUSE = 2, D_PAUSE = 3, D_MODE = 4, D_RESET = 5,
                     Q_BASE = 20, Q_CLOSE = 30, Q_BACKDROP = 31;
    static final int PAPER = 0xFFF6F2E9, NAVY = 0xFF203960, DARK = 0xFF0E243D, MINT = 0xFF7FD8BB,
                     GOLD = 0xFFF9C960, CORAL = 0xFFEC7964, WHITE = 0xFFFFFFFF, PALE = 0xFFE3EBF4,
                     MUTED = 0xFF8090A2, GREEN = 0xFF14815D, RED = 0xFFC84D3C, CARD = 0xFFFFFCF5;

    static final class Product {
        final String name;
        final float[] points;

        Product(String name, float[] points) {
            this.name = name;
            this.points = points;
        }
    }

    static final int Q_MENU = 32, G_TAB = 40;
    boolean menuOpen, keyboardFocus;
    int galleryTab;
    final MdbSession session;
    final MdbImage image;
    final int scene;
    final Product[] products;
    boolean closed, clipEnabled = true, paused, testMode, pointerValid, sheetAnimating, captureFreeze;
    int frameLimit, frameIndex;
    int captureSequence, captureSequenceStep;
    int pressedTarget, pressedPointer, heldKey, focusedProduct, selectedProduct = -1;
    float pointerX, pointerY, sheetProgress, sheetFrom, sheetTarget;
    static final int HISTORY_SAMPLES = 61;
    final float[] history = new float[HISTORY_SAMPLES];
    double seconds, modeStart;
    float modePressure;
    long lastSample;
    long lastTimestamp, sheetStarted, sheetDuration, captureSequenceStarted;

    MdbDemos(MdbSession session, MdbImage image, int scene, Product[] products) {
        this.session = session;
        this.image = image;
        this.scene = scene;
        this.products = products;
        this.quotesScene = scene == QUOTES ? new Quotes(this) : null;
        this.dashboardScene = scene == DASHBOARD ? new Dashboard(this) : null;
        this.galleryScene = scene == GALLERY ? new Gallery(this) : null;
    }

    static void require(boolean condition, String message) {
        if (!condition)
            throw new AssertionError("interaction verification failed: " + message);
    }

    final Quotes quotesScene;
    final Dashboard dashboardScene;
    final Gallery galleryScene;

    static void verifyInteractions(Product[] products) {
        Quotes.verify(products);
        Dashboard.verify(products);
        Gallery.verify(products);
    }

    public static void main(String[] args) throws Exception {
        if (args.length == 1 && args[0].equals("--verify-fixture")) {
            Product[] p = readFixture(Path.of("examples/mdb-m4.5/demos/assets/quotes-fixture.txt"));
            float[] expected = {1248, 542.3f, 87.4f, 136.8f};
            for (int i = 0; i < 4; i++)
                if (Math.abs(p[i].points[29] - expected[i]) > .01f)
                    throw new AssertionError("closing value mismatch: " + p[i].name);
            MdbDemos model = new MdbDemos(null, null, DASHBOARD, p);
            model.testMode = true;
            float[] pressure = {0, 4, 6.4f, 8, 12};
            for (int i = 0; i < 5; i++) {
                float got = model.dashboardScene.pressure(.65 + 2 * i);
                int lit = Dashboard.pressureTenths(got) / 4;
                if (Math.abs(got - pressure[i]) > .001f || lit != (int)(pressure[i] * 2.5f))
                    throw new AssertionError("pressure step mismatch: " + got + "/" + lit);
            }
            if (Dashboard.pressureTenths(6.36f) != 64 || Dashboard.pressureTenths(6.36f) / 4 != 16)
                throw new AssertionError("display and dash thresholds diverge");
            verifyInteractions(p);
            System.out.println("fixture: quote values; dashboard steps, history, mode and hit " +
                               "testing; Quotes dismissal/reversal; Gallery pause/clip/morph passed");
            return;
        }
        if (args.length < 1 || args.length > 2) {
            System.err.println("usage: MdbDemos gallery|dashboard|quotes [assets-directory]");
            System.exit(2);
        }
        int scene = switch (args[0]) {
            case "gallery" -> GALLERY;
            case "dashboard" -> DASHBOARD;
            case "quotes" -> QUOTES;
            default -> throw new IllegalArgumentException("unknown scene: " + args[0]);
        };
        Path assets = Path.of(args.length == 2 ? args[1] : "examples/mdb-m4.5/demos/assets");
        for (String face : new String[] {"Bold", "ExtraBold", "ExtraBoldItalic"}) {
            String path = "/META-INF/mdb/display/MDB-" + face + ".ttf";
            if (MdbDemos.class.getResource(path) == null)
                throw new IllegalStateException("Missing " + path +
                                                ". Build demo.jar with scripts/m45/build.sh standard");
        }
        byte[] png = scene == GALLERY ? Files.readAllBytes(assets.resolve("pixel-landscape.png")) : null;
        Product[] products =
            scene == QUOTES ? readFixture(assets.resolve("quotes-fixture.txt")) : new Product[0];
        int width = scene == GALLERY ? 960 : (scene == DASHBOARD ? 800 : 432),
            height = scene == GALLERY ? 600 : (scene == DASHBOARD ? 480 : 768);
        String title = "MDB " +
                       (scene == GALLERY     ? "Drawing Gallery"
                        : scene == DASHBOARD ? "Embedded Dashboard"
                                             : "Quotes") +
                       " · Java";
        long caps = MdbSession.CAP_OWNED_WINDOW | MdbSession.CAP_CPU | MdbSession.CAP_SKIA |
                    MdbSession.CAP_PNG_IMAGE | MdbSession.CAP_TEXT | MdbSession.CAP_POINTER_INPUT |
                    MdbSession.CAP_FRAME_DISCARD | MdbSession.CAP_WEIGHTED_TEXT |
                    MdbSession.CAP_FILL_POLYGON;
        try (MdbSession session = MdbRuntime.open(caps, width, height, title);
             MdbImage image = png == null ? null : session.createPngImage(png, 0, png.length)) {
            MdbDemos demo = new MdbDemos(session, image, scene, products);
            demo.applyCaptureState(System.getenv("MDB_CAPTURE_STATE"));
            System.out.printf("MDB Java %s %dx%d; Esc exits%n", args[0], width, height);
            String limit = System.getenv("MDB_FRAME_LIMIT");
            if (limit != null) {
                demo.frameLimit = Integer.parseInt(limit);
                if (demo.frameLimit < 1 || demo.frameLimit > 1_000_000)
                    throw new IllegalArgumentException("invalid MDB_FRAME_LIMIT");
            }
            session.runFrames(limit == null ? Integer.MAX_VALUE : demo.frameLimit, demo::frame);
        }
    }

    private static Product[] readFixture(Path file) throws Exception {
        String[] names = {"Coffee", "Cocoa", "Corn", "Soybeans"};
        List<String> rows = Files.readAllLines(file);
        Product[] result = new Product[4];
        int n = 0;
        for (String row : rows) {
            if (row.isBlank() || row.startsWith("#"))
                continue;
            String[] fields = row.split("\\|", -1);
            if (fields.length != 2 || n >= 4 || !names[n].equals(fields[0]))
                throw new IllegalArgumentException("invalid quote fixture row");
            String[] values = fields[1].split(",", -1);
            if (values.length != 30)
                throw new IllegalArgumentException("quote series must contain 30 values");
            float[] points = new float[30];
            for (int i = 0; i < 30; i++) {
                points[i] = Float.parseFloat(values[i]);
                if (!Float.isFinite(points[i]) || points[i] <= 0 || points[i] >= 1_000_000)
                    throw new IllegalArgumentException("invalid price");
            }
            result[n++] = new Product(fields[0], points);
        }
        if (n != 4)
            throw new IllegalArgumentException("quote fixture needs four products");
        return result;
    }

    void frame() {
        if (closed)
            return;
        long now =
            frameLimit == 0 ? System.nanoTime() : 1_000_000_000L + frameIndex++ * 1_000_000_000L / 30;
        advanceClock(now);
        advanceCaptureSequence(now);
        SurfaceMetrics m = session.surfaceMetrics();
        Viewport input =
            Viewport.fit(m.logicalWidth(), m.logicalHeight(), designWidth(), designHeight());
        for (MdbEvent e : session.drainEvents(64)) {
            handle(e, input, now);
            if (closed)
                return;
        }
        if (input.sx <= 0 || m.scale() <= 0)
            return;
        Viewport pixels = input.pixels(m.scale());
        try (MdbFrame f = session.acquireFrame()) {
            f.clear(scene == DASHBOARD ? DARK : PAPER);
            f.save();
            f.translate(pixels.tx, pixels.ty);
            f.scale(pixels.sx, pixels.sy);
            f.clipRect(0, 0, designWidth(), designHeight());
            if (scene == GALLERY)
                galleryScene.drawGallery(f);
            else if (scene == DASHBOARD)
                dashboardScene.drawDashboard(f);
            else
                quotesScene.drawQuotes(f, now);
            f.restore();
            f.present();
        }
    }

    float designWidth() {
        return scene == GALLERY ? 960 : (scene == DASHBOARD ? 800 : 432);
    }

    float designHeight() {
        return scene == GALLERY ? 600 : (scene == DASHBOARD ? 480 : 768);
    }

    void advanceClock(long now) {
        if (lastTimestamp != 0 && now >= lastTimestamp && !paused && !captureFreeze)
            seconds += (now - lastTimestamp) / 1_000_000_000.0;
        lastTimestamp = now;
        if (scene == DASHBOARD)
            dashboardScene.samplePressure();
    }

    void applyCaptureState(String state) {
        if (state == null)
            return;
        String prefix = switch (scene) {
            case GALLERY -> "gallery-";
            case DASHBOARD -> "dashboard-";
            default -> "quotes-";
        };
        if (!state.startsWith(prefix))
            throw new IllegalArgumentException("capture state for wrong scene");
        captureFreeze = !"1".equals(System.getenv("MDB_CAPTURE_LIVE"));
        String sequence = System.getenv("MDB_CAPTURE_SEQUENCE");
        if (sequence != null) {
            if (sequence.equals("dashboard") && scene == DASHBOARD)
                captureSequence = 1;
            else if (sequence.equals("quotes") && scene == QUOTES)
                captureSequence = 2;
            else if (sequence.equals("gallery") && scene == GALLERY)
                captureSequence = 3;
            else
                throw new IllegalArgumentException("unsupported MDB_CAPTURE_SEQUENCE=" + sequence +
                                                   " for scene " + scene);
        }
        switch (state) {
        case "quotes-list" -> {
            focusedProduct = 0;
            selectedProduct = -1;
        }
        case "quotes-coffee-mid" -> {
            focusedProduct = 0;
            selectedProduct = 0;
            sheetProgress = .75f;
        }
        case "quotes-coffee-open" -> {
            focusedProduct = 0;
            selectedProduct = 0;
            sheetProgress = 1;
        }
        case "quotes-cocoa-open" -> {
            focusedProduct = 1;
            selectedProduct = 1;
            sheetProgress = 1;
        }
        case "quotes-corn-open" -> {
            focusedProduct = selectedProduct = 2;
            sheetProgress = 1;
        }
        case "quotes-soybeans-open" -> {
            focusedProduct = selectedProduct = 3;
            sheetProgress = 1;
        }
        case "dashboard-red" -> seconds = 35;
        case "dashboard-33" -> seconds = 33;
        case "dashboard-0" -> {
            seconds = 0;
            paused = false;
            testMode = false;
            modeStart = 0;
            modePressure = 0;
        }
        case "dashboard-paused" -> {
            seconds = 33;
            paused = true;
        }
        case "dashboard-reset-paused" -> paused = true;
        case "gallery-0" -> seconds = 0;
        case "gallery-1" -> seconds = 1;
        case "gallery-2", "gallery-clip-off" -> seconds = 2;
        case "gallery-4" -> seconds = 4;
        case "gallery-0.5" -> seconds = .5;
        case "gallery-1.5" -> seconds = 1.5;
        case "gallery-2.5" -> seconds = 2.5;
        case "gallery-3" -> seconds = 3;
        case "gallery-3.5" -> seconds = 3.5;
        default -> throw new IllegalArgumentException("unknown MDB_CAPTURE_STATE=" + state);
        }
        if (state.equals("gallery-clip-off"))
            clipEnabled = false;
    }

    void handle(MdbEvent e, Viewport viewport, long now) {
        if (e.type == MdbEvent.QUIT) {
            close();
            return;
        }
        if (e.type == MdbEvent.POINTER_MOVE || e.type == MdbEvent.POINTER_DOWN ||
            e.type == MdbEvent.POINTER_UP) {
            if (viewport.sx <= 0) {
                pressedTarget = NONE;
                return;
            }
            pointerX = (e.x - viewport.tx) / viewport.sx;
            pointerY = (e.y - viewport.ty) / viewport.sy;
            pointerValid = true;
        }
        if (e.type == MdbEvent.POINTER_DOWN && e.button == 1) {
            keyboardFocus = false;
            pressedTarget = targetAt(pointerX, pointerY, now);
            pressedPointer = e.pointerId;
        }
        if (e.type == MdbEvent.POINTER_UP && e.pointerId == pressedPointer) {
            int target = targetAt(pointerX, pointerY, now);
            if (e.button == 1 && target == pressedTarget)
                activate(target, now);
            pressedTarget = NONE;
        }
        if (e.type == MdbEvent.POINTER_CANCEL || e.type == MdbEvent.FOCUS)
            pressedTarget = NONE;
        if (e.type == MdbEvent.FOCUS || (e.type == MdbEvent.KEY_UP && e.keyCode == heldKey))
            heldKey = 0;
        if (e.type == MdbEvent.KEY_DOWN && e.keyCode != heldKey) {
            heldKey = e.keyCode;
            keyDown(e.keyCode, now);
        }
    }

    void keyDown(int key, long now) {
        if (scene == QUOTES) {
            keyboardFocus = true;
            if (menuOpen && key == 27) {
                menuOpen = false;
                return;
            }
            if (key == 13 || key == 32)
                menuOpen = false;
        }
        if (key == 27) {
            if (scene == QUOTES && quotesScene.sheetVisible()) {
                focusedProduct = selectedProduct;
                quotesScene.requestSheet(false, now);
            } else
                close();
            return;
        }
        if (scene == GALLERY && (key == 'c' || key == 'C')) {
            clipEnabled = !clipEnabled;
            return;
        }
        if ((scene == GALLERY || scene == DASHBOARD) && key == 32) {
            advanceClock(now);
            paused = !paused;
            return;
        }
        if (scene == DASHBOARD && (key == 'm' || key == 'M')) {
            dashboardScene.toggleMode(now);
            return;
        }
        if (scene == DASHBOARD && (key == 'r' || key == 'R')) {
            dashboardScene.resetDashboard(now);
            return;
        }
        if (scene == QUOTES && !quotesScene.sheetVisible() && (key == 38 || key == 1073741906)) {
            focusedProduct = (focusedProduct + 3) % 4;
            return;
        }
        if (scene == QUOTES && !quotesScene.sheetVisible() && (key == 40 || key == 1073741905)) {
            focusedProduct = (focusedProduct + 1) % 4;
            return;
        }
        if (scene == QUOTES && (key == 13 || key == 32) && !quotesScene.sheetVisible()) {
            selectedProduct = focusedProduct;
            quotesScene.requestSheet(true, now);
            return;
        }
        if (scene == QUOTES && key == 13 && quotesScene.sheetVisible()) {
            focusedProduct = selectedProduct;
            quotesScene.requestSheet(false, now);
        }
    }

    void activate(int target, long now) {
        if (scene == GALLERY && target >= G_TAB && target < G_TAB + 5) {
            galleryTab = target - G_TAB;
            return;
        }
        if (target == Q_MENU) {
            menuOpen = !menuOpen;
            return;
        }
        if (target != NONE)
            menuOpen = false;
        switch (target) {
        case G_CLIP -> clipEnabled = !clipEnabled;
        case G_PAUSE, D_PAUSE -> {
            advanceClock(now);
            paused = !paused;
        }
        case D_MODE -> dashboardScene.toggleMode(now);
        case D_RESET -> {
            dashboardScene.resetDashboard(now);
        }
        case Q_CLOSE, Q_BACKDROP -> {
            focusedProduct = selectedProduct;
            quotesScene.requestSheet(false, now);
        }
        default -> {
            if (target >= Q_BASE && target < Q_BASE + 4) {
                selectedProduct = target - Q_BASE;
                focusedProduct = selectedProduct;
                quotesScene.requestSheet(true, now);
            }
        }
        }
    }

    void advanceCaptureSequence(long now) {
        if (captureSequence == 0)
            return;
        if (captureSequenceStarted == 0) {
            captureSequenceStarted = now;
            return;
        }
        double elapsed = (now - captureSequenceStarted) / 1_000_000_000.0;
        Cue[] sequence = TIMELINES[captureSequence];
        if (captureSequenceStep < sequence.length && elapsed >= sequence[captureSequenceStep].at)
            activate(sequence[captureSequenceStep++].target, now);
    }

    private record Cue(double at, int target) {}

    private static final Cue[][] TIMELINES = {
        {},
        {new Cue(3.8, D_PAUSE), new Cue(4.9, D_PAUSE), new Cue(6, D_MODE), new Cue(8.9, D_MODE),
         new Cue(10, D_PAUSE), new Cue(10.6, D_RESET)},
        {new Cue(1.2, Q_BASE), new Cue(3.6, Q_BACKDROP), new Cue(4.2, Q_BASE + 1), new Cue(6.4, Q_CLOSE),
         new Cue(7, Q_BASE + 2), new Cue(8.7, Q_BACKDROP), new Cue(9.3, Q_BASE + 3),
         new Cue(11.2, Q_CLOSE)},
        {new Cue(8.1, G_PAUSE), new Cue(8.6, G_CLIP), new Cue(10, G_CLIP), new Cue(10.5, G_PAUSE)}};

    int targetAt(float x, float y, long now) {
        return switch (scene) {
            case GALLERY -> galleryScene.targetAt(x, y);
            case DASHBOARD -> dashboardScene.targetAt(x, y);
            default -> quotesScene.targetAt(x, y, now);
        };
    }

    void close() {
        if (closed)
            return;
        if (image != null)
            image.close();
        session.close();
        closed = true;
    }

    static boolean inside(float x, float y, float l, float t, float w, float h) {
        return x >= l && y >= t && x <= l + w && y <= t + h;
    }

    static float ease(float x) {
        return x * x * (3 - 2 * x);
    }

    static void rect(MdbFrame f, float x, float y, float w, float h, int c) {
        f.drawRoundRect(x, y, w, h, 0, c);
    }

    static void round(MdbFrame f, float x, float y, float w, float h, float r, int c) {
        f.drawRoundRect(x, y, w, h, r, c);
    }

    static void circle(MdbFrame f, float x, float y, float r, int c) {
        f.drawRoundRect(x - r, y - r, r * 2, r * 2, r, c);
    }

    static void line(MdbFrame f, float x1, float y1, float x2, float y2, float width, int c) {
        f.drawLine(x1, y1, x2, y2, width, c);
    }

    // Two closed contours joined by a retraced edge give an even-odd hollow ring.
    static float[] ring(float w, float h, float radius, float stroke) {
        float[] xy = new float[2 * (4 * 13 + 1) * 2];
        int index = 0;
        for (int side = 0; side < 2; ++side) {
            int first = index;
            float offset = side == 0 ? stroke / 2 : -stroke / 2;
            float r = Math.max(0, radius + offset);
            for (int corner = 0; corner < 4; ++corner) {
                float cx = (corner == 0 || corner == 3 ? 1 : -1) * (w / 2 + offset - r);
                float cy = (corner < 2 ? 1 : -1) * (h / 2 + offset - r);
                for (int i = 0; i <= 12; ++i) {
                    double a = (corner * 12 + i) * Math.PI / 24;
                    xy[index++] = cx + r * (float)Math.cos(a);
                    xy[index++] = cy + r * (float)Math.sin(a);
                }
            }
            xy[index++] = xy[first];
            xy[index++] = xy[first + 1];
        }
        return xy;
    }

    static final String BOLD = "MDB Bold", HEAVY = "MDB ExtraBold", ITALIC = "MDB ExtraBoldItalic";

    private record Metric(String text, String face, float size, float width) {}

    private final Metric[] metrics = new Metric[128];
    private int nextMetric;

    float advance(String text, String face, float size) {
        for (Metric entry : metrics) {
            if (entry == null)
                break;
            if (entry.size == size && entry.text.equals(text) && entry.face.equals(face))
                return entry.width;
        }
        float width = session.measureText(text, face, size, 700);
        metrics[nextMetric] = new Metric(text, face, size, width);
        nextMetric = (nextMetric + 1) % metrics.length;
        return width;
    }

    static void bold(MdbFrame f, String s, float x, float baseline, float size, int c) {
        f.drawText(s, x, baseline, BOLD, size, 700, c);
    }

    static void heavy(MdbFrame f, String s, float x, float baseline, float size, int c) {
        f.drawText(s, x, baseline, HEAVY, size, 700, c);
    }

    void centerBold(MdbFrame f, String s, float x, float baseline, float size, int c) {
        bold(f, s, x - advance(s, BOLD, size) / 2, baseline, size, c);
    }

    void boldRight(MdbFrame f, String s, float right, float baseline, float size, int c) {
        bold(f, s, right - advance(s, BOLD, size), baseline, size, c);
    }

    record Viewport(float sx, float sy, float tx, float ty) {
        static Viewport fit(float w, float h, float dw, float dh) {
            float s = Math.min(w / dw, h / dh);
            return new Viewport(s, s, (w - dw * s) / 2, (h - dh * s) / 2);
        }

        Viewport pixels(float scale) {
            return new Viewport(sx * scale, sy * scale, tx * scale, ty * scale);
        }
    }
}
