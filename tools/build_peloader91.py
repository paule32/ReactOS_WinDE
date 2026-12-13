"""Build the freestanding PE32 mapping service, without CRT/imports."""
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
def build(out,cc=None,link=None):
    cc,link=pe_tools(cc,link)
    src=ROOT/'src/kernel/kmod';out=Path(out).resolve();out.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory() as d:
        objects=[]
        for name in ('pe32.c','peloader.c','peloader.s','../userland/pe_image.c','../userland/dll.c','../../native/runtime.c'):
            obj=Path(d)/(Path(name).name+'.obj')
            flags=['-DREDE_FREESTANDING=1','-ffreestanding','-march=i386','-mno-stack-arg-probe','-fno-builtin','-fno-stack-protector','-Os','-Wall','-Wextra','-Werror'] if name.endswith('.c') else []
            subprocess.run([*cc,'--target=i686-pc-windows-msvc',*flags,'-c',str(src/name),'-o',str(obj)],check=True);objects.append(str(obj))
        subprocess.run([*link,'/machine:x86','/timestamp:0','/subsystem:native','/nodefaultlib','/entry:KmodInitialize','/fixed:no','/dynamicbase','/safeseh:no','/base:0x10000000','/out:'+str(out),*objects],check=True)
    return out
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--cc');p.add_argument('--link');p.add_argument('--out',default=ROOT/'dist/kmods/peloader.kmod');a=p.parse_args();print(build(a.out,a.cc,a.link))
