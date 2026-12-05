# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import tempfile
import unittest
from pathlib import Path
try:
    from tools.font_preview import load_ttf, preview, install, rasterize_text, export_mask
except ImportError:
    load_ttf = None

@unittest.skipIf(load_ttf is None, 'optional Pillow dependency missing')
class FontPreviewTest(unittest.TestCase):
    def test_bad_font(self):
        with tempfile.TemporaryDirectory() as d:
            p = Path(d)/'bad.ttf'
            p.write_bytes(b'bad')
            with self.assertRaises(ValueError):
                load_ttf(p)

    def test_render_install(self):
        from PIL import ImageFont
        try:
            p = Path(ImageFont.truetype('DejaVuSans.ttf', 12).path)
        except OSError:
            self.skipTest('No test font available')
        data, name = load_ttf(p)
        self.assertTrue(name[0])
        im = preview(data)
        self.assertEqual(im.size, (1100,490))
        self.assertLess(im.getextrema()[0][0], 255)
        with tempfile.TemporaryDirectory() as d:
            mask = rasterize_text(data, 'ReactOS DE', 24)
            self.assertTrue(any(0 < x < 255 for x in mask.tobytes()))
            target = Path(d)/'text.rmk'
            export_mask(data,target,'ReactOS DE',24)
            import struct
            self.assertEqual(struct.unpack('<4sII', target.read_bytes()[:12]), (b'RMK1', *mask.size))
            self.assertEqual(target.read_bytes()[12:],mask.tobytes())
            dest = install(data,d)
            self.assertEqual(dest.read_bytes(),data)
            self.assertEqual(install(data,d),dest)
