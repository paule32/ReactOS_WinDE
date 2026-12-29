"""Compile new editor/menu/control instructions and exercise menu layout and controls. Native dispatch is mocked here; real FAT32 tested in test_editor158."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform,re,shutil,subprocess,tempfile,unittest
from test_desktop155 import source155,gas155,between,stage30,WM,ROOT
def source158(shell=False):
    base=source155()
    menu=(WM/'menubar30.asm').read_text()
    ed=(WM/'editor158.asm').read_text()
    # Compile the actual client painter and event handlers against a mock native dispatch.
    ed=ed.replace(between(ed,'ed_call158:','; Called on creation'),'ed_call158:\n mov eax,ed_fake158\n ret\n')
    ed=stage30(ed, shell=shell)
    ed=ed.replace('jmp ed_key158.handle','jmp ed_key158__handle').replace('ED_MONO158 equ COMP_CTL+0x79000','ED_MONO158 equ 0x54379000')
    base=base.replace('\ned_reset158: ret\n','\n')
    # Full popup renderer instead of the stub, but keep the one ink helper.
    base=base.replace('wm_menu_close: mov DWORD PTR [app_menu_owner],0\n ret\n','').replace('app_menu_owner: .long 0\n','')
    menu=stage30(menu.replace(between(menu,'wm_menu_ink154:','app_menu_owner dd'),''),shell=shell)
    ctl=(WM/'controls158.asm').read_text()
    ctl=re.sub(r'%macro[^\n]*\n.*?%endmacro\n','',ctl,flags=re.S)
    ctl=re.sub(r'^%unmacro[^\n]*\n','',ctl,flags=re.M)
    def expand(m):
     a=m[2].split(','); return ('\n'.join([f'mov {r},{v}' for r,v in zip(('eax','ebx','ecx','esi','dx') if m[1]=='ctlrect158' else ('eax','ebx','esi'),a)])+'\ncall '+('gfx_fillrect' if m[1]=='ctlrect158' else 'ed_label158'))
    ctl=re.sub(r'^\s*(ctlrect158|ctllabel158) ([^\n]+)',expand,ctl,flags=re.M)
    gfx=(ROOT/'src/drivers/video/gfx.asm').read_text()
    extra=gas155('\n'.join([menu,ed,ctl,gfx[gfx.index('gfx_line:'):gfx.index('gfx_textout:')].split('%if')[0], 'ed_fake158 times 7256 db 0']))
    # GNU AS requires an explicit size for absolute memory operations; translator handles it.
    extra=extra.replace('ed_key158__handle','ed_key158__handle')
    base+='\n.section .host155,"awx",@progbits\n'+extra+'\n.equ NATIVE_BASE,0x50000000\n'
    # Stub external boundaries only, as in baseline host harness.
    for name in ['debug_string','wm_click_reset','console_copy','console_paste','console_scroll','dlg_post','dlg_dispatch','dlg_button_dirty154','dlg_button_cancel167','wm_geometry_dirty','console_copy_selection','console_paste_clipboard','console_scroll_up','console_scroll_down','console_copy_selection30','console_paste30','console_scroll_page','wm_cursor_update','wm_hit','wm_raise','wm_geometry_dirty','ul_editor159','panel_call159','panel_changed159','panel_key159','frame_cancel221','frame_destroy221','frame_bevel221','cal_mark239']:
     if not re.search(r'^'+name+r':',base,re.M):base+='\n'+name+': ret\n'
    if shell:
        base+="""
file_dialog_open364:
 mov [file_mode364_test],edx
 mov [file_owner364_test],ebp
 ret
