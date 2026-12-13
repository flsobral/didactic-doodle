/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
package com.totalcross.mdb.demo;

import com.totalcross.mdb.MdbFrame;
import static com.totalcross.mdb.demo.MdbDemos.*;

final class Dashboard {
    private static final int DASH_CORAL = 0xFFFC7B6F;
    private static final int DASH_GOLD = 0xFFF9C05C;
    private static final int DASH_MINT = 0xFF6DE7BE;
    private static final int DASH_SCALE_MINT = 0xFF79FAC3;
    private static final int DASH_SCALE_GOLD = 0xFFFBBD20;
    private static final int DASH_CARD = 0xFF153150;
    private static final int DASH_AREA = 0xFF26646A;
    private static final float[] TEMPERATURES = {22, 24, 26, 29, 27, 25, 23};
    private static final float[] LOADS = {18, 34, 48, 62, 55, 30, 22};
    private static final String[] INTEGER_TEXT = new String[100];
    private static final String[] PRESSURE_TEXT = new String[121];

    static {
        for (int i = 0; i < INTEGER_TEXT.length; i++) INTEGER_TEXT[i] = Integer.toString(i);
        for (int i = 0; i < PRESSURE_TEXT.length; i++)
            PRESSURE_TEXT[i] = (i / 10) + "." + (i % 10);
    }

    private final MdbDemos d;
    private int chartCount;
    private final float[] chartArea = new float[((HISTORY_SAMPLES - 1) * 4 + 3) * 2];
    private final float[] chartStroke = new float[((HISTORY_SAMPLES - 1) * 4 + 1) * 4];
    private final float[] pressureWidths = new float[PRESSURE_TEXT.length];
    private final float[] pressureSizes = new float[PRESSURE_TEXT.length];
    private final boolean[] pressureMetricsReady = new boolean[PRESSURE_TEXT.length];
    private final float[] readingWidths = new float[INTEGER_TEXT.length];
    private final boolean[] readingWidthsReady = new boolean[INTEGER_TEXT.length];
    private float celsiusWidth;
    private float percentWidth;
    private boolean unitWidthsReady;

    Dashboard(MdbDemos demo) {
        d = demo;
        java.util.Arrays.fill(pressureSizes, 82.0f);
    }

    float pressure(double time) {
        float[] sequence = d.testMode ? TEST_PRESSURE : NORMAL_PRESSURE;
        time -= d.modeStart;
        if (time <= 0) return d.modePressure;
        int step = (int)Math.floor(time / 2);
        float phase = (float)(time % 2);
        float from = step == 0 ? d.modePressure : sequence[(step - 1) % 5];
        float to = sequence[step % 5];
        return phase >= .65f ? to : from + (to - from) * ease(phase / .65f);
    }

    void samplePressure() {
        long current = (long)(d.seconds * 2);
        if (current <= d.lastSample) return;
        chartCount = 0;
        if (current - d.lastSample >= HISTORY_SAMPLES)
            d.lastSample = current - HISTORY_SAMPLES;
        while (d.lastSample < current) {
            long sample = ++d.lastSample;
            d.history[(int)(sample % HISTORY_SAMPLES)] = pressure(sample / 2.0);
        }
    }

    void toggleMode(long now) {
        d.advanceClock(now);
        d.modePressure = pressure(d.seconds);
        d.modeStart = d.seconds;
        d.testMode = !d.testMode;
    }

    void resetDashboard(long now) {
        d.seconds = 0;
        d.lastTimestamp = now;
        d.modeStart = 0;
        d.modePressure = 0;
        d.lastSample = 0;
        chartCount = 0;
        java.util.Arrays.fill(d.history, 0);
    }

    private static float slow(double time, float[] values) {
        int step = (int)Math.floor(time / 5);
        float phase = (float)(time % 5);
        float p = Math.min(1, phase);
        return values[step % values.length] +
               (values[(step + 1) % values.length] - values[step % values.length]) * ease(p);
    }

    int targetAt(float x, float y) {
        if (inside(x, y, 12, 398, 252, 68)) return D_PAUSE;
        if (inside(x, y, 274, 398, 252, 68)) return D_MODE;
        if (inside(x, y, 536, 398, 252, 68)) return D_RESET;
        return NONE;
    }

    static int pressureTenths(float value) {
        return (int)Math.floor(Math.min(12, Math.max(0, value)) * 10 + .5f);
    }

