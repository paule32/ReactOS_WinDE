"""Stage 223: host roundtrips and execution of the actual linked i386 codec."""
import _repo  # Set up project imports for direct test execution.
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
                         SHELL_BUNDLE_MAX, FLOPPY_BYTES, KERNEL_STAGE_BASE,
                         BOOTCODEC223_WORKSPACE_BASE, BOOTCODEC223_WORKSPACE_BYTES,
                         BOOTCODEC223_WORKSPACE_END, KERNEL_LBA, fat_lba)
from tools.pack_kernel import (METHODS, MAGICS, checksum, packed_info,
                               pack_kernel_image, unpack_kernel_image)
from tools.build_bootcodec223 import build, verify
ROOT = Path(__file__).resolve().parents[1]


def samples():
    rng = random.Random(223)
    yield b'X'
    yield bytes(range(256))
    yield rng.randbytes(32000)
    yield (bytes(range(256))*313 + b'REACTOS DE\0'*3000).ljust(kernel_bytes(30), b'\0')
    yield (rng.randbytes(42000)+b'\xe8\x00\x00\x00\x00'*14000).ljust(kernel_disk_bytes(30),b'\0')


def large_kernel_fixture():
    # Keep the incompressible prefix near the reported 198,764-byte packet.
    raw=random.Random(330).randbytes(198700).ljust(kernel_bytes(30),b'\0')
    packed=pack_kernel_image(raw,'lzma')
    assert 192*1024 < len(packed) <= kernel_disk_bytes(30)
    return raw,packed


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
        self.assertEqual(bootcodec223_lba(30),1402)
        self.assertEqual(bootcodec223_lba(30)*512,shell_bundle_lba(30)*512+SHELL_BUNDLE_MAX)
        self.assertLessEqual((bootcodec223_lba(30)*512)+BOOTCODEC223_BYTES,FLOPPY_BYTES)
        self.assertEqual(BOOTCODEC223_BASE+BOOTCODEC223_BYTES,KERNEL_STAGE_BASE)
        self.assertEqual(native_lba(30),497)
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
            cases.append(large_kernel_fixture())
            raw=bytes(range(256))*150
            cases += [(raw,deflate_variant(raw,0,zlib.Z_DEFAULT_STRATEGY)),(raw,deflate_variant(raw,9,zlib.Z_FIXED))]
            rng=random.Random(223)
            for i,(raw,b) in enumerate(cases):
                out=ctypes.create_string_buffer(b'\xa5'*(len(raw)+2))
                dest=ctypes.byref(out,1)
                with self.subTest(case=i):
                    if len(b)>192*1024:
                        padded=b.ljust(kernel_disk_bytes(30),b'\0')
                        self.assertEqual(f(padded,len(padded),dest,len(raw),None),1)
                        self.assertEqual(out.raw[1:1+len(raw)],raw)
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
    @unittest.skipUnless(platform.system()=='Linux' and platform.machine()=='x86_64' and
                         shutil.which('as') and shutil.which('ld'), 'GNU x86-64 bridge required')
    def test_bios_header_limit(self):
        from test_ui_font30 import run_x86

        loader=(ROOT/'src/loader.asm').read_text()
        start=loader.index('kernel_parse_header:')
        stop=loader.index(' ret',loader.index('.bad:',start))+len(' ret')
        code=loader[start:stop]
        segment_ops=(' push es',' pop es',' mov ax,KERNEL_STAGE_BASE/16',' mov es,ax')
        code='\n'.join(line for line in code.splitlines() if line not in segment_ops)
        packed_begin=code.index('%ifdef PACK223')
        packed_end=code.index('%endif',packed_begin)+len('%endif')
        code=code[:packed_begin]+" cmp dword [packet],0x334d434b\n jne .bad"+code[packed_end:]
        code=code.replace('[es:4]','[packet+4]').replace('[es:8]','[packet+8]')
        size=kernel_disk_bytes(30)
        code=f"""
KERNEL_LBA equ {KERNEL_LBA}
FAT_LBA equ {fat_lba(30)}
KERNEL_BYTES equ {kernel_bytes(30)}
KERNEL_DISK_BYTES equ {size}
KERNEL_SECTORS equ {size//512}
DISK_SECTOR_BYTES equ 512
PACKED_KERNEL_HEADER equ 16
"""+code
        data="""
packet: .long 0x334d434b,KERNEL_BYTES,198764,0
kernel_load_end: .word 0
"""
        harness="""
.global _start
_start:
 call kernel_parse_header
 jc fail
 cmp WORD PTR [kernel_load_end],KERNEL_LBA+389
 jne fail
 mov DWORD PTR [packet+8],KERNEL_DISK_BYTES
 call kernel_parse_header
 jc fail
 cmp WORD PTR [kernel_load_end],FAT_LBA
 jne fail
 inc DWORD PTR [packet+8]
 call kernel_parse_header
 jnc fail
 xor edi,edi
 jmp exit
fail: mov edi,1
exit: mov eax,60
 syscall
"""
        self.assertEqual(run_x86(code,data,harness),0)

    @unittest.skipUnless(platform.system()=='Linux' and
                         all(shutil.which(x) for x in ('gcc','ld','objcopy','readelf')),
                         'ELF linker and inspection tools required')
    def test_linked_workspace_range(self):
        import re
        with tempfile.TemporaryDirectory() as td:
            out=Path(td)
            extension=build(out)
            sections=subprocess.check_output(['readelf','-SW',str(out/'decoder.elf')],text=True)
            workspace=re.search(r'\.bss\s+NOBITS\s+([0-9a-f]+)\s+[0-9a-f]+\s+([0-9a-f]+)',sections)
            self.assertIsNotNone(workspace)
            address,size=(int(value,16) for value in workspace.groups())
            self.assertEqual(address,BOOTCODEC223_WORKSPACE_BASE)
            self.assertGreater(size,0)
            self.assertLessEqual(address+size,BOOTCODEC223_WORKSPACE_END)
            self.assertEqual(len(extension),BOOTCODEC223_BYTES)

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
            capacity=kernel_disk_bytes(30)
            output_bytes=kernel_bytes(30)+1
            asm=[f'''.intel_syntax noprefix
.code32
.global _start
.text
_start:
 mov eax,192
 mov ebx,{BOOTCODEC223_BASE}
 mov ecx,{BOOTCODEC223_BYTES+capacity}
 mov edx,7
 mov esi,0x32
 mov edi,-1
 xor ebp,ebp
 int 0x80
 cmp eax,{BOOTCODEC223_BASE}
 jne no_map
 mov eax,192
 mov ebx,{BOOTCODEC223_WORKSPACE_BASE}
 mov ecx,{BOOTCODEC223_WORKSPACE_BYTES}
 mov edx,3
 mov esi,0x32
 mov edi,-1
 xor ebp,ebp
 int 0x80
 cmp eax,{BOOTCODEC223_WORKSPACE_BASE}
 jne no_map
 mov esi,OFFSET FLAT:codec
 mov edi,{BOOTCODEC223_BASE}
 mov ecx,{BOOTCODEC223_BYTES}
 cld
 rep movsb
''']
            ro=['.section .rodata',f'codec: .incbin "{p / "codec.bin"}"']
            cases=[]
            for raw in samples():
                for method in METHODS[:-1]:cases.append((raw,pack_kernel_image(raw,method)))
            raw=bytes(range(256))*150
            cases += [(raw,deflate_variant(raw,0,zlib.Z_DEFAULT_STRATEGY)),(raw,deflate_variant(raw,9,zlib.Z_FIXED))]
            cases.append(large_kernel_fixture())
            # Test malformed streams that retain a valid length/header shape.
            for i,(raw,blob) in enumerate(cases):
                (p/f'raw{i}').write_bytes(raw);(p/f'packed{i}').write_bytes(blob)
                bad=bytearray(blob);bad[12]^=1
                (p/f'bad{i}').write_bytes(bad)
                ro.extend((f'raw{i}: .incbin "{p / f"raw{i}"}"',f'packed{i}: .incbin "{p / f"packed{i}"}"',f'bad{i}: .incbin "{p / f"bad{i}"}"'))
                asm.append(f'''
 mov esi,OFFSET FLAT:packed{i}
 mov edi,{KERNEL_STAGE_BASE}
 mov ecx,{len(blob)}
 rep movsb
 push 0
 push {len(raw)}
 push OFFSET FLAT:output
 push {capacity}
 push {KERNEL_STAGE_BASE}
 mov eax,{BOOTCODEC223_BASE+16}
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
 mov eax,{BOOTCODEC223_BASE+16}
 call eax
 add esp,20
 test eax,eax
 jnz fail
 push 0
 push {len(raw)}
 push OFFSET FLAT:output
 push {len(blob)-1}
 push OFFSET FLAT:packed{i}
 mov eax,{BOOTCODEC223_BASE+16}
 call eax
 add esp,20
 test eax,eax
 jnz fail
 mov edi,OFFSET FLAT:output
 mov ecx,{output_bytes}
 mov al,0xa5
 rep stosb
''')
            asm.insert(1,f''' mov edi,OFFSET FLAT:output
 mov ecx,{output_bytes}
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
            (p/'run.s').write_text('\n'.join(asm+ro+['.data','.balign 16','before: .long 0x12345678',f'output: .space {output_bytes}'])+'\n')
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
