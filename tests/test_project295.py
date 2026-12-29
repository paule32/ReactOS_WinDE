"""Project 295: wide synchronous ATA transfers and FAT extent batching."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import shutil, subprocess, tempfile, unittest
ROOT=Path(__file__).resolve().parents[1]
K=ROOT/'src/kernel/userland'
class Project295(unittest.TestCase):
    @unittest.skipUnless(shutil.which('gcc'),'gcc required')
    def test_wide_ata_fat_cache(self):
        with tempfile.TemporaryDirectory() as work:
            exe=Path(work)/'storage295';legacy=Path(work)/'legacy.o'
            subprocess.run(['gcc','-O2','-Wall','-Wextra','-Werror','-DREDE_ATA_HOST_TEST',
                '-DREDE_ATA_LEGACY_HOST291','-DREDE_FREESTANDING','-DREDE_RETRO30',
                '-Data_pio_write=legacy_ata_write','-Data_pio_read=legacy_ata_read',
                '-Data_pio_identify=legacy_ata_identify','-Data_pio_flush=legacy_ata_flush',
                '-Data_stage250=legacy_ata_stage',
                '-c',str(ROOT/'src/native/ata_pio.c'),'-o',str(legacy)],check=True)
            subprocess.run(['gcc','-O2','-Wall','-Wextra','-Werror','-DREDE_ATA_HOST_TEST',
                '-DREDE_TEXTUI_MODULE','-DREDE_FAT_ATA_TEST','-DREDE_KMOD91','-DREDE_FREESTANDING','-DREDE_DISKCACHE291',
                str(ROOT/'src/tests/storage295_host.c'),str(K/'disk_cache291.c'),str(K/'iso9660.c'),str(K/'boot/pagefile.c'),
                str(ROOT/'src/native/ata_pio.c'),str(ROOT/'src/native/fat32.c'),str(legacy),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True,timeout=30)
    @unittest.skipUnless(shutil.which('clang'),'clang required')
    def test_ia32_storage(self):
        flags=['clang','-m32','-march=i386','-ffreestanding','-fno-builtin','-Oz','-Wall','-Wextra','-Werror']
        defs=['-DREDE_FREESTANDING','-DREDE_TEXTUI_MODULE','-DREDE_KMOD91','-DREDE_DISKCACHE291']
        with tempfile.TemporaryDirectory() as work:
            for i,src in enumerate((K/'disk_cache291.c',K/'iso9660.c',K/'atapi.c',K/'shell_service.c',K/'boot/pagefile.c',ROOT/'src/native/ata_pio.c',ROOT/'src/native/fat32.c')):
                subprocess.run([*flags,*defs,'-c',str(src),'-o',str(Path(work)/f'{i}.o')],check=True)
            subprocess.run([*flags,'-DREDE_FREESTANDING','-DREDE_RETRO30','-c',str(ROOT/'src/native/ata_pio.c'),'-o',str(Path(work)/'legacy.o')],check=True)
if __name__=='__main__':unittest.main()
