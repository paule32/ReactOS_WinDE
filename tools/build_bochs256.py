"""Build standalone native PE32 BOCHS.SYS probe (not auto-loaded)."""
from pathlib import Path
import subprocess, tempfile
try:
    from .pe_toolchain52 import pe_tools
except ImportError:
    from pe_toolchain52 import pe_tools
ROOT = Path(__file__).resolve().parents[1]
def build(out=None):
    cc, link = pe_tools()
    target = Path(out or ROOT/'dist/video/bochs.sys').resolve()
    target.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as d:
        obj = Path(d)/'bochs.obj'
        subprocess.run([*cc,'--target=i686-pc-windows-msvc','-c',str(ROOT/'src/drivers/video/bochs_pe256.s'),'-o',str(obj)],check=True)
        subprocess.run([*link,'/machine:x86','/timestamp:0','/subsystem:native','/nodefaultlib','/entry:DriverEntry','/fixed:no','/safeseh:no','/export:BochsProbe','/out:'+str(target),str(obj)],check=True)
    return target
if __name__ == '__main__':
    print(build())
