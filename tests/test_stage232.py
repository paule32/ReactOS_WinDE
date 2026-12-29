"""Build the ISO first to exercise every NET image from the published medium."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import shutil, subprocess, tempfile, unittest
from tools.net_manifest70 import header
from tools.build_shell54 import NET_DIRS232, NET_IMAGES232, NET_NAMES
from build_iso import stage_win32_apps

ROOT=Path(__file__).resolve().parents[1]
K=ROOT/'src/kernel/userland'
PE=ROOT/'dist/shell54'
ISO=ROOT/'dist/reactos-de-stage30.iso'

class Stage232(unittest.TestCase):
    def test_namespace(self):
        names=set('PING IPCONFIG FTP FTPSRV NETSTAT TELNET NETDUMP ROUTE ARP TRACERT NSLOOKUP'.split())
        self.assertEqual(set(NET_IMAGES232), {name+'.EXE' for name in names})
        self.assertEqual(len(set(NET_NAMES)),len(NET_NAMES))
        with tempfile.TemporaryDirectory() as d:
            tree=Path(d)
            files={name:name.encode() for name in NET_NAMES}
            stage_win32_apps(tree,files)
            self.assertFalse((tree/'WIN32/APPS/NET').exists())
            for i,area in enumerate(NET_DIRS232):
                dest=tree/area/'NET'
                self.assertEqual({p.name for p in dest.iterdir()},set(NET_IMAGES232))
                for name,row in NET_IMAGES232.items():
                    self.assertEqual((dest/name).read_bytes(),row[i].encode())
                    self.assertNotIn(row[i],files)
    @unittest.skipUnless(ISO.is_file() and shutil.which('gcc'),'ISO and GCC required')
    def test_real_net_loaders(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)
            (p/'net_hashes70.h').write_text(header(PE))
            (p/'image.inc').write_text((K/'boot/netapps.inc').read_text().split('/* One cooperative foreground',1)[0])
            exe=p/'loader'
            subprocess.run(['gcc','-DREDE_DOS_HOST','-Wall','-Wextra','-Werror','-I',p,'-I',K,
                            ROOT/'src/tests/net232_iso_host.c',*sorted(K.glob('*.c')),
                            ROOT/'src/native/fat32.c',ROOT/'src/common/sha25675.c','-o',exe],check=True)
            subprocess.run([exe,ISO],check=True,timeout=30)
if __name__=='__main__':unittest.main()
