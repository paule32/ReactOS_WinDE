import _repo  # Set up project imports for direct test execution.
import tempfile
import unittest
from pathlib import Path
from tools.utf8_sample60 import sample_bytes, write_sample


class SampleTests(unittest.TestCase):
    def test_exact_original(self):
        fixture = Path(__file__).resolve().parents[1] / 'docs/tests/UTF8TEST.TXT'
        self.assertEqual(sample_bytes(), fixture.read_bytes())

    def test_missing_source_and_output_directory(self):
        with tempfile.TemporaryDirectory() as tmp:
            dest = Path(tmp) / 'DBASE/UTF8TEST.TXT'
            write_sample(dest)
            self.assertEqual(dest.read_bytes(), sample_bytes())
            self.assertEqual(len(dest.read_bytes()), 870)

    def test_repertoire(self):
        text = sample_bytes().decode('utf-8')
        self.assertTrue(all(chr(i) in text for i in range(256)))
        self.assertIn('\u20ac', text)
        self.assertIn('A\r\nB', text)
        self.assertIn('A\x00B\tC', text)
