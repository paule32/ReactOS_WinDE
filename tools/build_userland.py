"""Compile the experimental userland core, without linking it into the boot kernel."""
try:
    from .build_report227 import install as _install_report227
except ImportError:
    from build_report227 import install as _install_report227
_install_report227()
import argparse, os, pathlib, shlex, subprocess
try:
 from .source_manifest import group
except ImportError:
 from source_manifest import group
root=pathlib.Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--cc',default=os.getenv('NATIVE_CC','gcc'))
a=p.parse_args()
out=root/'dist/userland';out.mkdir(parents=True,exist_ok=True)
for src in group(root,'kernel','boot_core'):
    subprocess.run([*shlex.split(a.cc),'-m32','-march=i386','-ffreestanding','-I',str(root/'src/userland/tvision'),'-fno-builtin','-fno-pic','-fno-pie','-fno-stack-protector','-Os','-Wall','-Wextra','-Werror','-c',str(src),'-o',str(out/(src.stem+'.o'))],check=True)
for src in group(root,'kernel','experimental_asm'):
    subprocess.run([*shlex.split(a.cc),'-m32','-march=i386','-ffreestanding','-c',str(src),'-o',str(out/(src.stem+'.o'))],check=True)
