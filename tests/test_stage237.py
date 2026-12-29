"""Stage 237: model, real x86 icon and list instructions, canonical ICO resources."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform, shutil, struct, subprocess, tempfile, unittest
from unittest.mock import patch
from test_desktop155 import gas155, WM, ROOT
from test_desktop158 import source158
from test_desktop167 import Desktop167
from tools.build_start_icons155 import NAMES, pixels
from tools.desktop_assets156 import stage_iso_assets, ico_pixels

class Stage237Model(unittest.TestCase):
    @unittest.skipUnless(shutil.which('gcc'),'gcc required')
    def test_font_index_scroll(self):
        with tempfile.TemporaryDirectory() as d:
            exe=Path(d)/'font'
            subprocess.run(['gcc','-no-pie','-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-unused-variable',str(ROOT/'src/tests/font237_host.c'),str(ROOT/'src/native/ttf.c'),str(ROOT/'src/native/raster.c'),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True)
    def test_canonical_ico_and_fallbacks(self):
        from PIL import Image
        with tempfile.TemporaryDirectory() as d,patch.dict('os.environ',{'REDE_FONT_DIR':'','REDE_START_ICON_DIR':''}):
            root=Path(d)/'src'; tree=Path(d)/'iso'; (root/'data/icons').mkdir(parents=True)
            shutil.copytree(ROOT/'assets/start155',root/'assets/start155')
            p=root/'data/icons/PC.ICO'
            Image.new('RGBA',(32,32),(255,0,0,255)).save(p,sizes=[(16,16),(32,32)])
            # Canonical PC wins over both the old name and role manifest.
            q=root/'data/icons/shutdown.ico'
            Image.new('RGBA',(32,32),(0,255,0,255)).save(q,sizes=[(16,16),(32,32)])
            (q.parent/'icons.json').write_text('{"shutdown":"shutdown.ico"}')
            self.assertEqual(stage_iso_assets(tree,root),(0,2))
            dest=tree/'WIN32/ICONS'
            self.assertEqual((dest/'pc.ico').read_bytes(),p.read_bytes())
            for size in (16,32):
                raw=(dest/f'desktop{size}.rgb').read_bytes()
                self.assertEqual(struct.unpack_from('<H',raw,4+NAMES.index('shutdown')*size*size*2)[0],0xf800)
            for role,name in (('find','glass.ico'),('font','font.ico'),('recycle','rbin.ico')):
                self.assertEqual(list(ico_pixels(dest/name,16)),list(pixels(root/'assets/start155'/f'{role}.bmp')))

@unittest.skipUnless(platform.system()=='Linux' and platform.machine()=='x86_64' and shutil.which('as') and shutil.which('ld'),'GNU x86 tools required')
class Stage237Instructions(unittest.TestCase):
    def source(self):
        s=source158(shell=True)
        for name in ('sm_desktop_cell155','desktop_icons155','desktop_shortcut155'):
            s=s.replace(name,name+'_legacy')
        desk=(WM/'desktopicons237.asm').read_text().replace('call sm_action155','call mock_action237')
        font=(WM/'fontlist237.asm').read_text()
        code=gas155('PN_LINES equ 228\nPN_SELECTED equ 48\nPN_MODE equ 24\n'+desk+'\n'+font)
        code=code.replace('mov edi,COMP_CURSOR_ROW','mov edi,OFFSET FLAT:COMP_CURSOR_ROW').replace('mov esi,COMP_CURSOR_ROW','mov esi,OFFSET FLAT:COMP_CURSOR_ROW').replace('add edx,sm_icons155','add edx,OFFSET FLAT:sm_icons155').replace('add edx,COMP_ICON32_157','add edx,OFFSET FLAT:COMP_ICON32_157')
        s=s.replace('panel_call159: ret','''panel_call159:
 cmp eax,2
 jne view237
 mov [last_action237],ecx
 mov [last_value237],edx
view237:
 mov eax,OFFSET FLAT:font_snapshot237
 ret''')
        s+='\n.section .host155,"awx",@progbits\n'+code+'''
mock_action237:
 mov [desk_action237],eax
 inc DWORD PTR [desk_launches237]
 ret
.balign 4
COMP_CURSOR_ROW: .zero 1600
desktop_icon_capture: .byte 0
.balign 4
last_action237: .long 0
last_value237: .long 0
desk_action237: .long 0
desk_launches237: .long 0
panel_req159: .zero 20
font_snapshot237: .zero 15672
'''
        return s
    def run_asm(self,body):
        Desktop167.run_asm(self,self.source(),body)
    def test_icon_drag_cancel_blend_and_launch(self):
        self.run_asm(r'''
 mov DWORD PTR [case_no],237
 call comp_target
 mov BYTE PTR [comp_dirty],0
 mov DWORD PTR [gfx_cursor_x],160
 mov DWORD PTR [gfx_cursor_y],110
 call desktop_shortcut155
 jnc fail
 check desk_id237,3
 cmp BYTE PTR [desktop_icon_capture],1
 jne fail
 cmp BYTE PTR [comp_dirty],10
 jne fail
 # Blend source red with blue selection on original icon; transparent skip.
 mov BYTE PTR [COMP_ICONS_READY157],1
 mov WORD PTR [COMP_ICON32_157+17*2048],0xf800
 mov WORD PTR [COMP_ICON32_157+17*2048+2],0xf81f
 mov WORD PTR [COMP_DESK+102*1600+152*2],0xf800
 mov WORD PTR [COMP_DESK+102*1600+153*2],0x1234
 mov esi,OFFSET FLAT:COMP_DESK+102*1600
 mov edx,102
 call desk_row237
 jnc fail
 cmp WORD PTR [COMP_CURSOR_ROW+152*2],0x7808
 jne fail
 cmp WORD PTR [COMP_CURSOR_ROW+153*2],0x1234
 jne fail
 cmp WORD PTR [COMP_DESK+102*1600+152*2],0xf800
 jne fail
 # Capture movement leaves original stored coordinates unchanged.
 mov DWORD PTR [gfx_cursor_x],799
 mov DWORD PTR [gfx_cursor_y],599
 mov DWORD PTR [event+12],1
 mov edi,OFFSET FLAT:event
 call desk_capture_event237
 jnc fail
 check desk_x237,696
 check desk_y237,500
 check desk_positions237+24,116
 check desk_positions237+28,102
 mov DWORD PTR [case_no],238
 mov DWORD PTR [event+8],27
 mov DWORD PTR [event+12],0
 call desk_key237
 jnc fail
 cmp BYTE PTR [desktop_icon_capture],0
 jne fail
 cmp BYTE PTR [desk_cancel237],1
 jne fail
 mov DWORD PTR [event+12],1
 call desk_capture_event237
 jnc fail
 mov DWORD PTR [event+12],0
 call desk_capture_event237
 jnc fail
 check desk_positions237+24,116
 check desk_positions237+28,102
 cmp BYTE PTR [desk_cancel237],0
 jne fail
 # Drop commits the final release position, not the last move event.
 mov DWORD PTR [case_no],239
 mov DWORD PTR [gfx_cursor_x],160
 mov DWORD PTR [gfx_cursor_y],110
 call desktop_shortcut155
 jnc fail
 mov DWORD PTR [gfx_cursor_x],400
 mov DWORD PTR [gfx_cursor_y],250
 call desk_capture_event237
 jnc fail
 check desk_positions237+24,356
 check desk_positions237+28,242
 check desk_launches237,0
 # Two no-motion clicks open Network Settings (action 3), not legacy info.
 mov DWORD PTR [case_no],240
 mov DWORD PTR [gfx_cursor_x],40
 mov DWORD PTR [gfx_cursor_y],110
 mov DWORD PTR [timer_ticks],1000
 call desktop_shortcut155
 jnc fail
 call desk_capture_event237
 jnc fail
 add DWORD PTR [timer_ticks],10
 call desktop_shortcut155
 jnc fail
 call desk_capture_event237
 jnc fail
 check desk_action237,3
 check desk_launches237,1
 # Recycle Bin after relocation still launches its own window.
 mov DWORD PTR [gfx_cursor_x],400
 mov DWORD PTR [gfx_cursor_y],250
 add DWORD PTR [timer_ticks],100
 call desktop_shortcut155
 jnc fail
 call desk_capture_event237
 jnc fail
 add DWORD PTR [timer_ticks],10
 call desktop_shortcut155
 jnc fail
 call desk_capture_event237
 jnc fail
 check desk_action237,9
 check desk_launches237,2
 call desktop_remove_fixture237
 mov eax,1
 call wm_get
 jnc fail
''')
    def test_list_raster_and_scrollbar(self):
        self.run_asm(r'''
 mov DWORD PTR [case_no],241
 call comp_target
 mov DWORD PTR [gfx_width],440
 mov DWORD PTR [gfx_height],360
 mov edi,OFFSET FLAT:font_snapshot237
 mov DWORD PTR [edi+FONT_ROWS237],12
 mov DWORD PTR [edi+FONT_TOTAL237],40
 mov DWORD PTR [edi+FONT_VISIBLE237],12
 mov DWORD PTR [edi+PN_SELECTED],0
 mov BYTE PTR [edi+PN_LINES],65
 mov BYTE PTR [COMP_ICONS_READY157],1
 mov WORD PTR [COMP_ICON16_157+9*512],0xf800
 call font_list_draw237
 cmp WORD PTR [COMP_DESK+51*1600+12*2],0xf800
 jne fail
 cmp WORD PTR [COMP_DESK+52*1600+40*2],WIN95_ACTIVE_TITLE
 jne fail
 cmp WORD PTR [COMP_DESK+69*1600+40*2],WIN95_HIGHLIGHT
 jne fail
 cmp WORD PTR [COMP_DESK+100*1600+420*2],WIN95_LIGHT
 je bar_ok237
 cmp WORD PTR [COMP_DESK+100*1600+420*2],WIN95_FACE
 jne fail
bar_ok237:
 mov DWORD PTR [case_no],242
 mov DWORD PTR [wm_windows+3*WM_SIZE+WM_LIVE],1
 mov DWORD PTR [wm_windows+3*WM_SIZE+WM_W],440
 mov DWORD PTR [wm_windows+3*WM_SIZE+WM_H],360
 mov ebp,4
 mov esi,420
 mov ebx,260
 mov edi,OFFSET FLAT:font_snapshot237
 call font_click237
 check last_action237,30
 check last_value237,1
 # Real thumb geometry and captured movement; the panel boundary is mocked.
 mov DWORD PTR [case_no],243
 mov ebx,70
 call font_click237
 check font_capture237,4
 mov DWORD PTR [wm_windows+3*WM_SIZE+WM_Y],100
 mov DWORD PTR [gfx_cursor_y],500
 mov BYTE PTR [sm_window_kind155+3],8
 mov DWORD PTR [event+12],1
 mov edi,OFFSET FLAT:event
 call font_capture_event237
 jnc fail
 check last_value237,28
 mov DWORD PTR [event+12],0
 call font_capture_event237
 jnc fail
 check font_capture237,0
''')

if __name__=='__main__': unittest.main()
