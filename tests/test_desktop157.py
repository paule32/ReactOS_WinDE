"""Stage 157: actual x86 cache/icon/overlay paths and ISO resource packaging."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import io
import platform
import shutil
import struct
import subprocess
import tempfile
import unittest
from unittest.mock import patch
from test_desktop155 import source155
from test_compositor import constants
from tools.desktop_assets156 import stage_iso_assets
from tools.desktop_resources157 import BRAND_W, BRAND_H, brand_mask

ROOT=Path(__file__).resolve().parents[1]


def ico_fixture(path):
    from PIL import Image
    # Different pixels in each size prove that the 32px entry is not
    # merely an enlarged 16px icon. PNG-in-ICO is also exercised.
    data=[]
    for size,color in ((16,(255,0,0,255)),(32,(0,255,0,255))):
        im=Image.new('RGBA',(size,size),color)
        im.putpixel((1,0),(255,0,255,0))
        buf=io.BytesIO();im.save(buf,format='PNG');data.append(buf.getvalue())
    offset=6+2*16
    entries=[]
    for size,payload in zip((16,32),data):
        entries.append(struct.pack('<BBBBHHII',size,size,0,0,1,32,len(payload),offset))
        offset+=len(payload)
    path.write_bytes(struct.pack('<HHH',0,1,2)+b''.join(entries)+b''.join(data))


class Desktop157Resources(unittest.TestCase):
    def test_exact_source_directory_and_native_icon_sizes(self):
        try: import PIL
        except ImportError: self.skipTest('Pillow missing')
        font=Path('/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf')
        if not font.is_file(): self.skipTest('host test font missing')
        with tempfile.TemporaryDirectory() as d,patch.dict('os.environ',{'REDE_FONT_DIR':'','REDE_START_ICON_DIR':''}):
            root=Path(d)/'source';tree=Path(d)/'iso'
            p=root/'data/icons';p.mkdir(parents=True)
            fonts=root/'data/fonts';fonts.mkdir()
            (root/'assets/start').mkdir(parents=True)
            shutil.copytree(ROOT/'assets/start155',root/'assets/start155')
            ico_fixture(p/'Program.ICO')
            (p/'icons.json').write_text('{"programs":"Program.ICO"}')
            (root/'assets/start/ignore.ico').write_bytes(b'old directory must be ignored')
            shutil.copyfile(font,fonts/'Microsoft Sans Serif.ttf')
            # Exact long name must win, even with a different old short-name file.
            (fonts/'micross.ttf').write_bytes(b'not the selected face')
            self.assertEqual(stage_iso_assets(tree,root),(2,1))
            self.assertEqual((tree/'WIN32/FONTS/Microsoft Sans Serif.ttf').read_bytes(),font.read_bytes())
            self.assertEqual((tree/'WIN32/ICONS/program.ico').read_bytes(),(p/'Program.ICO').read_bytes())
            self.assertFalse((tree/'WIN32/ICONS/ignore.ico').exists())
            for size,color in ((16,0xf800),(32,0x07e0)):
                raw=(tree/f'WIN32/ICONS/desktop{size}.rgb').read_bytes()
                self.assertEqual(len(raw),4+18*size*size*2)
                self.assertEqual(raw[:4],b'IC57')
                self.assertEqual(struct.unpack_from('<3H',raw,4),(color,0xf81f,color))
            brand=(tree/'WIN32/FONTS/brand.a8').read_bytes()
            self.assertEqual(brand,b'BR57'+brand_mask(font))
            self.assertEqual(len(brand),4+BRAND_W*BRAND_H)
            self.assertTrue(any(0<b<255 for b in brand[4:]))
            self.assertGreater(len(set(brand[4:])),16)
            # The vertical wordmark has a long axis and preserves grayscale coverage.
            occupied=[(i%BRAND_W,i//BRAND_W) for i,a in enumerate(brand[4:]) if a>16]
            self.assertGreater(max(y for x,y in occupied)-min(y for x,y in occupied),100)
            self.assertLess(max(x for x,y in occupied)-min(x for x,y in occupied),BRAND_W)

    def test_resource_memory_ranges(self):
        c=constants()
        self.assertEqual(c['COMP_ICON16_157'],0x5432a000)
        self.assertEqual(c['COMP_ICON32_157'],0x54356000)
        self.assertLessEqual(c['COMP_ICON16_157']+18*16*16*2,c['COMP_BAR'])
        self.assertEqual(c['COMP_ICON32_157']+18*32*32*2,c['COMP_ICONS_READY157'])
        self.assertLess(c['COMP_ICONS_READY157'],c['COMP_MENU'])
        self.assertLess(c['COMP_BRAND_READY157'],c['COMP_MENU_TEXT'])


@unittest.skipUnless(platform.system()=='Linux' and platform.machine()=='x86_64' and shutil.which('as') and shutil.which('ld'),'GNU x86 host raster harness required')
class Desktop157Instructions(unittest.TestCase):
    def run_extra(self,asm):
        source=source155()
        needle=' xor edi,edi\n jmp quit\nfail: mov edi,[case_no]'
        self.assertIn(needle,source)
        with tempfile.TemporaryDirectory() as d:
            p=Path(d);(p/'r.s').write_text(source.replace(needle,asm+needle))
            subprocess.run(['as','--64',str(p/'r.s'),'-o',str(p/'r.o')],check=True)
            subprocess.run(['ld','-m','elf_x86_64',str(p/'r.o'),'-o',str(p/'r')],check=True)
            r=subprocess.run([str(p/'r')],timeout=10,stdout=subprocess.DEVNULL)
            self.assertEqual(r.returncode,0,f'Host case {r.returncode}')

    def test_boot_menu_before_compositor_mapping(self):
        # The real boot calls sh_selftest before gfx_init / comp_init.
        # Make the first page read by sm_cache_capture157 inaccessible.
        # This catches the original Page Fault even on a mapped host buffer.
        self.run_extra(''' mov DWORD PTR [case_no],14
 mov BYTE PTR [sh_menu],0
 mov BYTE PTR [comp_ready],0
 mov BYTE PTR [gfx_active],0
 mov BYTE PTR [comp_dirty],0
 mov BYTE PTR [sm_cache_valid157],0
 mov BYTE PTR [wm_switch_active154],0
 mov DWORD PTR [wm_drag],0
 mov DWORD PTR [wm_resize_id],0
 mov DWORD PTR [app_menu_owner],0
 mov DWORD PTR [wm_system_menu],0
 mov BYTE PTR [console_menu],0
 lea rdi,[COMP_DESK+SM155_Y*1600]
 and rdi,-4096
 mov esi,4096
 xor edx,edx
 mov eax,10
 syscall
 test rax,rax
 jne fail
 mov eax,10
 mov ebx,580
 call sh_click155
 jnc fail
 cmp BYTE PTR [sh_menu],1
 jne fail
 cmp BYTE PTR [sm_cache_valid157],0
 jne fail
 cmp BYTE PTR [comp_dirty],1
 jne fail
 hover 90,325
 check sm_sub155,1
 call sm_close_only157
 cmp BYTE PTR [sh_menu],0
 jne fail
 /* Stale ready flags / direct fast paint cannot bypass the mapping guard. */
 mov BYTE PTR [sm_cache_valid157],1
 mov BYTE PTR [comp_dirty],0
 call sm_request157
 cmp BYTE PTR [comp_dirty],1
 jne fail
 call sm_fast_paint157
 cmp BYTE PTR [sm_cache_valid157],0
 jne fail
 lea rdi,[COMP_DESK+SM155_Y*1600]
 and rdi,-4096
 mov esi,4096
 mov edx,3
 mov eax,10
 syscall
 test rax,rax
 jne fail
 mov BYTE PTR [comp_ready],1
 mov BYTE PTR [gfx_active],1
 mov BYTE PTR [comp_dirty],0
 mov eax,10
 mov ebx,580
 call sh_click155
 jnc fail
 cmp BYTE PTR [comp_dirty],4
 jne fail
 cmp BYTE PTR [sm_cache_valid157],1
 jne fail
 call sm_fast_paint157
 check sm_fast_frames157,1
''')

    def test_menu_cache_and_dirty_priority(self):
        self.run_extra(''' mov DWORD PTR [case_no],11
 call comp_target
 xor eax,eax
 xor ebx,ebx
 mov ecx,800
 mov esi,600
 mov dx,0x1234
 call gfx_fillrect
 mov BYTE PTR [sh_menu],0
 mov BYTE PTR [comp_dirty],0
 mov BYTE PTR [wm_switch_active154],0
 mov DWORD PTR [wm_drag],0
 mov DWORD PTR [wm_resize_id],0
 mov DWORD PTR [app_menu_owner],0
 mov DWORD PTR [wm_system_menu],0
 mov BYTE PTR [console_menu],0
 mov eax,10
 mov ebx,580
 call sh_click155
 jnc fail
 cmp BYTE PTR [comp_dirty],4
 jne fail
 cmp BYTE PTR [sm_cache_valid157],1
 jne fail
 mov BYTE PTR [comp_dirty],0
 call sm_fast_paint157
 check sm_fast_frames157,1
 cmp WORD PTR [COMP_DESK+320*1600+40*2],0x1234
 je fail
 hover 90,325
 cmp BYTE PTR [comp_dirty],4
 jne fail
 mov BYTE PTR [comp_dirty],0
 call sm_fast_paint157
 check sm_fast_frames157,2
 check sm_sub155,1
 /* Changing the branch erases the prior submenu from the cached background. */
 hover 90,475
 mov BYTE PTR [comp_dirty],0
 call sm_fast_paint157
 cmp WORD PTR [COMP_DESK+325*1600+250*2],0x1234
 jne fail
 /* Pixels outside the cache/overlay region must remain unchanged. */
 cmp WORD PTR [COMP_DESK+320*1600+700*2],0x1234
 jne fail
 call sm_close_only157
 cmp BYTE PTR [comp_dirty],4
 jne fail
 mov BYTE PTR [comp_dirty],0
 call sm_fast_paint157
 cmp WORD PTR [COMP_DESK+320*1600+40*2],0x1234
 jne fail
 cmp BYTE PTR [sm_cache_valid157],0
 jne fail
 /* Competing work and drag must not be hidden by a fast menu request. */
 mov BYTE PTR [sm_cache_valid157],1
 mov BYTE PTR [comp_dirty],3
 call sm_request157
 cmp BYTE PTR [comp_dirty],1
 jne fail
 mov BYTE PTR [comp_dirty],0
 mov DWORD PTR [wm_drag],4
 call sm_request157
 cmp BYTE PTR [comp_dirty],1
 jne fail
 cmp WORD PTR [guard],0xa55a
 jne fail
''')

    def test_icon_cache_brand_and_clipping(self):
        self.run_extra(''' mov DWORD PTR [case_no],12
 call comp_target
 xor eax,eax
 xor ebx,ebx
 mov ecx,800
 mov esi,600
 mov dx,0x1234
 call gfx_fillrect
 mov BYTE PTR [COMP_ICONS_READY157],1
 mov WORD PTR [COMP_ICON16_157],0xf800
 mov WORD PTR [COMP_ICON16_157+2],0xf81f
 mov WORD PTR [COMP_ICON32_157],0x07e0
 mov WORD PTR [COMP_ICON32_157+2],0xf81f
 mov WORD PTR [COMP_ICON32_157+64],0xffe0
 mov eax,10
 mov ebx,10
 xor edx,edx
 mov ecx,1
 call sm_icon155
 cmp WORD PTR [COMP_DESK+10*1600+20],0xf800
 jne fail
 cmp WORD PTR [COMP_DESK+10*1600+22],0x1234
 jne fail
 mov eax,30
 mov ebx,10
 xor edx,edx
 mov ecx,2
 call sm_icon155
 cmp WORD PTR [COMP_DESK+10*1600+60],0x07e0
 jne fail
 cmp WORD PTR [COMP_DESK+10*1600+62],0x1234
 jne fail
 cmp WORD PTR [COMP_DESK+11*1600+60],0xffe0
 jne fail
 /* Bottom-right clip, no write past the screen. */
 mov eax,799
 mov ebx,599
 xor edx,edx
 mov ecx,2
 call sm_icon155
 cmp WORD PTR [COMP_DESK+959998],0x07e0
 jne fail
 mov BYTE PTR [COMP_BRAND_READY157],1
 mov BYTE PTR [COMP_BRAND157],255
 mov BYTE PTR [COMP_BRAND157+1],128
 call sh_brand155
 cmp WORD PTR [COMP_DESK+(SM155_Y+6)*1600+(SM155_X+4)*2],0xffe0
 jne fail
 movzx eax,WORD PTR [COMP_DESK+(SM155_Y+6)*1600+(SM155_X+5)*2]
 cmp eax,0xffe0
 je fail
 cmp eax,WIN95_ACTIVE_TITLE
 je fail
 cmp WORD PTR [COMP_DESK+(SM155_Y+6)*1600+(SM155_X+6)*2],WIN95_ACTIVE_TITLE
 jne fail
 cmp WORD PTR [guard],0xa55a
 jne fail
''')

    def test_focus_cache_size_and_occlusion(self):
        self.run_extra(''' mov DWORD PTR [case_no],13
 call comp_target
 /* A third inactive surface is reused as focus changes from 2 to 3. */
 mov BYTE PTR [comp_valid],1
 mov DWORD PTR [comp_focus],2
 mov DWORD PTR [wm_focus],3
 mov DWORD PTR [comp_render_count],0
 mov eax,1
 call comp_window
 check comp_render_count,0
 mov DWORD PTR [wm_focus],1
 mov eax,1
 call comp_window
 check comp_render_count,1
 mov DWORD PTR [wm_focus],2
 mov eax,1
 call comp_window
 check comp_render_count,2
 mov DWORD PTR [wm_focus],3
 mov eax,1
 call comp_window
 check comp_render_count,2
 /* Small slots 4/5 coexist. Slot 8 collides with 4. */
 mov eax,4
 call comp_window
 mov eax,5
 call comp_window
 mov eax,4
 call comp_window
 check comp_extra_slots157,4
 check comp_extra_slots157+4,5
 mov eax,8
 call comp_window
 check comp_extra_slots157,8
 cmp BYTE PTR [comp_valid+3],0
 jne fail
 /* Large surface invalidates every small slot, then yields on next small. */
 mov eax,8
 call wm_toggle_max
 mov eax,8
 call comp_window
 check comp_extra_large157,8
 check comp_extra_slots157,0
 check comp_extra_slots157+4,0
 cmp BYTE PTR [comp_valid+4],0
 jne fail
 mov eax,4
 call comp_window
 check comp_extra_large157,0
 check comp_extra_slots157,4
 cmp BYTE PTR [comp_valid+7],0
 jne fail
 /* Covered window is skipped only with no drag. */
 mov DWORD PTR [wm_focus],8
 mov DWORD PTR [wm_drag],0
 mov eax,4
 call wm_covered157
 jnc fail
 mov DWORD PTR [wm_drag],8
 mov eax,4
 call wm_covered157
 jc fail
 cmp WORD PTR [guard],0xa55a
 jne fail
''')


if __name__=='__main__': unittest.main()