    private float readingWidth(int value) {
        if (!readingWidthsReady[value]) {
            readingWidths[value] = d.advance(INTEGER_TEXT[value], BOLD, 50);
            readingWidthsReady[value] = true;
        }
        return readingWidths[value];
    }

    private void drawReading(MdbFrame f, int value, String unit, float baseline, int color,
                             int unitColor) {
        if (!unitWidthsReady) {
            celsiusWidth = d.advance("°C", BOLD, 30);
            percentWidth = d.advance("%", BOLD, 30);
            unitWidthsReady = true;
        }
        float unitWidth = unit.equals("°C") ? celsiusWidth : percentWidth;
        float x = 770 - readingWidth(value) - 6 - unitWidth;
        bold(f, INTEGER_TEXT[value], x, baseline, 50, color);
        bold(f, unit, x + readingWidth(value) + 6, baseline - 6, 30, unitColor);
    }

    private void drawGauge(MdbFrame f, float value) {
        float cx = 201, cy = 233, radius = 155;
        int tenths = pressureTenths(value);
        int lit = tenths / 4;
        for (int i = 0; i < 30; i++) {
            int active = i < 10 ? DASH_SCALE_MINT : i < 20 ? DASH_SCALE_GOLD : DASH_CORAL;
            int dim = i < 10 ? 0xFF3D716C : i < 20 ? 0xFF76643E : 0xFFB05958;
            f.save();
            f.translate(cx, cy);
            f.rotate(135 + i * 270.0f / 29);
            round(f, radius - 14, -6, 28, 12, 4, i < lit ? active : dim);
            f.restore();
        }
        for (int k = 0; k <= 6; k++) {
            double angle = Math.toRadians(135 + k * 45);
            d.centerBold(f, INTEGER_TEXT[k * 2], cx + (float)Math.cos(angle) * 112,
                cy + (float)Math.sin(angle) * 112 + 7, 20.5f, WHITE);
        }

        String pressureText = PRESSURE_TEXT[tenths];
        if (!pressureMetricsReady[tenths]) {
            float size = 82;
            float width = d.advance(pressureText, BOLD, size);
            if (width > 130) {
                size *= 130 / width;
                width = d.advance(pressureText, BOLD, size);
            }
            pressureSizes[tenths] = size;
            pressureWidths[tenths] = width;
            pressureMetricsReady[tenths] = true;
        }
        bold(f, pressureText, cx - pressureWidths[tenths] / 2, 251,
            pressureSizes[tenths], DASH_MINT);
        d.centerBold(f, "bar", cx, 284, 28, WHITE);
    }

    private float historyValue(long tick) {
        return d.history[(int)(tick % HISTORY_SAMPLES)];
    }

    private static float catmullRom(float p0, float p1, float p2, float p3, float t) {
        float t2 = t * t;
        float t3 = t2 * t;
        return .5f * ((2 * p1) + (-p0 + p2) * t +
            (2 * p0 - 5 * p1 + 4 * p2 - p3) * t2 +
            (-p0 + 3 * p1 - 3 * p2 + p3) * t3);
    }

    private static float smoothPressure(float p0, float p1, float p2, float p3, float t) {
        float low = Math.min(p1, p2);
        float high = Math.max(p1, p2);
        return Math.min(high, Math.max(low, catmullRom(p0, p1, p2, p3, t)));
    }

    private void buildHistory() {
        long last = d.lastSample;
        long first = Math.max(0, last - (HISTORY_SAMPLES - 1));
        int points = 0;
        chartArea[points++] = 422;
        chartArea[points++] = 355;

        points = putChartPoint(points, 0, historyValue(first));
        for (long tick = first; tick < last; tick++) {
            float p0 = tick > first ? historyValue(tick - 1) : historyValue(tick);
            float p1 = historyValue(tick);
            float p2 = historyValue(tick + 1);
            float p3 = tick + 2 <= last ? historyValue(tick + 2) : p2;
            for (int step = 1; step <= 4; step++) {
                float t = step / 4.0f;
                float sample = tick - first + t;
                float pressure = smoothPressure(p0, p1, p2, p3, t);
                points = putChartPoint(points, sample, pressure);
            }
        }
        chartArea[points++] = 422 + (last - first) * 348.0f / 60;
        chartArea[points++] = 355;

        chartCount = points / 2;
        int curveCount = points / 2 - 2;
        for (int i = 0; i < curveCount; i++) {
            int at = (i + 1) * 2;
            int before = (i == 0 ? 1 : i) * 2;
            int after = (i + 1 == curveCount ? i + 1 : i + 2) * 2;
            float dx = chartArea[after] - chartArea[before];
            float dy = chartArea[after + 1] - chartArea[before + 1];
            float length = (float)Math.max(.001, Math.hypot(dx, dy));
            float nx = -dy * 1.5f / length;
            float ny = dx * 1.5f / length;
            chartStroke[i * 2] = chartArea[at] + nx;
            chartStroke[i * 2 + 1] = chartArea[at + 1] + ny;
            int opposite = (curveCount * 2 - 1 - i) * 2;
            chartStroke[opposite] = chartArea[at] - nx;
            chartStroke[opposite + 1] = chartArea[at + 1] - ny;
        }
    }

