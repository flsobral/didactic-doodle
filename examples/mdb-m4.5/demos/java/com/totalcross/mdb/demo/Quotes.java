/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
package com.totalcross.mdb.demo;

import com.totalcross.mdb.MdbFrame;
import static com.totalcross.mdb.demo.MdbDemos.*;

final class Quotes {
    private static final int VECTOR_STEPS = 12;
    private static final int QUOTE_PAPER = 0xFFF7F0E9;
    private static final int QUOTE_INK = 0xFF091538;
    private static final int QUOTE_CARD = 0xFFFBF7F2;
    private static final int[] TILE = {0xFFE2AB5D, 0xFFF1754D, 0xFFFACF72, 0xFF6DD8B4};
    private static final int[] SWATCH = {0xFFDC9D32, 0xFFF1754D, 0xFFFACF72, 0xFF6DD8B4};

    private record
        Curve(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3) {}

    private static final Curve[] LEAF_CURVES = {
        new Curve(.08f, .91f, .12f, .24f, .65f, -.04f, .96f, .12f),
        new Curve(.96f, .12f, .94f, .71f, .53f, 1.02f, .08f, .91f)};
    private static final Curve[] BEAN_CURVES = {
        new Curve(.50f, .02f, .82f, .01f, 1.00f, .27f, .79f, .48f),
        new Curve(.79f, .48f, .98f, .62f, .86f, .90f, .62f, .98f),
        new Curve(.62f, .98f, .34f, 1.04f, .06f, .82f, .07f, .57f),
        new Curve(.07f, .57f, -.01f, .32f, .20f, .06f, .50f, .02f)};
    private static final Curve[] COCOA_CURVES = {
        new Curve(.48f, .01f, .73f, .02f, .93f, .18f, .89f, .34f),
        new Curve(.89f, .34f, 1.03f, .52f, .84f, .79f, .66f, .96f),
        new Curve(.66f, .96f, .47f, 1.08f, .26f, .88f, .12f, .66f),
        new Curve(.12f, .66f, -.01f, .44f, .17f, .18f, .48f, .01f)};
    private static final Curve[] POD_CURVES = {
        new Curve(.06f, .48f, .16f, .10f, .74f, -.04f, .96f, .17f),
        new Curve(.96f, .17f, 1.08f, .35f, .80f, .82f, .53f, .98f),
        new Curve(.53f, .98f, .32f, 1.10f, .02f, .82f, .06f, .48f)};
    private static final Curve[] FIELD_CURVES = {
        new Curve(.04f, .31f, .22f, .22f, .77f, .23f, .96f, .31f),
        new Curve(.96f, .31f, 1.02f, .51f, .92f, .82f, .79f, .91f),
        new Curve(.79f, .91f, .63f, 1.02f, .42f, .94f, .30f, .92f),
        new Curve(.30f, .92f, .16f, 1.00f, -.02f, .83f, .04f, .31f)};
    private static final Curve[] KERNEL_CURVES = {
        new Curve(.50f, .02f, .82f, .03f, .98f, .35f, .83f, .67f),
        new Curve(.83f, .67f, .68f, .97f, .35f, 1.02f, .15f, .75f),
        new Curve(.15f, .75f, -.02f, .48f, .13f, .08f, .50f, .02f)};
    private static final float[] LEAF = sample(LEAF_CURVES);
    private static final float[] BEAN = sample(BEAN_CURVES);
    private static final float[] COCOA = sample(COCOA_CURVES);
    private static final float[] POD = sample(POD_CURVES);
    private static final float[] FIELD = sample(FIELD_CURVES);
    private static final float[] KERNEL = sample(KERNEL_CURVES);

    private final MdbDemos d;
    private final float[] plotLine = new float[60];
    private final float[] plotArea = new float[64];
    private final String[] prices = new String[4];
    private final String[] listChanges = new String[4];
    private final String[] sheetChanges = new String[4];
    private final String[] lows = new String[4];
    private final String[] highs = new String[4];
    private boolean displayCacheReady;

    Quotes(MdbDemos demo) {
        d = demo;
    }

