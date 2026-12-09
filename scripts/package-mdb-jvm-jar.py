#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Build the desktop JAR with separately addressable JNI variants."""

from __future__ import annotations

import argparse
import hashlib
import re
import shutil
import zipfile
from pathlib import Path


STAMP = (2026, 12, 7, 0, 0, 0)


def add_file(archive: zipfile.ZipFile, path: Path, name: str) -> None:
    entry = zipfile.ZipInfo(name, STAMP)
    entry.compress_type = zipfile.ZIP_DEFLATED
    entry.external_attr = 0o100644 << 16
    archive.writestr(entry, path.read_bytes())


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--classes", type=Path, required=True)
    parser.add_argument("--resources", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--implementation-version")
    parser.add_argument("--bridge-abi", type=int, choices=(1, 2))
    parser.add_argument("--native", action="append", default=[], metavar="VARIANT=FILE")
    parser.add_argument("--dependency", action="append", default=[], metavar="VARIANT=FILE")
    args = parser.parse_args()
    natives: dict[str, Path] = {}
    for item in args.native:
        variant, separator, value = item.partition("=")
        if not separator or not variant or variant in natives:
            raise SystemExit(f"invalid or duplicate native mapping: {item}")
        path = Path(value)
        if not path.is_file():
            raise SystemExit(f"missing native library: {path}")
        natives[variant] = path
    if not natives:
        raise SystemExit("at least one native library is required")
    dependencies: dict[str, list[Path]] = {variant: [] for variant in natives}
    for item in args.dependency:
        variant, separator, value = item.partition("=")
        path = Path(value)
        if not separator or variant not in dependencies or not path.is_file():
            raise SystemExit(f"invalid or unmatched native dependency: {item}")
        dependencies[variant].append(path)
    stage = args.output.parent / (args.output.stem + ".stage")
    if stage.exists():
        shutil.rmtree(stage)
    shutil.copytree(args.classes, stage)
    if args.resources.exists():
        shutil.copytree(args.resources, stage, dirs_exist_ok=True)
    assets = []
    if args.resources.exists():
        for path in sorted(item for item in args.resources.rglob("*") if item.is_file()):
            relative = path.relative_to(args.resources).as_posix()
            assets.append(f"{hashlib.sha256(path.read_bytes()).hexdigest()}  {relative}")
    asset_manifest = stage / "META-INF/mdb/assets.sha256"
    asset_manifest.parent.mkdir(parents=True, exist_ok=True)
    asset_manifest.write_text("\n".join(assets) + "\n", encoding="ascii")
    native_root = stage / "META-INF/mdb/natives"
    native_root.mkdir(parents=True, exist_ok=True)
    manifest = ["format=1"]
    for variant, source in sorted(natives.items()):
        if not all(ch.isalnum() or ch in "-_" for ch in variant):
            raise SystemExit(f"invalid native variant: {variant}")
        filename = source.name
        digest = hashlib.sha256(source.read_bytes()).hexdigest()
        manifest.extend((f"{variant}.file={filename}", f"{variant}.sha256={digest}",
                         f"{variant}.dependencies={len(dependencies[variant])}"))
        for index, dependency in enumerate(dependencies[variant]):
            dep_name = dependency.name
            if not all(ch.isalnum() or ch in "_.-" for ch in dep_name):
                raise SystemExit(f"invalid dependency file name: {dep_name}")
            dep_hash = hashlib.sha256(dependency.read_bytes()).hexdigest()
            manifest.extend((f"{variant}.dependency.{index}.file={dep_name}",
                             f"{variant}.dependency.{index}.sha256={dep_hash}"))
            dep_destination = native_root / variant / dep_name
            dep_destination.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(dependency, dep_destination)
        destination = native_root / variant / filename
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, destination)
    (native_root / "manifest.properties").write_text("\n".join(manifest) + "\n", encoding="ascii")
    manifest_file = stage / "META-INF/MANIFEST.MF"
    manifest_file.parent.mkdir(parents=True, exist_ok=True)
    version = args.implementation_version
    if version is not None and not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9.+-]{0,63}", version):
        raise SystemExit("implementation version must be 1-64 safe ASCII version characters")
    manifest_lines = ["Manifest-Version: 1.0", "Main-Class: com.totalcross.mdb.jvm.ReferenceSmoke"]
    if version is not None:
        manifest_lines.append(f"Implementation-Version: {version}")
    if args.bridge_abi is not None:
        manifest_lines.append(f"MDB-Bridge-ABI: {args.bridge_abi}")
    manifest_file.write_bytes(("\r\n".join(manifest_lines) + "\r\n\r\n").encode("ascii"))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(args.output, "w", zipfile.ZIP_DEFLATED) as archive:
        for path in sorted(stage.rglob("*")):
            if path.is_file():
                add_file(archive, path, path.relative_to(stage).as_posix())
    print(f"packaged {args.output} with variants: {', '.join(sorted(natives))}")
    for variant, path in sorted(natives.items()):
        print(f"{variant} sha256={hashlib.sha256(path.read_bytes()).hexdigest()} path={path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
