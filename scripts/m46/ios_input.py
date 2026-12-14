# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
"""Run XCTest and check observable app effects even if XCTest reports success."""
import re
import subprocess
import sys
from smoke import ART, Runner


def verify(test, log):
    assert "error-" not in log and " submitted " in log, log[-500:]
    if test == "Lifecycle":
        paused = re.findall(r" pause gallery time=([0-9.]+)", log)
        resumed = re.findall(r" resume gallery time=([0-9.]+)", log)
        assert len(paused) >= 20 and paused[:20] == resumed[:20], (paused, resumed)
        assert log.count(" resize gallery ") >= 20
    if test == "Transitions":
        scenes = re.findall(r" tap (\w+)", log)
        assert scenes == ["quotes", "dashboard", "gallery"] * 7, scenes
        assert log.count(" return selector ") == 21
    if test == "Scenes":
        for effect in [r"tap quotes .*product=0 menu=0 sheet=1", r"tap quotes .*menu=1",
                       r"tap quotes .*product=2 menu=0 sheet=1", r"tap dashboard .*paused=1 test=0",
                       r"tap dashboard time=0.000 paused=1 test=1", r"tap dashboard .*paused=0 test=1",
                       r"tap gallery .*paused=1 test=0 clip=0 tab=2",
                       r"tap gallery .*paused=0 test=0 clip=0 tab=2"]:
            assert re.search(effect, log), effect


if __name__ == "__main__":
    runner = Runner("ios", sys.argv[1], "cpu")
    runner.install()
    folder = ART / "lifecycle"
    folder.mkdir(parents=True, exist_ok=True)
    for test in sys.argv[2:] or ["Scenes", "Transitions", "Lifecycle"]:
        runner.stop()
        runner.clear("showcase.log")
        subprocess.run(["bash", "scripts/m46/ui.sh", runner.device, "test",
                        "-only-testing:TouchTests/TouchTests/test" + test], check=True)
        trace = runner.read("showcase.log").decode()
        dest = {"Scenes": "touch", "Transitions": "transitions", "Lifecycle": "repeat"}[test]
        (folder / f"ios-{dest}.log").write_text(trace)
        verify(test, trace)
