"""Regression tests for the dBASE menu when the optical drive is unavailable."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import unittest

from boot_layout import shell_bundle_lba, SHELL_BUNDLE_MAX, net235_lba, NET235_BYTES
from tools.net_manifest70 import header
from tools.shell_bundle54 import RECOVERY235, build_bundle, parse_bundle
from tools.pack_kernel import packed_info

ROOT = Path(__file__).resolve().parents[1]
PE = ROOT / 'dist/shell54'
K = ROOT / 'src/kernel/userland'
IMAGE = ROOT / 'reactos-de-stage30.img'


@unittest.skipUnless(IMAGE.is_file(), 'build the regular Stage 30 image first')
class Stage235(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.disk = IMAGE.read_bytes()
        start = shell_bundle_lba(30)*512
        cls.bundle = cls.disk[start:start+SHELL_BUNDLE_MAX]

    def test_boot_files(self):
        info = packed_info(self.bundle)
        self.assertLess(info.packed_size, SHELL_BUNDLE_MAX)
        files = parse_bundle(self.bundle)
        self.assertEqual(tuple(files), RECOVERY235)
        for name, data in files.items():
            self.assertEqual(data, (PE/name).read_bytes())
        at = net235_lba(30)*512
        module = (ROOT/'dist/kmods/network.kmod').read_bytes()
        self.assertEqual(self.disk[at:at+NET235_BYTES], module.ljust(NET235_BYTES, b'\0'))
        self.assertIn('SHELL32.EXE', parse_bundle(build_bundle(PE)))

    def test_corruption(self):
        size = packed_info(self.bundle).packed_size
        with self.assertRaises(ValueError):
            parse_bundle(self.bundle[:size-1])
        # KCP2 checksums the output. The first token must be a literal,
        # so changing the first literal actually changes the decoded bytes.
        self.assertLess(self.bundle[16], 128)
        for offset in (0, 4, 8, 12, 17):
            data = bytearray(self.bundle)
            data[offset] ^= 128
            with self.assertRaises(ValueError):
                parse_bundle(data)
        # A final match can point to another identical run of zeros.
        # Either reject the mutation or recover every file byte-for-byte.
        data = bytearray(self.bundle)
        data[size-1] ^= 128
        try:
            restored = parse_bundle(data)
        except ValueError:
            pass
        else:
            self.assertEqual(restored, parse_bundle(self.bundle))
        for offset in (4, 8):
            data = bytearray(self.bundle)
            struct.pack_into('<I', data, offset, 0xffffffff)
            with self.assertRaises(ValueError):
                parse_bundle(data)

    @unittest.skipUnless(shutil.which('gcc'), 'requires gcc')
    def test_supervisor_no_cd(self):
        # Exercise the actual supervisor image source, including the SHA-256 gate.
        source = r'''
#include "shell_service.h"
#include "net_hashes70.h"
#include "sha25675.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static ul8 boot[UL_SHELL_BUNDLE_MAX];
#define BUNDLE boot
typedef struct { ul_shell54 service; int recovery235; } shell_state54;
#include "image.inc"
static unsigned live;
static void *get(void *ctx, ul32 size) { (void)ctx; live++; return malloc(size); }
static void put(void *ctx, void *p) { (void)ctx; assert(live && p); live--; free(p); }
int main(int argc, char **argv)
{
    assert(argc==3);
    FILE *f=fopen(argv[1],"rb");
    assert(f && fread(boot,1,sizeof boot,f)==sizeof boot);
    fclose(f);
    ul_backend ops={.alloc=get,.release=put};
    shell_state54 s={0};
    ul8 *p=0;
    ul32 size=0;
    const char *names[]={"DNSSET  EXE","NICSET  EXE","FTPSET  EXE","PRINTSETEXE",
                         "KERNEL32DLL","TVISION DLL","CABINET DLL","WINSPOOLDRV"};
    const char *dns="DBASE      /DNSSET  EXE";
    assert(!app_image70(&s,dns,&ops,&p,&size));
    s.recovery235=1;
    for (unsigned i=0;i<sizeof names/sizeof names[0];i++) {
        char path[24]="DBASE      /";
        memcpy(path+12,names[i],12);
        assert(app_image70(&s,path,&ops,&p,&size) && size>64 && p && live==1);
        put(NULL,p);
    }
    assert(!app_image70(&s,"DBASE      /NET        /PING    EXE",&ops,&p,&size));
    boot[12]^=1;
    assert(!app_image70(&s,dns,&ops,&p,&size) && !p && !size && !live);
    f=fopen(argv[2],"rb");
    assert(f && fread(boot,1,sizeof boot,f)>0);
    fclose(f);
    /* Correct outer and SH54 checksums, wrong PE hash. */
    assert(ul_shell_image54(boot,dns,&ops,&p,&size));
    put(NULL,p);
    assert(!app_image70(&s,dns,&ops,&p,&size) && !p && !size && !live);
    return 0;
}
'''
        with tempfile.TemporaryDirectory() as d:
            t = Path(d)
            (t/'net_hashes70.h').write_text(header(PE))
            (t/'image.inc').write_text((K/'boot/netapps.inc').read_text().split('/* One cooperative foreground',1)[0])
            (t/'test.c').write_text(source)
            (t/'bundle').write_bytes(self.bundle)
            for name, data in parse_bundle(self.bundle).items():
                if name == 'DNSSET.EXE':
                    data = data[:-1] + bytes([data[-1]^1])
                (t/name).write_bytes(data)
            (t/'wrong').write_bytes(build_bundle(t, recovery=True))
            exe = t/'test'
            subprocess.run(['gcc','-DREDE_DOS_HOST','-Wall','-Wextra','-Werror','-I',t,
                            '-I',K,'-I',ROOT/'src/common',t/'test.c',*sorted(K.glob('*.c')),
                            ROOT/'src/native/fat32.c',ROOT/'src/common/sha25675.c','-o',exe],check=True)
            subprocess.run([exe,t/'bundle',t/'wrong'],check=True,timeout=30)


if __name__ == '__main__':
    unittest.main()
