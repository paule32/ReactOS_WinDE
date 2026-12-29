"""Stage 168 models, PE images, and actual RGB565 drawing instructions."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform, shutil, struct, subprocess, tempfile, unittest
from test_desktop155 import gas155, WM
from test_desktop158 import source158
ROOT=Path(__file__).resolve().parents[1]

@unittest.skipUnless(shutil.which('gcc'),'gcc required')
class Models168(unittest.TestCase):
 def model(self,name,extra=(),args=()):
  with tempfile.TemporaryDirectory() as d:
   exe=Path(d)/name
   subprocess.run(['gcc','-no-pie','-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-unused-variable','-Wno-misleading-indentation',str(ROOT/'src/tests'/f'{name}168_host.c'),*map(str,extra),'-o',str(exe)],check=True)
   subprocess.run([str(exe),*map(str,args)],check=True,timeout=15)
 def test_calculator(self):self.model('calculator')
 def test_explorer(self):self.model('explorer')
 def test_font_samples(self):
  f=Path('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf')
  if not f.exists():self.skipTest('DejaVu test font unavailable')
  self.model('font',[ROOT/'src/native/ttf.c',ROOT/'src/native/raster.c'],[f])
 def test_pe32_apps(self):
  for name in ('CALC','EXPLORER','FONTVIEW'):
   p=ROOT/'dist/shell54'/f'{name}.EXE'
   if not p.exists():self.skipTest('build_shell54.py required')
   b=p.read_bytes();off=struct.unpack_from('<I',b,60)[0]
   self.assertEqual(b[off:off+4],b'PE\0\0');self.assertEqual(struct.unpack_from('<H',b,off+4)[0],0x14c)
   self.assertEqual(struct.unpack_from('<H',b,off+24)[0],0x10b);self.assertEqual(struct.unpack_from('<H',b,off+24+68)[0],2)

@unittest.skipUnless(platform.system()=='Linux' and platform.machine()=='x86_64' and shutil.which('as') and shutil.which('ld'),'GNU x86 tools required')
class Raster168(unittest.TestCase):
 def test_actual_calculator_explorer_font_and_hover(self):
  s=source158(shell=True)
  s=s.replace('panel_call159: ret','panel_call159: mov DWORD PTR [last_action168],ecx\n mov DWORD PTR [last_value168],edx\n mov eax,OFFSET FLAT:snapshot168\n ret')
  s+='\n.section .host155,"awx",@progbits\n'+gas155('PN_LINES equ 228\n'+(WM/'apps168.asm').read_text())+'\n.balign 4\nsnapshot168: .zero 16000\nlast_action168: .long 0\nlast_value168: .long 0\nmouse168: .zero 16\n'
  body=r'''
 mov DWORD PTR [case_no],168
 call comp_target
 mov DWORD PTR [gfx_width],254
 mov DWORD PTR [gfx_height],252
 mov edi,OFFSET FLAT:snapshot168
 mov DWORD PTR [edi+228],0x00312e31
 mov DWORD PTR [btn_paint167],4
 call cal_draw168
 cmp WORD PTR [COMP_DESK+54*1600+200*2],WIN95_HIGHLIGHT
 jne fail
 mov DWORD PTR [case_no],181
 cmp WORD PTR [COMP_DESK+122*1600+8*2],WIN95_LIGHT
 jne fail
 mov DWORD PTR [btn_handle167],4
 mov DWORD PTR [btn_x167],8
 mov DWORD PTR [btn_y167],122
 mov BYTE PTR [btn_state167],1
 call cal_draw168
 mov DWORD PTR [case_no],182
 cmp WORD PTR [COMP_DESK+122*1600+8*2],WIN95_SHADOW
 jne fail
 mov BYTE PTR [btn_state167],0
 mov DWORD PTR [case_no],169
 call comp_target
 mov DWORD PTR [gfx_width],580
 mov DWORD PTR [gfx_height],400
 mov edi,OFFSET FLAT:snapshot168
 mov DWORD PTR [edi+EX_SPLIT168],176
 mov DWORD PTR [edi+EX_ROWS168],15
 mov DWORD PTR [edi+EX_TOTAL168],1
 mov DWORD PTR [edi+EX_TOTAL168+4],1
 mov DWORD PTR [edi+EX_SEL168],0
 mov DWORD PTR [edi+EX_SEL168+4],0xffffffff
 mov DWORD PTR [edi+EX_PANES168],0x00444952
 mov DWORD PTR [edi+EX_PANES168+96],16
 mov DWORD PTR [edi+EX_PANES168+EX_PANE168],0x454c4946
 call exp_draw168
 cmp WORD PTR [COMP_DESK+78*1600+130*2],WIN95_ACTIVE_TITLE
 jne fail
 cmp WORD PTR [COMP_DESK+78*1600+420*2],WIN95_HIGHLIGHT
 jne fail
 cmp WORD PTR [COMP_DESK+240*1600+178*2],WIN95_FACE
 jne fail
 mov DWORD PTR [case_no],170
 mov eax,4
 mov BYTE PTR [sm_window_kind155+3],6
 call wm_menu_count168
 cmp edx,5
 jne fail
 mov ecx,3
 call wm_menu_heading161
 cmp BYTE PTR [esi], 'T'
 jne fail
 mov eax,4
 mov ecx,4
 call wm_menu_heading161
 cmp BYTE PTR [esi], 'H'
 jne fail
 mov DWORD PTR [case_no],171
 call comp_target
 mov DWORD PTR [gfx_width],440
 mov DWORD PTR [gfx_height],360
 mov edi,OFFSET FLAT:snapshot168
 mov BYTE PTR [edi+4904],1
 mov BYTE PTR [edi+4904+3584],1
 mov BYTE PTR [edi+4904+7168],1
 call font_samples_draw168
 cmp WORD PTR [COMP_DESK+145*1600+8*2],0
 jne fail
 cmp WORD PTR [COMP_DESK+183*1600+8*2],0
 jne fail
 cmp WORD PTR [COMP_DESK+221*1600+8*2],0
 jne fail
 mov DWORD PTR [case_no],173
 mov eax,4
 mov edi,OFFSET FLAT:wm_windows+3*WM_SIZE
 mov DWORD PTR [edi+WM_LIVE],1
 mov DWORD PTR [edi+WM_X],64
 mov DWORD PTR [edi+WM_Y],64
 mov DWORD PTR [edi+WM_W],580
 mov DWORD PTR [edi+WM_H],400
 mov DWORD PTR [wm_focus],4
 mov DWORD PTR [exp_split168+12],176
 mov ebp,4
 mov esi,178
 mov ebx,100
 call exp_click168
 cmp DWORD PTR [exp_capture_handle168],4
 jne fail
 mov DWORD PTR [gfx_cursor_x],314
 mov edi,OFFSET FLAT:mouse168
 mov DWORD PTR [edi+12],1
 call exp_capture168
 jnc fail
 cmp DWORD PTR [last_action168],300
 jne fail
 cmp DWORD PTR [last_value168],250
 jne fail
 mov DWORD PTR [edi+12],0
 call exp_capture168
 jnc fail
 cmp DWORD PTR [exp_capture_handle168],0
 jne fail
 mov eax,4
 mov ebp,1
 mov DWORD PTR [gfx_cursor_x],100
 mov DWORD PTR [gfx_cursor_y],150
 call exp_wheel168
 jnc fail
 cmp DWORD PTR [last_action168],305
 jne fail
 cmp DWORD PTR [last_value168],-3
 jne fail
 mov DWORD PTR [case_no],172
 mov eax,2
 call wm_get
 jc fail
 mov DWORD PTR [edi+WM_X],50
 mov DWORD PTR [edi+WM_Y],60
 mov DWORD PTR [edi+WM_W],380
 mov DWORD PTR [edi+WM_H],300
 call wm_raise
 mov BYTE PTR [d158_combo_open],1
 mov BYTE PTR [d158_hover168],255
 mov DWORD PTR [gfx_cursor_x],80
 mov DWORD PTR [gfx_cursor_y],280
 call dlg_combo_hover168
 cmp BYTE PTR [d158_hover168],0
 jne fail
 mov DWORD PTR [gfx_cursor_y],295
 call dlg_combo_hover168
 cmp BYTE PTR [d158_hover168],1
 jne fail
 mov DWORD PTR [gfx_cursor_x],20
 call dlg_combo_hover168
 cmp BYTE PTR [d158_hover168],255
 jne fail
'''
  needle=' xor edi,edi\n jmp quit\nfail: mov edi,[case_no]'
  self.assertIn(needle,s);s=s.replace(needle,body+'\n'+needle)
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);(p/'t.s').write_text(s);subprocess.run(['as','--64',str(p/'t.s'),'-o',str(p/'t.o')],check=True);subprocess.run(['ld','-m','elf_x86_64',str(p/'t.o'),'-o',str(p/'t')],check=True)
   r=subprocess.run([str(p/'t')],capture_output=True,timeout=10);self.assertEqual(r.returncode,0,f'host case {r.returncode}: {r.stderr!r}')
if __name__=='__main__':unittest.main()
