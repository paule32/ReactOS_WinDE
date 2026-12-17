"""Create a new BIOS HDD image; never write a physical device or overwrite a file."""
import argparse, pathlib, shutil, struct, subprocess, sys, tempfile
from tools.make_hdd import create
from tools.pack_kernel import METHODS
from tools.import_file import import_root
ROOT=pathlib.Path(__file__).resolve().parent
START=4096

def assemble(payload, output, mib=512, shell_dir=None):
    payload=pathlib.Path(payload).read_bytes()
    if len(payload)!=1474560 or payload[510:512]!=b'\x55\xaa' or any(payload[446:510]):
        raise ValueError('expected Stage 30 EDD boot payload with empty partition table')
    output=pathlib.Path(output)
    with tempfile.TemporaryDirectory() as d:
        part=pathlib.Path(d)/'fat.img';create(part,mib)
        if shell_dir:
            from tools.build_shell54 import NET_NAMES
            extra=('GMP32.DLL',) if (pathlib.Path(shell_dir)/'gmp286.on').is_file() else ()
            for name in ('SHELL32.EXE','KERNEL32.DLL','TVISION.DLL',*NET_NAMES,*extra):
                source=pathlib.Path(shell_dir)/name
                if name in NET_NAMES and not source.is_file():continue # old fixture or standalone assembly
                import_root(part,source,name)
        # Hidden sectors must match partition start, including backup BPB.
        with part.open('r+b') as f:
            for sector in (0,6):
                f.seek(sector*512+28);f.write(struct.pack('<I',START))
        mbr=bytearray(payload[:512]);struct.pack_into('<B3sB3sII',mbr,446,0x80,b'\xfe\xff\xff',0x0c,b'\xfe\xff\xff',START,mib*2048)
        # Sparse copy, preserving zeros without allocating the full disk.
        with output.open('xb') as f, part.open('rb') as src:
            f.write(mbr);f.write(payload[512:]);f.seek(START*512)
            while (chunk:=src.read(1024*1024)):
                if any(chunk):f.write(chunk)
                else:f.seek(len(chunk),1)
            f.truncate((START+mib*2048)*512)
    return output

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--stage',type=int,choices=[30],default=30);p.add_argument('--mib',type=int,default=512);p.add_argument('--output',type=pathlib.Path,default=ROOT/'dist/reactos-de-stage30-usb.img');p.add_argument('--pack-pe',action='store_true');p.add_argument('--pack-kernel',type=str.lower,choices=METHODS,default='lzss');p.add_argument('--pack-native',type=str.lower,choices=('none',*METHODS),default='none');a=p.parse_args()
    if a.output.exists():p.error('output already exists')
    subprocess.run([sys.executable,str(ROOT/'build.py'),'--stage','30','--native','--usb-boot','--pack-kernel',a.pack_kernel,'--pack-native',a.pack_native,*(['--pack-pe'] if a.pack_pe else [])],check=True,cwd=ROOT)
    a.output.parent.mkdir(parents=True,exist_ok=True)
    print(assemble(ROOT/'reactos-de-stage30-usb-boot.img',a.output,a.mib,ROOT/'dist/shell54'))
