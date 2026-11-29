"""Check physical memory and disk layout, plus actual NASM builds when installed."""
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import unittest

from boot_layout import (kernel_sectors, kernel_bytes, fat_lba, native_lba,
                         SECTOR_BYTES, RAMDISK_SECTORS, NATIVE_SECTORS,
                         FLOPPY_BYTES)

ROOT = Path(__file__).resolve().parent
INC = ROOT / 'src/include/bootlayout.inc'


class BootLayout(unittest.TestCase):
    def test_disk_layout(self):
        expected = [(2, 5, 16), (6, 8, 32), (9, 15, 48), (16, 22, 64),
                    (23, 27, 80), (28, 29, 96), (30, 30, 128)]
        for first, last, sectors in expected:
            for stage in range(first, last + 1):
                with self.subTest(stage=stage):
                    self.assertEqual(kernel_sectors(stage), sectors)
                    self.assertEqual(kernel_bytes(stage), sectors * 512)
                    self.assertEqual(fat_lba(stage), 17 + sectors)
                    self.assertEqual(native_lba(stage), 17 + sectors + 64)
                    self.assertLessEqual(kernel_bytes(stage), 65536)
                    self.assertLessEqual((native_lba(stage) + NATIVE_SECTORS)*SECTOR_BYTES, FLOPPY_BYTES)
        self.assertEqual((fat_lba(30), native_lba(30), native_lba(30)+NATIVE_SECTORS), (145, 209, 337))

    def test_stage30_physical_ranges(self):
        # Read the Stage 30 constants from the actual NASM include.
        text = INC.read_text().split('%if STAGE >= 30', 1)[1].split('%elif', 1)[0]
        defs = dict((line.split()[1], int(line.split()[2], 0))
                    for line in text.splitlines() if line.strip().startswith('%define '))
        self.assertEqual(defs['KERNEL_SECTORS'], kernel_sectors(30))
        ranges = [
            (0x10000, 0x10000+kernel_bytes(30), 'NASM kernel'),
            (0x20000, 0x20000+RAMDISK_SECTORS*512, 'FAT12 RAM-disk'),
            (0x28000, 0x30000, 'legacy scratch, PnP and ring-0 stack'),
            (0x30000, 0x30000+32*40+32*108, 'registry'),
            (defs['PMM_BITMAP_BASE'], defs['PMM_BITMAP_BASE']+8192, 'PMM used'),
            (defs['PMM_OWNED_BASE'], defs['PMM_OWNED_BASE']+8192, 'PMM owned'),
            (0x40000, 0x50000, 'native code'),
            (0x50000, 0x70000, 'native BSS'),
            (0x70000, 0x78000, 'native stack'),
            (0x180000, 0x190000, 'RTL8139 DMA'),
            (0x190000, 0x194000, 'UHCI DMA'),
        ]
        for (start, end, name), (next_start, _, next_name) in zip(ranges, ranges[1:]):
            self.assertLess(start, end, name)
            self.assertLessEqual(end, next_start, f'{name} overlaps {next_name}')
        self.assertLessEqual(ranges[-1][1], 0x200000)
        # Last BIOS read ends exactly at the 64 KiB boundary. No sector wraps.
        self.assertEqual((kernel_sectors(30)-1)*512, 0xfe00)
        self.assertEqual((kernel_sectors(30)-1)*512+512, 0x10000)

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
                             'dd KERNEL_BYTES,FAT_LBA,NATIVE_LBA,NATIVE_END_LBA,PMM_BITMAP_BASE,PMM_OWNED_BASE\n')
            out = tmp/'layout.bin'
            for stage in range(2, 31):
                subprocess.run(['nasm','-f','bin',f'-DSTAGE={stage}',*flags,str(probe),'-o',str(out)], check=True)
                values = struct.unpack('<6I', out.read_bytes())
                self.assertEqual(values[:4], (kernel_bytes(stage), fat_lba(stage), native_lba(stage), native_lba(stage)+128))
                if stage == 30:
                    self.assertEqual(values[4:], (0x32000,0x34000))
            for stage, variants in [(28,[[]]),(29,[[]]),(30,[[],['-DTEST_FAULT=1'],['-DTEST_PAGEFAULT=1']])]:
                for variant in variants:
                    with self.subTest(stage=stage, variant=variant):
                        cmd = ['nasm','-f','bin',f'-DSTAGE={stage}','-DNATIVE28=1',*variant,*flags]
                        for source, expected in [('src/loader.asm',8192),('src/kernel/kernel.asm',kernel_bytes(stage))]:
                            subprocess.run([*cmd,str(ROOT/source),'-o',str(out)],check=True)
                            self.assertEqual(out.stat().st_size,expected)


if __name__ == '__main__':
    unittest.main()
