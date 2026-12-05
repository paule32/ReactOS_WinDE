# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import unittest

from boot_layout import TEXTUI_OFFSET, kernel_bytes
from tools.pack_kernel import MAGIC, HEADER_SIZE, pack_kernel_image, packed_info, unpack_kernel_image


class PackKernelTests(unittest.TestCase):
    def test_roundtrip_mixed_kernel_image(self):
        size = kernel_bytes(30)
        payload = bytearray(size)
        payload[:64] = bytes(range(64))
        payload[TEXTUI_OFFSET:TEXTUI_OFFSET + 8] = b'TUI1\x04\0\0\0'
        payload[-1024:] = b'\xaa' * 1024
        packed = pack_kernel_image(bytes(payload))
        info = packed_info(packed)
        self.assertEqual(info.unpacked_size, size)
        self.assertEqual(info.packed_size, len(packed))
        self.assertEqual(unpack_kernel_image(packed), bytes(payload))

    def test_zero_padded_kernel_compresses(self):
        size = kernel_bytes(30)
        payload = b'REDE' + b'\0' * (size - 4)
        packed = pack_kernel_image(payload)
        info = packed_info(packed)
        self.assertLess(info.packed_size, size // 8)
        self.assertEqual(unpack_kernel_image(packed), payload)

    def test_invalid_magic_rejected(self):
        with self.assertRaises(ValueError):
            unpack_kernel_image(b'BAD!' + b'\0' * 32)
        with self.assertRaises(ValueError):
            packed_info(b'BAD!' + b'\0' * 32)

    def test_truncated_stream_rejected(self):
        payload = bytes([0x00, 0x41])
        blob = MAGIC + (4).to_bytes(4, 'little') + (HEADER_SIZE + len(payload)).to_bytes(4, 'little') + (0).to_bytes(4, 'little') + payload
        with self.assertRaises(ValueError):
            unpack_kernel_image(blob)



class NativeDecoderTests(unittest.TestCase):
    def test_native_decoder(self):
        import shutil, platform, subprocess, tempfile
        from pathlib import Path
        from tests.test_resize_cursor import gas
        if platform.system() != 'Linux' or platform.machine() != 'x86_64' or not shutil.which('as') or not shutil.which('ld'):
            self.skipTest('GNU x86-64 translated decoder execution required')
        root = Path(__file__).resolve().parents[1]
        raw = (bytes(range(256))*100 + b'ABCD'*5000).ljust(kernel_bytes(30), b'\0')
        packed = pack_kernel_image(raw)
        code = (root/'src/loader.asm').read_text().split('boot_unpack_kernel:',1)[1].split('boot_progress_init:',1)[0]
        code = gas('boot_unpack_kernel:'+code)
        with tempfile.TemporaryDirectory() as d:
            p = Path(d)
            (p/'packed').write_bytes(packed)
            (p/'raw').write_bytes(raw)
            source = '''.intel_syntax noprefix
.code64
.equ PACKED_KERNEL_HEADER,16
.equ KERNEL_BYTES,196608
.equ KERNEL_END,KERNEL_BASE+KERNEL_BYTES
.text
.global _start
_start:
 cld
 call boot_unpack_kernel
 jc fail
 cmp DWORD PTR [progress],KERNEL_BYTES
 jne fail
 mov esi,OFFSET FLAT:KERNEL_BASE
 mov edi,OFFSET FLAT:expected
 mov ecx,KERNEL_BYTES
 repe cmpsb
 jne fail
 xor DWORD PTR [KERNEL_STAGE_BASE+12],1
 mov DWORD PTR [progress],0
 call boot_unpack_kernel
 jnc fail
 cmp DWORD PTR [progress],KERNEL_BYTES
 je fail
 mov ebx,0
 jmp finish
fail:
 mov ebx,1
finish:
 mov edi,ebx
 mov eax,60
 syscall
boot_progress_update_bytes:
 mov [progress],eax
 ret
'''+code+'''\n.data
progress: .long 0
KERNEL_STAGE_BASE: .incbin "packed"
expected: .incbin "raw"
.bss
KERNEL_BASE: .space KERNEL_BYTES
'''
            # GNU Intel syntax treats bare symbols as memory, not immediates.
            import re
            source = re.sub(r'(mov (?:esi|edi),)(KERNEL_(?:STAGE_)?BASE(?:\+PACKED_KERNEL_HEADER)?)(\n)',r'\1OFFSET FLAT:\2\3',source)
            source = source.replace('add ebp,KERNEL_STAGE_BASE','add ebp,OFFSET FLAT:KERNEL_STAGE_BASE').replace('sub edx,KERNEL_BASE','sub edx,OFFSET FLAT:KERNEL_BASE').replace('sub eax,KERNEL_BASE','sub eax,OFFSET FLAT:KERNEL_BASE').replace('cmp edx,KERNEL_END','cmp edx,OFFSET FLAT:KERNEL_END').replace('cmp edi,KERNEL_END','cmp edi,OFFSET FLAT:KERNEL_END')
            regs = ('rax','rcx','rdx','rbx','rbp','rsi','rdi')
            source = source.replace('pushad', '\n'.join('push '+r for r in regs)).replace('popad', '\n'.join('pop '+r for r in reversed(regs))).replace('push esi','push rsi').replace('pop esi','pop rsi')
            (p/'test.S').write_text(source)
            subprocess.run(['as','--64','test.S','-o','test.o'],cwd=p,check=True)
            subprocess.run(['ld','-m','elf_x86_64','test.o','-o','test'],cwd=p,check=True)
            self.assertEqual(subprocess.run([str(p/'test')],timeout=5).returncode,0)

if __name__ == '__main__':
    unittest.main()
