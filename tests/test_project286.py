"""Project 286: private GMP32 host regression and real relocated IA-32 PE test."""
from pathlib import Path
import platform
import errno
import re
import shutil
import subprocess
import tempfile
import unittest
ROOT=Path(__file__).resolve().parent
SRC=ROOT/'src/userland/gmp32'


def assemble_test_dll(out):
    """Use NASM when available. Alternative only for the test environment:
    translate the checked-in NASM instruction stream to LLVM Intel syntax.
    No C source participates in the DLL assembly or link."""
    out=Path(out)
    if shutil.which('nasm'):
        from tools.build_gmp32 import build
        return build(out)
    # NASM source contains only these directives plus Intel instructions.
    lines=['.intel_syntax noprefix']
    for raw in (SRC/'gmp32.asm').read_text().splitlines():
        code=raw.split(';',1)[0].strip()
        if not code or code=='bits 32':continue
        if code=='section .text code align=16':code='.text'
        elif code=='section .bss bss align=4':code='.bss'
        elif code.startswith('global '):code='.globl '+code.split()[1]
        elif code.startswith('alignb '):code='.balign '+code.split()[1]
        elif code.startswith('align '):code='.balign '+code.split()[1].rstrip(',')+',0x90'
        elif ': resb ' in code:code=code.replace(': resb ',': .zero ')
        else:code=re.sub(r'\b(byte|word|dword|qword)\s+\[',r'\1 ptr [',code)
        lines.append(code)
    asm=out/'gmp_test.s';asm.write_text('\n'.join(lines)+'\n')
    obj=out/'gmp32.obj';dll=out/'GMP32.DLL'
    subprocess.run(['clang','--target=i686-pc-windows-msvc','-c',asm,'-o',obj],check=True)
    subprocess.run(['lld-link','/dll','/noentry','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:0x61a00000','/def:'+str(SRC/'gmp32.def'),'/out:'+str(dll),'/implib:'+str(out/'GMP32.lib'),obj],check=True)
    return dll

class NasmSyntaxRegression(unittest.TestCase):
    def test_explicit_shift_counts(self):
        from tools.generate_gmp32_286 import convert
        implicit = r"(?im)^\s*(?:sal|sar|shl|shr|rol|ror|rcl|rcr)[ \t]+[^,;\r\n]+$"
        asm = (SRC/'gmp32.asm').read_text()
        self.assertIsNone(re.search(implicit, asm))
        sample = "shr edi\nsar esi\nshl eax, 31\nshr ebp, cl\nror dword ptr [eax]\n"
        converted, _ = convert(sample)
        for instruction in ('shr edi, 1', 'sar esi, 1', 'shl eax, 31',
                            'shr ebp, cl', 'ror dword [eax], 1'):
            self.assertIn(instruction, converted)


