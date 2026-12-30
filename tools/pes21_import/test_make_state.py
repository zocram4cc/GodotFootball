"""make_state.py without PES's saves: it says so and how to name them, instead of running PES's start into its first-run menus."""
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))

with tempfile.TemporaryDirectory() as home:
    state = os.path.join(home, "pes_start")
    env = {k: v for k, v in os.environ.items() if k != "PES_SAVES"}
    run = subprocess.run([sys.executable, os.path.join(HERE, "make_state.py"), home, "no-image", state],
                         env=dict(env, HOME=home, USERPROFILE=home), capture_output=True, text=True)
    assert run.returncode != 0
    assert "PES_SAVES" in run.stderr, run.stderr
    with open(state + ".log") as log:  # the game's screen points at this file
        assert "PES_SAVES" in log.read()
