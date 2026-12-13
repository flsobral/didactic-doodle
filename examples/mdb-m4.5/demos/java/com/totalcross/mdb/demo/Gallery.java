/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
package com.totalcross.mdb.demo;

import com.totalcross.mdb.MdbFrame;
import static com.totalcross.mdb.demo.MdbDemos.*;

final class Gallery {
    private static final int TAB_COUNT = 5;
    private static final float[] TAB_CENTERS = {79, 185, 288, 397, 490};
    private static final float[] TAB_WIDTHS = {98, 74, 96, 88, 60};
    private static final String[] TAB_LABELS = {"Drawing", "Shapes", "Transforms", "Clipping", "Image"};
    private static final float[] WHITE_SQUARE_RING = ring(128, 128, 18, 7);
    private static final float[] GOLD_SQUARE_RING = ring(69, 69, 0, 5);
    private static final float[] PILL_RING = ring(82, 30, 15, 2.5f);
    private static final float[][] CARD_RINGS = {
        ring(316, 122, 12, 1.5f), ring(275, 122, 12, 1.5f), ring(274, 122, 12, 1.5f)
    };
    private static final float[][] CARD_FOCUS_RINGS = {
        ring(316, 122, 12, 3), ring(275, 122, 12, 3), ring(274, 122, 12, 3)
    };
    private static final float[] TRANSFORM_FOCUS_RING = ring(196, 196, 20, 3);
    private static final float[][] ANNULAR_BANDS = {
        annularBand(188, 32), annularBand(144, 32), annularBand(100, 32)
    };
    private static final int[] BAND_COLORS = {MINT, GOLD, CORAL};
    private static final float[] MINT_SECTOR = sector();
    private static final float[] CLIPPED_SHAPE = cutout();
    private static final float[] SHAPES_TRIANGLE = {177, 560, 205, 506, 233, 560};
    private static final float[] CENTRAL_TRIANGLE = {314, 417, 362, 335, 392, 394};
    private static final float[][] DASHED_ARC = dashedArc();

    private final MdbDemos d;

    Gallery(MdbDemos demo) { d = demo; }

    float galleryRadius() { return galleryRadius(d.seconds); }

    static float galleryRadius(double time) {
        float phase = (float)(time % 4);
        if (phase < 0) phase += 4;
        float from, to, local;
        if (phase < 1) { from = .5f; to = .22f; local = phase; }
        else if (phase < 2) { from = .22f; to = 0; local = phase - 1; }
        else if (phase < 3) { from = 0; to = .22f; local = phase - 2; }
        else { from = .22f; to = .5f; local = phase - 3; }
        return from + (to - from) * ease(local);
    }

    int targetAt(float x, float y) {
        for (int i = 0; i < TAB_COUNT; i++)
            if (inside(x, y, TAB_CENTERS[i] - TAB_WIDTHS[i] / 2, 35, TAB_WIDTHS[i], 34))
                return G_TAB + i;
        if (inside(x, y, 686, 4, 128, 40)) return G_CLIP;
        if (inside(x, y, 826, 4, 108, 40)) return G_PAUSE;
        return NONE;
    }

    private void drawTabs(MdbFrame f) {
        line(f, 26, 70, 934, 70, 1.2f, 0xFFD5CFC3);
        for (int i = 0; i < TAB_COUNT; i++) {
            boolean active = d.galleryTab == i;
            float center = TAB_CENTERS[i];
            if (active) round(f, center - TAB_WIDTHS[i] / 2, 37, TAB_WIDTHS[i], 28, 14, NAVY);
            int color = active ? WHITE : NAVY;
            float width = d.advance(TAB_LABELS[i], BOLD, 15);
            bold(f, TAB_LABELS[i], center - width / 2, 56, 15, color);
        }
    }

    private static float[] annularBand(float outerRadius, float width) {
        int steps = 48;
        float[] points = new float[(steps + 1) * 4];
        for (int i = 0; i <= steps; i++) {
            double angle = Math.PI + Math.PI * i / steps;
            int outer = i * 2;
            points[outer] = 864 + (float)Math.cos(angle) * outerRadius;
            points[outer + 1] = 474 + (float)Math.sin(angle) * outerRadius;
            double reverse = Math.PI + Math.PI * (steps - i) / steps;
            int inner = (steps + 1 + i) * 2;
            points[inner] = 864 + (float)Math.cos(reverse) * (outerRadius - width);
            points[inner + 1] = 474 + (float)Math.sin(reverse) * (outerRadius - width);
        }
        return points;
    }

    private static float[] sector() {
        float[] xy = new float[42*2];
        xy[0] = 503;
        xy[1] = 317;
        for (int i=0; i<=40; ++i) {
            double angle = Math.toRadians(-11 + 113.0*i/40);
            xy[2+i*2] = (float)(534 + 85*Math.cos(angle));
            xy[3+i*2] = (float)(304 + 85*Math.sin(angle));
        }
        return xy;
    }