    private static float[] sample(Curve[] curves) {
        float[] points = new float[curves.length * VECTOR_STEPS * 2];
        int index = 0;
        for (Curve curve : curves) {
            for (int step = 0; step < VECTOR_STEPS; step++) {
                float t = (float)step / VECTOR_STEPS, u = 1 - t;
                float a = u * u * u, b = 3 * u * u * t, c = 3 * u * t * t, e = t * t * t;
                points[index++] = a * curve.x0 + b * curve.x1 + c * curve.x2 + e * curve.x3;
                points[index++] = a * curve.y0 + b * curve.y1 + c * curve.y2 + e * curve.y3;
            }
        }
        return points;
    }

    void updateSheet(long now) {
        if (!d.sheetAnimating)
            return;
        float p = Math.min(1, (float)(now - d.sheetStarted) / d.sheetDuration);
        float q = d.sheetTarget > d.sheetFrom ? 1 - (1 - p) * (1 - p) : p * p;
        d.sheetProgress = d.sheetFrom + (d.sheetTarget - d.sheetFrom) * q;
        if (p >= 1) {
            d.sheetProgress = d.sheetTarget;
            d.sheetAnimating = false;
        }
    }

    boolean sheetVisible() {
        return d.sheetProgress > .001f || d.sheetAnimating;
    }

    void requestSheet(boolean open, long now) {
        updateSheet(now);
        if (open && d.selectedProduct < 0)
            d.selectedProduct = d.focusedProduct;
        d.sheetFrom = d.sheetProgress;
        d.sheetTarget = open ? 1 : 0;
        d.sheetStarted = now;
        d.sheetDuration =
            (long)((open ? 280_000_000 : 220_000_000) * Math.abs(d.sheetTarget - d.sheetFrom));
        d.sheetAnimating = d.sheetDuration > 0;
        if (!d.sheetAnimating)
            d.sheetProgress = d.sheetTarget;
    }

    int targetAt(float x, float y, long now) {
        if (d.scene != QUOTES || !inside(x, y, 0, 0, 432, 768))
            return NONE;
        updateSheet(now);
        if (sheetVisible()) {
            float top = sheetTop(d.sheetProgress);
            if (y < top)
                return Q_BACKDROP;
            if (inside(x, y, 372, top + 18, 48, 48))
                return Q_CLOSE;
            return NONE;
        }
        if (d.menuOpen) {
            if (inside(x, y, 361, 22, 56, 44))
                return Q_MENU;
            for (int i = 0; i < 4; i++)
                if (inside(x, y, 230, 67 + 43 * i, 187, 43))
                    return Q_BASE + i;
            return Q_MENU;
        }
        if (inside(x, y, 361, 22, 56, 44))
            return Q_MENU;
        for (int i = 0; i < 4; i++)
            if (inside(x, y, 12, quoteRowY(i), 408, 94))
                return Q_BASE + i;
        return NONE;
    }

    static float change(Product p, int start) {
        return (p.points[29] - p.points[start]) * 100 / p.points[start];
    }

    static float low(Product p) {
        float v = p.points[0];
        for (float x : p.points)
            v = Math.min(v, x);
        return v;
    }

    static float high(Product p) {
        float v = p.points[0];
        for (float x : p.points)
            v = Math.max(v, x);
        return v;
    }

    private static String money(float value) {
        long cents = Math.round(value * 100), whole = cents / 100;
        int fraction = (int)(cents % 100);
        String tail = (fraction < 10 ? "0" : "") + fraction;
        if (whole >= 1000)
            return "R$" + (whole / 1000) + "," + pad3(whole % 1000) + "." + tail;
        return "R$" + whole + "." + tail;
    }

    private static String pad3(long value) {
        return value < 10 ? "00" + value : value < 100 ? "0" + value : Long.toString(value);
    }

    private static String percent(float value) {
        long cents = Math.round(Math.abs(value) * 100);
        return (value >= 0 ? "+" : "-") + (cents / 100) + "." + (cents % 100 < 10 ? "0" : "") +
            (cents % 100) + "%";
    }

