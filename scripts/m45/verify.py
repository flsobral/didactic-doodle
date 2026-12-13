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
        env = {k: v for k, v in os.environ.items() if not k.startswith("MDB_")}
        env["MDB_FRAME_LIMIT"] = "1"
        file.write_text(valid)
        subprocess.run(cmd, env=env, check=True, timeout=15)
        for value in ("NaN", "0", "1.0oops", "", "1,2", "1e37"):
            file.write_text(valid.replace("Coffee|" + first + ",", "Coffee|" + value + ","))
            result = subprocess.run(cmd, env=env, capture_output=True, timeout=15)
            assert result.returncode > 0, (language, value)
        for malformed in (valid.replace("Coffee|","Tea|"), valid.rstrip()+"\n"+row+"\n"):
            file.write_text(malformed)
            assert subprocess.run(cmd,env=env,capture_output=True,timeout=15).returncode > 0
        print(language, "rejected all eight invalid price fixtures")

        file.write_text(valid)
        for key, value in (("MDB_CAPTURE_STATE","gallery-0"), ("MDB_FRAME_LIMIT","0")):
            error = subprocess.run(cmd,env={**env,key:value},capture_output=True,timeout=15)
            assert error.returncode > 0, (language,key)
        print(language, "rejected wrong-scene capture and zero frame limit")

    # Shadow a single display face on the classpath and force a new loader cache.
    # A preexisting valid cache must not hide a broken test resource.
    face = Path(tmp) / "META-INF/mdb/display/MDB-ExtraBold.ttf"
    face.parent.mkdir(parents=True)
    face.write_bytes(b"corrupt test font")
    java = command("java", "dashboard")
    java[java.index("-cp")+1] = tmp + os.pathsep + java[java.index("-cp")+1]
    java.insert(1, "-Djava.io.tmpdir=" + tmp)
    result = subprocess.run(java,env=env,capture_output=True,text=True,timeout=15)
    assert result.returncode > 0 and "SHA-256 mismatch" in result.stderr, result.stderr
    print("java rejected corrupt display resource")
