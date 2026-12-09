#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Prove portable projection classes byte-match the desktop JAR classes."""

from __future__ import annotations

import argparse
import hashlib
import runpy
import zipfile
from pathlib import Path


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("projection", type=Path)
    parser.add_argument("desktop_jar", type=Path)
    args = parser.parse_args()
    expected = runpy.run_path(
        str(Path(__file__).with_name("project-mdb-portable-classes.py"))
    )["PORTABLE_FILES"]
    digests = []
    with zipfile.ZipFile(args.projection) as portable, zipfile.ZipFile(args.desktop_jar) as desktop:
        portable_names = sorted(name for name in portable.namelist() if name.endswith(".class"))
        if portable_names != sorted(expected):
            raise SystemExit("Portable projection differs from the exact class allowlist")
        if any(name.startswith("META-INF/mdb/natives/") for name in portable.namelist()):
            raise SystemExit("native binary/resource is present in portable projection")
        for name in portable_names:
            data = portable.read(name)
            if name not in desktop.namelist() or desktop.read(name) != data:
                raise SystemExit(f"class differs between projection and JAR: {name}")
            digest = hashlib.sha256(data).hexdigest()
            digests.append(f"{digest}  {name}")
    report = args.projection.with_suffix(".sha256")
    report.write_text("\n".join(digests) + "\n", encoding="ascii")
    print(f"portable projection verified: {len(portable_names)} matching classes")
    print(f"class digests: {report}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
