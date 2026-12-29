"""Stage 167: real x86 dialog/capture/painter instructions, mocked PE dispatch."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform, shutil, subprocess, tempfile, unittest
from test_desktop158 import source158
from test_desktop155 import gas155, stage30, WM

NEEDLE=' xor edi,edi\n jmp quit\nfail: mov edi,[case_no]'

@unittest.skipUnless(platform.system()=='Linux' and platform.machine()=='x86_64' and shutil.which('as') and shutil.which('ld'), 'Linux x86 host tools required')
class Desktop167(unittest.TestCase):
    def run_asm(self,s,body):
        self.assertIn(NEEDLE,s)
        s=s.replace(NEEDLE,body+'\n'+NEEDLE)
        with tempfile.TemporaryDirectory() as d:
            p=Path(d); (p/'t.s').write_text(s)
            subprocess.run(['as','--64',str(p/'t.s'),'-o',str(p/'t.o')],check=True)
            subprocess.run(['ld','-m','elf_x86_64',str(p/'t.o'),'-o',str(p/'t')],check=True)
            r=subprocess.run([str(p/'t')],capture_output=True,timeout=10)
            self.assertEqual(r.returncode,0,f'host case {r.returncode}: {r.stderr!r}')

    def test_decoration_excludes_app_and_confirmation_clears_client(self):
        s=source158(shell=True)
        c=(WM/'compositor.asm').read_text()
        code=stage30(c[c.index('comp_decor:'):c.index('; One boot-time integration check')],shell=True).replace('call comp_element_begin','call mock_begin167')
        # Only the caption-element boundaries and label emission are mocked.
        # The real comp_decor branch is executed; the real editor alias painter
        # then clears a deliberately contaminated local surface.
        code+='''
mock_begin167: ret
comp_element_end: ret
wm_caption_icon: ret
wm_extra_buttons: ret
comp_label: inc dword [label_calls167]
 ret
label_calls167 dd 0
wm_body db 'HELLO FROM USER32!',0
COMP_TITLE1 equ 0x54310000
COMP_TITLE2 equ 0x54318000
COMP_CLOSE1 equ 0x54320000
COMP_CLOSE2 equ 0x54321000
COMP_LABEL1 equ 0x54322000
COMP_LABEL2 equ 0x54323000
'''
        s+='\n.section .host155,"awx",@progbits\n'+gas155(code)
        self.run_asm(s,r'''
 mov DWORD PTR [case_no],167
 call comp_target
 mov eax,1
 call wm_get
 jc fail
 mov ebp,1
 call comp_decor
 check label_calls167,1
 mov eax,4
 call wm_get
 jc fail
 mov ebp,4
 call comp_decor
 check label_calls167,1
 mov DWORD PTR [case_no],168
 mov eax,5
 call wm_destroy
 mov DWORD PTR [ed_views161+12],OFFSET FLAT:ed_fake158
 mov BYTE PTR [sm_window_kind155+3],1
 mov DWORD PTR [ed_fake158+ED_MODE158],2
 mov ebp,4
 mov eax,OFFSET FLAT:ed_fake158
 call ed_changed158
 mov DWORD PTR [ed_fake158+ED_MODE158],4
 mov eax,5
 call wm_get
 jc fail
 call comp_target
 mov DWORD PTR [gfx_width],440
 mov DWORD PTR [gfx_height],350
 mov eax,12
 mov ebx,48
 mov ecx,120
 mov esi,16
 xor edx,edx
 call gfx_fillrect
 mov ebp,5
 call ed_alias_draw166
 jnc fail
 # Stale label band above the confirmation is erased, including old ink.
 cmp WORD PTR [COMP_DESK+50*1600+20*2],WIN95_FACE
 jne fail
 cmp WORD PTR [COMP_DESK+55*1600+120*2],WIN95_FACE
 jne fail
''')

    def test_button_real_mouse_capture_and_combo_selection(self):
        s=source158(shell=True)
        s=s.replace('ed_call158:\nmov eax,OFFSET FLAT:ed_fake158\nret', '''ed_call158:
 cmp eax,4
 jne mock167_view
 inc DWORD PTR [button_callbacks167]
 mov [button_action167],ecx
mock167_view:
 mov eax,OFFSET FLAT:ed_fake158
 ret''')
        s=s.replace('panel_call159: ret','''panel_call159:
 cmp eax,2
 jne panel_view167
 inc DWORD PTR [panel_callbacks167]
 mov [button_action167],ecx
panel_view167:
 mov eax,OFFSET FLAT:panel_snapshot167
 ret''')
        panel=(WM/'panel159.asm').read_text()
        constants=panel[:panel.index('panel_kind159:')]
        code=constants+panel[panel.index('panel_kind159:'):panel.index('panel_call159:')]+panel[panel.index('panel_click159:'):panel.index('panel_key159:')]
        # Only the DOS scroll start is outside this focused panel test.
        s+='\n.section .host155,"awx",@progbits\n'+gas155(code)+'\ncal_click168: ret\nexp_click168: ret\nfont_click237: ret\nmdi_pointer240: ret\n'
        s+='\n.balign 4\nbutton_callbacks167: .long 0\npanel_callbacks167: .long 0\nbutton_action167: .long 0\npanel_snapshot167: .zero 10000\n'
        self.run_asm(s,r'''
 mov DWORD PTR [case_no],169
 mov eax,5
 call wm_destroy
 mov DWORD PTR [ed_views161+12],OFFSET FLAT:ed_fake158
 mov BYTE PTR [sm_window_kind155+3],1
 mov DWORD PTR [ed_fake158+ED_MODE158],2
 mov DWORD PTR [ed_fake158+ED_DROWS166],11
 mov DWORD PTR [ed_fake158+ED_DRIVE166],67
 mov DWORD PTR [ed_fake158+ED_DRIVES166],12
 mov ebp,4
 mov eax,OFFSET FLAT:ed_fake158
 call ed_changed158
 mov eax,5
 call wm_get
 jc fail
 check wm_focus,5
 mov DWORD PTR [edi+WM_X],100
 mov DWORD PTR [edi+WM_Y],100
 mov DWORD PTR [ed_fake158+ED_MODE158],4
 mov DWORD PTR [gfx_cursor_x],120
 mov DWORD PTR [gfx_cursor_y],210
 mov DWORD PTR [wm_button],1
 call ed_dialog_click166
 jnc fail
 cmp BYTE PTR [btn_state167],1
 jne fail
 check button_callbacks167,0
 check btn_handle167,5
 check btn_owner167,4
 check btn_action167,1
 call comp_target
 mov DWORD PTR [gfx_width],440
 mov DWORD PTR [gfx_height],350
 mov ebp,5
 call ed_alias_draw166
 jnc fail
 cmp WORD PTR [COMP_DESK+100*1600+12*2],WIN95_SHADOW
 jne fail
 # Leaving then re-entering the same button cannot reactivate it.
 mov DWORD PTR [case_no],170
 mov DWORD PTR [event+12],1
 mov edi,OFFSET FLAT:event
 mov DWORD PTR [gfx_cursor_x],200
 call btn_event167
 jnc fail
 cmp BYTE PTR [btn_state167],2
 jne fail
 mov ebp,5
 call ed_alias_draw166
 cmp WORD PTR [COMP_DESK+100*1600+12*2],WIN95_LIGHT
 jne fail
 mov DWORD PTR [gfx_cursor_x],120
 call btn_event167
 mov DWORD PTR [event+12],0
 call btn_event167
 jnc fail
 cmp BYTE PTR [btn_state167],0
 jne fail
 check button_callbacks167,0
 # Valid press/release invokes exactly one owner callback.
 mov DWORD PTR [case_no],171
 mov eax,5
 call wm_get
 call ed_dialog_click166
 jnc fail
 check button_callbacks167,0
 mov edi,OFFSET FLAT:event
 call btn_event167
 jnc fail
 check button_callbacks167,1
 check button_action167,1
 call btn_event167
 jc fail
 check button_callbacks167,1
 # Losing focus while still inside cancels.
 mov DWORD PTR [case_no],172
 mov eax,5
 call wm_get
 call ed_dialog_click166
 jnc fail
 mov eax,2
 call btn_focus_change167
 cmp BYTE PTR [btn_state167],2
 jne fail
 mov DWORD PTR [wm_focus],2
 mov DWORD PTR [event+12],1
 mov edi,OFFSET FLAT:event
 call btn_event167
 cmp BYTE PTR [btn_state167],2
 jne fail
 mov DWORD PTR [wm_focus],5
 mov DWORD PTR [event+12],0
 call btn_event167
 check button_callbacks167,1
 # Shared panel dispatch uses the same capture/release state.
 mov DWORD PTR [case_no],173
 mov eax,6
 call wm_get
 jc fail
 mov DWORD PTR [edi+WM_X],100
 mov DWORD PTR [edi+WM_Y],100
 mov DWORD PTR [edi+WM_W],300
 mov DWORD PTR [edi+WM_H],300
 call wm_raise
 mov BYTE PTR [sm_window_kind155+eax-1],3
 mov DWORD PTR [panel_snapshot167+PN_MODE],1
 mov DWORD PTR [gfx_cursor_x],200
 mov DWORD PTR [gfx_cursor_y],330
 call panel_click159
 jnc fail
 check panel_callbacks167,0
 cmp BYTE PTR [btn_state167],1
 jne fail
 check btn_action167,2
 mov edi,OFFSET FLAT:event
 call btn_event167
 jnc fail
 check panel_callbacks167,1
 check button_action167,2
 # Stage 234. Execute the real panel hit test, tracking and release.
 # Each row gives the top left of an actual control in window 6.
 mov DWORD PTR [case_no],234
 mov eax,6
 call wm_get
 mov DWORD PTR [edi+WM_W],440
 mov DWORD PTR [panel_callbacks167],0
.macro panel234 x,y,action
 mov eax,6
 call wm_get
 mov DWORD PTR [gfx_cursor_x],100+\x
 mov DWORD PTR [gfx_cursor_y],100+\y
 call panel_click159
 jnc fail
 cmp BYTE PTR [btn_state167],1
 jne fail
 check btn_x167,\x
 check btn_y167,\y
 check btn_action167,\action
 check panel_callbacks167,0
 mov DWORD PTR [btn_paint167],6
 mov eax,\x
 mov ebx,\y
 call btn_pressed167
 jnc fail
 # Exit on the exact right boundary. Re-entry and release cannot rearm.
 mov edi,OFFSET FLAT:event
 mov DWORD PTR [event+12],1
 mov eax,[btn_w168]
 add [gfx_cursor_x],eax
 call btn_event167
 jnc fail
 cmp BYTE PTR [btn_state167],2
 jne fail
 mov eax,\x
 mov ebx,\y
 call btn_pressed167
 jc fail
 mov DWORD PTR [gfx_cursor_x],100+\x
 mov DWORD PTR [event+12],0
 call btn_event167
 check panel_callbacks167,0
 # The last in-bounds pixel must still belong to this button.
 mov eax,6
 call wm_get
 call panel_click159
 check panel_callbacks167,0
 mov edi,OFFSET FLAT:event
 mov eax,[btn_w168]
 dec eax
 add [gfx_cursor_x],eax
 mov eax,[btn_h168]
 dec eax
 add [gfx_cursor_y],eax
 call btn_event167
 jnc fail
 check panel_callbacks167,1
 check button_action167,\action
 call btn_event167
 jc fail
 check panel_callbacks167,1
 mov DWORD PTR [panel_callbacks167],0
.endm
 panel234 16,228,1
 panel234 90,228,2
 panel234 164,228,3
 panel234 16,201,4
 mov DWORD PTR [panel_snapshot167+PN_MODE],0
 panel234 12,148,12
 mov DWORD PTR [panel_snapshot167+PN_MODE],3
 panel234 12,50,65537
 panel234 88,50,65538
 panel234 164,50,65539
 panel234 240,50,65540
 panel234 316,50,65541
 mov BYTE PTR [panel_snapshot167+PN_FTP_PAGE234],2
 panel234 12,220,65542
 panel234 88,220,65543
 panel234 164,220,65544
 panel234 240,220,65545
 mov BYTE PTR [panel_snapshot167+PN_LINES+432],1
 panel234 132,190,65560
 mov BYTE PTR [panel_snapshot167+PN_FTP_PAGE234],3
 panel234 12,130,65537
 panel234 88,130,65538
 panel234 164,130,65539
 # The gap after Save must not capture or dispatch.
 mov eax,6
 call wm_get
 mov DWORD PTR [gfx_cursor_x],178
 mov DWORD PTR [gfx_cursor_y],231
 call panel_click159
 cmp BYTE PTR [btn_state167],0
 jne fail
 check panel_callbacks167,0
 # Only the hovered popup row is navy; the collapsed value stays white.
 mov DWORD PTR [case_no],174
 call comp_target
 mov BYTE PTR [d158_combo],1
 mov BYTE PTR [d158_combo_open],1
 mov BYTE PTR [d158_hover168],0
 call dlg_extra_draw158
 cmp WORD PTR [COMP_DESK+204*1600+140*2],WIN95_HIGHLIGHT
 jne fail
 cmp WORD PTR [COMP_DESK+220*1600+140*2],WIN95_ACTIVE_TITLE
 jne fail
 cmp WORD PTR [COMP_DESK+238*1600+140*2],WIN95_HIGHLIGHT
 jne fail
 mov DWORD PTR [case_no],175
 mov DWORD PTR [ed_fake158+ED_MODE158],2
 mov BYTE PTR [ed_combo166+4],1
 mov DWORD PTR [ed_hoverrow166+16],0x203
 mov DWORD PTR [gfx_width],440
 mov DWORD PTR [gfx_height],350
 mov ebp,5
 call ed_alias_draw166
 cmp WORD PTR [COMP_DESK+52*1600+130*2],WIN95_HIGHLIGHT
 jne fail
 cmp WORD PTR [COMP_DESK+70*1600+130*2],WIN95_HIGHLIGHT
 jne fail
 cmp WORD PTR [COMP_DESK+86*1600+130*2],WIN95_ACTIVE_TITLE
 jne fail
 # Selecting a different drive still uses the real combo click path.
 mov DWORD PTR [case_no],176
 mov eax,5
 call wm_get
 call wm_raise
 mov DWORD PTR [gfx_cursor_x],175
 mov DWORD PTR [gfx_cursor_y],186
 call ed_dialog_click166
 jnc fail
 check button_callbacks167,2
 check button_action167,203
 # Normal Save button is deferred until release as well.
 mov eax,5
 call wm_get
 mov DWORD PTR [gfx_cursor_x],410
 mov DWORD PTR [gfx_cursor_y],415
 call ed_dialog_click166
 jnc fail
 check button_callbacks167,2
 cmp BYTE PTR [btn_state167],1
 jne fail
 mov edi,OFFSET FLAT:event
 mov DWORD PTR [event+12],0
 call btn_event167
 jnc fail
 check button_callbacks167,3
 check button_action167,1
 # Fallback confirmation in the parent window uses the same capture.
 mov DWORD PTR [case_no],177
 mov ebp,4
 call ed_dialog_detach166
 mov eax,4
 call wm_get
 mov DWORD PTR [edi+WM_X],100
 mov DWORD PTR [edi+WM_Y],100
 mov DWORD PTR [edi+WM_W],400
 mov DWORD PTR [edi+WM_H],300
 call wm_raise
 mov DWORD PTR [ed_owner158],4
 mov DWORD PTR [ed_fake158+ED_MODE158],3
 mov DWORD PTR [gfx_cursor_x],120
 mov DWORD PTR [gfx_cursor_y],210
 mov DWORD PTR [wm_button],0
 mov DWORD PTR [event+12],1
 mov edi,OFFSET FLAT:event
 call ed_modal_mouse158
 jnc fail
 check button_callbacks167,3
 cmp BYTE PTR [btn_state167],1
 jne fail
 mov DWORD PTR [event+12],0
 call btn_event167
 jnc fail
 check button_callbacks167,4
 check button_action167,1
''')

if __name__=='__main__': unittest.main()
