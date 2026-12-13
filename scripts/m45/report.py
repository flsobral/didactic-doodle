# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Make a portable visual review with embedded originals and real paired PNGs."""
import base64
import json
from pathlib import Path
from capture import OUT


def uri(path):
    return "data:image/png;base64," + base64.b64encode(path.read_bytes()).decode()


data = {}
for name in ("quotes", "dashboard", "gallery"):
    data[name] = uri(Path(f"plans/references/mdb-{name}-mockup.png"))
for folder in ("baseline", "screenshots"):
    for path in sorted((OUT / folder).glob("*.png")):
        data[folder+"/"+path.stem] = uri(path)
data["study"] = uri(OUT/"type-study.png")
stats = json.loads((OUT/"comparisons.json").read_text())
html = (Path(__file__).with_name("report.html")).read_text()
(OUT/"index.html").write_text(html.replace("/*PIXELS*/",json.dumps(data)).replace("/*STATS*/",json.dumps(stats)))
