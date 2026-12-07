/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
package com.totalcross.mdb.jvm;

import com.totalcross.mdb.MdbSession;

/** JVM-only entry point that loads the matching packaged JNI library. */
public final class MdbRuntime {
    private MdbRuntime() { }

    public static MdbSession open(long requiredCapabilities) {
        NativeLoader.load();
        NativeLoader.registerBundledFont();
        return MdbSession.open(requiredCapabilities);
    }
}
