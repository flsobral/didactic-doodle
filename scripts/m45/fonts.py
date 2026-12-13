# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Give each OFL display face an unambiguous family for ABI-2 selection."""
import hashlib
from pathlib import Path
from fontTools.ttLib import TTFont

assets = Path("examples/mdb-m4.5/demos/assets")
for style, digest in {
    "Bold": "bc6e854971cea46b463be6f9eef4d9cd52f51cfc1fc0dd90c9d3e6483dc0ec61",
    "ExtraBold": "d3ac6a843d3ba6d5cafd44cf39e437055c8aed7e261010f595f57d3c7b3e2c1b",
    "ExtraBoldItalic": "0984784ee9883389e76bf2c7ceeeda848af26535ec111109fa92e18d448a4759",
}.items():
    path = Path("build/fonts") / (style + ".ttf")
    if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
        raise ValueError(path)
    font = TTFont(path, recalcTimestamp=False)
    family = "MDB " + style
    names = font["name"]
    for record in names.names:
        if record.nameID in (1, 4, 16, 21):
            record.string = family.encode(record.getEncoding())
        elif record.nameID in (3, 6):
            record.string = family.replace(" ", "-").encode(record.getEncoding())
    font.save(assets / ("MDB-" + style + ".ttf"))
