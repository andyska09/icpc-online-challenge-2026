"""Run one heavy command while it holds the lock of tools/evaluate.py, so that no timed pass runs at the same time.

uv run tools/locked.py COMMAND [ARGUMENTS]
"""
import fcntl
import subprocess
import sys
from pathlib import Path

if sys.argv[1:2] in ([], ["--help"]):
    sys.exit(__doc__)
with open(Path(__file__).resolve().parent.parent / "scratch/runs/evaluate.lock", "w") as lock:
    fcntl.flock(lock, fcntl.LOCK_EX)
    sys.exit(subprocess.run(sys.argv[1:]).returncode)
