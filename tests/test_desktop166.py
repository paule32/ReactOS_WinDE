"""Stage 166: real PE document model (mocked filesystem) and x86 painter."""
import _repo  # Set up project imports for direct test execution.
import platform, shutil, subprocess, tempfile, unittest
from pathlib import Path
from test_desktop158 import source158
ROOT=Path(__file__).resolve().parents[1]
class Dialog166(unittest.TestCase):
    @unittest.skipUnless(shutil.which('gcc'),'gcc required')
    def test_cached_dialog_and_drives(self):
        with tempfile.TemporaryDirectory() as d:
            exe=Path(d)/'dialog166'
            subprocess.run(['gcc','-no-pie','-std=c11','-O2','-Wall','-Wextra','-Werror','-Wno-misleading-indentation','-DREDE_SHELL54=1','-DREDE_TEXTUI_MODULE=1',str(ROOT/'src/tests/dialog166_host.c'),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True,timeout=10)
    @unittest.skipUnless(platform.system()=='Linux' and platform.machine()=='x86_64' and shutil.which('as') and shutil.which('ld'),'GNU x86 tools required')
    def test_nonmodal_window_and_raster(self):
        s=source158(shell=True)
        s=s.replace('ed_call158:\nmov eax,OFFSET FLAT:ed_fake158\nret', '''ed_call158:
 cmp eax,11
 jne mock166_done
 mov [ed_fake158+ED_DROWS166],ecx
mock166_done:
 mov eax,OFFSET FLAT:ed_fake158
 ret
''')
        t='''
 mov DWORD PTR [case_no],101
 mov eax,5
 call wm_destroy
 mov DWORD PTR [ed_views161+12],OFFSET FLAT:ed_fake158
 mov BYTE PTR [sm_window_kind155+3],1
 mov DWORD PTR [ed_fake158+ED_MODE158],2
 mov DWORD PTR [ed_fake158+ED_DROWS166],11
 mov DWORD PTR [ed_fake158+ED_DRIVE166],67
 mov DWORD PTR [ed_fake158+ED_DRIVES166],28
 mov DWORD PTR [ed_fake158+ED_DT166],30
 mov DWORD PTR [ed_fake158+ED_FT166],40
 mov DWORD PTR [ed_fake158+ED_DLIST166],0x00524944
 mov DWORD PTR [ed_fake158+ED_FLIST166],0x454c4946
 mov DWORD PTR [ed_fake158+ED_DNAME166],0x0057454e
 mov ebp,4
 mov eax,OFFSET FLAT:ed_fake158
 call ed_changed158
 cmp BYTE PTR [ed_child166+3],5
 jne fail
 check ed_owner158,0
 mov eax,5
 call ed_alias166
 jc fail
 cmp edx,4
 jne fail
 call wm_get
 jc fail
 check wm_focus,5
 mov DWORD PTR [edi+WM_X],120
 mov DWORD PTR [edi+WM_Y],110
 call comp_target
 mov DWORD PTR [gfx_width],440
 mov DWORD PTR [gfx_height],350
 mov BYTE PTR [comp_ready],1
 mov DWORD PTR [ed_hoverrow166+16],0
 mov ebp,5
 call ed_alias_draw166
 jnc fail
 mov DWORD PTR [case_no],102
 cmp WORD PTR [COMP_DESK+91*1600+100*2],WIN95_ACTIVE_TITLE
 jne fail
 cmp WORD PTR [COMP_DESK+94*1600+208*2],0
 jne fail
 mov DWORD PTR [case_no],105
 # With only C: and D:, wheel must never hide C: from the popup.
 mov DWORD PTR [ed_fake158+ED_DRIVES166],12
 mov DWORD PTR [ed_fake158+ED_DRIVE166],68
 mov BYTE PTR [ed_combo166+4],1
 mov BYTE PTR [ed_combo_top166+4],0
 mov DWORD PTR [gfx_cursor_x],200
 mov DWORD PTR [gfx_cursor_y],185
 mov eax,5
 mov ebp,-1
 call ed_dialog_wheel166
 jnc fail
 cmp BYTE PTR [ed_combo_top166+4],0
 jne fail
 # If there are many drives, clamp to the final full visible page.
 mov DWORD PTR [ed_fake158+ED_DRIVES166],0x03fffffc
 mov eax,5
 mov ebp,-127
 call ed_dialog_wheel166
 jnc fail
 cmp BYTE PTR [ed_combo_top166+4],11
 jne fail
 mov BYTE PTR [ed_combo166+4],0
 mov BYTE PTR [ed_combo_top166+4],0
 mov DWORD PTR [ed_fake158+ED_DRIVES166],28
 mov ebp,4
 mov DWORD PTR [case_no],103
 call comp_target
 mov edi,OFFSET FLAT:COMP_DESK
 mov eax,0x12341234
 mov ecx,240000
 rep stosd
 mov BYTE PTR [comp_ready],1
 mov BYTE PTR [gfx_active],1
 mov BYTE PTR [comp_dirty],0
 mov BYTE PTR [comp_valid+4],1
 mov DWORD PTR [comp_focus+16],5
 mov DWORD PTR [comp_extra_large157],5
 mov DWORD PTR [wm_focus],5
 mov BYTE PTR [app_menu_cache161],0
 mov BYTE PTR [app_menu_uncached161],0
 mov ebp,4
 mov eax,OFFSET FLAT:ed_fake158
 call ed_fast_name166
 jnc fail
 check ed_name_fast_frames166,1
 cmp WORD PTR [COMP_DESK+392*1600+600*2],0x1234
 jne fail
 cmp WORD PTR [COMP_DESK+399*1600+480*2],WIN95_HIGHLIGHT
 jne fail
 mov DWORD PTR [case_no],104
 mov ebp,4
 call ed_dialog_detach166
 cmp BYTE PTR [ed_child166+3],0
 jne fail
 cmp BYTE PTR [ed_parent166+4],0
 jne fail
 mov eax,5
 call wm_get
 jnc fail
 mov eax,4
 call wm_get
 jc fail
'''
        s=s.replace(' xor edi,edi\n jmp quit\nfail: mov edi,[case_no]',t+'\n xor edi,edi\n jmp quit\nfail: mov edi,[case_no]')
        with tempfile.TemporaryDirectory() as d:
            p=Path(d); (p/'t.s').write_text(s)
            subprocess.run(['as','--64',str(p/'t.s'),'-o',str(p/'t.o')],check=True)
            subprocess.run(['ld','-m','elf_x86_64',str(p/'t.o'),'-o',str(p/'t')],check=True)
            r=subprocess.run([str(p/'t')],capture_output=True,timeout=10)
            self.assertEqual(r.returncode,0,f'host case {r.returncode}; stderr {r.stderr!r}')