    private static float[] cutout() {
        float[] xy = new float[28*2];
        xy[0] = 515;
        xy[1] = 499;
        for (int i=0; i<=24; ++i) {
            double angle = i*Math.PI/48;
            xy[2+i*2] = (float)(606 - 31*Math.cos(angle));
            xy[3+i*2] = (float)(499 + 31*Math.sin(angle));
        }
        xy[52] = 606;
        xy[53] = 563;
        xy[54] = 515;
        xy[55] = 563;
        return xy;
    }

    private static float[][] dashedArc() {
        float[][] points = new float[20][4];
        for (int i = 0; i < points.length; i++) {
            double start = Math.toRadians(-33 + 8.7 * i);
            double end = Math.toRadians(Math.min(-33 + 8.7 * i + 4.5, 143));
            points[i][0] = 533 + (float)Math.cos(start) * 123;
            points[i][1] = 283 + (float)Math.sin(start) * 123;
            points[i][2] = 533 + (float)Math.cos(end) * 123;
            points[i][3] = 283 + (float)Math.sin(end) * 123;
        }
        return points;
    }

    private void drawImageGrid(MdbFrame f, float x, float y, float size) {
        float step = size / 8;
        for (int i = 0; i <= 8; i++) {
            line(f, x + i * step, y, x + i * step, y + size, 1, 0xAA203960);
            line(f, x, y + i * step, x + size, y + i * step, 1, 0xAA203960);
        }
    }

    private void drawCard(MdbFrame f, int index, float x, float w, String title) {
        int selectedTab = index == 0 ? 1 : index == 1 ? 3 : 4;
        boolean selected = d.galleryTab == selectedTab;
        round(f, x, 461, w, 122, 12, selected ? 0xFFFFF2DB : CARD);
        fillRing(f, selected ? CARD_FOCUS_RINGS[index] : CARD_RINGS[index], x + w / 2, 522, 0,
            selected ? NAVY : 0xFFCDC7BA);
        bold(f, title, x + 16, 487, 18, NAVY);
    }

    private static void fillRing(MdbFrame f, float[] points, float x, float y,
                                 float degrees, int color) {
        f.save();
        f.translate(x, y);
        if (degrees != 0) f.rotate(degrees);
        f.fillPolygon(points, 0, points.length / 2, color);
        f.restore();
    }

    private void drawStripes(MdbFrame f) {
        // Define each band in rotated space, then draw the actual silhouette.
        circle(f, 448, 531, 35.5f, WHITE);
        f.fillPolygon(CLIPPED_SHAPE, 0, CLIPPED_SHAPE.length/2, WHITE);
        for (int i=-3; i<=3; ++i) {
            f.save();
            f.translate(448, 531);
            f.rotate(45);
            f.clipRect(i*13-3.25f, -40, 6.5f, 80);
            circle(f, 0, 0, 35.5f, 0xFF39B89D);
            f.restore();
        }
        for (int i=-5; i<=5; ++i) {
            f.save();
            f.translate(560, 531);
            f.rotate(45);
            f.clipRect(i*11.5f-3, -60, 6, 120);
            f.rotate(-45);
            f.translate(-560, -531);
            f.fillPolygon(CLIPPED_SHAPE, 0, CLIPPED_SHAPE.length/2, NAVY);
            f.restore();
        }
    }