    private void prepareDisplayCache() {
        if (displayCacheReady || d.products == null || d.products.length < 4)
            return;
        for (int i = 0; i < 4; i++) {
            Product p = d.products[i];
            prices[i] = money(p.points[29]);
            listChanges[i] = percent(change(p, 23));
            sheetChanges[i] = percent(change(p, 0));
            lows[i] = money(low(p));
            highs[i] = money(high(p));
        }
        displayCacheReady = true;
    }

    private void fillShape(MdbFrame f, float[] shape, float x, float y, float w, float h, float angle,
                           int color) {
        f.save();
        f.translate(x + w * .5f, y + h * .5f);
        f.rotate(angle);
        f.scale(w, h);
        f.translate(-.5f, -.5f);
        f.fillPolygon(shape, 0, shape.length / 2, color);
        f.restore();
    }

    private static void strokeCubic(MdbFrame f, float x, float y, float w, float h, float angle,
                                    int color, float width, float x0, float y0, float x1, float y1,
                                    float x2, float y2, float x3, float y3) {
        double r = Math.toRadians(angle);
        float cs = (float)Math.cos(r), sn = (float)Math.sin(r);
        float cx = x + w * .5f, cy = y + h * .5f;
        float px = cx + cs * (x0 * w - w * .5f) - sn * (y0 * h - h * .5f);
        float py = cy + sn * (x0 * w - w * .5f) + cs * (y0 * h - h * .5f);
        for (int step = 1; step <= VECTOR_STEPS; step++) {
            float t = (float)step / VECTOR_STEPS, u = 1 - t;
            float a = u * u * u, b = 3 * u * u * t, c = 3 * u * t * t, e = t * t * t;
            float nx = a * x0 + b * x1 + c * x2 + e * x3, ny = a * y0 + b * y1 + c * y2 + e * y3;
            float tx = cx + cs * (nx * w - w * .5f) - sn * (ny * h - h * .5f);
            float ty = cy + sn * (nx * w - w * .5f) + cs * (ny * h - h * .5f);
            line(f, px, py, tx, ty, width, color);
            px = tx;
            py = ty;
        }
    }

    private void drawIcon(MdbFrame f, int item, float x, float y) {
        round(f, x, y, 56, 56, 13, TILE[item]);
        if (item == 0) {
            fillShape(f, BEAN, x + 10, y + 23, 19, 28, -43, 0xFF6B351C);
            fillShape(f, BEAN, x + 28, y + 7, 18, 27, 42, 0xFF75401F);
            strokeCubic(f, x + 10, y + 23, 19, 28, -43, 0xFFE2AB5D, 1.6f, .12f, .92f, .58f, .69f, .31f,
                        .38f, .84f, .07f);
            strokeCubic(f, x + 28, y + 7, 18, 27, 42, 0xFFE2AB5D, 1.5f, .12f, .92f, .58f, .69f, .31f,
                        .38f, .84f, .07f);
        } else if (item == 1) {
            fillShape(f, COCOA, x + 15, y + 5, 28, 46, 28, 0xFF793A20);
            for (int rib = 0; rib < 4; rib++) {
                float u = .28f + rib * .15f;
                strokeCubic(f, x + 15, y + 5, 28, 46, 28, 0xFFF5A273, 1.25f, u, .10f, u - .13f, .38f,
                            u + .13f, .65f, u - .02f, .91f);
            }
            strokeCubic(f, x + 15, y + 5, 28, 46, 28, 0xFFFFB078, 1.7f, .48f, .01f, .45f, .26f, .56f,
                        .67f, .66f, .96f);
        } else if (item == 2) {
            f.save();
            f.translate(x + 28, y + 28);
            f.rotate(25);
            round(f, -10, -20, 20, 36, 9, 0xFFE9A535);
            for (int row = 0; row < 5; row++)
                for (int col = 0; col < 3; col++) {
                    float cx = (col - 1) * 5.6f, cy = -14 + row * 5.7f;
                    fillShape(f, KERNEL, cx - 2.5f, cy - 2.5f, 5, 5, 0, 0xFFBD7414);
                }
            fillShape(f, LEAF, -20, 8, 24, 17, -15, 0xFF207552);
            fillShape(f, LEAF, -4, 10, 25, 16, 25, 0xFF247E51);
            f.restore();
        } else {
            fillShape(f, LEAF, x + 7, y + 13, 42, 31, -40, 0xFF217153);
            for (int i = 0; i < 3; i++) {
                float bx = x + 18 + 9 * i, by = y + 37 - 9 * i;
                circle(f, bx, by, 6.1f, 0xFF185D43);
                circle(f, bx, by, 4.7f, 0xFFF1C632);
            }
        }
    }

