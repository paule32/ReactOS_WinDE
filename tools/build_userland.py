"""Compile the experimental userland core, without linking it into the boot kernel."""
import argparse, os, pathlib, shlex, subprocess
root=pathlib.Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--cc',default=os.getenv('NATIVE_CC','gcc'))
a=p.parse_args()
out=root/'dist/userland';out.mkdir(parents=True,exist_ok=True)
for src in sorted((root/'src/kernel/userland').glob('*.c')):
    subprocess.run([*shlex.split(a.cc),'-m32','-march=i386','-ffreestanding','-I',str(root/'src/userland/tvision'),'-fno-builtin','-fno-pic','-fno-pie','-fno-stack-protector','-Os','-Wall','-Wextra','-Werror','-c',str(src),'-o',str(out/(src.stem+'.o'))],check=True)
for src in sorted((root/'src/kernel/userland').glob('*.S')):
    subprocess.run([*shlex.split(a.cc),'-m32','-march=i386','-ffreestanding','-c',str(src),'-o',str(out/(src.stem+'.o'))],check=True)
