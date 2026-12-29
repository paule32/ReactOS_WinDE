"""Run actual scrollbar geometry, pixels and editor mouse dispatch in the x86 host bridge."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform, shutil, subprocess, tempfile, unittest
from test_desktop158 import source158

@unittest.skipUnless(platform.system()=='Linux' and platform.machine()=='x86_64' and shutil.which('as') and shutil.which('ld'), 'GNU x86 tools required')
class Desktop162(unittest.TestCase):
    def test_arrow_raster_and_mouse(self):
        s=source158(shell=True)
        s=s.replace('ed_call158:\nmov eax,OFFSET FLAT:ed_fake158\nret', '''ed_call158:
 cmp eax,9
 jne mock_done162
 inc DWORD PTR [mock_calls162]
 test edx,edx
 jnz mock_horizontal162
 mov [ed_fake158+ED_FIRST161],ecx
 jmp mock_done162
mock_horizontal162:
 mov [ed_fake158+ED_LEFT161],ecx
mock_done162:
 mov eax,OFFSET FLAT:ed_fake158
 ret
mock_calls162: .long 0
mock_event162: .zero 16
''')
        t='''
 mov DWORD PTR [case_no],91
 mov eax,170
 mov ebx,100
 mov ecx,10
 mov edx,45
 call ed_scroll_geometry162
 jc fail
 cmp eax,14
 jne fail
 cmp ecx,128
 jne fail
 cmp edx,64
 jne fail
 mov eax,35
 call ed_scroll_geometry162
 jnc fail
 call comp_target
 mov ebp,4
 mov edi,OFFSET FLAT:ed_fake158
 mov BYTE PTR [ed_bars161+3],3
 mov DWORD PTR [ed_rows158],10
 mov DWORD PTR [ed_cols158],20
 mov DWORD PTR [edi+ED_TOTALROWS161],100
 mov DWORD PTR [edi+ED_TOTALCOLS161],100
 mov DWORD PTR [edi+ED_FIRST161],45
 mov DWORD PTR [edi+ED_LEFT161],40
 call ed_scroll_draw161
 mov DWORD PTR [case_no],92
 # Arrow tips and bases are black on the light face.
 cmp WORD PTR [COMP_DESK+51*1600+786*2],0
 jne fail
 cmp WORD PTR [COMP_DESK+54*1600+783*2],0
 jne fail
 cmp WORD PTR [COMP_DESK+557*1600+786*2],0
 jne fail
 cmp WORD PTR [COMP_DESK+571*1600+12*2],0
 jne fail
 cmp WORD PTR [COMP_DESK+571*1600+772*2],0
 jne fail
 mov DWORD PTR [case_no],93
 mov eax,4
 imul edi,eax,WM_SIZE
 add edi,OFFSET FLAT:wm_windows-WM_SIZE
 mov DWORD PTR [edi+WM_LIVE],1
 mov DWORD PTR [edi+WM_X],50
 mov DWORD PTR [edi+WM_Y],60
 mov DWORD PTR [edi+WM_W],400
 mov DWORD PTR [edi+WM_H],300
 mov DWORD PTR [wm_focus],4
 mov BYTE PTR [sm_window_kind155+3],1
 mov DWORD PTR [ed_views161+12],OFFSET FLAT:ed_fake158
 mov DWORD PTR [ed_grid161+12],0xa0014
 mov BYTE PTR [comp_ready],1
 mov DWORD PTR [wm_button],0
 mov DWORD PTR [wm_system_menu],0
 mov BYTE PTR [console_menu],0
 mov DWORD PTR [app_menu_owner],0
 mov DWORD PTR [sh_hidden],0
 mov BYTE PTR [sh_menu],0
 mov BYTE PTR [wm_switch_active154],0
 mov DWORD PTR [ed_capture161],0
 mov DWORD PTR [gfx_cursor_x],436
 mov DWORD PTR [gfx_cursor_y],114
 mov DWORD PTR [mock_event162+12],1
 mov edi,OFFSET FLAT:mock_event162
 call ed_mouse161
 jnc fail
 check mock_calls162,1
 check ed_fake158+ED_FIRST161,44
 # Held button does not repeat; release does not scroll again.
 call ed_mouse161
 check mock_calls162,1
 mov DWORD PTR [mock_event162+12],0
 call ed_mouse161
 check ed_capture161,0
 check mock_calls162,1
 mov DWORD PTR [case_no],94
 mov DWORD PTR [gfx_cursor_y],317
 mov DWORD PTR [mock_event162+12],1
 call ed_mouse161
 check ed_fake158+ED_FIRST161,45
 mov DWORD PTR [mock_event162+12],0
 call ed_mouse161
 mov DWORD PTR [gfx_cursor_x],64
 mov DWORD PTR [gfx_cursor_y],330
 mov DWORD PTR [mock_event162+12],1
 call ed_mouse161
 check ed_fake158+ED_LEFT161,39
 mov DWORD PTR [mock_event162+12],0
 call ed_mouse161
 mov DWORD PTR [gfx_cursor_x],422
 mov DWORD PTR [mock_event162+12],1
 call ed_mouse161
 check ed_fake158+ED_LEFT161,40
 mov DWORD PTR [mock_event162+12],0
 call ed_mouse161
 mov DWORD PTR [case_no],95
 mov DWORD PTR [ed_fake158+ED_LEFT161],80
 mov DWORD PTR [mock_event162+12],1
 call ed_mouse161
 check ed_fake158+ED_LEFT161,80
 check mock_calls162,4
 mov DWORD PTR [mock_event162+12],0
 call ed_mouse161
 mov DWORD PTR [ed_fake158+ED_FIRST161],0
 mov DWORD PTR [gfx_cursor_x],436
 mov DWORD PTR [gfx_cursor_y],114
 mov DWORD PTR [mock_event162+12],1
 call ed_mouse161
 check ed_fake158+ED_FIRST161,0
 check mock_calls162,4
 mov DWORD PTR [mock_event162+12],0
 call ed_mouse161
 mov DWORD PTR [case_no],96
 # Thumb press at offset 5: no jump. Drag to lower endpoint.
 mov DWORD PTR [ed_fake158+ED_FIRST161],45
 mov DWORD PTR [gfx_cursor_y],211
 mov DWORD PTR [mock_event162+12],1
 call ed_mouse161
 check mock_calls162,4
 check ed_grab162,5
 mov DWORD PTR [gfx_cursor_y],297
 call ed_mouse161
 check ed_fake158+ED_FIRST161,90
 check mock_calls162,5
 mov DWORD PTR [mock_event162+12],0
 call ed_mouse161
 # No overflow: draw no arrows or track.
 mov DWORD PTR [case_no],97
 call comp_target
 mov edi,OFFSET FLAT:COMP_DESK
 mov ecx,240000
 mov eax,0x12341234
 rep stosd
 mov ebp,4
 mov edi,OFFSET FLAT:ed_fake158
 mov BYTE PTR [ed_bars161+3],0
 call ed_scroll_draw161
 mov edi,OFFSET FLAT:COMP_DESK
 mov ecx,240000
 mov eax,0x12341234
 repe scasd
 jne fail
''' 
        s=s.replace(' xor edi,edi\n jmp quit\nfail: mov edi,[case_no]',t+'\n xor edi,edi\n jmp quit\nfail: mov edi,[case_no]')
        with tempfile.TemporaryDirectory() as d:
            p=Path(d); (p/'test.s').write_text(s)
            subprocess.run(['as','--64',str(p/'test.s'),'-o',str(p/'test.o')],check=True)
            subprocess.run(['ld','-m','elf_x86_64',str(p/'test.o'),'-o',str(p/'test')],check=True)
            r=subprocess.run([str(p/'test')],capture_output=True,timeout=10)
            self.assertEqual(r.returncode,0,f'host case {r.returncode}; stderr {r.stderr!r}')
if __name__=='__main__':unittest.main()