    private void drawHistory(MdbFrame f) {
        if (d.lastSample == 0) return;
        if (chartCount == 0) buildHistory();
        f.save();
        f.clipRect(422, 277, 348, 78);
        f.fillPolygon(chartArea, 0, chartCount, DASH_AREA);
        f.fillPolygon(chartStroke, 0, (chartCount - 2) * 2, DASH_MINT);
        f.restore();
    }

    private int putChartPoint(int index, float sample, float pressure) {
        chartArea[index++] = 422 + sample * 348 / 60;
        chartArea[index++] = 355 - pressure * 6.5f;
        return index;
    }

    void drawDashboard(MdbFrame f) {
        float value = pressure(d.seconds);
        int temperature = (int)Math.floor(slow(d.seconds, TEMPERATURES) + .5f);
        int load = (int)Math.floor(slow(d.seconds, LOADS) + .5f);

        rect(f, 0, 0, 800, 480, DARK);
        d.centerBold(f, "Embedded Dashboard", 400, 36, 33.5f, WHITE);
        rect(f, 0, 49, 800, 4, DASH_CORAL);

        round(f, 404, 68, 384, 73, 12, DASH_CARD);
        bold(f, "Temperature", 422, 114, 24, WHITE);
        line(f, 624, 82, 624, 127, 2, 0xFF8BC4E8);
        drawReading(f, temperature, "°C", 121, DASH_SCALE_GOLD, WHITE);

        round(f, 404, 151, 384, 73, 12, DASH_CARD);
        bold(f, "Load", 422, 197, 24, WHITE);
        line(f, 624, 165, 624, 210, 2, 0xFF8BC4E8);
        drawReading(f, load, "%", 204, DASH_SCALE_MINT, DASH_SCALE_MINT);

        round(f, 404, 235, 384, 137, 12, DASH_CARD);
        bold(f, "Last 30 s", 422, 263, 21, WHITE);
        d.boldRight(f, d.testMode ? "TEST MODE" : "NORMAL MODE", 770, 263, 12.5f, DASH_MINT);
        drawHistory(f);
        line(f, 422, 355, 770, 355, 2, PALE);
        line(f, 422, 277, 422, 355, 2, PALE);

        drawGauge(f, value);
        round(f, 12, 398, 252, 68, 12, DASH_CORAL);
        round(f, 274, 398, 252, 68, 12, DASH_GOLD);
        round(f, 536, 398, 252, 68, 12, DASH_MINT);
        d.centerBold(f, d.paused ? "Resume" : "Pause", 138, 445, 37, WHITE);
        d.centerBold(f, "Mode", 400, 445, 37, DARK);
        d.centerBold(f, "Reset", 662, 445, 37, DARK);
    }

    static final float[] TEST_PRESSURE = {0, 4, 6.4f, 8, 12};
    static final float[] NORMAL_PRESSURE = {3.2f, 6.4f, 9.2f, 5.4f, 1.8f};

