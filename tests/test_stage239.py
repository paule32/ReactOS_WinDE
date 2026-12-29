"""Stage 239: execute partial calculator/taskbar painting and publication.

The host bridge uses the actual RGB565 NASM instruction subset, but mocks
BIOS, cursor and Ring-3 transport. Arithmetic tests exercise the real PE model
in test_desktop168.Models168.test_calculator.
"""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
import unittest
from test_desktop155 import gas155, stage30, between, WM
from test_desktop158 import source158


@unittest.skipUnless(platform.system() == 'Linux' and platform.machine() == 'x86_64'
                     and shutil.which('as') and shutil.which('ld'), 'GNU x86 bridge required')
class Dirty239(unittest.TestCase):
    def test_partial_calculator_and_taskbar(self):
        s = source158(shell=True)
        s = s.replace('cal_mark239: ret\n', '')
        s = s.replace('panel_call159: ret', 'panel_call159: mov eax,OFFSET FLAT:snapshot239\n ret')
        s = s.replace('comp_publish: ret\n', '')
        code = 'PN_LINES equ 228\n' + (WM / 'apps168.asm').read_text() + '\n'
        code += stage30((WM / 'dirty239.asm').read_text(), shell=True) + '\n'
        code += stage30(between((WM / 'compositor.asm').read_text(), 'comp_publish:', '; Raised classic'), shell=True)
        code += '''
gfx_cursor_origin: ret
gfx_cursor_overlay_row: ret
desk_row237: clc
 ret
comp_hw_base dd framebuffer239
comp_hw_pitch dd 1600
comp_changed dd 0
comp_written_bytes152 dd 0
gfx_cursor_visible db 0
gfx_cursor_draw_y dd 0
gfx_cursor_draw_x dd 0
gfx_cursor_draw_h dd 0
gfx_cursor_origin_y dd 0
gfx_cursor_origin_x dd 0
gfx_cursor_origin_h dd 0
exp_pub_x0238 dd 0
exp_pub_x1238 dd 0
COMP_CURSOR_ROW times 1600 db 0
COMP_SHADOW times 960000 db 0
framebuffer239 times 960000 db 0
snapshot239 times 16000 db 0
'''
        s += '\n.section .host155,"awx",@progbits\n' + gas155(code) + '\n'
        body = r'''_start:
 cld
 mov DWORD PTR [case_no],1
 mov eax,4
 mov edi,OFFSET FLAT:wm_windows+3*WM_SIZE
 mov DWORD PTR [edi+WM_LIVE],1
 mov DWORD PTR [edi+WM_X],40
 mov DWORD PTR [edi+WM_Y],40
 mov DWORD PTR [edi+WM_W],254
 mov DWORD PTR [edi+WM_H],260
 mov DWORD PTR [edi+WM_TITLE],OFFSET FLAT:title1
 mov DWORD PTR [wm_focus],4
 mov BYTE PTR [sm_window_kind155+3],9
 mov DWORD PTR [snapshot239+228],0x30
 mov edi,OFFSET FLAT:COMP_DESK
 mov eax,0x12341234
 mov ecx,240000
 rep stosd
 call comp_target
 mov DWORD PTR [gfx_base],OFFSET FLAT:COMP_DESK+40*1600+40*2
 mov DWORD PTR [gfx_width],254
 mov DWORD PTR [gfx_height],260
 mov DWORD PTR [btn_paint167],4
 mov edi,OFFSET FLAT:snapshot239
 call cal_draw168
 call comp_target
 mov BYTE PTR [comp_only_cursor],0
 call comp_publish
 # Mouse down: real capture/dirty dispatch, only 36x24 button.
 mov DWORD PTR [case_no],2
 mov eax,4
 mov ebp,4
 mov ecx,107
 mov edx,48
 mov ebx,122
 mov esi,3
 call btn_arm167
 cmp BYTE PTR [comp_dirty],12
 jne fail
 check cal_pending239,128
 mov BYTE PTR [comp_dirty],0
 call cal_fast239
 check cal_fast_frames239,1
 check exp_pub_x0238,88
 check exp_pub_x1238,124
 check comp_move_y0,162
 check comp_move_y1,186
 cmp DWORD PTR [comp_written_bytes152],0
 je fail
 cmp DWORD PTR [comp_written_bytes152],1728
 ja fail
 cmp WORD PTR [COMP_DESK+162*1600+88*2],WIN95_SHADOW
 jne fail
 call equal239
 # Release and display invalidations coalesce; other control cells are
 # not touched. Snapshot changes to the result of a Ring-3 action.
 mov DWORD PTR [case_no],3
 mov BYTE PTR [btn_state167],0
 call btn_dirty167
 mov ebp,4
 mov edx,0x40000000
 call cal_mark239
 check cal_pending239,0x40000080
 mov DWORD PTR [snapshot239+228],0x37343231
 mov BYTE PTR [snapshot239+232],0
 mov BYTE PTR [comp_dirty],0
 call cal_fast239
 check cal_fast_frames239,2
 cmp WORD PTR [COMP_DESK+162*1600+88*2],WIN95_LIGHT
 jne fail
 call equal239
 # Keyboard action changes display only, including the memory indicator.
 mov DWORD PTR [case_no],4
 mov DWORD PTR [snapshot239+276],0x4d
 mov edx,0x40000000
 call cal_mark239
 mov BYTE PTR [comp_dirty],0
 call cal_fast239
 check cal_fast_frames239,3
 check exp_pub_x0238,48
 check exp_pub_x1238,286
 check comp_move_y0,89
 check comp_move_y1,158
 call equal239
 # Clock does not touch desktop or task buttons.
 mov DWORD PTR [case_no],5
 mov DWORD PTR [sm_clock155],0x343a3231
 mov BYTE PTR [sm_clock155+4],53
 mov edx,2
 call task_mark239
 cmp BYTE PTR [comp_dirty],13
 jne fail
 mov BYTE PTR [comp_dirty],0
 call task_fast239
 check task_fast_frames239,1
 check exp_pub_x0238,698
 check exp_pub_x1238,796
 check comp_move_y0,571
 check comp_move_y1,595
 cmp DWORD PTR [comp_written_bytes152],0
 je fail
 cmp DWORD PTR [comp_written_bytes152],4704
 ja fail
 call equal239
 # Task page paints just the button strip.
 mov DWORD PTR [case_no],6
 mov edx,1
 call task_mark239
 mov BYTE PTR [comp_dirty],0
 call task_fast239
 check task_fast_frames239,2
 check exp_pub_x0238,92
 check exp_pub_x1238,690
 call equal239
 # Existing global invalidation and overlays must not be overwritten.
 mov DWORD PTR [case_no],7
 mov BYTE PTR [comp_dirty],1
 mov edx,2
 call task_mark239
 cmp BYTE PTR [comp_dirty],1
 jne fail
 mov BYTE PTR [comp_dirty],0
 mov BYTE PTR [sh_menu],1
 mov ebp,4
 mov edx,0x40000000
 call cal_mark239
 cmp BYTE PTR [comp_dirty],1
 jne fail
 xor edi,edi
 jmp quit
# Shadow and hardware must match *every* clean backbuffer pixel. Any drawing
# outside the submitted rectangle will fail this comparison.
equal239:
 mov esi,OFFSET FLAT:COMP_DESK
 mov edi,OFFSET FLAT:framebuffer239
 mov ecx,240000
 repe cmpsd
 jne fail
 mov esi,OFFSET FLAT:COMP_DESK
 mov edi,OFFSET FLAT:COMP_SHADOW
 mov ecx,240000
 repe cmpsd
 jne fail
 ret
'''
        s = s[:s.index('_start:\n')] + body + s[s.index('fail: mov edi,[case_no]'):]
        with tempfile.TemporaryDirectory() as d:
            p = Path(d)
            (p / 't.s').write_text(s)
            subprocess.run(['as', '--64', str(p / 't.s'), '-o', str(p / 't.o')], check=True)
            subprocess.run(['ld', '-m', 'elf_x86_64', str(p / 't.o'), '-o', str(p / 't')], check=True)
            self.assertEqual(subprocess.run([str(p / 't')], timeout=10).returncode, 0)


if __name__ == '__main__':
    unittest.main()
