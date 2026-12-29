"""Stage 119 layout checks and host execution of the actual loader instructions.
The x86-64 harness translates the small NASM subset; it does not emulate BIOS.
"""
import _repo  # Set up project imports for direct test execution.
import pathlib, platform, shutil, struct, subprocess, tempfile, unittest
from native_layout119 import (check, image_info, STAGE_BASE, RAMDISK_STAGE,
    LOAD_BASE, CODE_END, BSS_END, CODE_BYTES, BSS_BYTES, SECTORS, META_OFFSET, META_MAGIC)
from boot_layout import (native_lba, native_sectors, amiga_png_lba, c64_rom_lba,
    shell_bundle_lba, SHELL_BUNDLE_MAX, FLOPPY_BYTES)

ROOT = pathlib.Path(__file__).resolve().parents[1]

class NativeLayout119(unittest.TestCase):
    def test_layout(self):
        check()
        self.assertEqual(native_sectors(28),128)
        self.assertEqual(native_sectors(29),128)
        self.assertEqual(SECTORS,384)
        self.assertEqual(STAGE_BASE+CODE_BYTES,RAMDISK_STAGE)
        self.assertEqual(RAMDISK_STAGE+32768,0x78000)
        self.assertGreaterEqual(LOAD_BASE,0x194000)
        self.assertEqual(CODE_END-LOAD_BASE,CODE_BYTES)
        self.assertEqual(BSS_END-CODE_END,BSS_BYTES)
        self.assertEqual(BSS_END,0x210000)
        self.assertEqual((native_lba(30),amiga_png_lba(30),c64_rom_lba(30),shell_bundle_lba(30)),(497,881,1137,1146))
        self.assertLessEqual(shell_bundle_lba(30)*512+SHELL_BUNDLE_MAX,FLOPPY_BYTES)

    def test_metadata(self):
        b=bytearray(CODE_BYTES);b[:8]=b'RDN4\x01\0\0\0'
        struct.pack_into('<4I',b,META_OFFSET,META_MAGIC,70000,CODE_END,CODE_END+1000)
        self.assertEqual(image_info(b),(70000,CODE_END,CODE_END+1000))
        self.assertEqual(image_info(b[:70000]),(70000,CODE_END,CODE_END+1000))
        with self.assertRaises(ValueError):image_info(b[:69999])
        for i,v in ((0,0),(1,207),(1,CODE_BYTES+1),(2,CODE_END-1),(3,BSS_END+1),(3,CODE_END-1)):
            broken=b.copy();struct.pack_into('<I',broken,META_OFFSET+4*i,v)
            with self.subTest(field=i,value=v),self.assertRaises(ValueError):image_info(broken)
        b[70000]=1
        with self.assertRaises(ValueError):image_info(b)

    @unittest.skipUnless(platform.system()=='Linux' and shutil.which('as') and shutil.which('ld') and shutil.which('objcopy'),'Linux ELF tools required')
    def test_linker_limits(self):
        with tempfile.TemporaryDirectory() as d:
            p=pathlib.Path(d)
            for code,bss,ok in ((70000,130000,True),(CODE_BYTES,4,False),(8,BSS_BYTES+1,False)):
                src=p/'fake.s';obj=p/'fake.o';elf=p/'fake.elf';raw=p/'fake.bin'
                src.write_text(f'.section .native_api,"a"\n.globl rede_native_api\nrede_native_api:\n.ascii "RDN4"\n.long 1\n.space 184\n.section .native_editor158,"a"\n.space 12\n.section .native_retro173,"a"\n.space 8\n.text\n.space {code},0x90\n.bss\n.space {bss}\n')
                subprocess.run(['as','--32',str(src),'-o',str(obj)],check=True)
                for ld in ['ld']+(['ld.lld'] if shutil.which('ld.lld') else []):
                    r=subprocess.run([ld,'-m','elf_i386','-T',str(ROOT/'src/native/native.ld'),str(obj),'-o',str(elf)],capture_output=True)
                    self.assertEqual(r.returncode==0,ok,r.stderr.decode())
                    if ok:
                        subprocess.run(['objcopy','-O','binary',str(elf),str(raw)],check=True)
                        self.assertEqual(image_info(raw.read_bytes()),(228+code,CODE_END,CODE_END+bss))

    @unittest.skipUnless(platform.system()=='Linux' and platform.machine()=='x86_64' and shutil.which('gcc'),'Linux x86-64 host required')
    def test_loader_instructions(self):
        from test_resize_cursor import gas
        text=(ROOT/'src/loader.asm').read_text()
        relocate_body=text.split('boot_relocate_native119:',1)[1].split('%ifdef PACK223\n; Verify',1)[0]
        import re
        relocate_body=re.sub(r'%ifdef PACK223\n.*?%else\n(.*?)%endif',r'\1',relocate_body,flags=re.S)
        relocate_body=re.sub(r'%ifdef PACK223\n.*?%endif','',relocate_body,flags=re.S)
        relocate='boot_relocate_native119:'+relocate_body.rsplit('%endif',1)[0]
        e820='kernel_range_usable:'+text.split('kernel_range_usable:',1)[1].split('%endif',1)[0]
        e820=e820.replace('mov esi,MAP','mov esi,OFFSET FLAT:map_entries119')
        sector=text.split('load_native:',1)[1].split('%if STAGE >= 30',1)[1].split('%else',1)[0]
        sector='native_sector119:\n push rbx\n mov word [lba],di\n'+sector.replace('mov es,ax','mov word [host_es],ax')+'\n movzx eax,word [host_es]\n shl eax,4\n pop rbx\n ret\n'
        regs=('rax','rcx','rdx','rbx','rbp','rsi','rdi')
        code=gas(relocate+'\n'+e820+'\n'+sector).replace('pushad','\n'.join('push '+r for r in regs)).replace('popad','\n'.join('pop '+r for r in reversed(regs))).replace('push ecx','push rcx').replace('pop ecx','pop rcx')
        defs=dict(NATIVE_STAGE_BASE=STAGE_BASE,NATIVE_STAGE_END=STAGE_BASE+CODE_BYTES,NATIVE_LOAD_BASE=LOAD_BASE,NATIVE_CODE_END=CODE_END,NATIVE_BSS_BASE=CODE_END,NATIVE_BSS_END=BSS_END,NATIVE_META_OFFSET=META_OFFSET,NATIVE_META_MAGIC=META_MAGIC,KERNEL_BASE=0x100000,BOOT_HIGH_END=BSS_END,NATIVE_LBA=native_lba(30))
        asm='.intel_syntax noprefix\n.text\n'+''.join(f'.equ {k},{v}\n' for k,v in defs.items())+code+'''
.globl relocate119, usable119, native_sector119
relocate119:
 call boot_relocate_native119
 setc al
 movzx eax,al
 ret
usable119:
 call kernel_range_usable
 setc al
 movzx eax,al
 ret
.data
lba: .word 0
host_es: .word 0
.section .note.GNU-stack,"",@progbits
'''
        with tempfile.TemporaryDirectory() as d:
            p=pathlib.Path(d);(p/'loader.S').write_text(asm)
            subprocess.run(['gcc','-O2','-fno-pie','-no-pie','-Wall','-Wextra','-Werror',f'-DNATIVE_DISK_LBA119={native_lba(30)}','-I',str(ROOT/'src/include'),str(ROOT/'src/tests/native_layout119_host.c'),str(p/'loader.S'),'-o',str(p/'test')],check=True)
            subprocess.run([str(p/'test')],check=True,timeout=10)

if __name__=='__main__':unittest.main()
