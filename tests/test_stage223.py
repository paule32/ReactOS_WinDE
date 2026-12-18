"""Stage 223: host roundtrips and execution of the actual linked i386 codec."""
import ctypes
import errno
import os
import platform
import random
import shutil
import struct
import subprocess
import tempfile
import unittest
import zlib
from pathlib import Path
from boot_layout import (bootcodec223_lba, BOOTCODEC223_BASE, BOOTCODEC223_BYTES,
                         kernel_disk_bytes, kernel_bytes, native_lba, shell_bundle_lba,
                         SHELL_BUNDLE_MAX, FLOPPY_BYTES)
from tools.pack_kernel import (METHODS, MAGICS, checksum, packed_info,
                               pack_kernel_image, unpack_kernel_image)
from tools.build_bootcodec223 import build, verify
ROOT = Path(__file__).resolve().parent


def samples():
    rng = random.Random(223)
    yield b'X'
    yield bytes(range(256))
    yield rng.randbytes(32000)
    yield (bytes(range(256))*313 + b'REACTOS DE\0'*3000).ljust(kernel_bytes(30), b'\0')
    yield (rng.randbytes(42000)+b'\xe8\x00\x00\x00\x00'*14000).ljust(kernel_disk_bytes(30),b'\0')


def deflate_variant(raw, level, strategy):
    d=zlib.compressobj(level,zlib.DEFLATED,-15,8,strategy)
    payload=d.compress(raw)+d.flush()
    return MAGICS['deflate']+struct.pack('<III',len(raw),len(payload)+16,checksum(raw))+payload


