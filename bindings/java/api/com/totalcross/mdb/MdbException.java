/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
package com.totalcross.mdb;

public final class MdbException extends RuntimeException {
    private final int status;

    public MdbException(int status, String operation) {
        super(operation + " failed with MDB status " + status);
        this.status = status;
    }

    public int status() { return status; }
}
