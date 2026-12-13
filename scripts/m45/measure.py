# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Measure real frames without pixel readback or video encoding."""
import json
import re
import subprocess
import sys
from capture import command, OUT
import os

def measure(lang, state):
    env = {k:v for k,v in os.environ.items() if not k.startswith('MDB_')}
    env.update(MDB_FRAME_LIMIT="210", MDB_TIMING="1", MDB_CAPTURE_STATE=state)
    if state != 'quotes-coffee-open':
        env["MDB_CAPTURE_LIVE"] = "1"
    proc = subprocess.run(["/usr/bin/time", "-lp", *command(lang, state.split("-")[0])],
                          env=env, capture_output=True, text=True, timeout=90)
    if proc.returncode:
        raise RuntimeError(proc.stderr)
    rows = [list(map(int,r)) for r in re.findall(r'timing (\d+) (\d+) (\d+) (\d+)',proc.stderr)]
    assert len(rows)==210, proc.stderr[-1000:]
    return dict(samples=rows, usage=proc.stderr.splitlines()[-20:])

if __name__ == "__main__":
    OUT.mkdir(exist_ok=True)
    results={}
    for state in ("quotes-list", "quotes-coffee-open", "dashboard-33", "gallery-0"):
        for lang in ("c","java"):
            print(lang,state,flush=True)
            results[lang+"-"+state] = measure(lang,state)
    (OUT / (sys.argv[1]+".json")).write_text(json.dumps(results,indent=1)+"\n")
