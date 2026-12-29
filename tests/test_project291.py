"""Project 291: clean global block cache and actual ATA/ISO call sites."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import shutil, subprocess, tempfile, unittest, os
from unittest.mock import patch
ROOT=Path(__file__).resolve().parents[1]
K=ROOT/'src/kernel/userland'

class Project291(unittest.TestCase):
    @unittest.skipUnless(shutil.which('gcc'),'gcc required')
    def test_cache_ata_iso_and_pressure(self):
        with tempfile.TemporaryDirectory() as work:
            exe=Path(work)/'cache291'
            legacy=Path(work)/'legacy.o'
            subprocess.run(['gcc','-O2','-Wall','-Wextra','-Werror','-DREDE_ATA_HOST_TEST',
                '-DREDE_ATA_LEGACY_HOST291','-DREDE_FREESTANDING','-DREDE_RETRO30',
                '-Data_pio_write=legacy_ata_write','-Data_pio_read=legacy_ata_read',
                '-Data_pio_identify=legacy_ata_identify','-Data_pio_flush=legacy_ata_flush',
                '-Data_stage250=legacy_ata_stage',
                '-c',str(ROOT/'src/native/ata_pio.c'),'-o',str(legacy)],check=True)
            subprocess.run(['gcc','-O2','-Wall','-Wextra','-Werror','-DREDE_ATA_HOST_TEST',
                '-DREDE_TEXTUI_MODULE','-DREDE_FAT_ATA_TEST','-DREDE_KMOD91','-DREDE_FREESTANDING','-DREDE_DISKCACHE291',
                str(ROOT/'src/tests/disk_cache291_host.c'),str(K/'disk_cache291.c'),str(K/'iso9660.c'),
                str(ROOT/'src/native/ata_pio.c'),str(ROOT/'src/native/fat32.c'),str(legacy),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True,timeout=20)
    @unittest.skipUnless(shutil.which('clang'),'clang required')
    def test_freestanding_ia32(self):
        with tempfile.TemporaryDirectory() as work:
            flags=['clang','-m32','-march=i386','-ffreestanding','-fno-builtin','-Oz','-Wall','-Wextra','-Werror']
            for i,source in enumerate((K/'disk_cache291.c',K/'iso9660.c',K/'shell_service.c',K/'boot/pagefile.c',ROOT/'src/native/ata_pio.c')):
                subprocess.run([*flags,'-DREDE_TEXTUI_MODULE','-DREDE_KMOD91','-DREDE_FREESTANDING','-DREDE_DISKCACHE291','-c',str(source),'-o',str(Path(work)/f'{i}.o')],check=True)
            subprocess.run([*flags,'-DREDE_FREESTANDING','-DREDE_RETRO30','-c',str(ROOT/'src/native/ata_pio.c'),'-o',str(Path(work)/'native.o')],check=True)
    def test_build_cache_budget_stamp(self):
        from tools.build_stamp160 import source_digest
        with patch.dict(os.environ,{'REDE_DISKCACHE_MIB':'8'}):a=source_digest(ROOT)
        with patch.dict(os.environ,{'REDE_DISKCACHE_MIB':'16'}):b=source_digest(ROOT)
        self.assertNotEqual(a,b)
    def test_lifecycle_and_coherency_wiring(self):
        for name in ('boot_shell.c','desktop153.inc','amiga174.inc'):
            s=(K/'boot'/name).read_text()
            self.assertIn('cache_start291(e);',s);self.assertIn('BOOT_PA_FN291(e)',s)
        self.assertIn('cache_stop291();',(K/'boot/desktop153.inc').read_text())
        self.assertIn('cache_stop291();',(K/'boot/boot_shell.c').read_text())
        self.assertIn('native_bind291(dc291_native_invalidate)',(K/'boot/disk_cache_boot291.h').read_text())
        self.assertIn('invalidate291(d,l);',(ROOT/'src/native/ata_pio.c').read_text())
        self.assertIn('out->compare ? ata_batch_uncached291 : ata_batch253',(K/'store250.inc').read_text())
        self.assertIn('if(read==ata_pio_read)read=ata_read_uncached291',(K/'boot/pagefile.c').read_text())
        # Live handoffs keep the same supervisor and must not tear down the cache.
        for name in ('desktop219.inc','environment221.inc'):
            self.assertNotIn('cache_stop291',(K/'boot'/name).read_text())

if __name__=='__main__':unittest.main()
