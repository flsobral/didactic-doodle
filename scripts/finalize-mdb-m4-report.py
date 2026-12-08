#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Validate M4 package consumer evidence and write the handoff report."""

from __future__ import annotations

import hashlib
import json
import re
from pathlib import Path


CONSUMERS = {
    "macos-arm64-sdl2-cpu-skia": {
        "directory": "macos-arm64",
        "binary": "clean/mdb_consumer",
        "architecture": "Mach-O arm64",
        "minimum_os": "macOS 13.0",
        "runtime": "passed on macOS host",
    },
    "win32-x86-sdl2-cpu-skia": {
        "directory": "win32-x86",
        "binary": "clean/mdb_consumer.exe",
        "architecture": "PE32/I386",
        "minimum_os": "Windows SDK 10.0.26100; Release /MT",
        "runtime": "not run; cross-link validation only",
    },
    "linux-x86_64-totalcross-v1.0.7-headless-cpu-skia": {
        "directory": "linux-x86_64-totalcross-v1.0.7-headless-cpu-skia",
        "binary": "clean/mdb_consumer",
        "architecture": "ELF64/X86-64",
        "minimum_os": "GLIBC 2.27",
        "runtime": "passed in totalcross/linux-amd64:v1.0.7",
    },
    "linux-aarch64-totalcross-v1.0.7-headless-cpu-skia": {
        "directory": "linux-aarch64-totalcross-v1.0.7-headless-cpu-skia",
        "binary": "clean/mdb_consumer",
        "architecture": "ELF64/AArch64",
        "minimum_os": "GLIBC 2.27",
        "runtime": "passed in totalcross/linux-arm64:v1.0.7",
    },
    "linux-armv7l-totalcross-v1.0.7-headless-cpu-skia": {
        "directory": "linux-armv7l-totalcross-v1.0.7-headless-cpu-skia",
        "binary": "clean/mdb_consumer",
        "architecture": "ELF32/ARM EABI5 hard-float",
        "minimum_os": "GLIBC 2.27",
        "runtime": "passed under QEMU user 6.2.0, Cortex-A7",
    },
    "android-arm64-v8a-android-native-cpu-skia": {
        "directory": "android-arm64-v8a",
        "binary": "clean/mdb_consumer",
        "architecture": "ELF64/AArch64 Android",
        "minimum_os": "Android API 24 consumer; producer CMake API 26",
        "runtime": "not run; clean compile/link validation only",
    },
    "ios-arm64-ios-native-cpu-skia": {
        "directory": "ios-arm64",
        "binary": "clean/mdb_consumer.app/mdb_consumer",
        "architecture": "Mach-O arm64 device",
        "minimum_os": "iOS 13.0",
        "runtime": "not run; clean compile/link validation only",
    },
    "ios-simulator-arm64-ios-native-cpu-skia": {
        "directory": "ios-simulator-arm64",
        "binary": "clean/mdb_consumer.app/mdb_consumer",
        "architecture": "Mach-O arm64 simulator",
        "minimum_os": "iOS Simulator 14.0",
        "runtime": "not run; clean compile/link validation only",
    },
}


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def main() -> int:
    root = Path(__file__).resolve().parents[1]
    manifest_path = root / "artifacts/mdb-m4/package-manifest.json"
    manifest = json.loads(manifest_path.read_text())
    by_id = {record["id"]: record for record in manifest["packages"]}
    if set(by_id) != set(CONSUMERS):
        raise SystemExit("package manifest and M4 consumer matrix do not match")

    profile_results = []
    clean_results = {}
    for profile_id, expectation in CONSUMERS.items():
        record = by_id[profile_id]
        base = root / "build/mdb-m4/consumers" / expectation["directory"]
        binary = base / expectation["binary"]
        link_map = base / "link.map"
        cache = base / "clean/CMakeCache.txt"
        for required in (binary, link_map, cache):
            if not required.is_file():
                raise SystemExit(f"missing {profile_id} evidence: {required}")
        archive = root / "build/mdb-m4" / record["archive"]
        if sha256(archive) != record["archive_sha256"]:
            raise SystemExit(f"package archive checksum changed: {archive}")
        extracted = root / "build/mdb-m4/extracted" / profile_id / "install"
        expected_files = {str(item["path"]): item for item in record["install_files"]}
        actual_files = {path.relative_to(extracted).as_posix() for path in extracted.rglob("*") if path.is_file()}
        if actual_files != set(expected_files):
            raise SystemExit(f"extracted package file list differs from its manifest: {profile_id}")
        for relative, item in expected_files.items():
            if sha256(extracted / relative) != item["sha256"]:
                raise SystemExit(f"extracted package file checksum mismatch: {profile_id}/{relative}")
        if f"/extracted/{profile_id}/install" not in cache.read_text(errors="replace"):
            raise SystemExit(f"consumer did not use the extracted versioned package: {profile_id}")

        map_text = link_map.read_text(errors="replace")
        if profile_id.startswith("macos-"):
            if "Mach-O 64-bit executable arm64" not in (base / "clean-file.log").read_text() or "minos 13.0" not in (base / "clean-vtool.log").read_text():
                raise SystemExit("macOS consumer architecture/minimum-OS evidence is missing")
        elif profile_id.startswith("win32-"):
            readobj = (base / "clean-readobj.log").read_text(errors="replace")
            directives = (base / "clean-runtime-directives.log").read_text(errors="replace")
            if "IMAGE_FILE_MACHINE_I386" not in readobj or "DEFAULTLIB:libcmt.lib" not in directives:
                raise SystemExit("Win32 consumer architecture/CRT evidence is missing")
        elif profile_id.startswith("linux-x86_64-"):
            if "X86-64" not in (base / "clean-elf-machine.log").read_text() or "GLIBC_2.27" not in (base / "clean-glibc-max.log").read_text():
                raise SystemExit("Linux x86_64 consumer architecture/GLIBC evidence is missing")
        elif profile_id.startswith("linux-aarch64-"):
            if "AArch64" not in (base / "clean-elf-machine.log").read_text() or "GLIBC_2.27" not in (base / "clean-glibc-max.log").read_text():
                raise SystemExit("Linux AArch64 consumer architecture/GLIBC evidence is missing")
        elif profile_id.startswith("linux-armv7l-"):
            attributes = (base / "clean-elf-attributes.log").read_text()
            if "ARM" not in (base / "clean-elf-machine.log").read_text() or "GLIBC_2.27" not in (base / "clean-glibc-max.log").read_text() or "Tag_ABI_VFP_args: VFP registers" not in attributes:
                raise SystemExit("Linux ARMv7 consumer architecture/ABI evidence is missing")
        elif profile_id.startswith("android-"):
            if "AArch64" not in (base / "clean-readelf.log").read_text() or "android-24" not in cache.read_text(errors="replace"):
                raise SystemExit("Android consumer architecture/API evidence is missing")
        elif profile_id.startswith("ios-simulator-"):
            if "platform IOSSIMULATOR" not in (base / "clean-vtool.log").read_text() or "minos 14.0" not in (base / "clean-vtool.log").read_text():
                raise SystemExit("iOS Simulator consumer platform/minimum-OS evidence is missing")
        elif profile_id.startswith("ios-"):
            if "platform IOS" not in (base / "clean-vtool.log").read_text() or "minos 13.0" not in (base / "clean-vtool.log").read_text():
                raise SystemExit("iOS device consumer platform/minimum-OS evidence is missing")
        skia_dep = next(dep for dep in record["external_dependencies"] if dep["name"] == "Skia")
        expected_skia = Path(skia_dep["archive_name"]).stem
        skia_ids = {value.removesuffix(".a").removesuffix(".lib") for value in re.findall(r"libskia[-_][A-Za-z0-9._-]+", map_text)}
        if skia_ids != {expected_skia}:
            raise SystemExit(f"expected one pinned Skia archive identity for {profile_id}; found {sorted(skia_ids)}")

        sdl_ids: list[str] = []
        if any(dep["name"] == "SDL2" for dep in record["external_dependencies"]):
            if profile_id.startswith("macos-"):
                sdl_ids = sorted(set(re.findall(r"[^\s\[\]()]+/libSDL2\.a", map_text)))
                if len(sdl_ids) != 1:
                    raise SystemExit(f"expected one SDL2 archive in macOS link map; found {sdl_ids}")
            else:
                sdl_ids = sorted(set(re.findall(r"SDL2-static(?=:|\.)", map_text)))
                if sdl_ids != ["SDL2-static"]:
                    raise SystemExit(f"expected one SDL2 2.x archive in Win32 link map; found {sdl_ids}")
        if re.search(r"(?:lib)?SDL3(?:\.a|\.lib|[-_]static)(?:\b|\.)", map_text, re.IGNORECASE):
            raise SystemExit(f"unexpected SDL3 input in {profile_id} link map")

        relative_map = link_map.relative_to(root).as_posix()
        relative_binary = binary.relative_to(root).as_posix()
        result = {
            "id": profile_id,
            "status": "passed",
            "package_version": record["version"],
            "package_archive": record["archive"],
            "package_archive_sha256": record["archive_sha256"],
            "relocated_install_prefix": f"build/mdb-m4/extracted/{profile_id}/install",
            "consumer_binary": relative_binary,
            "consumer_binary_sha256": sha256(binary),
            "architecture": expectation["architecture"],
            "minimum_os_or_runtime": expectation["minimum_os"],
            "runtime": expectation["runtime"],
            "link_map": relative_map,
            "link_map_sha256": sha256(link_map),
            "link_map_skia_archives": sorted(skia_ids),
            "link_map_sdl2_archives": sdl_ids,
            "package_file_count": len(expected_files),
        }
        profile_results.append(result)
        clean_results[profile_id] = {
            "status": "passed",
            "report": "consumer-report.json",
            "binary_sha256": result["consumer_binary_sha256"],
            "link_map_sha256": result["link_map_sha256"],
        }

    desktop_dir = root / "build/mdb-m4/consumers/desktop-jvm"
    projection_log = (desktop_dir / "projection.log").read_text()
    bridge_log = (desktop_dir / "bridge-smoke.log").read_text()
    jar_log = (desktop_dir / "jar-smoke.log").read_text()
    if "8 matching classes" not in projection_log or "MDB bridge smoke passed" not in bridge_log or "frames=3" not in jar_log:
        raise SystemExit("staged desktop JAR/projection consumer evidence did not pass")
    jvm_results = []
    for artifact in manifest["desktop_jvm_artifacts"]:
        staged = root / "build/mdb-m4" / artifact["path"]
        if sha256(staged) != artifact["sha256"]:
            raise SystemExit(f"staged JVM artifact checksum changed: {staged}")
        artifact["consumer_status"] = "passed"
        jvm_results.append({
            "name": artifact["name"],
            "path": artifact["path"],
            "sha256": artifact["sha256"],
            "consumer_status": "passed",
        })

    wrong_arch = root / "build/mdb-m4/consumers/wrong-architecture-arm64-vs-win32"
    wrong_log = (wrong_arch / "configure.log").read_text(errors="replace")
    wrong_readobj = (wrong_arch / "win32-board-readobj.log").read_text(errors="replace")
    if "0.1.0 (32bit)" not in wrong_log or "not compatible" not in wrong_log or "IMAGE_FILE_MACHINE_I386" not in wrong_readobj:
        raise SystemExit("wrong-architecture package rejection evidence is incomplete")

    report = {
        "schema_version": 1,
        "m4_worktree_base_commit": manifest["m4_worktree_base_commit"],
        "m2_producer_commit": manifest["m2_source_commit"],
        "m3_jvm_source_commit": manifest["m3_source_commit"],
        "static_package_count": len(profile_results),
        "static_packages": profile_results,
        "desktop_jvm_artifacts": jvm_results,
        "wrong_architecture_check": {
            "status": "passed; rejected during CMake package discovery",
            "host_architecture": "64-bit macOS arm64",
            "candidate_package": "Win32 x86 MDB static package",
            "archive_machine": "IMAGE_FILE_MACHINE_I386",
            "diagnostic": "Board package version 0.1.0 (32bit) is marked not compatible",
            "configure_log": "build/mdb-m4/consumers/wrong-architecture-arm64-vs-win32/configure.log",
            "archive_readobj": "build/mdb-m4/consumers/wrong-architecture-arm64-vs-win32/win32-board-readobj.log",
        },
        "link_map_checks": {
            "status": "passed",
            "skia": "Each clean consumer map contains exactly one pinned Skia archive identity.",
            "sdl": "macOS and Win32 maps contain only the pinned SDL2 2.x archive; no SDL3 identity is present.",
        },
    }

    for package in manifest["packages"]:
        package["clean_consumer"] = clean_results[package["id"]]
    manifest_path.write_text(json.dumps(manifest, indent=2, sort_keys=True) + "\n")
    (root / "build/mdb-m4/package-manifest.json").write_text(json.dumps(manifest, indent=2, sort_keys=True) + "\n")
    report_path = root / "artifacts/mdb-m4/consumer-report.json"
    report_path.write_text(json.dumps(report, indent=2, sort_keys=True) + "\n")
    print(f"Validated {len(profile_results)} static package consumers, {len(jvm_results)} JVM artifacts, link maps, and the wrong-architecture diagnostic")
    print(f"Wrote {report_path.relative_to(root)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
