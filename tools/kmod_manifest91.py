"""Bind optional Ring-0 modules to the kernel image, never trust media alone."""
import hashlib
from pathlib import Path
from tools.build_subsystems91 import MODULES
MARKER=b'KMOD91 ISO MANIFEST V1'
def files(directory):
    result={name+'.kmod':(Path(directory)/(name+'.kmod')).read_bytes() for name in MODULES}
    driver=Path(directory)/'rtl8139.sys'
    if driver.is_file():result[driver.name]=driver.read_bytes()
    audio=Path(directory)/'audio.sys'
    if audio.is_file():result[audio.name]=audio.read_bytes()
    bochs=Path(directory)/'bochs.sys'
    if bochs.is_file():result[bochs.name]=bochs.read_bytes()
    vmware=Path(directory)/'vmware.sys'
    if vmware.is_file():result[vmware.name]=vmware.read_bytes()
    virtgpu=Path(directory)/"virtgpu.sys"
    if virtgpu.is_file():result[virtgpu.name]=virtgpu.read_bytes()
    qxl=Path(directory)/"qxl.sys"
    if qxl.is_file():result[qxl.name]=qxl.read_bytes()
    return result
def header(directory):
    rows=[]
    for name,data in files(directory).items():
        digest=','.join(f'0x{x:02x}' for x in hashlib.sha256(data).digest())
        rows.append('{"/MODULES/'+name+'",'+str(len(data))+'u,{'+digest+'}}')
    return 'static const char kmod_marker91[]="KMOD91 ISO MANIFEST V1";\nstatic const struct {char path[48];unsigned size;unsigned char hash[32];} kmod_files91[]={'+','.join(rows)+'};\n'
def verify_kernel(directory,kernel):
    if MARKER not in kernel:return {}
    result=files(directory)
    if b'/MODULES/rtl8139.sys' in kernel and 'rtl8139.sys' not in result:raise ValueError('Missing RTL8139.SYS')
    if b'/MODULES/audio.sys' in kernel and 'audio.sys' not in result:raise ValueError('Missing AUDIO.SYS')
    if b'/MODULES/bochs.sys' in kernel and 'bochs.sys' not in result:raise ValueError('Missing BOCHS.SYS')
    if b'/MODULES/vmware.sys' in kernel and 'vmware.sys' not in result:raise ValueError('Missing VMWARE.SYS')
    if b"/MODULES/virtgpu.sys" in kernel and "virtgpu.sys" not in result:raise ValueError("Missing VIRTGPU.SYS")
    if b"/MODULES/qxl.sys" in kernel and "qxl.sys" not in result:raise ValueError("Missing QXL.SYS")
    for name,data in result.items():
        if hashlib.sha256(data).digest() not in kernel:raise ValueError('Stale kernel module: '+name)
    return result
