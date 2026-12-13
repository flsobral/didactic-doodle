# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Exercise SDL input conversion, live resizes and reversible transitions."""
import re
import sys
from pathlib import Path
import tempfile
from PIL import Image
from capture import OUT, run

# Commands run immediately after the numbered presentation, in window units.
# p = click, k = key code, r = resize. All runs render the actual window.
CASES = {
    "quotes-reversing": ("quotes-list", 9, "2 p 48 238\n6 p 100 72"),
    "quotes-focus": ("quotes-list", 26, "2 k 1073741905 0\n4 k 13 0\n16 k 27 0"),
    "quotes-menu": ("quotes-list", 6, "2 p 386 43"),
    "quotes-selected": ("quotes-list", 19, "2 p 386 43\n5 p 264 164"),
    "quotes-dismissed": ("quotes-list", 27, "2 p 42 236\n14 p 172 60"),
    "quotes-consumed": ("quotes-coffee-open", 10, "2 p 240 475"),
    "quotes-resized": ("quotes-list", 25, "2 r 560 704\n10 p 160 315"),
    "dashboard-cleared": ("dashboard-33", 15, "2 p 110 430\n6 p 650 430"),
    "dashboard-normal": ("dashboard-33", 52, "2 k 109 0\n38 k 109 0"),
    "dashboard-test": ("dashboard-33", 39, "2 p 400 430"),
    "dashboard-resumed": ("dashboard-33", 76, "2 k 32 0\n14 k 32 0"),
    "dashboard-resized": ("dashboard-33", 17, "2 r 900 420\n9 p 220 378\n12 p 679 378"),
    "gallery-toggle": ("gallery-2", 10, "2 p 865 35\n5 p 745 35"),
    "gallery-paused": ("gallery-0", 28, "15 k 32 0"),
    "gallery-resumed": ("gallery-0", 43, "15 k 32 0\n30 k 32 0"),
    "gallery-resized": ("gallery-0", 22, "2 r 1000 540\n10 p 855 30\n12 p 744 30"),
}
for name, x in zip(("shapes","transforms","clipping","image","drawing"), (185,288,397,490,79)):
    CASES["gallery-"+name] = ("gallery-0", 8, f"2 p 185 50\n4 p {x} 50")


def capture(name, directory):
    state, count, actions = CASES[name]
    with tempfile.TemporaryDirectory() as tmp:
        script, frame = Path(tmp)/"actions", Path(tmp)/"raw"
        script.write_text(actions+"\n")
        for lang in ("c","java"):
            expected = [f"input {tick} {6 if kind=='p' else 9}\n"
                        for tick,kind,x,y in map(str.split,actions.splitlines()) if kind != 'r']
            # A busy host can defer one SDL event by a tick. Only compare
            # captures that actually received every action at its chosen tick.
            for attempt in range(5):
                log = run(lang, state, count, MDB_INPUT_SCRIPT=str(script),
                          MDB_SNAPSHOT=str(count), MDB_PIXELS=str(frame), MDB_CAPTURE_LIVE="1")
                delivered = re.findall(r"input [0-9]+ (?:6|9)\n", log)
                if delivered == expected:
                    break
                print("retry unexpected delivery",lang,name,log.strip(),flush=True)
            else:
                raise AssertionError((name,log))
            w,h,fmt = re.search(r"pixels (\d+) (\d+) (\w+)",log).groups()
            size = int(w),int(h)
            assert frame.stat().st_size == size[0]*size[1]*4
            for cmd in actions.splitlines():
                tick, kind, x, y = cmd.split()
                if kind == "r":
                    assert size == (int(x)*2,int(y)*2), (name, size)
            im = Image.frombytes("RGBA",size,frame.read_bytes(),"raw",fmt.upper())
            im.convert("RGB").save(directory/f"{lang}-{name}.png")
            print(lang, name, size, log.strip().replace("\n", " / "),flush=True)


if __name__ == "__main__":
    directory = OUT / "screenshots"
    directory.mkdir(exist_ok=True)
    for name in sys.argv[1:] or CASES:
        capture(name,directory)
