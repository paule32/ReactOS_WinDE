"""Bind optional Ring-0 modules to the kernel image, never trust media alone."""
import hashlib
from pathlib import Path
from tools.build_subsystems91 import MODULES
MARKER=b'KMOD91 ISO MANIFEST V1'
def files(directory):
    return {name+'.kmod':(Path(directory)/(name+'.kmod')).read_bytes() for name in MODULES}
def header(directory):
    rows=[]
    for name,data in files(directory).items():
        digest=','.join(f'0x{x:02x}' for x in hashlib.sha256(data).digest())
        rows.append('{"/MODULES/'+name+'",'+str(len(data))+'u,{'+digest+'}}')
    return 'static const char kmod_marker91[]="KMOD91 ISO MANIFEST V1";\nstatic const struct {char path[48];unsigned size;unsigned char hash[32];} kmod_files91[]={'+','.join(rows)+'};\n'
def verify_kernel(directory,kernel):
    if MARKER not in kernel:return {}
    result=files(directory)
    for name,data in result.items():
        if hashlib.sha256(data).digest() not in kernel:raise ValueError('Stale kernel module: '+name)
    return result
