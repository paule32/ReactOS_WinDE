"""Build trusted native-ABI RTL8139.SYS, a standard relocatable PE32 image."""
try:
    from .build_report227 import install as _install_report227
except ImportError:
    from build_report227 import install as _install_report227
_install_report227()
import argparse, subprocess, tempfile
from pathlib import Path
try:
    from .pe_toolchain52 import pe_tools
except ImportError:
    from pe_toolchain52 import pe_tools
ROOT=Path(__file__).resolve().parents[1]
def build(out=None,cc=None,link=None):
    cc,link=pe_tools(cc,link)
    target=Path(out or ROOT/'dist/kmods/rtl8139.sys').resolve();target.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory() as d:
        d=Path(d);asm=d/'meta.s'
        asm.write_text('.section .kmod,"dr"\n.long 0x444f4d4b,52,3\n.short 1,0,1,0,5,0\n.long 0,9\n.rva _KmodInitialize\n.rva _KmodShutdown\n.rva modname\n.long 0,0\nmodname:\n.asciz "rtl8139.sys"\n')
        flags=['-DREDE_FREESTANDING=1','-DKMOD_KIND=9','-ffreestanding','-march=i386','-mno-stack-arg-probe','-fno-builtin','-fno-stack-protector','-Oz','-Wall','-Wextra','-Werror']
        sources=[ROOT/'src'/p for p in ('drivers/network/rtl8139.c','drivers/network/pci.c','kernel/kmod/subsystem.c','native/runtime.c')]+[asm]
        objects=[]
        for i,src in enumerate(sources):
            obj=d/f'{i}.obj';subprocess.run([*cc,'--target=i686-pc-windows-msvc',*(flags if src.suffix=='.c' else []),'-c',str(src),'-o',str(obj)],check=True);objects.append(str(obj))
        subprocess.run([*link,'/machine:x86','/timestamp:0','/subsystem:native','/nodefaultlib','/entry:KmodInitialize','/fixed:no','/dynamicbase','/safeseh:no','/base:0x10000000','/out:'+str(target),*objects],check=True)
    return target
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--out');p.add_argument('--cc');p.add_argument('--link');a=p.parse_args();print(build(a.out,a.cc,a.link))
