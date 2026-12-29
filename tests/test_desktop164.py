"""Stage 164: real CMD model, caption policy and local raster/hit tests."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import subprocess, tempfile, shutil, unittest, platform
from test_wdm153 import DesktopPolicy
ROOT=Path(__file__).resolve().parents[1]
class Desktop164(unittest.TestCase):
 @unittest.skipUnless(shutil.which('gcc'),'gcc required')
 def test_dos_drive_and_streaming(self):
  with tempfile.TemporaryDirectory() as d:
   exe=Path(d)/'dos164'
   subprocess.run(['gcc','-no-pie','-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-unused-variable','-Wno-misleading-indentation',str(ROOT/'src/tests/dos164_host.c'),'-o',str(exe)],check=True)
   subprocess.run([str(exe)],check=True)
 @unittest.skipUnless(shutil.which('cc'),'C compiler needed')
 def test_title_only_geometry(self):
  DesktopPolicy.setUpClass()
  try:
   t=DesktopPolicy()
   for i in (1,2,3,4,12):
    q=t.request(5,w=420,h=300,a=-600,b=-600,c=158,d=26,flags=10,id=i)
    self.assertEqual((q.rw,q.rh),(158,26))
    t.request(2,x=100,y=8,w=158,h=26,flags=0)
    q=t.request(3,w=158,h=26,flags=0)
    self.assertEqual((q.rw,q.rh),(800,566))
  finally:DesktopPolicy.tearDownClass()
 @unittest.skipUnless(platform.system()=='Linux' and platform.machine()=='x86_64' and shutil.which('as') and shutil.which('ld'),'GNU x86 tools required')
 def test_system_menu_and_console_pixels(self):
  from test_desktop158 import source158
  from test_desktop155 import gas155,stage30
  s=source158(shell=True)
  wm=ROOT/'src/kernel/wm';z=(wm/'shell30.asm').read_text();p=(wm/'panel159.asm').read_text()
  code=z[z.index('wm_system_draw:'):z.index('%ifdef SHELL54\n; Menu rectangle')]
  code+='\nwm_system_x dd 100\nwm_system_y dd 90\nwm_system_hover164_row dd -1\nwm_system_labels164 dd wm_sys_restore,wm_sys_min,wm_sys_max,wm_sys_close\nwm_sys_restore db "Restore",0\nwm_sys_min db "Minimize",0\nwm_sys_max db "Maximize",0\nwm_sys_close db "Close",0\nwm_sys_short164 db "ALT + F4",0\n'
  code+='\nDOS_CELL164 equ 7\n'+p[p.index('dos_text164:'):p.index('mixer_draw190:')]+ '\ndos_sample164 db "A",0\n'
  s+='\n'+gas155(stage30(code,shell=True))
  t=r'''
 mov DWORD PTR [case_no],101
 call comp_target
 mov DWORD PTR [wm_system_menu],2
 mov DWORD PTR [comp_ready],1
 mov BYTE PTR [comp_dirty],0
 mov DWORD PTR [gfx_cursor_x],110
 mov DWORD PTR [gfx_cursor_y],152
 call wm_system_hover164
 check wm_system_hover164_row,3
 call wm_system_draw
 mov DWORD PTR [case_no],103
 cmp WORD PTR [COMP_DESK+152*1600+101*2],0x0010
 jne fail
 mov DWORD PTR [case_no],104
 cmp WORD PTR [COMP_DESK+152*1600+278*2],0x0010
 jne fail
 mov DWORD PTR [case_no],105
 cmp WORD PTR [COMP_DESK+116*1600+104*2],0xc618
 jne fail
 mov DWORD PTR [case_no],102
 mov eax,300
 mov ebx,300
 mov ecx,8
 mov esi,9
 xor edx,edx
 call gfx_fillrect
 mov esi,OFFSET FLAT:dos_sample164
 mov dx,0xffff
 call dos_text164
 # A bottom row is nonblank, and its rightmost column is used.
 cmp WORD PTR [COMP_DESK+307*1600+305*2],0xffff
 jne fail
 cmp WORD PTR [COMP_DESK+308*1600+305*2],0
 jne fail
'''
  s=s.replace(' xor edi,edi\n jmp quit\nfail: mov edi,[case_no]',t+'\n xor edi,edi\n jmp quit\nfail: mov edi,[case_no]')
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);(p/'t.s').write_text(s)
   subprocess.run(['as','--64',str(p/'t.s'),'-o',str(p/'t.o')],check=True)
   subprocess.run(['ld','-m','elf_x86_64',str(p/'t.o'),'-o',str(p/'t')],check=True)
   r=subprocess.run([str(p/'t')],timeout=10,capture_output=True);self.assertEqual(r.returncode,0,f'host case {r.returncode}')
