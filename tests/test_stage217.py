"""Stage 217: real EDIT -> SHELL -> DBASEC on all seven text geometries."""
import _repo  # Set up project imports for direct test execution.
import unittest

class Stage217(unittest.TestCase):
    def test_form_geometry(self):
        from test_stage144 import Stage144
        Stage144()._editor_run('src/tests/dbasec217_host.c',[[]])

if __name__ == '__main__':
    unittest.main()
