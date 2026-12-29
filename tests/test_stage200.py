"""Stage 200: native interpreter plus bounded PS/2 controller polling.
The I/O instructions alone are mocked in the host assembly test.
"""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform, shutil, subprocess, tempfile, unittest
ROOT = Path(__file__).resolve().parents[1]

class Stage200(unittest.TestCase):
    @unittest.skipUnless(shutil.which('gcc'), 'gcc required')
    def test_language(self):
        with tempfile.TemporaryDirectory() as d:
            exe = Path(d)/'parser200'
            subprocess.run(['gcc','-std=c99','-O2','-Wall','-Wextra','-Werror','-I',str(ROOT/'src/userland/dbasec'),str(ROOT/'src/tests/dbasec200_host.c'),str(ROOT/'src/userland/dbasec/parser.c'),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True,timeout=10)

    def test_editor_to_interpreter(self):
        from test_stage144 import Stage144
        Stage144()._editor_run('src/tests/dbasec200_editor_host.c',[[]])

    @unittest.skipUnless(platform.system()=='Linux' and platform.machine()=='x86_64' and shutil.which('as') and shutil.which('ld'), 'GNU x86-64 tools required')
    def test_pending_ps2_bytes(self):
        from test_ui_font30 import run_x86
        source = (ROOT/'src/drivers/input/ps2.asm').read_text()
        code = source[source.index('ps2_irq:'):source.index('ps2_ready200 db')]
        code = code.replace('in al,0x64','call mock_status').replace('in al,0x60','call mock_data').replace('pushfd','pushfq').replace('popfd','popfq').replace(' cli','')
        data = '''
ps2_ready200: .byte 1
pos: .long 0
key_count: .long 0
mouse_count: .long 0
last_key: .byte 0
last_mouse: .byte 0
'''
        harness = '''
.global _start
_start:
 mov ebp,0x12345678
 call ps2_poll200
 cmp ebp,0x12345678
 jne fail
 cmp DWORD PTR [pos],32
 jne fail
 cmp DWORD PTR [key_count],30
 jne fail
 cmp DWORD PTR [mouse_count],1
 jne fail
 call ps2_poll200
 cmp DWORD PTR [pos],40
 jne fail
 cmp DWORD PTR [key_count],38
 jne fail
 cmp BYTE PTR [last_key],0xcd
 jne fail
 cmp BYTE PTR [last_mouse],8
 jne fail
 call ps2_poll200
 cmp DWORD PTR [pos],40
 jne fail
 xor edi,edi
 jmp done
fail: mov edi,1
done: mov eax,60
 syscall
mock_status:
 mov al,1
 cmp DWORD PTR [pos],40
 jae empty
 cmp DWORD PTR [pos],2
 je mouse_status
 cmp DWORD PTR [pos],3
 je bad_status
 ret
mouse_status: mov al,0x21
 ret
bad_status: mov al,0xc1
 ret
empty: xor al,al
 ret
mock_data:
 mov al,0xcd
 cmp DWORD PTR [pos],0
 jne check_mouse
 mov al,0xe0
check_mouse:
 cmp DWORD PTR [pos],2
 jne advance
 mov al,8
advance:
 inc DWORD PTR [pos]
 ret
input_key:
 inc DWORD PTR [key_count]
 mov BYTE PTR [last_key],al
 ret
input_mouse:
 inc DWORD PTR [mouse_count]
 mov BYTE PTR [last_mouse],al
 ret
'''
        self.assertEqual(run_x86(code,data,harness),0)
if __name__ == '__main__': unittest.main()
