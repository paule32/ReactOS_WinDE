"""Stage 165: real GUI CMD mask handling and control layout/hit testing."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform, shutil, subprocess, tempfile, unittest
ROOT=Path(__file__).resolve().parents[1]
class Desktop165(unittest.TestCase):
 @unittest.skipUnless(shutil.which('gcc'),'gcc required')
 def test_dos_masks(self):
  with tempfile.TemporaryDirectory() as d:
   exe=Path(d)/'dos165'
   subprocess.run(['gcc','-no-pie','-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-unused-variable','-Wno-misleading-indentation',str(ROOT/'src/tests/dos165_host.c'),'-o',str(exe)],check=True)
   subprocess.run([str(exe)],check=True)
 @unittest.skipUnless(platform.system()=='Linux' and platform.machine()=='x86_64' and shutil.which('as') and shutil.which('ld'),'GNU x86 tools required')
 def test_compact_controls(self):
  from test_desktop158 import source158
  s=source158(shell=True)
  t=r'''
 mov DWORD PTR [case_no],111
 call comp_target
 mov DWORD PTR [d158_checks],0
 mov BYTE PTR [d158_radio],0
 call dlg_extra_draw158
 # Radio/checkbox pixels use the new left inset. First checkbox Y unchanged.
 cmp WORD PTR [COMP_DESK+168*1600+217*2],0x8410
 jne fail
 cmp WORD PTR [COMP_DESK+168*1600+214*2],0xffff
 jne fail
 cmp WORD PTR [COMP_DESK+185*1600+217*2],0x8410
 jne fail
 cmp WORD PTR [COMP_DESK+202*1600+217*2],0x8410
 jne fail
 mov DWORD PTR [case_no],112
 mov eax,2
 call wm_get
 jc fail
 mov DWORD PTR [edi+WM_X],50
 mov DWORD PTR [edi+WM_Y],60
 mov DWORD PTR [edi+WM_W],380
 mov DWORD PTR [edi+WM_H],300
 mov DWORD PTR [gfx_cursor_x],267
 mov DWORD PTR [gfx_cursor_y],141
 call dlg_extra_click158
 jnc fail
 cmp BYTE PTR [d158_radio],0
 jne fail
 mov DWORD PTR [gfx_cursor_y],162
 call dlg_extra_click158
 jnc fail
 cmp BYTE PTR [d158_radio],1
 jne fail
 mov DWORD PTR [gfx_cursor_y],226
 call dlg_extra_click158
 jnc fail
 check d158_checks,1
 mov DWORD PTR [gfx_cursor_y],243
 call dlg_extra_click158
 jnc fail
 check d158_checks,3
 mov DWORD PTR [gfx_cursor_y],260
 call dlg_extra_click158
 jnc fail
 check d158_checks,7
 mov DWORD PTR [gfx_cursor_y],277
 call dlg_extra_click158
 jc fail
 check d158_checks,7
'''
  s=s.replace(' xor edi,edi\n jmp quit\nfail: mov edi,[case_no]',t+'\n xor edi,edi\n jmp quit\nfail: mov edi,[case_no]')
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);(p/'t.s').write_text(s)
   subprocess.run(['as','--64',str(p/'t.s'),'-o',str(p/'t.o')],check=True)
   subprocess.run(['ld','-m','elf_x86_64',str(p/'t.o'),'-o',str(p/'t')],check=True)
   r=subprocess.run([str(p/'t')],timeout=10,capture_output=True);self.assertEqual(r.returncode,0,f'host case {r.returncode}')