class Stage223(unittest.TestCase):
    def test_roundtrip(self):
        for raw in samples():
            candidates = []
            for method in METHODS:
                with self.subTest(method=method, size=len(raw)):
                    blob=pack_kernel_image(raw,method)
                    self.assertEqual(packed_info(blob).unpacked_size,len(raw))
                    self.assertEqual(packed_info(blob).packed_size,len(blob))
                    self.assertEqual(unpack_kernel_image(blob+b'\0'*512),raw)
                    if method!='auto': candidates.append(len(blob))
                    else: self.assertEqual(len(blob),min(candidates))
    def test_corruption(self):
        raw=b'ABCD'*500
        for m in METHODS[:-1]:
            b=pack_kernel_image(raw,m)
            for bad in (b[:15],b[:-1],b'BAD!'+b[4:],b[:12]+bytes([b[12]^1])+b[13:],
                        b[:4]+struct.pack('<I',len(raw)-1)+b[8:]):
                with self.subTest(method=m), self.assertRaises(ValueError):
                    unpack_kernel_image(bad)
    def test_lz4_standard_interop(self):
        try: import lz4.block
        except ImportError: self.skipTest('optional reference LZ4 package not installed')
        for raw in samples():
            packed=pack_kernel_image(raw,'lz4')
            self.assertEqual(lz4.block.decompress(packed[16:],uncompressed_size=len(raw)),raw)
            data=lz4.block.compress(raw,store_size=False)
            blob=MAGICS['lz4']+struct.pack('<III',len(raw),len(data)+16,checksum(raw))+data
            self.assertEqual(unpack_kernel_image(blob),raw)
    def test_layout_and_cli(self):
        self.assertEqual(bootcodec223_lba(30),1370)
        self.assertEqual(bootcodec223_lba(30)*512,shell_bundle_lba(30)*512+SHELL_BUNDLE_MAX)
        self.assertLessEqual((bootcodec223_lba(30)*512)+BOOTCODEC223_BYTES,FLOPPY_BYTES)
        self.assertEqual(BOOTCODEC223_BASE+BOOTCODEC223_BYTES,0xc000)
        self.assertEqual(native_lba(30),465)
        for name in ('build.py','build_iso.py'):
            h=subprocess.check_output([os.sys.executable,str(ROOT/name),'--help'],text=True)
            self.assertIn('--pack-kernel',h);self.assertIn('--pack-native',h)
            for m in METHODS:self.assertIn(m,h)
        loader=(ROOT/'src/loader.asm').read_text()
        self.assertIn('call load_codec223',loader)
        self.assertIn('call verify_codec223',loader)
        self.assertEqual(loader.count('call BOOTCODEC223_BASE+16'),2)
        self.assertIn('times 8192-($-$$)',loader)
    @unittest.skipUnless(shutil.which('gcc') and platform.system()=='Linux','GCC host required')
    def test_bounded_c_decoder(self):
        with tempfile.TemporaryDirectory() as td:
            so=Path(td)/'decoder.so'
            subprocess.run(['gcc','-shared','-fPIC','-O2','-Wall','-Wextra','-Werror','-fsanitize=undefined','-fno-sanitize-recover=all',str(ROOT/'src/bootcodec/decode223.c'),'-o',str(so)],check=True)
            f=ctypes.CDLL(str(so)).boot_decode223
            f.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p]
            f.restype=ctypes.c_int
            # A matching oversized header must be rejected before writing
            # even one byte, not merely because the caller disagrees with it.
            over=kernel_bytes(30)+1
            bad=struct.pack('<4sIII',MAGICS['lzma'],over,17,0)+b'\0'
            guard=ctypes.create_string_buffer(b'\xa5'*32)
            before=guard.raw
            self.assertEqual(f(bad,len(bad),guard,over,None),0)
            self.assertEqual(guard.raw,before)
            cases=[(raw,pack_kernel_image(raw,m)) for raw in samples() for m in METHODS[:-1]]
            raw=bytes(range(256))*150
            cases += [(raw,deflate_variant(raw,0,zlib.Z_DEFAULT_STRATEGY)),(raw,deflate_variant(raw,9,zlib.Z_FIXED))]
            rng=random.Random(223)
            for i,(raw,b) in enumerate(cases):
                out=ctypes.create_string_buffer(b'\xa5'*(len(raw)+2))
                dest=ctypes.byref(out,1)
                with self.subTest(case=i):
                    self.assertEqual(f(b,len(b),dest,len(raw),None),1)
                    self.assertEqual(out.raw[1:1+len(raw)],raw)
                    self.assertEqual(out.raw[0],0xa5);self.assertEqual(out.raw[1+len(raw)],0xa5)
                    self.assertEqual(f(b,len(b)-1,dest,len(raw),None),0)
                    self.assertEqual(f(b,len(b),dest,len(raw)-1,None),0)
                    bad=bytearray(b);bad[12]^=1;bad=bytes(bad)
                    self.assertEqual(f(bad,len(bad),dest,len(raw),None),0)
                    # Keep legitimate packet headers, mutate the compressed stream.
                    for _ in range(12):
                        bad=bytearray(b);off=rng.randrange(16,len(bad));bad[off]^=1<<rng.randrange(8);bad=bytes(bad)
                        r=f(bad,len(bad),dest,len(raw),None)
                        if r:self.assertEqual(out.raw[1:1+len(raw)],raw)
                        self.assertEqual(out.raw[0],0xa5);self.assertEqual(out.raw[1+len(raw)],0xa5)
    @unittest.skipUnless(platform.system()=='Linux' and platform.machine() in ('x86_64','i686','i386') and all(shutil.which(x) for x in ('gcc','as','ld','objcopy')),'Linux i386 toolchain required')
    def test_actual_linked_i386_decoder(self):
        with tempfile.TemporaryDirectory() as td:
            p=Path(td)
            extension=build(p/'codec')
            size=verify(extension)
            self.assertLessEqual(size,8192-16)
            broken=bytearray(extension);broken[16]^=1
            with self.assertRaises(ValueError):verify(broken)
            (p/'codec.bin').write_bytes(extension)
            # Map the exact bootloader addresses (code, workspace); execute the
            # actual linked binary, not a second compilation of the decoder.
            # No BIOS calls are involved in this host-side test.
            asm=['''.intel_syntax noprefix
.code32
.global _start
.text
_start:
 mov eax,192
 mov ebx,0xa000
 mov ecx,0x6000
 mov edx,7
 mov esi,0x32
 mov edi,-1
 xor ebp,ebp
 int 0x80
 cmp eax,0xa000
 jne no_map
 mov esi,OFFSET FLAT:codec
 mov edi,0xa000
 mov ecx,8192
 cld
 rep movsb
''']
            ro=['.section .rodata',f'codec: .incbin "{p / "codec.bin"}"']
            cases=[]
            for raw in samples():
                for method in METHODS[:-1]:cases.append((raw,pack_kernel_image(raw,method)))
            raw=bytes(range(256))*150
            cases += [(raw,deflate_variant(raw,0,zlib.Z_DEFAULT_STRATEGY)),(raw,deflate_variant(raw,9,zlib.Z_FIXED))]
            # Test malformed streams that retain a valid length/header shape.
            for i,(raw,blob) in enumerate(cases):
                (p/f'raw{i}').write_bytes(raw);(p/f'packed{i}').write_bytes(blob)
                bad=bytearray(blob);bad[12]^=1
                (p/f'bad{i}').write_bytes(bad)
                ro.extend((f'raw{i}: .incbin "{p / f"raw{i}"}"',f'packed{i}: .incbin "{p / f"packed{i}"}"',f'bad{i}: .incbin "{p / f"bad{i}"}"'))
                asm.append(f'''
 push 0
 push {len(raw)}
 push OFFSET FLAT:output
 push {len(blob)}
 push OFFSET FLAT:packed{i}
 mov eax,0xa010
 call eax
 add esp,20
 test eax,eax
 jz fail
 cmp DWORD PTR [before],0x12345678
 jne fail
 cmp BYTE PTR [output+{len(raw)}],0xa5
 jne fail
 mov esi,OFFSET FLAT:raw{i}
 mov edi,OFFSET FLAT:output
 mov ecx,{len(raw)}
 repe cmpsb
 jne fail
 push 0
 push {len(raw)}
 push OFFSET FLAT:output
 push {len(blob)}
 push OFFSET FLAT:bad{i}
 mov eax,0xa010
 call eax
 add esp,20
 test eax,eax
 jnz fail
 push 0
 push {len(raw)}
 push OFFSET FLAT:output
 push {len(blob)-1}
 push OFFSET FLAT:packed{i}
 mov eax,0xa010
 call eax
 add esp,20
 test eax,eax
 jnz fail
 mov edi,OFFSET FLAT:output
 mov ecx,327681
 mov al,0xa5
 rep stosb
''')
            asm.insert(1,''' mov edi,OFFSET FLAT:output
 mov ecx,327681
 mov al,0xa5
 rep stosb
''')
            asm.append(''' xor ebx,ebx
 jmp quit
no_map:
 mov ebx,77
 jmp quit
fail:
 mov ebx,1
quit:
 mov eax,1
 int 0x80
''')
            (p/'run.s').write_text('\n'.join(asm+ro+['.data','.balign 16','before: .long 0x12345678','output: .space 327681'])+'\n')
            subprocess.run(['as','--32',str(p/'run.s'),'-o',str(p/'run.o')],check=True)
            subprocess.run(['ld','-m','elf_i386',str(p/'run.o'),'-o',str(p/'run')],check=True)
            try:
                result=subprocess.run([str(p/'run')],timeout=30)
            except OSError as exc:
                if exc.errno==errno.ENOEXEC: self.skipTest('host cannot execute i386 ELF; decoder link succeeded')
                raise
            if result.returncode==77:self.skipTest('low-address mapping prohibited by host')
            self.assertEqual(result.returncode,0)
    @unittest.skipUnless(shutil.which('nasm'),'NASM unavailable')
    def test_loader_assembly_all_variants(self):
        with tempfile.TemporaryDirectory() as td:
            out=Path(td)/'loader.bin'
            for flags in ([],['-DPACK223=1'],['-DPACK223=1','-DSHELL54=1'],['-DPACK223=1','-DSHELL54=1','-DUSB_BOOT68=1']):
                subprocess.run(['nasm','-f','bin','-DSTAGE=30','-DNATIVE28=1',*flags,'-I',str(ROOT/'src/include')+'/',str(ROOT/'src/loader.asm'),'-o',str(out)],check=True)
                self.assertEqual(out.stat().st_size,8192)

if __name__=='__main__':unittest.main()
