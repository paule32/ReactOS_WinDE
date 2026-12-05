"""Fix 23: execute the PS/2 parser, wheel negotiation and text UI page setup.

GNU x86 host bridge: I/O and PMM are mocked; no actual guest or IRQs.
"""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

from pathlib import Path
import platform
import shutil
import unittest
from tests.test_ui_font30 import run_x86
from tests.test_resize_cursor import stage30
ROOT=Path(__file__).resolve().parents[1]

@unittest.skipUnless(platform.system()=='Linux' and platform.machine()=='x86_64' and shutil.which('as') and shutil.which('ld'),'Linux x86-64 GNU tools required')
class TextUI23Instructions(unittest.TestCase):
    def test_ps2_wheel_packet_decoder(self):
        src=(ROOT/'src/drivers/input/input.asm').read_text()
        code=stage30(src[src.index('input_mouse:'):src.index('input_head dd')])
        data='''
input_mouse_count: .byte 0
input_mouse_id: .byte 0
input_packet: .zero 4
guard: .byte 0xa5
calls: .long 0
last_type: .long 0
last_dx: .long 0
last_dy: .long 0
last_flags: .long 0
'''
        harness=r'''
.global _start
.macro byte value
 mov al,\value
 call input_mouse
.endm
.macro verify count,dx,dy,flags
 cmp DWORD PTR [calls],\count
 jne fail
 cmp DWORD PTR [last_type],2
 jne fail
 cmp DWORD PTR [last_dx],\dx
 jne fail
 cmp DWORD PTR [last_dy],\dy
 jne fail
 cmp DWORD PTR [last_flags],\flags
 jne fail
 cmp BYTE PTR [input_mouse_count],0
 jne fail
.endm
_start:
 byte 0x00
 byte 0x29
 byte 5
 byte 0xfd
 verify 1,5,3,1
 mov BYTE PTR [input_mouse_id],3
 byte 0x08
 byte 0
 byte 0
 cmp DWORD PTR [calls],1
 jne fail
 cmp BYTE PTR [input_mouse_count],3
 jne fail
 byte 0xff
 verify 2,0,0,0x100
 byte 0x1a
 byte 0xfe
 byte 3
 byte 2
 verify 3,-2,-3,0xfe02
 byte 0x08
 byte 0
 byte 0
 byte 0x80
 verify 4,0,0,0x7f00
 byte 0xc8
 byte 0
 byte 0
 byte 0xff
 cmp DWORD PTR [calls],4
 jne fail
 mov BYTE PTR [input_mouse_id],4
 byte 0x0c
 byte 0
 byte 0
 byte 0x1f
 verify 5,0,0,0x104
 byte 0x08
 byte 0
 byte 0
 byte 0x42
 verify 6,0,0,0
 mov BYTE PTR [input_mouse_id],0
 byte 0x08
 byte 1
 byte 0
 verify 7,1,0,0
 cmp BYTE PTR [guard],0xa5
 jne fail
 xor edi,edi
 jmp quit
fail: mov edi,1
quit: mov eax,60
 syscall
input_push:
 inc DWORD PTR [calls]
 mov [last_type],eax
 mov [last_dx],ebx
 mov [last_dy],ecx
 mov [last_flags],edx
 ret
'''
        self.assertEqual(run_x86(code,data,harness),0)

    def test_wheel_probe_with_three_and_four_byte_devices(self):
        src=(ROOT/'src/drivers/input/ps2.asm').read_text()
        code=src[src.index('ps2_wheel_probe:'):src.index('ps2_wheel_ready db')].replace('mov esi,ps2_wheel_ready','mov esi,OFFSET FLAT:ps2_wheel_ready')
        data='''
input_mouse_id: .byte 0
ps2_wheel_ready: .asciz "PS2 WHEEL READY"
commands: .byte 0xf3,200,0xf3,100,0xf3,80,0xf2
cmd_count: .long 0
fail_at: .long -1
mouse_id: .byte 0
logs: .long 0
'''
        harness='''
.global _start
_start:
 call ps2_wheel_probe
 jc fail
 cmp BYTE PTR [input_mouse_id],0
 jne fail
 cmp DWORD PTR [cmd_count],7
 jne fail
 cmp DWORD PTR [logs],0
 jne fail
 mov DWORD PTR [cmd_count],0
 mov BYTE PTR [mouse_id],3
 call ps2_wheel_probe
 jc fail
 cmp BYTE PTR [input_mouse_id],3
 jne fail
 cmp DWORD PTR [logs],1
 jne fail
 mov DWORD PTR [cmd_count],0
 mov BYTE PTR [mouse_id],4
 call ps2_wheel_probe
 jc fail
 cmp BYTE PTR [input_mouse_id],4
 jne fail
 cmp DWORD PTR [logs],2
 jne fail
 mov DWORD PTR [cmd_count],0
 mov DWORD PTR [fail_at],4
 call ps2_wheel_probe
 jnc fail
 cmp BYTE PTR [input_mouse_id],0
 jne fail
 xor edi,edi
 jmp quit
fail: mov edi,2
quit: mov eax,60
 syscall
ps2_mouse_cmd:
 mov ecx,[cmd_count]
 cmp ecx,7
 jae fail
 cmp al,[commands+ecx]
 jne fail
 cmp ecx,[fail_at]
 je rejected
 inc DWORD PTR [cmd_count]
 clc
 ret
rejected: stc
 ret
ps2_read:
 cmp DWORD PTR [cmd_count],7
 jne fail
 mov al,[mouse_id]
 clc
 ret
debug_string:
 inc DWORD PTR [logs]
 ret
'''
        self.assertEqual(run_x86(code,data,harness),0)

    def test_textui_state_mapping_and_rollback(self):
        src=(ROOT/'src/kernel/wm/textui30.asm').read_text()
        code=src[src.index('textui30_map_state:'):src.index('; EDI points')]
        code='TEXTUI_STATE_BASE equ 0x55000000\nTEXTUI_STATE_END equ 0x55064000\n'+code.replace('pushfd','nop').replace('popfd','nop').replace(' cli',' nop')
        data='''
allocs: .long 0
mapped: .long 0
freed: .long 0
unmapped: .long 0
alloc_fail: .long -1
map_fail: .long -1
'''
        harness='''
.global _start
_start:
 call textui30_map_state
 jc fail
 cmp DWORD PTR [allocs],92
 jne fail
 cmp DWORD PTR [mapped],92
 jne fail
 cmp DWORD PTR [freed],0
 jne fail
 call reset
 mov DWORD PTR [alloc_fail],11
 call textui30_map_state
 jnc fail
 cmp DWORD PTR [allocs],11
 jne fail
 cmp DWORD PTR [mapped],11
 jne fail
 cmp DWORD PTR [freed],11
 jne fail
 cmp DWORD PTR [unmapped],11
 jne fail
 call reset
 mov DWORD PTR [map_fail],9
 call textui30_map_state
 jnc fail
 cmp DWORD PTR [allocs],10
 jne fail
 cmp DWORD PTR [mapped],9
 jne fail
 cmp DWORD PTR [freed],10
 jne fail
 cmp DWORD PTR [unmapped],9
 jne fail
 xor edi,edi
 jmp quit
fail: mov edi,3
quit: mov eax,60
 syscall
reset:
 mov DWORD PTR [allocs],0
 mov DWORD PTR [mapped],0
 mov DWORD PTR [freed],0
 mov DWORD PTR [unmapped],0
 mov DWORD PTR [alloc_fail],-1
 mov DWORD PTR [map_fail],-1
 ret
alloc_page:
 mov eax,[allocs]
 cmp eax,[alloc_fail]
 je bad
 inc DWORD PTR [allocs]
 shl eax,12
 add eax,0x200000
 clc
 ret
map_page:
 mov ecx,[mapped]
 cmp ecx,[map_fail]
 je bad
 shl ecx,12
 cmp edx,0x200000
 jb fail
 add ecx,TEXTUI_STATE_BASE
 cmp eax,ecx
 jne fail
 inc DWORD PTR [mapped]
 clc
 ret
unmap_page:
 mov ecx,[mapped]
 sub ecx,[unmapped]
 dec ecx
 js fail
 shl ecx,12
 mov edx,ecx
 add edx,0x200000
 add ecx,TEXTUI_STATE_BASE
 cmp eax,ecx
 jne fail
 inc DWORD PTR [unmapped]
 clc
 ret
free_page:
 mov ecx,[allocs]
 sub ecx,[freed]
 dec ecx
 js fail
 shl ecx,12
 add ecx,0x200000
 cmp eax,ecx
 jne fail
 inc DWORD PTR [freed]
 clc
 ret
bad: stc
 ret
'''
        self.assertEqual(run_x86(code,data,harness),0)

if __name__=='__main__':unittest.main()
