"""Stage 197: command, format confirmation, ISO PE placement and manifest."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import struct, subprocess, tempfile, shutil, unittest
from build_iso import stage_win32_apps
from tools.build_shell54 import NET_IMAGES232, NET_DIRS232
from tools.build_shell54 import GRAPH_APPS, GRAPH_FORMAT, GRAPH_IPCONFIG
from tools.net_manifest70 import header
ROOT = Path(__file__).resolve().parents[1]
class Storage197(unittest.TestCase):
    @unittest.skipUnless(shutil.which('gcc'), 'GCC required')
    def test_host_models(self):
        for name in ('format197_host.c', 'console197_host.c'):
            with self.subTest(name=name), tempfile.TemporaryDirectory() as d:
                exe = Path(d)/'test'
                subprocess.run(['gcc','-no-pie','-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-unused-variable','-Wno-misleading-indentation',str(ROOT/'src/tests'/name),'-o',str(exe)],check=True)
                subprocess.run([str(exe)],check=True)
    @unittest.skipUnless(shutil.which('gcc'), 'GCC required')
    def test_real_supervisor_format(self):
        k=ROOT/'src/kernel/userland'; n=ROOT/'src/native'
        with tempfile.TemporaryDirectory() as d:
            exe=Path(d)/'service197'
            subprocess.run(['gcc','-DREDE_DOS_HOST','-O2','-Wall','-Wextra','-Werror','-Wno-misleading-indentation',str(ROOT/'src/tests/format197_service_host.c'),*map(str,sorted(k.glob('*.c'))),str(n/'fat32.c'),*[str(n/'network'/f) for f in ('network.c','dns.c','net.c')],'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True)
    @unittest.skipUnless((ROOT/'dist/shell54'/GRAPH_FORMAT).is_file(),'PE build required')
    def test_pe_and_iso(self):
        pe = ROOT/'dist/shell54'
        data = (pe/GRAPH_FORMAT).read_bytes()
        off = struct.unpack_from('<I',data,60)[0]
        self.assertEqual(data[off:off+6],b'PE\0\0L\1')
        self.assertEqual(struct.unpack_from('<H',data,off+24+68)[0],3)
        # Stage 244 can store the original import names in compressed .rdata.
        from tools.pack_pe120 import PE
        original = PE(data).stored_data()
        self.assertIn(b'RedeFsCall', original.get(b'.rdata', data))
        self.assertIn('FORMAT.EXE',header(pe))
        files = {internal:(pe/internal).read_bytes() for internal,_,_,_ in GRAPH_APPS}
        files.update({n:(pe/n).read_bytes() for row in NET_IMAGES232.values() for n in row})
        for name in (GRAPH_FORMAT,'DISKINFO.EXE','CHKDSK.EXE'):
            files[name]=(pe/name).read_bytes()
        with tempfile.TemporaryDirectory() as d:
            stage_win32_apps(Path(d),files)
            self.assertEqual((Path(d)/'WIN32/APPS/FORMAT.EXE').read_bytes(),data)
            self.assertNotIn(GRAPH_FORMAT,files)
            for name in ('DISKINFO.EXE','CHKDSK.EXE'):
                self.assertEqual((Path(d)/'WIN32/APPS'/name).read_bytes(),files[name])
if __name__ == '__main__': unittest.main()
