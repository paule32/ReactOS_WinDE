"""Support unittest discovery from the repository root."""
from pathlib import Path
import sys

TESTS = str(Path(__file__).resolve().parent)
if TESTS not in sys.path:
    sys.path.insert(0, TESTS)
