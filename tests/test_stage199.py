"""Stage 199: inherited components and real multi-row button GUI."""
import _repo  # Set up project imports for direct test execution.
import unittest
from test_stage144 import Stage144 as _Stage144
class Stage199(unittest.TestCase):
    def test_components(self):
        _Stage144()._editor_run('src/tests/dbasec199_host.c',[[]])
if __name__ == '__main__': unittest.main()
