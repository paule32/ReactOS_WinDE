"""Stage 156: ISO resources, ICO override and actual in-memory TTF atlas."""
import _repo  # Set up project imports for direct test execution.
import ctypes as C
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
from unittest.mock import patch
from tools.desktop_assets156 import stage_iso_assets, ico_pixels
from tools.build_start_icons155 import generate

ROOT=Path(__file__).resolve().parents[1]

class Desktop156Resources(unittest.TestCase):
    def test_iso_staging(self):
        with tempfile.TemporaryDirectory() as d, patch.dict('os.environ',{'REDE_FONT_DIR':'','REDE_START_ICON_DIR':''}):
            root=Path(d)/'source';tree=Path(d)/'iso'
            (root/'data/fonts').mkdir(parents=True);(root/'assets/start').mkdir(parents=True)
            try: from PIL import Image
            except ImportError: self.skipTest('Pillow missing')
            font=Path('/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf')
            if not font.is_file(): self.skipTest('host test font missing')
            shutil.copyfile(font,root/'data/fonts/MICROSS.TTF')
            shutil.copytree(ROOT/'assets/start155',root/'assets/start155')
            Image.new('RGBA',(32,32),(255,255,0,255)).save(root/'assets/start/Program.ICO',sizes=[(16,16),(32,32)])
            (root/'assets/start/ignore.txt').write_text('not a resource')
            self.assertEqual(stage_iso_assets(tree,root),(1,1))
            self.assertEqual((tree/'WIN32/FONTS/micross.ttf').read_bytes(),font.read_bytes())
            self.assertEqual((tree/'WIN32/ICONS/program.ico').read_bytes(),(root/'assets/start/Program.ICO').read_bytes())
            self.assertFalse((tree/'WIN32/ICONS/ignore.txt').exists())
    def test_ico_override(self):
        try: from PIL import Image
        except ImportError: self.skipTest('Pillow not installed')
        with tempfile.TemporaryDirectory() as d, patch.dict('os.environ',{'REDE_FONT_DIR':'','REDE_START_ICON_DIR':''}):
            root=Path(d);shutil.copytree(ROOT/'assets/start155',root/'assets/start155');p=root/'assets/start';p.mkdir()
            im=Image.new('RGBA',(16,16),(255,0,255,0));im.putpixel((0,0),(255,255,0,255));im.putpixel((1,0),(255,0,255,255))
            im.save(p/'my_program.ico',sizes=[(16,16)])
            (p/'icons.json').write_text('{"programs":"my_program.ico"}')
            colors=list(ico_pixels(p/'my_program.ico'))
            self.assertEqual(colors[:3],[0xffe0,0xf81e,0xf81f]);self.assertEqual(len(colors),256)
            out=generate(root)
            self.assertIn('; programs\n dw 0xffe0,0xf81e,0xf81f',out)
            self.assertEqual(out.split('; documents\n',1)[1],generate(ROOT).split('; documents\n',1)[1])
    def test_rotated_font_pixels(self):
        import platform
        if platform.system()!='Linux' or platform.machine()!='x86_64' or not shutil.which('as') or not shutil.which('ld'):
            self.skipTest('GNU x86 host raster harness required')
        from test_desktop155 import source155
        source=source155()
        needle=' xor edi,edi\n jmp quit\nfail: mov edi,[case_no]'
        self.assertIn(needle,source)
        asm=""" mov DWORD PTR [case_no],9
 call comp_target
 mov BYTE PTR [ui_font_ready],1
 mov edi,OFFSET FLAT:COMP_UI_ATLAS
 mov ecx,95
.nextglyph156:
 mov BYTE PTR [edi],6
 add edi,257
 loop .nextglyph156
 mov BYTE PTR [COMP_UI_ATLAS+(82-32)*257+1+5*16+2],255
 call sh_brand155
 mov eax,SM155_X+8+5
 mov ebx,SM155_BRAND_Y-4
 call gfx_getpixel
 jc fail
 cmp eax,0xffe0
 jne fail
 mov eax,SM155_X+8+5
 mov ebx,SM155_BRAND_Y-3
 call gfx_getpixel
 jc fail
 cmp eax,0xffe0
 jne fail
 mov eax,SM155_X+8+4
 mov ebx,SM155_BRAND_Y-4
 call gfx_getpixel
 jc fail
 cmp eax,WIN95_ACTIVE_TITLE
 jne fail
 cmp WORD PTR [guard],0xa55a
 jne fail
"""
        with tempfile.TemporaryDirectory() as d:
            p=Path(d);(p/'r.s').write_text(source.replace(needle,asm+needle))
            subprocess.run(['as','--64',str(p/'r.s'),'-o',str(p/'r.o')],check=True)
            subprocess.run(['ld','-m','elf_x86_64',str(p/'r.o'),'-o',str(p/'r')],check=True)
            self.assertEqual(subprocess.run([str(p/'r')],timeout=10,stdout=subprocess.DEVNULL).returncode,0)

    def test_font_from_memory(self):
        if not shutil.which('gcc'): self.skipTest('gcc missing')
        font=Path('/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf')
        if not font.is_file(): self.skipTest('host test font missing')
        with tempfile.TemporaryDirectory() as d:
            so=Path(d)/'native.so'
            subprocess.run(['gcc','-shared','-fPIC','-Wall','-Wextra','-Werror',*[str(x) for x in (ROOT/'src/native').glob('*.c')],'-o',str(so)],check=True)
            lib=C.CDLL(str(so));f=lib.native_ui_prepare156;f.argtypes=[C.c_void_p,C.c_void_p,C.c_uint32];f.restype=C.c_int
            size=3*95*257;atlas=(C.c_uint8*(size+2))();atlas[0]=0xa5;atlas[-1]=0x5a
            data=font.read_bytes();self.assertEqual(f(C.byref(atlas,1),data,len(data)),1)
            for k in range(3):
                for c in range(32,127):
                    off=1+(k*95+c-32)*257
                    self.assertGreater(atlas[off],0,(k,c));self.assertEqual(any(atlas[off+1:off+257]),c!=32,(k,c))
            self.assertNotEqual(bytes(atlas)[1:1+95*257],bytes(atlas)[1+2*95*257:-1]);self.assertEqual((atlas[0],atlas[-1]),(0xa5,0x5a))
            self.assertEqual(f(C.byref(atlas,1),b'invalid',7),-1)
            self.assertEqual((atlas[0],atlas[-1]),(0xa5,0x5a))

if __name__=='__main__': unittest.main()
