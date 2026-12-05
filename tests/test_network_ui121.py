"""Stage 121 real C UI and native network owner (mock hardware, no live NIC)."""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

from pathlib import Path
import shutil, subprocess, tempfile, unittest
ROOT=Path(__file__).resolve().parents[1]
@unittest.skipUnless(shutil.which('clang') and shutil.which('gcc'),'C host compilers required')
class NetworkUI121(unittest.TestCase):
    def test_ui(self):
        with tempfile.TemporaryDirectory() as d:
            exe=Path(d)/'ui121'
            subprocess.run(['clang','-Wall','-Wextra','-Werror','-no-pie','-DREDE_SHELL54','-DREDE_TEXTUI_MODULE',str(ROOT/'tests/nic121_host.c'),str(ROOT/'src/userland/tvision/tvision.c'),str(ROOT/'src/userland/shell32/fsproxy.c'),str(ROOT/'src/common/sha25675.c'),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True)
    def kernel(self,minimal):
        with tempfile.TemporaryDirectory() as d:
            exe=Path(d)/'net121'
            src=ROOT/'src/native/network'
            subprocess.run(['gcc','-O2','-fno-builtin','-Wall','-Wextra','-Werror','-Wno-misleading-indentation','-ffunction-sections','-fdata-sections','-Wl,--gc-sections',*(['-DREDE_NET105_MINIMAL=1'] if minimal else []),str(ROOT/'tests/network121_host.c'),*[str(src/f) for f in ('network.c','dns.c','net.c','net_dispatch.c')],'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True)
    def test_native_fallback(self):self.kernel(True)
    def test_full_and_module_dispatch(self):self.kernel(False)
if __name__=='__main__':unittest.main()
