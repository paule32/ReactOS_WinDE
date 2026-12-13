"""Build the trusted relocatable AUDIO.SYS driver (no user-mode imports)."""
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
    target=Path(out or ROOT/'dist/kmods/audio.sys').resolve();target.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        d=Path(tmp); asm=d/'meta.s'
        asm.write_text('.section .kmod,"dr"\n.long 0x444f4d4b,52,3\n.short 1,0,1,0,5,0\n.long 0,10\n.rva _KmodInitialize\n.rva _KmodShutdown\n.rva modname\n.long 0,0\nmodname:\n.asciz "audio.sys"\n')
        flags=['-DREDE_FREESTANDING=1','-DPCM189_MODULE=1','-ffreestanding','-march=i386','-mno-stack-arg-probe','-fno-builtin','-fno-stack-protector','-Oz','-Wall','-Wextra','-Werror']
        objects=[]
        for i,src in enumerate([ROOT/'src/drivers/audio/pcm187.c',ROOT/'src/kernel/kmod/audio189.c.inc',ROOT/'src/native/runtime.c',asm]):
            obj=d/f'{i}.obj';subprocess.run([*cc,'--target=i686-pc-windows-msvc',*(flags+['-x','c'] if src!=asm else []),'-c',str(src),'-o',str(obj)],check=True);objects.append(str(obj))
        subprocess.run([*link,'/machine:x86','/timestamp:0','/subsystem:native','/nodefaultlib','/entry:KmodInitialize','/fixed:no','/dynamicbase','/safeseh:no','/base:0x10000000','/out:'+str(target),*objects],check=True)
    return target
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--out');p.add_argument('--cc');p.add_argument('--link');a=p.parse_args();print(build(a.out,a.cc,a.link))
