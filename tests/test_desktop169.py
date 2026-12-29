"""Stage 169: real PE models, dirty pane raster, dispatch and ISO packaging."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform, shutil, subprocess, tempfile, unittest
from test_desktop155 import gas155, WM
from test_desktop158 import source158
from build_iso import stage_win32_apps
from tools.build_shell54 import NET_IMAGES232, NET_DIRS232
from tools.build_shell54 import GRAPH_APPS, GRAPH_IPCONFIG
ROOT=Path(__file__).resolve().parents[1]

class Stage169(unittest.TestCase):
 @unittest.skipUnless(shutil.which('gcc'),'gcc required')
 def test_models(self):
  for name in ('network169_console','explorer169'):
   with self.subTest(name=name), tempfile.TemporaryDirectory() as d:
    exe=Path(d)/name
    subprocess.run(['gcc','-no-pie','-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-unused-variable','-Wno-misleading-indentation',str(ROOT/'src/tests'/f'{name}_host.c'),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True,timeout=10)
 def test_global_dispatch(self):
  idle=(ROOT/'src/drivers/input/inputtest.asm').read_text()
  self.assertLess(idle.index('call wm_switch_key154'),idle.index('call ed_modal_key158'))
  self.assertLess(idle.index('call wm_switch_key154'),idle.index('call ed_alt_close158'))
  self.assertIn('call exp_fast169',idle)
  self.assertIn('jmp exp_mark169',(WM/'panel159.asm').read_text())
 def test_network_iso_layout(self):
  files={name:name.encode() for row in NET_IMAGES232.values() for name in row}
  files.update({internal:internal.encode() for internal,_,_,_ in GRAPH_APPS})
  files.update({n:n.encode() for n in ('PING.EXE','IPCONFIG.EXE','FTP.EXE')})
  files[GRAPH_IPCONFIG]=b'graph ipconfig'
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);stage_win32_apps(p,files)
   self.assertEqual((p/'WIN32/NET/IPCONFIG.EXE').read_bytes(),b'graph ipconfig')
   self.assertEqual((p/'DBASE/NET/IPCONFIG.EXE').read_bytes(),b'IPCONFIG.EXE')
   for n in ('PING.EXE','FTP.EXE'):
    self.assertEqual((p/'WIN32/NET'/n).read_bytes(),NET_IMAGES232[n][1].encode())
   self.assertFalse(files)
 @unittest.skipUnless(platform.system()=='Linux' and platform.machine()=='x86_64' and shutil.which('as') and shutil.which('ld'),'GNU x86 tools required')
 def test_dirty_rectangle(self):
  s=source158(shell=True)
  s=s.replace('panel_call159: ret','panel_call159: mov eax,OFFSET FLAT:snapshot169\n ret')
  s+='\n.section .host155,"awx",@progbits\n'+gas155('PN_LINES equ 228\nPN_AVAILABLE equ 32\n'+(WM/'apps168.asm').read_text()+'\n'+(WM/'explorer169.asm').read_text())+'\n.balign 4\nsnapshot169: .zero 5844\n'
  body=r''' 
 mov DWORD PTR [case_no],169
 call comp_target
 mov edi,OFFSET FLAT:COMP_DESK
 mov eax,0x12341234
 mov ecx,240000
 rep stosd
 mov eax,4
 mov edi,OFFSET FLAT:wm_windows+3*WM_SIZE
 mov DWORD PTR [edi+WM_LIVE],1
 mov DWORD PTR [edi+WM_X],64
 mov DWORD PTR [edi+WM_Y],64
 mov DWORD PTR [edi+WM_W],580
 mov DWORD PTR [edi+WM_H],400
 mov DWORD PTR [wm_focus],4
 mov BYTE PTR [sm_window_kind155+3],6
 mov DWORD PTR [sh_hidden],0
 mov BYTE PTR [comp_ready],1
 mov BYTE PTR [gfx_active],1
 mov BYTE PTR [comp_first],1
 mov BYTE PTR [sh_menu],0
 mov DWORD PTR [app_menu_owner],0
 mov DWORD PTR [wm_system_menu],0
 mov BYTE PTR [console_menu],0
 mov BYTE PTR [wm_switch_active154],0
 mov BYTE PTR [launch_modal160],0
 mov DWORD PTR [ed_owner158],0
 mov DWORD PTR [wm_drag],0
 mov DWORD PTR [wm_resize_id],0
 mov BYTE PTR [app_menu_cache161],0
 mov BYTE PTR [app_menu_uncached161],0
 mov BYTE PTR [comp_dirty],0
 mov eax,OFFSET FLAT:snapshot169
 mov DWORD PTR [eax+PN_AVAILABLE],1
 mov DWORD PTR [eax+EX_SPLIT168],176
 mov DWORD PTR [eax+EX_ROWS168],15
 mov DWORD PTR [eax+EX_TOTAL168],1
 mov DWORD PTR [eax+EX_TOTAL168+4],1
 mov DWORD PTR [eax+EX_SEL168],0
 mov DWORD PTR [eax+EX_SEL168+4],0xffffffff
 mov DWORD PTR [eax+EX_PANES168],0x00444952
 mov DWORD PTR [eax+EX_PANES168+96],16
 mov DWORD PTR [eax+EX_PANES168+EX_PANE168],0x454c4946
 mov ebp,4
 mov ecx,305
 call exp_mark169
 cmp BYTE PTR [comp_dirty],8
 jne fail
 cmp DWORD PTR [exp_pending169],1
 jne fail
 mov BYTE PTR [comp_dirty],0
 call exp_fast169
 cmp DWORD PTR [exp_fast_frames169],1
 jne fail
 cmp DWORD PTR [exp_pub_x0238],72
 jne fail
 cmp DWORD PTR [exp_pub_x1238],240
 jne fail
 cmp BYTE PTR [comp_only_cursor],3
 jne fail
 cmp DWORD PTR [comp_move_y0],130
 jne fail
 cmp DWORD PTR [comp_move_y1],426
 jne fail
 cmp WORD PTR [COMP_DESK+(64+78)*1600+(64+130)*2],WIN95_ACTIVE_TITLE
 jne fail
 # right pane, left heading, title, outside window untouched
 cmp WORD PTR [COMP_DESK+(64+78)*1600+(64+420)*2],0x1234
 jne fail
 cmp WORD PTR [COMP_DESK+(64+52)*1600+(64+130)*2],0x1234
 jne fail
 cmp WORD PTR [COMP_DESK+70*1600+200*2],0x1234
 jne fail
 mov eax,OFFSET FLAT:snapshot169
 mov ebp,4
 mov ecx,306
 call exp_mark169
 call exp_fast169
 cmp DWORD PTR [exp_fast_frames169],2
 jne fail
 cmp WORD PTR [COMP_DESK+(64+78)*1600+(64+420)*2],WIN95_HIGHLIGHT
 jne fail
 mov BYTE PTR [comp_dirty],0
 mov eax,OFFSET FLAT:snapshot169
 mov DWORD PTR [eax+PN_AVAILABLE],0
 mov ebp,4
 mov ecx,305
 call exp_mark169
 cmp BYTE PTR [comp_dirty],0
 jne fail
 mov DWORD PTR [eax+PN_AVAILABLE],1
 mov DWORD PTR [wm_focus],3
 call exp_mark169
 cmp BYTE PTR [comp_dirty],1
 jne fail
'''
  needle=' xor edi,edi\n jmp quit\nfail: mov edi,[case_no]'
  self.assertIn(needle,s);s=s.replace(needle,body+'\n'+needle)
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);(p/'t.s').write_text(s);subprocess.run(['as','--64',str(p/'t.s'),'-o',str(p/'t.o')],check=True);subprocess.run(['ld','-m','elf_x86_64',str(p/'t.o'),'-o',str(p/'t')],check=True)
   r=subprocess.run([str(p/'t')],capture_output=True,timeout=10);self.assertEqual(r.returncode,0,f'host case {r.returncode}: {r.stderr!r}')
if __name__=='__main__':unittest.main()
