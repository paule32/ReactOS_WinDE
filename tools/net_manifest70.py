"""Bind cooperative executable images to the trusted kernel build (SHA-256)."""
import hashlib
from pathlib import Path
from tools.shell_bundle54 import packed_name
from tools.build_shell54 import NET_APPS,NET_NAMES

def files(directory):
    out={}
    for name in ('KERNEL32.DLL','TVISION.DLL',*NET_NAMES):
        data=(Path(directory)/name).read_bytes()
        if not 64<=len(data)<=1024*1024 or data[:2]!=b'MZ':
            raise ValueError(f'Invalid network PE: {name}')
        out[name]=data
    return out

def header(directory):
    rows=[]
    for name,data in files(directory).items():
        digest=','.join(f'0x{x:02x}' for x in hashlib.sha256(data).digest())
        rows.append('{"'+name+'","'+packed_name(name)[:-1].decode('ascii')+'",'+str(len(data))+'u,{'+digest+'},'+str(int(name in NET_APPS))+'}')
    return 'static const struct {char name[16],packed[12];unsigned size;unsigned char hash[32];int executable;} net_images70[]={'+','.join(rows)+'};\n'

def verify_kernel(directory,kernel):
    result=files(directory)
    for name,data in result.items():
        if hashlib.sha256(data).digest() not in kernel:
            raise ValueError(f'Stale network image: {name}; rebuild with build.py')
    return {name:data for name,data in result.items() if name in NET_NAMES}