    static float quoteRowY(int item) {
        return 194 + 107 * item;
    }

    static float sheetTop(float progress) {
        return 768 - 652.8f * progress;
    }

    private void drawLogo(MdbFrame f) {
        fillShape(f, FIELD, 26, 39, 66, 36, 0, 0xFFDC9D32);
        fillShape(f, LEAF, 28, 17, 28, 29, -20, 0xFF14815D);
        fillShape(f, LEAF, 51, 16, 31, 28, 21, 0xFF08794F);
        line(f, 49, 45, 47, 29, 2, 0xFF15734C);
        strokeCubic(f, 26, 39, 66, 36, 0, QUOTE_PAPER, 2.4f, .02f, .43f, .24f, .51f, .57f, .57f, .98f,
                    .39f);
        strokeCubic(f, 26, 39, 66, 36, 0, QUOTE_PAPER, 2.4f, .13f, .84f, .36f, .69f, .64f, .41f, .90f,
                    .30f);
        strokeCubic(f, 26, 39, 66, 36, 0, QUOTE_PAPER, 2.4f, .38f, .98f, .53f, .80f, .78f, .53f, .98f,
                    .48f);
    }

    private void drawMenuButton(MdbFrame f) {
        for (int i = 0; i < 3; i++)
            line(f, 373, 34 + i * 10, 405, 34 + i * 10, 4, QUOTE_INK);
    }

    private void drawMenu(MdbFrame f) {
        if (!d.menuOpen)
            return;
        round(f, 233, 70, 187, 178, 13, 0xFFE8DED0);
        round(f, 230, 67, 187, 178, 13, QUOTE_CARD);
        for (int i = 0; i < 4; i++) {
            float y = 67 + i * 43;
            if (i > 0)
                line(f, 243, y, 404, y, .7f, 0xFFEAE2D7);
            circle(f, 250, y + 21.5f, 5.5f, SWATCH[i]);
            bold(f, d.products[i].name, 264, y + 26, 14, QUOTE_INK);
            d.boldRight(f, prices[i], 410, y + 26, 12, MUTED);
        }
    }

    private void drawPlot(MdbFrame f, Product p, float x, float y, float w, float h, int start,
                          int color, int strokeColor, float stroke, int bands) {
        float lo = p.points[start], hi = lo;
        for (int i = start + 1; i < 30; i++) {
            lo = Math.min(lo, p.points[i]);
            hi = Math.max(hi, p.points[i]);
        }
        if (hi - lo < .01f)
            hi = lo + 1;
        int values = 30 - start;
        for (int i = 0; i < values; i++) {
            plotLine[2 * i] = x + i * w / (values - 1);
            plotLine[2 * i + 1] = y + h - (p.points[start + i] - lo) * h / (hi - lo);
        }
        int n = 0;
        plotArea[n++] = x;
        plotArea[n++] = y + h;
        for (int i = 0; i < values; i++) {
            plotArea[n++] = plotLine[i * 2];
            plotArea[n++] = plotLine[i * 2 + 1];
        }
        plotArea[n++] = x + w;
        plotArea[n++] = y + h;
        for (int band = 0; band < bands; band++) {
            float bandY = (float)Math.floor(y + h - (band + 1) * h / bands);
            float bandBottom = (float)Math.floor(y + h - band * h / bands), bandH = bandBottom - bandY;
            int alpha = h > 100 ? 24 + 88 * band / (bands - 1) : 3 + 41 * band / (bands - 1);
            f.save();
            f.clipRect(x, bandY, w, bandH);
            f.fillPolygon(plotArea, 0, n / 2, (alpha << 24) | (color & 0x00FFFFFF));
            f.restore();
        }
        for (int i = 1; i < values; i++)
            line(f, plotLine[(i - 1) * 2], plotLine[(i - 1) * 2 + 1], plotLine[i * 2],
                 plotLine[i * 2 + 1], stroke, strokeColor);
    }

