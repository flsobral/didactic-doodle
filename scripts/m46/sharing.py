# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Count complete physical lines in the example, retaining support and tests."""
from pathlib import Path
from collections import defaultdict
import json

c = Path("examples/mdb-m4.5/demos/c")
m = Path("examples/mdb-m4.6")
a = Path("android/showcase")
groups = {
    "three-platform C application": [c / n for n in ("application.c", "demo.h", "quotes.c", "dashboard.c", "gallery.c")],
    "two-platform C mobile host": [m / "showcase.c", m / "showcase.h"],
    "desktop host": [c / "main.c"],
    "Android host": sorted((a / "src/main").rglob("*.java")) + [a / "src/main/cpp/showcase_jni.c"],
    "iOS host": [m / "ios/MDBShowcase.mm"],
    "build and packaging": [m / "sources.cmake", c / "CMakeLists.txt", m / "ios/CMakeLists.txt",
        m / "ios/Info.plist", a / "build.gradle", a / "src/main/AndroidManifest.xml",
        a / "src/main/cpp/CMakeLists.txt", Path("scripts/m46/build.sh")],
}
counts = defaultdict(int)
files = {}
for group, paths in groups.items():
    for path in paths:
        num = len(path.read_text().splitlines())
        counts[group] += num
        files[str(path)] = num
# Include the complete Android module declaration and the root opt-in block.
for filename, first, last in [("android/settings.gradle", 'include(":app"', 'include(":app"'),
                              ("CMakeLists.txt", 'option(MDB_IOS_SHOWCASE', 'endif()')]:
    text = Path(filename).read_text().splitlines()
    i = next(i for i, line in enumerate(text) if first in line)
    j = next(j for j in range(i, len(text)) if last in text[j])
    counts["build and packaging"] += j - i + 1
    files[f"{filename} lines {i+1}-{j+1}"] = j - i + 1
shared, mobile, desktop, android, ios, build = counts.values()
total = sum(counts.values())
result = dict(files=files, counts=counts, total=total,
              three_platform_percent=round(shared * 100 / total, 2),
              runtime_only_percent=round(shared * 100 / (total - build), 2),
              mobile_runtime_percent=round((shared + mobile) * 100 / (shared + mobile + android + ios), 2))
print(json.dumps(result, indent=2))