    void drawGallery(MdbFrame f) {
        float phase = (float)(d.seconds % 4), cornerFraction = galleryRadius();
        rect(f, 0, 0, 960, 600, PAPER);
        bold(f, "Magic Doodle Board", 26, 21, 14, NAVY);
        drawTabs(f);
        round(f, 686, 8, 128, 28, 14, d.clipEnabled ? NAVY : MUTED);
        String clipLabel = d.clipEnabled ? "Clip: On" : "Clip: Off";
        bold(f, clipLabel, 750 - d.advance(clipLabel, BOLD, 16) / 2, 28, 16, WHITE);
        round(f, 826, 8, 108, 28, 14, d.paused ? GOLD : CORAL);
        String pauseLabel = d.paused ? "Resume" : "Pause";
        bold(f, pauseLabel, 880 - d.advance(pauseLabel, BOLD, 16) / 2, 28, 16, NAVY);

        round(f, 26, 85, 908, 357, 13, NAVY);
        f.save();
        f.clipRect(26, 85, 908, 357);
        f.save();
        f.clipRect(26, 85, d.clipEnabled ? 847 : 908, 357);
        for (int i = 0; i < ANNULAR_BANDS.length; i++)
            f.fillPolygon(ANNULAR_BANDS[i], 0, ANNULAR_BANDS[i].length / 2, BAND_COLORS[i]);
        f.restore();

        heavy(f, "Magic", 60, 158, 60, WHITE);
        f.drawText("Doodle", 60, 217, ITALIC, 60, 700, GOLD);
        heavy(f, "Board", 60, 275, 60, WHITE);
        round(f, 61, 300, 253, 39, 19.5f, CORAL);
        round(f, 65, 357, 213, 18, 9, MINT);
        round(f, 65, 389, 178, 18, 9, MINT);
        line(f, 307, 159, 367, 99, 5, GOLD);
        line(f, 319, 171, 379, 111, 5, GOLD);

        f.save(); f.translate(458, 218); f.rotate(16 + phase * 90);
        round(f, -88, -88, 176, 176, cornerFraction * 176, GOLD); f.restore();
        f.save(); f.translate(560, 183); f.rotate(26);
        round(f, -62, -62, 124, 124, 0, 0xDDF1806A); f.restore();
        f.fillPolygon(MINT_SECTOR, 0, MINT_SECTOR.length / 2, MINT);

        fillRing(f, WHITE_SQUARE_RING, 398, 246, -15, WHITE);
        fillRing(f, GOLD_SQUARE_RING, 512, 311, 20, 0xFFDA9D33);
        for (float[] dash : DASHED_ARC)
            line(f, dash[0], dash[1], dash[2], dash[3], 3.5f, PAPER);
        if (d.galleryTab == 2)
            fillRing(f, TRANSFORM_FOCUS_RING, 458, 218, 16 + phase * 90, 0xFFDA9D33);

        f.fillPolygon(CENTRAL_TRIANGLE, 0, 3, CORAL);
        circle(f, 437, 399, 20, MINT);
        f.drawImage(d.image, 686, 112, 148, 148);
        drawImageGrid(f, 686, 112, 148);
        f.restore();
        if (d.clipEnabled) rect(f, 873, 180, 61, 178, PAPER);

        drawCard(f, 0, 26, 316, "Shapes");
        round(f, 43, 505, 56, 56, 10, CORAL);
        circle(f, 133, 533, 28, GOLD);
        f.fillPolygon(SHAPES_TRIANGLE, 0, 3, MINT);
        fillRing(f, PILL_RING, 290, 533, 0, NAVY);

        drawCard(f, 1, 363, 275, "Clipping");
        drawStripes(f);

        drawCard(f, 2, 660, 274, "Image");
        f.drawImage(d.image, 741, 488, 84, 84);
        drawImageGrid(f, 741, 488, 84);
    }

    static void verify(Product[] products) {
        final long start = 1_000_000_000L;
        MdbDemos gallery = new MdbDemos(null, null, GALLERY, products);
        gallery.clipEnabled = true;
        gallery.seconds = 1.75;
        gallery.lastTimestamp = start;
        require(gallery.galleryTab == 0, "Drawing is the default Gallery tab");
        for (int i = 0; i < TAB_COUNT; i++) {
            int target = gallery.galleryScene.targetAt(TAB_CENTERS[i], 51);
            require(target == G_TAB + i, "each Gallery tab has its own hit target");
            gallery.activate(target, start);
            require(gallery.galleryTab == i, "Gallery tab selection updates the focused component");
        }

        int clipOn = gallery.targetAt(700, 20, start), pauseOn = gallery.targetAt(850, 20, start);
        gallery.clipEnabled = false;
        require(clipOn == G_CLIP && pauseOn == G_PAUSE && gallery.targetAt(700, 20, start) == clipOn &&
            gallery.targetAt(850, 20, start) == pauseOn &&
            gallery.targetAt(700, 35, start) == clipOn && gallery.targetAt(850, 35, start) == pauseOn,
            "clip-off leaves Gallery controls in place");
        gallery.clipEnabled = true;
        gallery.activate(G_CLIP, start);
        require(!gallery.clipEnabled, "Gallery clip target disables the artwork mask");
        gallery.activate(G_CLIP, start);
        require(gallery.clipEnabled, "Gallery clip target restores the artwork mask");

        gallery.activate(G_PAUSE, start);
        require(gallery.paused && Math.abs(gallery.seconds - 1.75) < .001, "Gallery pause freezes current phase");
        gallery.advanceClock(start + 4_000_000_000L);
        require(Math.abs(gallery.seconds - 1.75) < .001, "Gallery remains frozen while paused");
        gallery.activate(G_PAUSE, start + 4_000_000_000L);
        gallery.advanceClock(start + 4_500_000_000L);
        require(!gallery.paused && Math.abs(gallery.seconds - 2.25) < .001, "Gallery resumes from frozen phase");

        MdbDemos.Viewport resized = MdbDemos.Viewport.fit(1280, 1024, 960, 600);
        float x = resized.tx() + TAB_CENTERS[2] * resized.sx();
        float y = resized.ty() + 51 * resized.sy();
        x = (x - resized.tx()) / resized.sx();
        y = (y - resized.ty()) / resized.sy();
        require(resized.sx() > 0 && gallery.galleryScene.targetAt(x, y) == G_TAB + 2,
            "resized viewport keeps Gallery navigation aligned");

        require(Math.abs(galleryRadius(0) - .5f) < .001f && Math.abs(galleryRadius(1) - .22f) < .001f &&
            Math.abs(galleryRadius(2)) < .001f && Math.abs(galleryRadius(3) - .22f) < .001f &&
            Math.abs(galleryRadius(4) - .5f) < .001f && Math.abs(galleryRadius(.5) - galleryRadius(4.5)) < .001f,
            "Gallery square cycle eases smoothly and repeats every four seconds");
    }
}