file_mode364_test: .long 0
file_owner364_test: .long 0
"""
    base+='\nconsole_rows: .long 10\n'
    if shell:base+='\ncomp_first: .byte 1\nlaunch_modal160: .byte 0\ninput_ctrl: .byte 0\n'
    # Test menu measurement (bitmap 6px advance) plus Window 2 controls and editor paint.
    test='''
test158_start:
     cld
     mov DWORD PTR [wm_windows+WM_SIZE],250
     mov DWORD PTR [wm_windows+WM_SIZE+4],180
     mov DWORD PTR [wm_windows+WM_SIZE+8],420
     mov DWORD PTR [wm_windows+WM_SIZE+12],300
     mov DWORD PTR [wm_windows+WM_SIZE+20],1
     mov DWORD PTR [case_no],88
     mov esi,OFFSET FLAT:menu_editor_file158
     call wm_menu_measure158
     check app_menu_short158,98
     check app_menu_w158,144
     mov eax,2
     call wm_get
     jc fail
     mov eax,[edi+WM_X]
     add eax,224
     mov [gfx_cursor_x],eax
     mov eax,[edi+WM_Y]
     add eax,110
     mov [gfx_cursor_y],eax
     mov eax,2
     call dlg_extra_click158
     jnc fail
     cmp BYTE PTR [d158_radio],1
     jne fail
     call dlg_extra_draw158
    '''
    if shell:test+="""
     mov DWORD PTR [case_no],89
     mov eax,2
     call wm_get
     jc fail
     mov DWORD PTR [edi+WM_X],50
     mov DWORD PTR [edi+WM_Y],60
     mov DWORD PTR [edi+WM_W],380
     mov DWORD PTR [edi+WM_H],300
     mov DWORD PTR [wm_focus],2
     mov DWORD PTR [sh_hidden],0
     mov BYTE PTR [sh_menu],0
     mov BYTE PTR [sm_cache_valid157],0
     mov BYTE PTR [wm_switch_active154],0
     mov DWORD PTR [wm_drag],0
     mov DWORD PTR [wm_resize_id],0
     mov DWORD PTR [ed_owner158],0
     mov BYTE PTR [comp_dirty],0
     call comp_target
     mov edi,OFFSET FLAT:COMP_DESK
     mov eax,0x12341234
     mov ecx,240000
     rep stosd
     mov eax,2
     xor ecx,ecx
     call wm_menu_open
     cmp BYTE PTR [comp_dirty],5
     jne fail
     call wm_menu_fast161
     cmp BYTE PTR [app_menu_cache161],1
     jne fail
     mov eax,2
     mov ecx,1
     call wm_menu_open
     call wm_menu_fast161
     check app_menu_fast_frames161,2
     call wm_menu_close
     call wm_menu_fast161
     check app_menu_fast_frames161,3
     mov edi,OFFSET FLAT:COMP_DESK
     mov ecx,240000
     mov eax,0x12341234
     repe scasd
     jne fail
     mov eax,4
     mov BYTE PTR [sm_window_kind155+3],1
     mov ecx,2
     call wm_menu_heading161
     # The rich editor uses Format since Stage 215 (6 glyphs at 6 px + 8 padding).
     cmp edx,44
     jne fail
     mov BYTE PTR [comp_ready],0
     mov BYTE PTR [comp_dirty],0
     call wm_menu_request161
     cmp BYTE PTR [comp_dirty],1
     jne fail
     mov DWORD PTR [case_no],90
     mov DWORD PTR [ed_fake158+ED_MODE158],0
     mov DWORD PTR [ed_fake158+ED_FLAGS161],0x700
     mov ebp,4
     mov eax,OFFSET FLAT:ed_fake158
     call ed_changed158
     check file_mode364_test,7
     check file_owner364_test,4
     cmp BYTE PTR [ed_child166+3],0
     jne fail
    """
    base=base.replace(' xor edi,edi\n jmp quit\nfail: mov edi,[case_no]',test+'\n xor edi,edi\n jmp quit\nfail: mov edi,[case_no]')
    return base.replace('_start:\n', '_start:\n jmp test158_start\n', 1)

@unittest.skipUnless(platform.system()=="Linux" and platform.machine()=="x86_64" and shutil.which("as") and shutil.which("ld"), "GNU x86-64 tools required")
class Desktop158Instructions(unittest.TestCase):
    def test_actual_menu_measurement_and_controls(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)
            (p/'test.s').write_text(source158())
            subprocess.run(['as','--64',str(p/'test.s'),'-o',str(p/'test.o')],check=True)
            subprocess.run(['ld','-m','elf_x86_64',str(p/'test.o'),'-o',str(p/'test')],check=True)
            r=subprocess.run([str(p/'test')],capture_output=True,timeout=10)
            self.assertEqual(r.returncode,0,f'host case {r.returncode}; stderr {r.stderr!r}')

    def test_shell161_dirty_menu(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)
            (p/'test.s').write_text(source158(shell=True))
            subprocess.run(['as','--64',str(p/'test.s'),'-o',str(p/'test.o')],check=True)
            subprocess.run(['ld','-m','elf_x86_64',str(p/'test.o'),'-o',str(p/'test')],check=True)
            r=subprocess.run([str(p/'test')],capture_output=True,timeout=10)
            self.assertEqual(r.returncode,0,f'host case {r.returncode}; stderr {r.stderr!r}')

if __name__=='__main__':unittest.main()
