# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Check input rejection and the packaged consumer without touching the user's assets."""
from pathlib import Path
import os
import subprocess
import tempfile
from capture import command

with tempfile.TemporaryDirectory() as tmp:
    file = Path(tmp) / "quotes-fixture.txt"
    assets = Path("examples/mdb-m4.5/demos/assets")
    for font in assets.glob("*.ttf"):
        (file.parent / font.name).symlink_to(font.resolve())
    valid = (assets / file.name).read_text()
    row = next(line for line in valid.splitlines() if line.startswith("Coffee|"))
    first = row.split("|")[1].split(",")[0]
    for language in ("c", "java"):
        cmd = command(language, "quotes") + [tmp]
        env = {**os.environ, "MDB_FRAME_LIMIT":"1"}
        file.write_text(valid)
        subprocess.run(cmd, env=env, check=True, timeout=15)
        for value in ("NaN", "0", "1.0oops", "", "1,2"):
            file.write_text(valid.replace("Coffee|" + first + ",", "Coffee|" + value + ","))
            result = subprocess.run(cmd, env=env, capture_output=True, timeout=15)
            assert result.returncode > 0, (language, value)
        for malformed in (valid.replace("Coffee|","Tea|"), valid.rstrip()+"\n"+row+"\n"):
            file.write_text(malformed)
            assert subprocess.run(cmd,env=env,capture_output=True,timeout=15).returncode > 0
        print(language, "rejected all seven invalid price fixtures")
