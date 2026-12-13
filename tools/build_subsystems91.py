"""Package the existing subsystem algorithms as import-free PE32 services."""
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
MODULES={
 'usbcore':(2,['drivers/usb/'+n+'.c' for n in ('manager','drives','volume','storage','bulk')]+['native/fat32.c']),
 'fat32':(3,['native/fat32.c']),
 'exfat':(4,['kernel/kmod/exfat.c']),
 'registry':(5,['native/hive.c','native/fat32.c']),
 'network':(6,['native/network/'+n+'.c' for n in ('network','dns','net')]),
 'truetype':(7,['native/ttf.c','native/raster.c']),
 'wmframe':(8,['kernel/kmod/wm_geometry.c']),
}
def build_all(out,cc=None,link=None):
    cc,link=pe_tools(cc,link);out=Path(out).resolve();out.mkdir(parents=True,exist_ok=True)
    results=[]
    for name,(kind,sources) in MODULES.items():
        target=out/(name+'.kmod')
        with tempfile.TemporaryDirectory() as d:
            asm=Path(d)/'meta.s';asm.write_text(f'.section .kmod,"dr"\n.long 0x444f4d4b,52,4\n.short 1,0,1,0,0,0\n.long 0,{kind}\n.rva _KmodInitialize\n.rva _KmodShutdown\n.rva modname\n.long 0,0\nmodname:\n.asciz "{name}.kmod"\n')
            flags=['-DREDE_FREESTANDING=1',f'-DKMOD_KIND={kind}','-ffreestanding','-march=i386','-mno-stack-arg-probe','-fno-builtin','-fno-stack-protector','-Os','-Wall','-Wextra','-Werror']
            objects=[]
            for i,src in enumerate([ROOT/'src'/s for s in sources+['kernel/kmod/subsystem.c','native/runtime.c']]+[asm]):
                obj=Path(d)/f'{i}.obj';subprocess.run([*cc,'--target=i686-pc-windows-msvc',*(flags if src.suffix=='.c' else []),'-c',str(src),'-o',str(obj)],check=True);objects.append(str(obj))
            subprocess.run([*link,'/machine:x86','/timestamp:0','/subsystem:native','/nodefaultlib','/entry:KmodInitialize','/fixed:no','/dynamicbase','/safeseh:no','/base:0x10000000','/out:'+str(target),*objects],check=True)
        results.append(target)
    return results
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--cc');p.add_argument('--link');p.add_argument('--out',default=ROOT/'dist/kmods');a=p.parse_args()
    for path in build_all(a.out,a.cc,a.link):print(path)
