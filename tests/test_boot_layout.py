"""Check physical memory and disk layout, plus actual NASM builds when installed."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import shutil
import platform
import re
import struct
import subprocess
import tempfile
import unittest

from native_layout119 import LOAD_BASE, CODE_END, BSS_END, STAGE_BASE, CODE_BYTES
from boot_layout import (native_sectors, kernel_sectors, kernel_bytes, kernel_disk_bytes, fat_lba, native_lba,
                         SECTOR_BYTES, RAMDISK_SECTORS, NATIVE_SECTORS,
                         FLOPPY_BYTES, KERNEL_STAGE_BASE, KERNEL_BASE_30, RAMDISK_BASE,
                         RAMDISK_STAGE_BASE_30, NATIVE_LOAD_BASE, amiga_png_lba,
                         c64_rom_lba, C64_ROM_SECTORS, pad_kernel, BOOTCODEC223_BASE,
                         BOOTCODEC223_BYTES, BOOTCODEC223_WORKSPACE_BASE,
                         BOOTCODEC223_WORKSPACE_BYTES, BOOTCODEC223_WORKSPACE_END)

ROOT = Path(__file__).resolve().parents[1]
INC = ROOT / 'src/include/bootlayout.inc'


class BootLayout(unittest.TestCase):
    def test_disk_layout(self):
        expected = [(2, 5, 16), (6, 8, 32), (9, 15, 48), (16, 22, 64),
                    (23, 27, 80), (28, 29, 96), (30, 30, 416)]
        for first, last, sectors in expected:
            for stage in range(first, last + 1):
                with self.subTest(stage=stage):
                    self.assertEqual(kernel_sectors(stage), sectors)
                    self.assertEqual(kernel_disk_bytes(stage), sectors * 512)
                    self.assertEqual(kernel_bytes(stage), 458752 if stage == 30 else sectors * 512)
                    self.assertEqual(fat_lba(stage), 17 + sectors)
                    self.assertEqual(native_lba(stage), 17 + sectors + 64)
                    self.assertLessEqual(kernel_bytes(stage), 458752 if stage == 30 else 65536)
                    self.assertLessEqual((native_lba(stage) + native_sectors(stage))*SECTOR_BYTES, FLOPPY_BYTES)
        self.assertEqual((fat_lba(30), native_lba(30), native_lba(30)+NATIVE_SECTORS), (433, 497, 881))

    def test_stage30_physical_ranges(self):
        # Read the Stage 30 constants from the actual NASM include.
        text = INC.read_text().split('%if STAGE >= 30', 1)[1].split('%elif', 1)[0]
        text += (ROOT/'src/include/native_layout.inc').read_text()
        defs = dict((line.split()[1], int(line.split()[2], 0))
                    for line in text.splitlines() if line.strip().startswith('%define '))
        self.assertEqual(defs['KERNEL_SECTORS'], kernel_sectors(30))
        self.assertEqual(defs['KERNEL_BYTES'], kernel_bytes(30))
        codec=(ROOT/'src/bootcodec/decode223.c').read_text()
        self.assertEqual(int(re.search(r'^#define BOOT_MAX_OUTPUT (\d+)u$',codec,re.M).group(1)),kernel_bytes(30))
        ranges = [
            (0x20000, 0x20000+RAMDISK_SECTORS*512, 'FAT12 RAM-disk'),
            (0x28000, 0x30000, 'legacy scratch, PnP and ring-0 stack'),
            (0x30000, 0x30000+32*40+32*108, 'registry'),
            (defs['PMM_BITMAP_BASE'], defs['PMM_BITMAP_BASE']+8192, 'PMM used'),
            (defs['PMM_OWNED_BASE'], defs['PMM_OWNED_BASE']+8192, 'PMM owned'),
            (0x70000, 0x78000, 'native stack'),
            (0x78000, 0x98000, 'Amiga PNG / C64 ROM / dBASE recovery'),
            (0x98000, 0x9f000, 'dBASE network.kmod when BIOS memory permits'),
            (KERNEL_BASE_30, KERNEL_BASE_30+kernel_bytes(30), 'NASM kernel'),
            (BOOTCODEC223_WORKSPACE_BASE, BOOTCODEC223_WORKSPACE_END, 'boot decoder workspace'),
            (0x180000, 0x190000, 'RTL8139 DMA'),
            (0x190000, 0x194000, 'UHCI DMA'),
            (LOAD_BASE, CODE_END, 'native code'),
            (CODE_END, BSS_END, 'native BSS'),
        ]
        for (start, end, name), (next_start, _, next_name) in zip(ranges, ranges[1:]):
            self.assertLess(start, end, name)
            self.assertLessEqual(end, next_start, f'{name} overlaps {next_name}')
        self.assertEqual(ranges[-1][1], BSS_END)
        # During BIOS reads, staging occupies low memory; old FAT12 and
        # registry/PMM addresses may be overwritten BEFORE initialization.
        self.assertEqual(defs['KERNEL_BASE'], KERNEL_BASE_30)
        self.assertEqual(defs['KERNEL_STAGE_BASE'], KERNEL_STAGE_BASE)
        self.assertEqual(BOOTCODEC223_BASE+BOOTCODEC223_BYTES, KERNEL_STAGE_BASE)
        self.assertEqual(defs['RAMDISK_STAGE_BASE'], RAMDISK_STAGE_BASE_30)
        self.assertEqual(KERNEL_STAGE_BASE+kernel_disk_bytes(30), STAGE_BASE)
        self.assertLessEqual(STAGE_BASE+NATIVE_SECTORS*512, RAMDISK_STAGE_BASE_30)
        self.assertLessEqual(RAMDISK_STAGE_BASE_30+RAMDISK_SECTORS*512, 0x78000)
        self.assertEqual(amiga_png_lba(30),881)
        self.assertEqual(c64_rom_lba(30),1137)
        self.assertLessEqual((c64_rom_lba(30)+C64_ROM_SECTORS)*512,FLOPPY_BYTES)
        for i in range(kernel_sectors(30)):
            segment = KERNEL_STAGE_BASE//16 + i*32
            physical = segment*16
            self.assertLessEqual(segment,0xffff)
            self.assertEqual(physical,KERNEL_STAGE_BASE+i*512)
            self.assertLessEqual((physical & 0xffff)+512,0x10000)
        self.assertEqual((KERNEL_STAGE_BASE//16+(kernel_sectors(30)-1)*32)*16+512,0x40000)

    def test_reported_packed_kernel_size(self):
        # The reported LZMA packet takes 389 BIOS sectors. Verify that every
        # sector from the first through the last fits before the next payload.
        packed=198764
        sectors=(packed+SECTOR_BYTES-1)//SECTOR_BYTES
        self.assertEqual(sectors,389)
        self.assertGreater(packed,192*1024)
        self.assertEqual(kernel_disk_bytes(30)-packed,14228)
        self.assertLessEqual(KERNEL_STAGE_BASE+sectors*SECTOR_BYTES,STAGE_BASE)
        self.assertLessEqual(17+sectors,fat_lba(30))

    def test_padding_and_overflow_diagnostic(self):
        data = bytes([0x41])*67978
        padded = pad_kernel(data,30)
        self.assertEqual(len(padded),kernel_bytes(30))
        self.assertEqual(padded[:len(data)],data)
        self.assertEqual(padded[len(data):],bytes(kernel_bytes(30)-len(data)))
        with self.assertRaisesRegex(ValueError,'overflow 1 bytes'):
            pad_kernel(bytes(kernel_bytes(30)+1),30)
        with self.assertRaisesRegex(ValueError,'empty'):
            pad_kernel(b'',30)

    def test_project294_reported_overflow(self):
        # User's build: 320 KiB minus 176480 bytes remaining for supervisor.
        from tools.pack_kernel import MAX_OUTPUT, pack_kernel_image, unpack_kernel_image
        base = KERNEL_BASE_30 + (320 * 1024 - 176480)
        module = 180517
        self.assertEqual(base, 0x124ea0)
        self.assertEqual(module - 176480, 4037)
        self.assertEqual(kernel_bytes(30), MAX_OUTPUT)
        self.assertEqual(KERNEL_BASE_30 + kernel_bytes(30) - base - module, 127035)
        self.assertEqual(0x180000 - (KERNEL_BASE_30 + kernel_bytes(30)), 65536)
        # Synthetic payload exercises both the relocated size and BIOS staging slot;
        # it is not a measurement of the actual compressed guest kernel.
        raw = pad_kernel((bytes(range(256))*1296)[:base-KERNEL_BASE_30+module], 30)
        for method in ('lzss','deflate','lz4','lzma'):
            packed = pack_kernel_image(raw, method)
            self.assertLessEqual(len(packed), kernel_disk_bytes(30))
            self.assertEqual(unpack_kernel_image(packed), raw)
        with self.assertRaises(ValueError):
            pack_kernel_image(bytes(MAX_OUTPUT+1), 'lzma')

    def test_loader_relocation_order(self):
        loader = (ROOT/'src/loader.asm').read_text()
        kernel = (ROOT/'src/kernel/kernel.asm').read_text()
        self.assertIn('cmp ax,RAMDISK_STAGE_END/1024',loader)
        self.assertIn('cmp eax,0x200000',loader)
        self.assertLess(loader.index('call kernel_range_usable'),loader.index('call a20_test'))
        enter = loader.split('.enter:',1)[1].split('boot_relocate_payloads:',1)[0]
        self.assertLess(enter.index('call boot_relocate_payloads'),enter.index('jmp 0x08:KERNEL'))
        self.assertIn('org KERNEL',kernel)
        self.assertIn('mov eax,KERNEL\n call free_page',kernel)
        self.assertIn('%define KERNEL KERNEL_BASE',(ROOT/'src/include/bootinfo.inc').read_text())
        pmm = (ROOT/'src/kernel/mm/pmm.asm').read_text()
        self.assertIn('mov eax,PMM_FIRST',pmm.split('alloc_page:',1)[1])
        self.assertIn('cmp eax,PMM_FIRST*4096',pmm.split('free_page:',1)[1])
        self.assertIn('cmp eax,PMM_FIRST\n jb .reserve_low',pmm)

    @unittest.skipUnless(platform.system()=='Linux' and platform.machine()=='x86_64' and shutil.which('as') and shutil.which('ld'), 'Linux x86-64 GNU tools required')
    def test_relocation_and_e820_instructions(self):
        from test_resize_cursor import gas
        loader=(ROOT/'src/loader.asm').read_text()
        if 'call boot_unpack_kernel' in loader or 'boot_progress_init:' in loader:
            self.skipTest('Host relocation harness is not yet adapted to the packed-kernel boot UI path')
        e820='kernel_range_usable:'+loader.split('kernel_range_usable:',1)[1].split('%endif',1)[0]
        e820=e820.replace('mov esi,MAP','mov esi,OFFSET FLAT:map_entries')
        copy='boot_relocate_payloads:'+loader.split('boot_relocate_payloads:',1)[1].split('; Physical VESA',1)[0]
        for old,new in (('mov esi,KERNEL_STAGE_BASE','mov esi,OFFSET FLAT:stage_mem'),
                        ('mov edi,KERNEL_BASE','mov edi,OFFSET FLAT:dest_mem'),
                        ('mov esi,RAMDISK_STAGE_BASE','mov esi,OFFSET FLAT:fat_stage_mem'),
                        ('mov edi,KERNEL_STAGE_BASE','mov edi,OFFSET FLAT:stage_mem'),
                        ('mov edi,RAMDISK_STAGE_BASE','mov edi,OFFSET FLAT:fat_stage_mem'),
                        ('mov edi,RAMDISK_BASE','mov edi,OFFSET FLAT:stage_mem+65536')):
            copy=copy.replace(old,new)
        # Execute the loader's 16-bit segment calculation, mocking only ES.
        sector=loader.split('; advances by 32 paragraphs per sector, including the 64 KiB crossings.',1)[1].split('%else',1)[0]
        sector='host_sector_address:'+sector.replace('mov es,ax','mov word [host_es],ax')+'\n ret\n'
        code=gas(e820+'\n'+copy+'\n'+sector)
        regs=('rax','rcx','rdx','rbx','rbp','rsi','rdi')
        code=re.sub(r'\bpushad\b','\n'.join('push '+r for r in regs),code)
        code=re.sub(r'\bpopad\b','\n'.join('pop '+r for r in reversed(regs)),code)
        defs={'KERNEL_LBA':17,'KERNEL_BASE':KERNEL_BASE_30,'KERNEL_END':KERNEL_BASE_30+kernel_bytes(30),'KERNEL_BYTES':kernel_bytes(30),'KERNEL_STAGE_BASE':KERNEL_STAGE_BASE,'RAMDISK_SECTORS':RAMDISK_SECTORS,'DISK_SECTOR_BYTES':SECTOR_BYTES}
        source='.intel_syntax noprefix\n.code64\n'+''.join(f'.equ {k},{v}\n' for k,v in defs.items())+'.text\n'+code+'\n'+(ROOT/'src/tests/boot_relocate30_host.S').read_text()
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp)
            (p/'relocate.S').write_text(source)
            subprocess.run(['as','--64',str(p/'relocate.S'),'-o',str(p/'relocate.o')],check=True)
            subprocess.run(['ld','-m','elf_x86_64',str(p/'relocate.o'),'-o',str(p/'relocate')],check=True)
            r=subprocess.run([str(p/'relocate')],timeout=5)
            self.assertEqual(r.returncode,0,f'relocation host case {r.returncode}')

    @unittest.skipUnless(shutil.which('nasm'), 'NASM not installed')
    def test_assembler_layout_and_kernel_size(self):
        # Check the real assembler constants and actual flat binaries, not a
        # stand-in assembler. CI and MSYS2 can execute this test.
        includes = sorted({str(p.parent)+'/' for p in (ROOT/'src').rglob('*.asm')} |
                          {str(ROOT/'src/include')+'/'})
        flags = [arg for path in includes for arg in ('-I', path)]
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            probe = tmp/'layout.asm'
            probe.write_text('%include "bootlayout.inc"\n'
                             'dd KERNEL_BYTES,FAT_LBA,NATIVE_LBA,NATIVE_END_LBA,PMM_BITMAP_BASE,PMM_OWNED_BASE,KERNEL_BASE,KERNEL_STAGE_BASE,RAMDISK_STAGE_BASE,BOOTCODEC223_WORKSPACE_BASE,BOOTCODEC223_WORKSPACE_BYTES\n')
            out = tmp/'layout.bin'
            for stage in range(2, 31):
                subprocess.run(['nasm','-f','bin',f'-DSTAGE={stage}',*flags,str(probe),'-o',str(out)], check=True)
                values = struct.unpack('<11I', out.read_bytes())
                self.assertEqual(values[:4], (kernel_bytes(stage), fat_lba(stage), native_lba(stage), native_lba(stage)+native_sectors(stage)))
                if stage == 30:
                    self.assertEqual(values[4:], (0x32000,0x34000,KERNEL_BASE_30,KERNEL_STAGE_BASE,
                                               RAMDISK_STAGE_BASE_30,BOOTCODEC223_WORKSPACE_BASE,
                                               BOOTCODEC223_WORKSPACE_BYTES))
                else:
                    self.assertEqual(values[6:9],(0x10000,0x10000,0x20000))
            for stage, variants in [(28,[[]]),(29,[[]]),(30,[[],['-DTEST_FAULT=1'],['-DTEST_PAGEFAULT=1']])]:
                for variant in variants:
                    with self.subTest(stage=stage, variant=variant):
                        cmd = ['nasm','-f','bin',f'-DSTAGE={stage}','-DNATIVE28=1',*variant,*flags]
                        for source, expected in [('src/loader.asm',8192),('src/kernel/kernel.asm',kernel_bytes(stage))]:
                            subprocess.run([*cmd,str(ROOT/source),'-o',str(out)],check=True)
                            self.assertEqual(out.stat().st_size,expected)
                            if stage == 30 and source.endswith('kernel.asm'):
                                padded=out.read_bytes()
                                subprocess.run([*cmd,'-DKERNEL_UNPADDED=1',str(ROOT/source),'-o',str(out)],check=True)
                                self.assertEqual(pad_kernel(out.read_bytes(),30),padded)


if __name__ == '__main__':
    unittest.main()
