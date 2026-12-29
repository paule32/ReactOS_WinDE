"""Two real network states plus a fresh, memory-backed FAT32 system volume."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]

class Stage231(unittest.TestCase):
    @unittest.skipUnless(shutil.which('gcc'), 'GCC required')
    def test_routing_registry(self):
        k, n = ROOT/'src/kernel/userland', ROOT/'src/native'
        with tempfile.TemporaryDirectory() as out:
            exe = Path(out)/'network231'
            subprocess.run(['gcc', '-DREDE_DOS_HOST', '-O1', '-Wall', '-Wextra', '-Werror',
                            '-Wno-misleading-indentation', '-fno-builtin', '-ffunction-sections',
                            '-fdata-sections', '-Wl,--gc-sections', ROOT/'src/tests/network231_host.c',
                            *sorted(k.glob('*.c')), n/'fat32.c', ROOT/'src/userland/ws2_32/ws2_32.c',
                            *[n/'network'/f for f in ('network.c','dns.c','net.c','net_dispatch.c')],
                            '-o',exe], check=True)
            subprocess.run([exe], check=True, timeout=30)

    def test_iso_layout(self):
        from build_iso import stage_win32_apps
        from tools.build_shell54 import NET_IMAGES232, NET_DIRS232
        from tools.build_shell54 import GRAPH_APPS
        names = ('ROUTE.EXE','ARP.EXE','NSLOOKUP.EXE','TRACERT.EXE')
        files = {internal: internal.encode() for internal, *_ in GRAPH_APPS}
        files.update({n:n.encode() for row in NET_IMAGES232.values() for n in row})
        files.update({app:app.encode() for app in (*names,'PING.EXE')})
        with tempfile.TemporaryDirectory() as out:
            stage_win32_apps(Path(out),files)
            for name in names:
                for area,internal in zip(NET_DIRS232,NET_IMAGES232[name]):
                    self.assertEqual((Path(out)/area/'NET'/name).read_bytes(),internal.encode())

if __name__ == '__main__':
    unittest.main()
