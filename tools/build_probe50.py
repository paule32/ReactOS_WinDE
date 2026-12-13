"""Build trusted i386 PE32 loader/CPU test fixtures; not normal applications."""
try:
    from .build_report227 import install as _install_report227
except ImportError:
    from build_report227 import install as _install_report227
_install_report227()
import argparse, pathlib, subprocess
if __package__:
    from .pe_toolchain52 import pe_tools
else:
    from pe_toolchain52 import pe_tools
ROOT=pathlib.Path(__file__).resolve().parents[1]
NAMES=('LEAF.DLL','PARENT.DLL','EXTRA.DLL','PROBE.EXE','FAULT.EXE','DATA.TXT')
def build(cc=None,link=None,out=None):
    cc,link=pe_tools(cc,link)
    out=pathlib.Path(out or ROOT/'dist/userland-probe');out.mkdir(parents=True,exist_ok=True)
    src=ROOT/'src/tests/userland50'
    for i,name in enumerate(('leaf','parent','extra','probe','fault')):
        obj=out/(name+'.obj')
        subprocess.run([*cc,'--target=i686-pc-windows-msvc','-march=i386','-ffreestanding','-fno-builtin','-fno-stack-protector','-Os','-Wall','-Wextra','-Werror','-c',str(src/(name+'.c')),'-o',str(obj)],check=True)
        dll=i<3;base=0x61000000+i*0x100000 if dll else 0x62000000+(i-3)*0x100000
        dest=out/(name.upper()+('.DLL' if dll else '.EXE'))
        args=[*link,'/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/timestamp:0','/base:'+hex(base),'/out:'+str(dest)]
        if dll:args+=['/dll','/entry:DllMain@12','/implib:'+str(out/(name+'.lib'))]
        else:args+=['/entry:entry','/subsystem:console']
        args+=[str(obj)]
        if name=='parent':args+=[str(out/'leaf.lib')]
        if name=='probe':args+=[str(out/'parent.lib')]
        subprocess.run(args,check=True)
    (out/'DATA.TXT').write_bytes(b'REDE')
    return out
def ensure(out=None):
    out=pathlib.Path(out or ROOT/'dist/userland-probe')
    missing=[name for name in NAMES if not (out/name).is_file() or not (out/name).stat().st_size]
    if missing:
        print('Missing Ring-3 test fixtures: '+', '.join(missing),flush=True)
        print('Building complete PE32 fixture set (PE_CC / PE_LINK)...',flush=True)
        try:
            build(out=out)
        except (OSError, subprocess.CalledProcessError) as exc:
            raise SystemExit('Cannot build Ring-3 fixtures. Set PE_CC and PE_LINK to clang and lld-link (or run tools/build_probe50.py explicitly). '+str(exc)) from exc
        if any(not (out/name).is_file() or not (out/name).stat().st_size for name in NAMES):
            raise SystemExit('Ring-3 fixture build did not produce all required files')
        print('Fixture set regenerated; create a fresh dedicated test disk before booting.',flush=True)
    return out
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--cc');p.add_argument('--link');a=p.parse_args()
    try:
        print(build(a.cc,a.link))
    except (OSError, subprocess.CalledProcessError) as exc:
        p.exit(1, f"PE32 build failed: {exc}\nSet PE_CC and PE_LINK or pass --cc and --link.\n")
