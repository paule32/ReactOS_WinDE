"""Stage 198: real shell-to-EDIT key ABI and DBASEC interpreter."""
import _repo  # Set up project imports for direct test execution.
import unittest
from test_stage144 import Stage144
class Stage198(unittest.TestCase):
    def test_scopes_and_editor(self):
        Stage144()._editor_run('src/tests/dbasec198_host.c',[[]])
if __name__ == '__main__': unittest.main()
