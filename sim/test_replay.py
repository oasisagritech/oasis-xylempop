"""Exercise the full firmware logger with simulated peripherals in the regular test suite."""
from pathlib import Path
import subprocess
import sys


def test_replay(tmp_path):
    script = Path(__file__).parent / "host/replay.py"
    target = tmp_path
    subprocess.run([sys.executable, str(script), str(target)], check=True, timeout=90)
    assert (target / "synthetic-log.csv").stat().st_size > 0
