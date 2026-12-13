"""Build experimental PE32 DLL and, when present, applications via clang/lld-link."""
try:
    from .build_report227 import install as _install_report227
except ImportError:
    from build_report227 import install as _install_report227
_install_report227()
import argparse, pathlib, subprocess, shlex
try:
 from .source_manifest import group
except ImportError:
 from source_manifest import group
ROOT=pathlib.Path(__file__).resolve().parents[1]
def build(cc='clang',link='lld-link'):
 out=ROOT/'dist/userapps';out.mkdir(parents=True,exist_ok=True)
 src=ROOT/'src/userland'; tv=src/'tvision'
 def compile(p,obj,extra=()):
  subprocess.run([*shlex.split(cc),'--target=i686-pc-windows-msvc','-march=i386','-ffreestanding','-fno-builtin','-fno-stack-protector','-Os','-Wall','-Wextra','-Werror',*extra,'-c',str(p),'-o',str(obj)],check=True)
 obj=out/'tvision.obj';compile(tv/'tvision.c',obj,['-DTV_BUILD'])
 subprocess.run([*shlex.split(link),'/dll','/noentry','/machine:x86','/nodefaultlib','/safeseh:no','/base:0x61000000','/dynamicbase:no','/out:'+str(out/'TVISION.DLL'),'/implib:'+str(out/'tvision.lib'),str(obj)],check=True)
 for i,p in enumerate(group(ROOT,'userland','experimental_apps')):
  obj=out/(p.stem+'.obj');compile(p,obj,['-I'+str(tv)])
  subprocess.run([*shlex.split(link),'/entry:app_entry','/subsystem:console','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:'+hex(0x62000000+i*0x100000),'/out:'+str(out/(p.stem.upper()+'.EXE')),str(obj),str(out/'tvision.lib')],check=True)
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--cc',default='clang');p.add_argument('--link',default='lld-link');a=p.parse_args();build(a.cc,a.link)
