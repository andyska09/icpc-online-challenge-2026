"""Run one heavy command while it holds the lock of the timed runs, so that no timed pass runs at the same time.

uv run tools/locked.py COMMAND [ARGUMENTS]
"""
import subprocess
import sys

from evaluate import lock

if sys.argv[1:2] in ([], ["--help"]):
    sys.exit(__doc__)
with lock():
    sys.exit(subprocess.run(sys.argv[1:]).returncode)
