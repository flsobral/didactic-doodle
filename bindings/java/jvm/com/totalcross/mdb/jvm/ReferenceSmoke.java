/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
package com.totalcross.mdb.jvm;

import com.totalcross.mdb.MdbFrame;
import com.totalcross.mdb.MdbImage;
import com.totalcross.mdb.MdbSession;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;

public final class ReferenceSmoke {
    private ReferenceSmoke() { }

    public static void main(String[] args) throws Exception {
        int frameLimit = args.length == 0 ? 3 : Integer.parseInt(args[0]);
        MdbSession session = MdbRuntime.open(MdbSession.CAP_OWNED_WINDOW |
            MdbSession.CAP_CPU | MdbSession.CAP_SKIA | MdbSession.CAP_PNG_IMAGE |
            MdbSession.CAP_TEXT | MdbSession.CAP_POINTER_INPUT | MdbSession.CAP_FRAME_DISCARD);
        System.out.printf("MDB bridge=%d C-ABI=%d/%d/%d caps=0x%x%n",
            session.bridgeAbi(), session.boardAbi(), session.magicAbi(),
            session.doodleAbi(), session.capabilities());
        byte[] png = resource("/com/totalcross/mdb/alpha-gradient.png");
        try (session; MdbImage image = session.createPngImage(png, 0, png.length)) {
            final int[] frame = {0};
            session.runFrames(frameLimit, () -> {
                try (MdbFrame current = session.acquireFrame()) {
                    current.clear(0xFFF4F1EA);
                    current.clipRect(16, 16, 288, 208);
                    current.drawRoundRect(24, 24, 272, 192, 16, 0xFF233B68);
                    current.drawImage(image, 40, 64, 64, 48);
                    current.drawLabel("Luna · café Ω · " + frame[0], 120, 80, 18, 0xFFFFFFFF);
                    current.present();
                    frame[0]++;
                }
                if (frame[0] < frameLimit) session.requestFrame();
            });
            System.out.println("MDB reference scene frames=" + frame[0]);
        }
    }

    private static byte[] resource(String name) throws IOException {
        try (InputStream input = ReferenceSmoke.class.getResourceAsStream(name);
             ByteArrayOutputStream output = new ByteArrayOutputStream()) {
            if (input == null) throw new IOException("Missing resource " + name);
            byte[] buffer = new byte[4096];
            int read;
            while ((read = input.read(buffer)) >= 0) output.write(buffer, 0, read);
            return output.toByteArray();
        }
    }
}
