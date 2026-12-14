# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Build a separate measurement-only bridge from the M4.5 Makefiles profile."""
from pathlib import Path
import re
import shlex
import subprocess

root = Path.cwd()
build = root / "build/m45-macos-arm64-sdl2-cpu-skia"
native = build / "native"
out = root / "build/m46"
out.mkdir(exist_ok=True)
jni = root / "bindings/java/jni"
src = (jni / "mdb_jni.cpp").read_text()
start = src.index("    std::vector<jfloat> coordinates;", src.index("Native_fillPolygon("))
end = src.index("\n}", start)
body = src[start:end]
clock = "clock_gettime_nsec_np(CLOCK_MONOTONIC_RAW)"
body = f"    auto t0 = {clock};\n" + body
for marker, n in [("env->GetFloatArrayRegion", 1), ("for (jint i", 2), ("return mdb_native_fill_polygon", 3)]:
    assert marker in body
    body = body.replace(marker, f"auto t{n} = {clock};\n    {marker}", 1)
body = body.replace("return mdb_native_fill_polygon", "int status = mdb_native_fill_polygon")
body += f"""
    auto t4 = {clock};
    fprintf(stderr, "polygon %d %llu %llu %llu %llu\\n", point_count,
        t1-t0, t2-t1, t3-t2, t4-t3);
    return status;"""
(out / "probe.cpp").write_text("#include <time.h>\n#include <stdio.h>\n" + src[:start] + body + src[end:])
target = native / "CMakeFiles/mdb_jni.dir"
flags = re.findall(r"^CXX_(?:FLAGS|DEFINES|INCLUDES) = (.*)$",
                   (target / "flags.make").read_text(), re.M)
subprocess.run(["/usr/bin/c++", *shlex.split(" ".join(flags)), "-I", jni, "-c", out / "probe.cpp",
                "-o", out / "probe.o"], check=True)
link = shlex.split((target / "link.txt").read_text())
link[link.index("-o") + 1] = out / "libmdb_jni.dylib"
link[link.index("CMakeFiles/mdb_jni.dir/bindings/java/jni/mdb_jni.cpp.o")] = out / "probe.o"
subprocess.run(link, cwd=native, check=True)
subprocess.run(["python3", "scripts/package-mdb-jvm-jar.py", "--classes", "build/mdb-jvm/classes",
                "--resources", build / "resources", "--implementation-version", "0.1.0-m46-probe",
                "--bridge-abi", "2", "--output", out / "probe.jar", "--native",
                f"macos-arm64={out}/libmdb_jni.dylib"], check=True)
