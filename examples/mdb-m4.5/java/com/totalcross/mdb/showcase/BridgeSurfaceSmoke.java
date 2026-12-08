/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
package com.totalcross.mdb.showcase;

import com.totalcross.mdb.MdbFrame;
import com.totalcross.mdb.MdbSession;
import com.totalcross.mdb.MdbException;
import com.totalcross.mdb.SurfaceMetrics;
import com.totalcross.mdb.jvm.MdbRuntime;

/** Focused M4.5 proof for the additive Java Canvas operations. */
public final class BridgeSurfaceSmoke {
    private BridgeSurfaceSmoke() { }

    public static void main(String[] args) {
        long caps = MdbSession.CAP_OWNED_WINDOW | MdbSession.CAP_CPU |
            MdbSession.CAP_SKIA | MdbSession.CAP_TEXT | MdbSession.CAP_FRAME_DISCARD;
        try (MdbSession session = MdbRuntime.open(caps, 432, 768, "MDB Java bridge smoke")) {
            SurfaceMetrics metrics = session.surfaceMetrics();
            if (Math.abs(metrics.logicalWidth() - 432.0f) > 1.0f ||
                Math.abs(metrics.logicalHeight() - 768.0f) > 1.0f) {
                throw new AssertionError("requested window dimensions were not applied");
            }
            try (MdbFrame frame = session.acquireFrame()) {
                frame.clear(0xFFF5F2EA);
                frame.save();
                frame.translate(12.0f, 8.0f);
                frame.scale(1.1f, 1.1f);
                frame.rotate(12.0f);
                frame.drawLine(4.0f, 4.0f, 90.0f, 28.0f, 3.0f, 0xFF203960);
                frame.drawLabel("MDB M4.5", 8.0f, 55.0f, 16.0f, 0xFF203960);
                frame.clipRect(0.0f, 0.0f, 100.0f, 80.0f);
                frame.restore();
                float advance = frame.measureText("Roboto", 18.0f);
                if (!(advance > 0.0f && Float.isFinite(advance))) {
                    throw new AssertionError("measureText returned " + advance);
                }
                frame.present();
                System.out.printf("Canvas operations passed; Roboto advance=%.2f%n", advance);
            }
            try (MdbFrame frame = session.acquireFrame()) {
                try {
                    frame.scale(0.0f, 1.0f);
                    throw new AssertionError("zero transform scale was accepted");
                } catch (MdbException expected) {
                    System.out.println("invalid transform rejected; frame discarded cleanly");
                }
            }
        }
    }
}
