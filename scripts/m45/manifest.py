# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Index evidence and rendering inputs without depending on Git working state."""
from pathlib import Path
import hashlib
import json
from capture import OUT, SIZES, STATES
from interaction import CASES

def digest(path):
    with path.open("rb") as stream:
        result = hashlib.sha256()
        for chunk in iter(lambda: stream.read(1024*1024),b""):
            result.update(chunk)
        return result.hexdigest()


demo = Path("examples/mdb-m4.5/demos")
manifest = OUT/"manifest.json"
inputs = [Path(f"plans/references/mdb-{scene}-mockup.png") for scene in SIZES]
inputs += [p for folder in ("c","java","assets") for p in (demo/folder).rglob("*") if p.is_file()]
inputs += [Path("bindings/java/jvm/com/totalcross/mdb/jvm/NativeLoader.java")]
inputs += [p for p in Path("scripts/m45").glob("*") if p.is_file()]
artifacts = [p for p in OUT.rglob("*") if p.is_file() and p != manifest]
data = dict(refinement="4a06cd399ff8eed3fe074ff96733b225e8f29f32", baseline_probe="5f8d6a4",
            profile="Release macOS arm64 SDL2 CPU Skia ABI 2, C11 and JVM 17",
            backing_pixels=SIZES, backing_scale=2, ticks_per_second=30,
            states=STATES, input_cases=CASES, clean_video="C", paired_video=["C","Java"],
            inputs_sha256={str(p):digest(p) for p in sorted(inputs)},
            evidence_sha256={str(p.relative_to(OUT)):digest(p) for p in sorted(artifacts)})
manifest.write_text(json.dumps(data,indent=2)+"\n")
