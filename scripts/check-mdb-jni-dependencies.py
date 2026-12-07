#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Reject build-machine paths in packaged MDB JNI libraries."""

import argparse
import platform
import subprocess
from pathlib import Path


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("library", type=Path)
    args = parser.parse_args()
    system = platform.system()
    if system == "Darwin":
        result = subprocess.run(["otool", "-L", str(args.library)], check=True,
                                universal_newlines=True, stdout=subprocess.PIPE,
                                stderr=subprocess.PIPE)
        dependencies = [line.strip().split(" ", 1)[0] for line in result.stdout.splitlines()[1:]]
        bad = [path for path in dependencies if path.startswith("/") and
               not path.startswith("/usr/lib/") and not path.startswith("/System/Library/")]
    elif system == "Linux":
        result = subprocess.run(["ldd", str(args.library)], check=True,
                                universal_newlines=True, stdout=subprocess.PIPE,
                                stderr=subprocess.PIPE)
        dependencies = result.stdout.splitlines()
        bad = [line.strip() for line in dependencies if "not found" in line or
               ("=> /" in line and any(prefix in line for prefix in ("/Users/", "/opt/", "/home/")))]
    else:
        print(f"dependency path check deferred on {system}: {args.library}")
        return 0
    if bad:
        raise SystemExit("JNI library contains unresolved or build-machine dependencies:\n" + "\n".join(bad))
    print(f"JNI dependency paths are clean: {args.library}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