    static void verify(Product[] products) {
        final long start = 1_000_000_000L;
        MdbDemos startup = new MdbDemos(null, null, DASHBOARD, products);
        require(!startup.paused && !startup.testMode &&
                Math.abs(startup.dashboardScene.pressure(0)) < .001f,
                "Dashboard starts in truthful normal mode");
        require(startup.dashboardScene.targetAt(138, 432) == D_PAUSE &&
                startup.dashboardScene.targetAt(400, 432) == D_MODE &&
                startup.dashboardScene.targetAt(662, 432) == D_RESET &&
                startup.dashboardScene.targetAt(270, 432) == NONE,
                "Dashboard button hit areas remain distinct");

        MdbDemos dashboard = new MdbDemos(null, null, DASHBOARD, products);
        require(Math.abs(dashboard.dashboardScene.pressure(4.65) - 9.2f) < .001f &&
                pressureTenths(dashboard.dashboardScene.pressure(4.65)) / 4 > 20,
                "Dashboard enters red band");
        require(Math.abs(dashboard.dashboardScene.pressure(6.65) - 5.4f) < .001f &&
                dashboard.dashboardScene.pressure(6.65) < dashboard.dashboardScene.pressure(4.65),
                "Dashboard red-band value falls");
        require(pressureTenths(6.34f) / 4 == 15 && pressureTenths(6.36f) == 64 &&
                pressureTenths(6.36f) / 4 == 16,
                "Dashboard display rounding and mark threshold agree");
        require(Math.abs(smoothPressure(0, 5, 5, 0, .25f) - 5) < .001f &&
                Math.abs(smoothPressure(0, 5, 5, 0, .5f) - 5) < .001f &&
                Math.abs(smoothPressure(0, 5, 5, 0, .75f) - 5) < .001f,
                "Smoothed history stays within real flat plateaus");

        float normal = dashboard.dashboardScene.pressure(4.65);
        dashboard.seconds = 4.65;
        dashboard.lastTimestamp = start;
        dashboard.dashboardScene.toggleMode(start);
        require(dashboard.testMode &&
                Math.abs(dashboard.dashboardScene.pressure(dashboard.seconds) - normal) < .001f,
                "Mode toggle preserves current pressure");
        require(Math.abs(dashboard.dashboardScene.pressure(6.65)) < .001f,
                "Test mode follows its deterministic sequence");

        Viewport dashViewport = Viewport.fit(1000, 700, 800, 480);
        int[] designX = {138, 400, 662};
        int[] targets = {D_PAUSE, D_MODE, D_RESET};
        for (int i = 0; i < designX.length; i++) {
            float px = designX[i] * dashViewport.sx() + dashViewport.tx();
            float py = 432 * dashViewport.sy() + dashViewport.ty();
            float dx = (px - dashViewport.tx()) / dashViewport.sx();
            float dy = (py - dashViewport.ty()) / dashViewport.sy();
            require(dashboard.dashboardScene.targetAt(dx, dy) == targets[i],
                    "Dashboard resized button hit geometry");
        }

        MdbDemos history = new MdbDemos(null, null, DASHBOARD, products);
        history.advanceClock(start);
        history.advanceClock(31_000_000_000L);
        require(Math.abs(history.seconds - 30) < .001, "Dashboard clock advances to history window");
        history.dashboardScene.buildHistory();
        require(history.dashboardScene.chartCount == (HISTORY_SAMPLES - 1)*4 + 3,
                "Complete history geometry");
        float[] savedHistory = history.history.clone();
        history.paused = true;
        history.advanceClock(32_000_000_000L);
        require(Math.abs(history.seconds - 30) < .001 &&
                java.util.Arrays.equals(savedHistory, history.history),
                "Pause stops dashboard clock and history");
        history.activate(D_PAUSE, 32_000_000_000L);
        history.advanceClock(32_500_000_000L);
        require(!history.paused && Math.abs(history.seconds - 30.5) < .001,
                "Resume continues dashboard time");

        require(history.dashboardScene.chartCount == 0, "A new sample invalidates the trace");
        history.dashboardScene.buildHistory();
        history.paused = true;
        history.testMode = true;
        history.dashboardScene.resetDashboard(33_000_000_000L);
        require(history.paused && history.testMode && history.seconds == 0 && history.lastSample == 0,
                "Reset clears paused history while preserving mode");
        require(history.dashboardScene.chartCount == 0, "Reset invalidates the trace");
        for (float sample : history.history)
            require(sample == 0, "Reset clears every history sample");
        history.advanceClock(34_000_000_000L);
        require(history.seconds == 0 && history.lastSample == 0,
                "Paused reset keeps time stopped");
        history.activate(D_PAUSE, 34_000_000_000L);
        history.advanceClock(34_500_000_000L);
        require(!history.paused && Math.abs(history.seconds - .5) < .001,
                "Resume continues after paused reset");
    }
}
