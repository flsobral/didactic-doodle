#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Copy only the portable MDB Java class projection from one javac output."""

from __future__ import annotations

import argparse
import shutil
from pathlib import Path


PORTABLE_FILES = {
    "com/totalcross/mdb/Internal.class",
    "com/totalcross/mdb/Internal$Native.class",
    "com/totalcross/mdb/MdbException.class",
    "com/totalcross/mdb/MdbEvent.class",
    "com/totalcross/mdb/MdbFrame.class",
    "com/totalcross/mdb/MdbImage.class",
    "com/totalcross/mdb/MdbSession.class",
    "com/totalcross/mdb/SurfaceMetrics.class",
}
FORBIDDEN_REFERENCES = (
    "com/totalcross/mdb/jvm/",
    "java/io/",
    "java/nio/file/",
    "java/security/",
    "java/lang/System.load",
)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("classes", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    if args.output.exists():
        shutil.rmtree(args.output)
    args.output.mkdir(parents=True)
    for relative in sorted(PORTABLE_FILES):
        source = args.classes / relative
        if not source.is_file():
            raise SystemExit(f"missing portable class: {source}")
        data = source.read_bytes()
        forbidden = [token for token in FORBIDDEN_REFERENCES if token.encode() in data]
        if forbidden:
            raise SystemExit(f"{relative} references JVM-only API: {forbidden}")
        destination = args.output / relative
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, destination)
    unexpected_api = sorted(
        item.relative_to(args.classes).as_posix()
        for item in (args.classes / "com/totalcross/mdb").glob("*.class")
        if item.relative_to(args.classes).as_posix() not in PORTABLE_FILES
        and "/jvm/" not in item.relative_to(args.classes).as_posix()
    )
    if unexpected_api:
        raise SystemExit(f"portable API allowlist needs review: {unexpected_api}")
    print(f"portable projection contains {len(PORTABLE_FILES)} classes")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