    private void drawChange(MdbFrame f, float value, String text, float right, float y, float height,
                            float size) {
        float advance = d.advance(text, BOLD, size), pill = height >= 40 ? 120 : advance + 20;
        round(f, right - pill, y, pill, height, height / 2, value >= 0 ? 0xFFDDF4E8 : 0xFFFCE2D9);
        bold(f, text, right - pill + (pill - advance) * .5f, y + (height + size) / 2 - 2, size,
             value >= 0 ? GREEN : RED);
    }

    private void drawList(MdbFrame f, float visibleBottom) {
        rect(f, 0, 0, 432, 768, QUOTE_PAPER);
        drawLogo(f);
        drawMenuButton(f);
        bold(f, "Quotes", 24, 131, 46, QUOTE_INK);
        bold(f, "Last 7 days", 24, 169, 28, QUOTE_INK);
        for (int i = 0; i < 4; i++) {
            float y = quoteRowY(i);
            if (y >= visibleBottom - 25)
                continue;
            Product item = d.products[i];
            float delta = change(item, 23);
            if (d.keyboardFocus && d.focusedProduct == i)
                round(f, 12, y, 408, 94, 13, QUOTE_INK);
            round(f, 14, y + 2, 404, 90, 11, QUOTE_CARD);
            drawIcon(f, i, 24, y + 19);
            float nameSize = 25;
            while (nameSize > 17 && d.advance(item.name, BOLD, nameSize) > 92)
                nameSize -= .5f;
            bold(f, item.name, 93, y + 57, nameSize, QUOTE_INK);
            drawPlot(f, item, 192, y + 29, 83, 34, 23, delta >= 0 ? 0xFF36EA93 : 0xFFF95837,
                     delta >= 0 ? 0xFF00B77E : 0xFFF95837, 2.5f, 17);
            d.boldRight(f, prices[i], 408, y + 34, 21, QUOTE_INK);
            drawChange(f, delta, listChanges[i], 408, y + 44, 32, 16);
        }
        if (visibleBottom > 740)
            bold(f, "Simulated data", 19, 740, 16, QUOTE_INK);
        drawMenu(f);
    }

    private void drawSheet(MdbFrame f, long now) {
        updateSheet(now);
        float p = d.sheetProgress;
        if (p <= 0)
            return;
        float top = sheetTop(p);
        rect(f, 0, 0, 432, 768, (Math.round(107 * p) << 24) | 0x00142743);
        f.save();
        f.clipRect(0, top - 7, 432, 32);
        for (int layer = 6; layer > 0; layer--) {
            int alpha = Math.round(p * (5 + layer * 4));
            round(f, 0, top - layer, 432, 676.8f, 24, (alpha << 24) | 0x00142743);
        }
        f.restore();

        int product = d.selectedProduct;
        Product item = d.products[product];
        float delta = change(item, 0);
        f.save();
        f.clipRect(0, top, 432, 768 - top);
        f.translate(0, top);
        round(f, 0, 0, 432, 676.8f, 24, QUOTE_PAPER);
        round(f, 183, 16, 66, 6, 3, 0xFFBDB7AD);
        circle(f, 396, 42, 20, 0xFFECE6DB);
        line(f, 389, 35, 403, 49, 2, QUOTE_INK);
        line(f, 403, 35, 389, 49, 2, QUOTE_INK);
        drawIcon(f, product, 24, 58);
        bold(f, item.name, 96, 103, 36, QUOTE_INK);
        float priceSize = 44;
        while (priceSize > 27 && d.advance(prices[product], BOLD, priceSize) > 251)
            priceSize -= .5f;
        bold(f, prices[product], 24, 178, priceSize, QUOTE_INK);
        drawChange(f, delta, sheetChanges[product], 408, 140, 43, 24);
        bold(f, "Last 30 days", 24, 236, 25, QUOTE_INK);
        drawPlot(f, item, 20, 250, 392, 196, 0, delta >= 0 ? 0xFF36EA93 : 0xFFF95837, QUOTE_INK, 3.4f,
                 49);
        round(f, 14, 473, 404, 80, 12, 0xFFEDE6D9);
        line(f, 153, 484, 153, 541, 1.2f, MUTED);
        line(f, 296, 484, 296, 541, 1.2f, MUTED);
        bold(f, "Low", 26, 495, 16, QUOTE_INK);
        bold(f, "High", 167, 495, 16, QUOTE_INK);
        bold(f, "Change", 310, 495, 16, QUOTE_INK);
        bold(f, lows[product], 26, 538, 20, QUOTE_INK);
        bold(f, highs[product], 167, 538, 20, QUOTE_INK);
        bold(f, sheetChanges[product], 310, 538, 20, delta >= 0 ? GREEN : RED);
        bold(f, "Simulated data", 19, 625, 16, QUOTE_INK);
        f.restore();
    }