class PackedGmp32(unittest.TestCase):
    @unittest.skipUnless(shutil.which('lld-link') and (shutil.which('nasm') or shutil.which('clang')),
                         'PE toolchain required')
    def test_build_pack_modes_and_cabinet(self):
        from unittest.mock import patch
        from tools import build_gmp32
        from tools.pack_pe120 import PE, is_packed, u32
        import ctypes
        with tempfile.TemporaryDirectory() as work:
            work = Path(work)
            original = assemble_test_dll(work)
            plain = original.read_bytes()
            lib = (work/'GMP32.lib').read_bytes()
            # Standalone build routing: reuse actual linker output, no mock packing.
            # This also makes the test independent of the production NASM binary.
            out = work/'standalone'
            def linked(args, **kwargs):
                if any(str(arg).startswith('/out:') for arg in args):
                    (out/'GMP32.DLL').write_bytes(plain)
                    (out/'GMP32.lib').write_bytes(lib)
                return None
            with patch.object(build_gmp32, 'resolve', return_value=['fixture']), \
                    patch.object(build_gmp32.subprocess, 'run', side_effect=linked):
                result = build_gmp32.build(out)
                self.assertEqual(result.read_bytes(), plain)
                result = build_gmp32.build(out, pack_pe=True)
                packed = result.read_bytes()
                self.assertTrue(is_packed(packed))
                self.assertEqual((out/'GMP32.lib').read_bytes(), lib)
                # A subsequent build always starts from freshly linked bytes.
                self.assertEqual(build_gmp32.build(out).read_bytes(), plain)
            p, q = PE(plain), PE(packed)
            self.assertLess(len(packed), len(plain))
            self.assertEqual(p.dirs[0], q.dirs[0])
            self.assertEqual(p.relocs(), q.relocs())
            self.assertEqual(q.byname(b'.text')['rs'], 0)
            self.assertEqual(q.byname(b'.rdata')['rs'], 0)
            self.assertEqual(p.byname(b'.data')['rs'], 0)
            self.assertEqual(p.byname(b'.data')['vs'], q.byname(b'.data')['vs'])
            self.assertEqual(q.entry, q.byname(b'.loader')['va'])
            image = q.mapped()
            imp = q.dirs[1][0]
            self.assertEqual(q.dirs[1][1], 40)
            name = u32(image, imp+12)
            hint = u32(image, u32(image, imp))
            self.assertEqual(image[name:name+12], b'CABINET.DLL\0')
            self.assertEqual(image[hint+2:hint+2+len(b'RedeCabinetUnpackImage\0')], b'RedeCabinetUnpackImage\0')
            self.assertEqual(image[q.entry+35:q.entry+43], b'\xb8\x01\0\0\0\xc2\x0c\0')
            if not shutil.which('gcc'):
                self.skipTest('Host GCC required for actual CABINET decoder test')
            # Use the original kernel PE mapper and data restorer plus the
            # original CABINET decompressor, not the Python decompressor alone.
            k = ROOT/'src/kernel/userland'
            bridge = work/'bridge.c'
            bridge.write_text('''#include "pack.h"
#include "dll.h"
int map_gmp(const ul8 *f, ul32 n, ul8 *m, ul32 cap, ul32 base) {
    ul_pe p; ul_pack120 pack;
    return ul_pe_parse(f,n,&p) && ul_pe_map(f,n,&p,m,cap,base) &&
           ul_pack_info120(&p,m,base,&pack) && pack.state == CAB120_PENDING;
}
int export_gmp(const ul8 *f, ul32 n, ul8 *m, ul32 base, const char *name, ul32 *addr) {
    ul_module mod = {0};
    if (!ul_pe_parse(f,n,&mod.pe)) return 0;
    mod.image=m; mod.base=base; mod.refs=1;
    return ul_module_export(&mod,name,0,addr);
}
''')
            so = work/'cab.so'
            subprocess.run(['gcc','-shared','-fPIC','-O2','-Wall','-Wextra','-Werror',
                            '-I',str(k),str(bridge),str(ROOT/'src/userland/cabinet/cabinet.c'),
                            *(str(f) for f in sorted(k.glob('*.c'))),
                            str(ROOT/'src/native/fat32.c'),'-o',str(so)],check=True)
            dll = ctypes.CDLL(str(so))
            mapper = dll.map_gmp
            mapper.argtypes = [ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p,ctypes.c_uint,ctypes.c_uint]
            expand = dll.RedeCabinetExpandImage
            expand.argtypes = [ctypes.c_void_p,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint]
            export = dll.export_gmp
            export.argtypes = [ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p,ctypes.c_uint,ctypes.c_char_p,ctypes.POINTER(ctypes.c_uint)]
            names = (SRC/'gmp32.def').read_text().splitlines()[2:]
            self.assertEqual(len(names), 55)
            for base in (p.base, 0x5f000000):
                mapped = bytearray(q.size)
                buf = (ctypes.c_ubyte*len(mapped)).from_buffer(mapped)
                self.assertEqual(mapper(packed,len(packed),buf,len(mapped),base),1)
                expected = p.mapped(base)
                for section in p.sections:
                    if section['name'] != b'.text':
                        va, size = section['va'], max(section['rs'],section['vs'])
                        self.assertEqual(mapped[va:va+size],expected[va:va+size])
                orig = (ctypes.c_ubyte*len(expected)).from_buffer(expected)
                for name in names:
                    a,b = ctypes.c_uint(),ctypes.c_uint()
                    name = name.strip().encode('ascii')
                    self.assertEqual(export(plain,len(plain),orig,base,name,ctypes.byref(a)),1)
                    self.assertEqual(export(packed,len(packed),buf,base,name,ctypes.byref(b)),1)
                    self.assertEqual(a.value,b.value)
                self.assertEqual(expand(buf,len(mapped),q.byname(b'.packed')['va'],base),1)
                scratch = q.byname(b'.scratch')['va']
                text = p.byname(b'.text')
                self.assertEqual(mapped[scratch:scratch+text['rs']],expected[text['va']:text['va']+text['rs']])

