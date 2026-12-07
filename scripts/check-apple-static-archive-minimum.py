#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Check Mach-O object minimums inside one Apple static archive."""

from __future__ import annotations

import argparse
import re
import subprocess
import sys
from pathlib import Path


PLATFORMS = {"ios": 2, "ios-simulator": 7}
VERSION_RE = re.compile(r"([0-9]+(?:\.[0-9]+){1,2})")


def version_tuple(value: str) -> tuple[int, ...]:
    return tuple(int(part) for part in value.split("."))


def inspect_archive(archive: Path, arch: str, platform: str) -> list[str]:
    if platform not in PLATFORMS:
        raise ValueError(f"unsupported Apple platform {platform!r}")
    result = subprocess.run(
        ["xcrun", "otool", "-arch", arch, "-l", str(archive)],
        check=False,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
    )
    if result.returncode:
        raise ValueError(result.stderr.strip() or f"otool failed for {archive}")

    versions: list[str] = []
    command = ""
    current_platform: int | None = None
    for line in result.stdout.splitlines():
        stripped = line.strip()
        if stripped.startswith("cmd "):
            command = stripped.removeprefix("cmd ")
            current_platform = None
        elif command == "LC_BUILD_VERSION" and stripped.startswith("platform "):
            current_platform = int(stripped.split()[1])
        elif command == "LC_BUILD_VERSION" and stripped.startswith("minos "):
            version = stripped.split()[1]
            if current_platform == PLATFORMS[platform]:
                versions.append(version)
            else:
                raise ValueError(
                    f"{archive} contains {arch} object platform {current_platform}, "
                    f"expected {PLATFORMS[platform]} ({platform})"
                )
        elif command == "LC_VERSION_MIN_IPHONEOS" and stripped.startswith("version "):
            if platform != "ios":
                raise ValueError(
                    f"{archive} has legacy iOS minimum metadata that cannot identify a simulator slice"
                )
            versions.append(stripped.split()[1])

    if not versions:
        raise ValueError(f"no {platform} minimum-version records found in {archive}")
    return versions


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    parser.add_argument("platform", choices=tuple(PLATFORMS))
    parser.add_argument("minimum")
    parser.add_argument("--arch", default="arm64")
    args = parser.parse_args()

    try:
        versions = inspect_archive(args.archive, args.arch, args.platform)
        maximum = max(versions, key=version_tuple)
        if version_tuple(maximum) > version_tuple(args.minimum):
            raise ValueError(
                f"{args.archive}: {len(versions)} {args.platform}/{args.arch} object "
                f"minimums inspected; maximum is {maximum}, above allowed {args.minimum}"
            )
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        print(f"apple archive minimum check failed: {error}", file=sys.stderr)
        return 1

    print(
        f"Apple archive minimums verified: {args.archive} "
        f"platform={args.platform} arch={args.arch} objects={len(versions)} "
        f"maximum_minos={maximum} allowed={args.minimum}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
