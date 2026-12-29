"""Network Settings close: execute actual x86 window and event instructions.

The PE boundary supplies snapshots (the real PE model is exercised separately
by test_stage233). No BIOS or full guest is required for these checks.
"""
import _repo  # Set up project imports for direct test execution.
import platform
import shutil
import unittest
from test_desktop158 import source158
from test_desktop155 import gas155, stage30, between, WM
import test_desktop167


@unittest.skipUnless(platform.system() == 'Linux' and platform.machine() == 'x86_64'
                     and shutil.which('as') and shutil.which('ld'), 'GNU x86 host required')
class Stage236(unittest.TestCase):
    def test_close_paths_and_panel_completion(self):
        s = source158(shell=True)
        panel = (WM / 'panel159.asm').read_text()
        wnd = (WM / 'window.asm').read_text()
        shell = (WM / 'shell30.asm').read_text()
        frame = (WM / 'frame221.asm').read_text()
        caption = (WM / 'frame30.asm').read_text()
        s = s.replace(between(s, 'wm_destroy:', 'wm_hit:'),
                      gas155(stage30(between(wnd[wnd.index('wm_destroy:'):], 'wm_destroy:', '; EAX=x EBX=y'), shell=True)) + '\n')
        for name in ('panel_call159', 'panel_changed159', 'frame_destroy221', 'frame_cancel221', 'frame_bevel221'):
            s = s.replace(name + ': ret\n', '')
        extra = (panel[:panel.index('panel_kind159:')] +
                 between(panel, 'panel_kind159:', 'panel_call159:') +
                 between(panel, 'panel_release159:', 'panel_draw159:') +
                 between(panel, 'panel_changed159:', 'net_fields222:') +
                 stage30(between(shell, 'wm_alt_close164:', '; Desktop shortcut:'), shell=True) + '\n' +
                 frame + '\n' + between(caption[caption.index('wm_caption_hit:'):], 'wm_caption_hit:', '; ECX local x'))
        s += '\n.section .host155,"awx",@progbits\n' + gas155(extra) + '\n'
        s += r'''
# Stub only the PE boundary and unrelated panel actions. Every close event
# still goes through the actual shared close handler and wm_destroy.
panel_call159:
 mov [panel_req159],eax
 mov [panel_req159+8],ecx
 cmp eax,7
 je release236
 cmp eax,2
 jne return236
 cmp ecx,-1
 je close236
 mov [last_button236],ecx
 jmp response236
close236:
 inc DWORD PTR [close_requests236]
response236:
 mov eax,[response_mode236]
 mov [snapshot236+PN_MODE],eax
return236:
 mov eax,OFFSET FLAT:snapshot236
 ret
release236:
 cmp ebp,4
 jne release_done236
 cmp BYTE PTR [sm_window_kind155+ebp-1],3
 jne release_done236
 inc DWORD PTR [releases236]
release_done236:
 xor eax,eax
 ret
mdi_changed242: ret
mdi_work242: .zero 128
mdi_limit242: .zero 128
net_mark222: ret
exp_mark169: ret
font_changed237: ret
reg_release374: ret
reg_changed375: ret
ul_launch160: ret
launch_message160: ret
wm_toggle_max153: ret
.balign 4
wm_system_x: .long 0
wm_system_y: .long 0
panel_req159: .zero 20
snapshot236: .zero 804
response_mode236: .long 0
close_requests236: .long 0
releases236: .long 0
last_button236: .long 0
open236:
 mov BYTE PTR [sm_window_kind155+3],3
 mov DWORD PTR [wm_windows+3*WM_SIZE+WM_LIVE],1
 mov DWORD PTR [wm_windows+3*WM_SIZE+WM_X],100
 mov DWORD PTR [wm_windows+3*WM_SIZE+WM_Y],100
 mov DWORD PTR [wm_windows+3*WM_SIZE+WM_W],440
 mov DWORD PTR [wm_windows+3*WM_SIZE+WM_H],350
 mov DWORD PTR [sh_hidden],0
 mov DWORD PTR [wm_focus],4
 mov BYTE PTR [btn_state167],0
 ret
'''
        # Execute all three real dispatch paths, then a Save/Discard response.
        test_desktop167.Desktop167.run_asm(self, s, r'''
 mov DWORD PTR [case_no],236
 call open236
 mov DWORD PTR [response_mode236],4
 mov DWORD PTR [event+4],0x3e
 mov DWORD PTR [event+12],4
 mov edi,OFFSET FLAT:event
 call wm_alt_close164
 jnc fail
 check close_requests236,1
 check releases236,1
 check wm_windows+3*WM_SIZE+WM_LIVE,0
 # System menu Close: dirty draft remains live until successful Save.
 mov DWORD PTR [case_no],237
 call open236
 mov DWORD PTR [response_mode236],3
 mov DWORD PTR [wm_system_menu],4
 mov DWORD PTR [wm_system_x],100
 mov DWORD PTR [wm_system_y],100
 mov eax,110
 mov ebx,160
 call wm_system_click
 jnc fail
 check close_requests236,2
 check releases236,1
 check wm_windows+3*WM_SIZE+WM_LIVE,1
 mov ebp,4
 mov eax,OFFSET FLAT:snapshot236
 call panel_changed159
 check releases236,1
 # Successful Save on real TButton release. GSET returns CLOSED.
 mov DWORD PTR [response_mode236],4
 mov eax,4
 mov edx,12
 mov ebx,130
 mov ecx,65537
 mov esi,2
 call btn_arm167
 mov DWORD PTR [gfx_cursor_x],120
 mov DWORD PTR [gfx_cursor_y],235
 mov DWORD PTR [event+12],0
 mov edi,OFFSET FLAT:event
 call btn_event167
 jnc fail
 # The final release overwrites the wire request, so record the Save ID separately.
 check last_button236,65537
 check releases236,2
 check wm_windows+3*WM_SIZE+WM_LIVE,0
 # Caption Close X: real press/release capture and completion.
 mov DWORD PTR [case_no],238
 call open236
 mov DWORD PTR [response_mode236],4
 mov eax,4
 mov edx,3
 call frame_arm221
 mov DWORD PTR [gfx_cursor_x],530
 mov DWORD PTR [gfx_cursor_y],110
 mov DWORD PTR [event+12],0
 mov edi,OFFSET FLAT:event
 call frame_event221
 jnc fail
 check close_requests236,3
 check releases236,3
 check wm_windows+3*WM_SIZE+WM_LIVE,0
 check frame_capture221,0
''')


if __name__ == '__main__':
    unittest.main()