@unittest.skipUnless(platform.system()=='Linux' and shutil.which('gcc'),'Linux GCC host tests')
class Project286(unittest.TestCase):
    def run_db(self,*extra):
        with tempfile.TemporaryDirectory() as work:
            exe=Path(work)/'fixture'
            subprocess.run(['gcc','-O2','-no-pie','-std=c11','-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-unused-variable','-DREDE_GMP285','-DREDE_BC267','-I',SRC,*extra,'src/tests/bytecode267_host.c','src/userland/dbasec/parser.c','src/userland/dbasec/preproc218.c',SRC/'reference286.c','-o',exe],cwd=ROOT,check=True)
            subprocess.run([exe],cwd=ROOT/'examples/bc267',check=True,timeout=100)
    def test_text_dos32(self):self.run_db()
    def test_gui_win32(self):self.run_db('-DREDE_DBASEW262')
    def test_calculator(self):
        with tempfile.TemporaryDirectory() as work:
            exe=Path(work)/'calc'
            subprocess.run(['gcc','-O2','-std=c11','-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-unused-variable','-DREDE_GMP285','-I',SRC,'src/tests/calculator168_host.c',SRC/'reference286.c','-o',exe],cwd=ROOT,check=True)
            subprocess.run([exe],check=True,timeout=30)
    @unittest.skipUnless(shutil.which('clang') and shutil.which('lld-link'),'LLVM toolchain required')
    def test_pe_loader(self):
        with tempfile.TemporaryDirectory() as work:
            work=Path(work);dll=assemble_test_dll(work);exe=work/'verify'
            subprocess.run(['gcc','-O2','-Wall','-Wextra','-Werror','src/tests/gmp32_286_loader.c','src/kernel/userland/pe_image.c','src/kernel/userland/dll.c','-o',exe],cwd=ROOT,check=True)
            names=(SRC/'gmp32.def').read_text().splitlines()[2:]
            subprocess.run([exe,dll,*(name.strip() for name in names)],check=True)
    @unittest.skipUnless(platform.machine() in ('x86_64','i686') and shutil.which('clang') and shutil.which('lld-link'),'IA-32 and LLVM toolchain required')
    def test_pe_real_ia32(self):
        with tempfile.TemporaryDirectory() as work:
            work=Path(work);dll=assemble_test_dll(work)
            blob=work/'blob.s';blob.write_text('.section .rodata\n.globl gmp286_blob,gmp286_end\ngmp286_blob:\n.incbin "'+str(dll)+'"\ngmp286_end:\n.section .note.GNU-stack,"",@progbits\n')
            exe=work/'test32'
            subprocess.run(['clang','--target=i386-unknown-linux-gnu','-march=i386','-fno-pie','-fno-pic','-fno-builtin','-fno-stack-protector','-ffreestanding','-O2','-nostdlib','-static','-fuse-ld=lld','-Wl,-e,_start','src/tests/gmp32_286_pe.c','src/kernel/userland/pe_image.c','src/kernel/userland/dll.c',blob,'-o',exe],cwd=ROOT,check=True)
            try:result=subprocess.run([exe],timeout=30)
            except OSError as exc:
                if exc.errno==errno.ENOEXEC:self.skipTest('Host kernel does not execute IA-32 ELF binaries')
                raise
            self.assertEqual(result.returncode,0,f'IA-32 fixture check line {result.returncode-1}')

@unittest.skipUnless(shutil.which('clang'), 'Clang PE32 compiler required')
class RdpCalculatorBuildRegression(unittest.TestCase):
    def test_rdp_server_strict_build(self):
        from tools.build_rdp278 import config, extract, SRC as rdp_src
        with tempfile.TemporaryDirectory() as tmp:
            work = Path(tmp)
            # Compile-only fixture; never use production RDP codes or TLS keys.
            config(work, 16, (b'compile-only fixture', [bytes(128)] * 5),
                   store=work/'codes.txt')
            bear = extract(work)
            flags = ['--target=i686-pc-windows-msvc', '-march=i386', '-Oz',
                     '-ffreestanding', '-fno-builtin', '-fno-stack-protector',
                     '-mno-stack-arg-probe', '-ffunction-sections', '-fdata-sections',
                     '-I'+str(rdp_src/'libc'), '-I'+str(work),
                     '-I'+str(bear/'inc'), '-I'+str(bear/'src'),
                     '-DREDE_FREESTANDING=1', '-DBR_USE_WIN32_RAND=0',
                     '-DBR_USE_WIN32_TIME=0', '-DBR_USE_URANDOM=0',
                     '-DBR_RDRAND=0', '-DBR_INT128=0', '-DBR_UMUL128=0',
                     '-DBR_AES_X86NI=0', '-DBR_SSE2=0', '-DBR_64=0',
                     '-Wall', '-Wextra', '-Werror']
            for name in ('server', 'crt'):
                obj = work/(name+'.obj')
                subprocess.run(['clang', *flags, '-c', str(rdp_src/(name+'.c')),
                                '-o', str(obj)], check=True)
                self.assertGreater(obj.stat().st_size, 0)


if __name__=='__main__':unittest.main()
