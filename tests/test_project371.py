"""WordPad's real TrueType renderer, guest font discovery and viewport masks."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform
import shutil
from struct import unpack_from
import subprocess
import tempfile
import unittest
from test_ui_font30 import run_x86

ROOT = Path(__file__).resolve().parents[1]
FONTS = Path("/usr/share/fonts/truetype/dejavu")
TEST_FONTS = [FONTS / name for name in ("DejaVuSerif.ttf", "DejaVuSerif-Bold.ttf", "DejaVuSans.ttf")]
LIBERATION = Path("/usr/share/fonts/truetype/liberation/LiberationSerif-Regular.ttf")
LIBERATION2 = LIBERATION.parent.with_name("liberation2") / LIBERATION.name


@unittest.skipUnless(platform.system() == "Linux" and shutil.which("gcc")
                     and all(font.is_file() for font in TEST_FONTS),
                     "Linux GCC and local DejaVu test faces required")
class WordPad371(unittest.TestCase):
    def test_ttf_catalog_and_wordpad_viewport(self):
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / "wordpad371"
            subprocess.run(
                ["gcc", "-O2", "-Wall", "-Wextra", "-Werror", "-fno-pie", "-no-pie",
                 "-ffunction-sections", "-Wl,--gc-sections", "-DREDE_SHELL54",
                 "-DREDE_TEXTUI_MODULE", "-DREDE_WORDPAD367", "-Wno-misleading-indentation",
                 "src/tests/wordpad371_host.c", "src/userland/win32/wordpad_docx.c",
                 "src/userland/win32/wordpad_ttf371.c", "src/userland/win32/wordpad_kern373.c",
                 "src/userland/win32/wordpad_rtf.c",
                 "src/userland/win32/wordpad_doc.c", "src/native/ttf.c",
                 "src/native/raster.c", "-o", str(exe)], cwd=ROOT, check=True,
            )
            # Hide the legacy table in a disposable test face. All glyph
            # and GPOS offsets remain exactly as in the original font.
            data = bytearray(TEST_FONTS[0].read_bytes())
            tables, = unpack_from(">H", data, 4)
            legacy = next(i for i in range(12, 12 + tables * 16, 16) if data[i:i+4] == b"kern")
            data[legacy:legacy+4] = b"TEST"
            gpos_only = Path(work) / "gpos_only.ttf"
            gpos_only.write_bytes(data)
            fonts = [*TEST_FONTS, gpos_only]
            liberation = next((path for path in (LIBERATION, LIBERATION2) if path.is_file()), None)
            if liberation:
                fonts.append(liberation)
            subprocess.run([str(exe), *map(str, fonts)], check=True, timeout=15)

@unittest.skipUnless(platform.system() == "Linux" and platform.machine() == "x86_64"
                     and shutil.which("as") and shutil.which("ld"), "Linux x86-64 GNU tools required")
class WordPad372Painter(unittest.TestCase):
    def test_pixel_positions_and_mask_left_clip(self):
        gfx = (ROOT / "src/drivers/video/gfx.asm").read_text()
        ed = (ROOT / "src/kernel/wm/editor158.asm").read_text()
        painter = (ROOT / "src/kernel/wm/wordpad368.asm").read_text()
        code = ("ED_COLS161 equ 0\nED_ROWS161 equ 4\n"
                "ED_WP_ATLAS371 equ 8\nED_WP_COUNT371 equ 12\n"
                "ED_WP_DRAW372 equ 16\nED_WP_ROWS372 equ 20\nED_WP_PAD372 equ 16\n"
                "WIN95_ACTIVE_TITLE equ 0x001f\nWIN95_HIGHLIGHT equ 0xffff\n")
        code += gfx[gfx.index("gfx_address:"):gfx.index("; EAX=x EBX=y -> EAX=RGB565")]
        code += gfx[gfx.index("gfx_fillrect:"):gfx.index("gfx_rectangle:")]
        code += gfx[gfx.index("gfx_alpha_mask_skip372:"):gfx.index("%endif\n\ngfx_base")]
        code = code.replace("gfx_alpha_mask.clipped372", "gfx_alpha_mask__clipped372")
        assert "call ed_wordpad_document372" in ed
        code += painter[painter.index("ed_wordpad_document372:"):painter.index("align 4")]
        data = """
gfx_base: .long pixels
gfx_width: .long 22
gfx_height: .long 80
gfx_pitch: .long 44
ed_px_cell368: .long 32
ed_px_line368: .long 20
ed_palette215: .zero 16
pixels: .fill 22*80,2,0x1234
mask: .zero 32*20
snapshot: .long 9,1,mask,1,glyphs
          .long 0,2
          .word 6,8
glyphs:   .word -1,1,0
          .byte 65,16
          .word 6,1,512
          .byte 65,16
"""
        harness = """
.global _start
_start:
 mov BYTE PTR [mask+16],255
 mov BYTE PTR [mask+17],255
 mov BYTE PTR [mask+32+16],255
 mov edi,OFFSET FLAT:snapshot
 call ed_wordpad_document372
 # The first glyph crosses the left edge, the second is selected.
 cmp WORD PTR [pixels+49*44+8*2],0x1234
 jne failure
 cmp WORD PTR [pixels+49*44+9*2],0
 jne failure
 cmp WORD PTR [pixels+49*44+15*2],0xffff
 jne failure
 cmp WORD PTR [pixels+49*44+17*2],0x1234
 jne failure
 # The clipped first glyph's next row still advances by the source stride.
 cmp WORD PTR [pixels+50*44+9*2],0x1234
 jne failure
 cmp WORD PTR [pixels+50*44+15*2],0xffff
 jne failure
 cmp WORD PTR [pixels+50*44+16*2],0x001f
 jne failure
 xor edi,edi
 jmp quit
ed_wordpad_glyph368:
failure:
 mov edi,1
quit:
 mov eax,60
 syscall
"""
        self.assertEqual(run_x86(code, data, harness), 0)