    void drawQuotes(MdbFrame f, long now) {
        prepareDisplayCache();
        if (!displayCacheReady)
            return;
        updateSheet(now);
        boolean visible = sheetVisible();
        if (visible) {
            f.save();
            f.clipRect(0, 0, 432, sheetTop(d.sheetProgress) + 25);
            drawList(f, sheetTop(d.sheetProgress) + 25);
            f.restore();
            drawSheet(f, now);
        } else
            drawList(f, 768);
    }

    static void verify(Product[] products) {
        final long start = 1_000_000_000L;
        String[] expectedPrice = {"R$1,248.00", "R$542.30", "R$87.40", "R$136.80"};
        float[] expectedListChange = {2.34f, -1.27f, 1.15f, -.62f};
        float[] expectedLow = {1200, 542.3f, 80.2f, 133};
        float[] expectedHigh = {1248, 594, 87.4f, 146};
        require("R$2.00".equals(money(1.995f)), "currency rounds cents after combining value");
        for (int i = 0; i < 4; i++) {
            require(expectedPrice[i].equals(money(products[i].points[29])), "formatted closing price");
            require(Math.abs(change(products[i], 23) - expectedListChange[i]) < .015f,
                    "seven-day percentage is derived from fixture points");
            require(Math.abs(low(products[i]) - expectedLow[i]) < .01f,
                    "thirty-day low uses all fixture points");
            require(Math.abs(high(products[i]) - expectedHigh[i]) < .01f,
                    "thirty-day high uses all fixture points");
        }
        MdbDemos quotes = new MdbDemos(null, null, QUOTES, products);
        require(quotes.targetAt(388, 42, start) == Q_MENU, "hamburger hit test");
        quotes.activate(Q_MENU, start);
        require(quotes.menuOpen, "hamburger opens product menu");
        require(quotes.targetAt(300, 84, start) == Q_BASE, "menu product hit test");
        require(quotes.targetAt(120, 330, start) == Q_MENU, "outside menu click is consumed");
        quotes.activate(Q_MENU, start);
        require(!quotes.menuOpen && quotes.selectedProduct < 0,
                "outside menu click dismisses without selecting");
        quotes.activate(Q_MENU, start);
        quotes.activate(quotes.targetAt(300, 84, start), start);
        require(!quotes.menuOpen && quotes.selectedProduct == 0 && quotes.sheetTarget == 1,
                "menu row selects and opens a product");
        quotes.sheetProgress = 0;
        quotes.sheetAnimating = false;
        quotes.selectedProduct = -1;

        require(quotes.targetAt(50, 220, start) == Q_BASE, "Coffee row hit test");
        quotes.activate(Q_BASE, start);
        require(quotes.selectedProduct == 0 && quotes.focusedProduct == 0,
                "opening a product selects and focuses it");
        quotes.quotesScene.updateSheet(start + 140_000_000L);
        require(Math.abs(quotes.sheetProgress - .75f) < .001f, "Quotes opening midpoint");
        require(Math.abs(sheetTop(quotes.sheetProgress) - 278.4f) < .1f, "Quotes midpoint sheet top");
        require(Math.round(107 * quotes.sheetProgress) == 80, "Quotes midpoint backdrop opacity");
        require(quotes.targetAt(100, 220, start + 140_000_000L) == Q_BACKDROP,
                "outside tap targets backdrop");
        require(quotes.targetAt(50, 220, start + 140_000_000L) == Q_BACKDROP &&
                    quotes.selectedProduct == 0,
                "opening sheet blocks click-through to quote rows");
        require(quotes.targetAt(200, 420, start + 140_000_000L) == NONE &&
                    quotes.quotesScene.sheetVisible(),
                "chart tap leaves the sheet open");
        quotes.quotesScene.updateSheet(start + 280_000_000L);
        require(Math.abs(sheetTop(quotes.sheetProgress) - 115.2f) < .1f, "settled sheet top");
        int close = quotes.targetAt(396, sheetTop(quotes.sheetProgress) + 42, start + 280_000_000L);
        require(close == Q_CLOSE, "X control hit test");
        quotes.activate(close, start + 280_000_000L);
        require(quotes.focusedProduct == quotes.selectedProduct && quotes.sheetTarget == 0,
                "X dismissal restores product focus");
        require(quotes.targetAt(50, 220, start + 300_000_000L) == NONE,
                "closing sheet still blocks click-through");
        quotes.quotesScene.updateSheet(start + 500_000_000L);
        require(!quotes.quotesScene.sheetVisible() &&
                    quotes.targetAt(50, 220, start + 500_000_000L) == Q_BASE,
                "dismissed sheet reveals list hit targets");

        MdbDemos escape = new MdbDemos(null, null, QUOTES, products);
        escape.menuOpen = true;
        escape.keyDown(27, start);
        require(!escape.menuOpen, "Escape dismisses product menu");
        escape.selectedProduct = 1;
        escape.focusedProduct = 1;
        escape.sheetProgress = 1;
        escape.keyDown(27, start);
        require(escape.focusedProduct == 1 && escape.sheetTarget == 0,
                "Escape dismisses sheet and returns focus");
        MdbDemos backdrop = new MdbDemos(null, null, QUOTES, products);
        backdrop.selectedProduct = 2;
        backdrop.focusedProduct = 2;
        backdrop.sheetProgress = 1;
        require(backdrop.targetAt(150, 80, start) == Q_BACKDROP, "outside tap hits exposed backdrop");
        backdrop.activate(Q_BACKDROP, start);
        require(backdrop.focusedProduct == 2 && backdrop.sheetTarget == 0,
                "backdrop dismissal returns focus");

        MdbDemos reversed = new MdbDemos(null, null, QUOTES, products);
        reversed.focusedProduct = 2;
        reversed.quotesScene.requestSheet(true, start);
        reversed.quotesScene.updateSheet(start + 140_000_000L);
        reversed.quotesScene.requestSheet(false, start + 140_000_000L);
        reversed.quotesScene.updateSheet(start + 222_500_000L);
        require(Math.abs(reversed.sheetProgress - .5625f) < .002f, "closing midpoint before reversal");
        reversed.quotesScene.requestSheet(true, start + 222_500_000L);
        reversed.quotesScene.updateSheet(start + 283_750_000L);
        require(reversed.sheetProgress > .56f && reversed.sheetProgress < 1 && reversed.sheetTarget == 1,
                "mid-animation reversal continues from current progress");

        Viewport view = Viewport.fit(1000, 768, 432, 768);
        float qx = (50 * view.sx() + view.tx() - view.tx()) / view.sx();
        float qy = (220 * view.sy() + view.ty() - view.ty()) / view.sy();
        require(Math.abs(qx - 50) < .001f && Math.abs(qy - 220) < .001f &&
                    quotes.targetAt(qx, qy, start + 500_000_000L) == Q_BASE,
                "Quotes resize round-trip preserves hit geometry");
    }
}
