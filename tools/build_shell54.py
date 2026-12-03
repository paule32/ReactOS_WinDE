"""Build dBASE PE32 programs, DLLs and optional CABINET code compression."""
import argparse
import subprocess
from pathlib import Path
try:
    from .pe_toolchain52 import pe_tools
    from .build_help import embed, DEFAULT
except ImportError:
    from pe_toolchain52 import pe_tools
    from build_help import embed, DEFAULT
ROOT=Path(__file__).resolve().parents[1]
NAMES=('SHELL32.EXE','KERNEL32.DLL','TVISION.DLL')
NET_APPS={'PING.EXE':'ping70.c','IPCONFIG.EXE':'ipconfig70.c','NETSTAT.EXE':'netstat78.c','TELNET.EXE':'telnet74.c','FTP.EXE':'ftp72.c','FTPSRV.EXE':'ftpsrv122.c','TRACERT.EXE':'tracert105.c','ARP.EXE':'arp105.c','ROUTE.EXE':'route105.c','NSLOOKUP.EXE':'nslookup105.c','NETDUMP.EXE':'netdump105.c','DISKINFO.EXE':'diskinfo115.c','CHKDSK.EXE':'chkdsk115.c'}
NET_NAMES=('WS2_32.DLL','CRYPTO.DLL','CABINET.DLL',*NET_APPS)
def build(cc=None,link=None,out=None,pack=False):
    cc,link=pe_tools(cc,link)
    out=Path(out or ROOT/'dist/shell54').resolve();out.mkdir(parents=True,exist_ok=True)
    src=ROOT/'src';tv=src/'userland/tvision';shell=src/'userland/shell32'
    embed(DEFAULT,out/'help_catalog.inc')
    def compile(source,stem,*extra):
        obj=out/(stem+'.obj')
        subprocess.run([*cc,'--target=i686-pc-windows-msvc','-march=i386','-ffreestanding','-fno-builtin','-fno-stack-protector','-mno-stack-arg-probe','-Oz','-Wall','-Wextra','-Werror',*extra,'-c',str(source),'-o',str(obj)],check=True)
        return str(obj)
    def dll(name,base,obj,*deps):
        subprocess.run([*link,'/dll','/noentry','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:'+hex(base),'/out:'+str(out/(name+'.DLL')),'/implib:'+str(out/(name+'.lib')),obj,*deps],check=True)
    dll('CABINET',0x61400000,compile(src/'userland/cabinet/cabinet120.c','cabinet120'))
    dll('TVISION',0x61000000,compile(tv/'tvision.c','tvision54','-DTV_BUILD'))
    dll('KERNEL32',0x61100000,compile(src/'userland/kernel32/kernel32.c','kernel3254','-DREDE_K32_BUILD'))
    rt=compile(src/'native/runtime.c','netapp_runtime','-DREDE_FREESTANDING=1')
    share_hash=compile(src/'common/sha25675.c','share122_hash')
    dll('WS2_32',0x61200000,compile(src/'userland/ws2_32/ws2_32.c','ws2_32_70','-DREDE_WS2_BUILD'),rt,str(out/'KERNEL32.lib'))
    dll('CRYPTO',0x61300000,compile(src/'userland/crypto/crypto75.c','crypto75'),compile(src/'common/sha25675.c','sha25675'),rt)
    for i,(name,source) in enumerate(NET_APPS.items()):
        app=compile(src/'userland/netapps'/source,'netapp_'+name.split('.')[0])
        subprocess.run([*link,'/entry:app_entry','/subsystem:console','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:'+hex(0x63000000+i*0x100000),'/stack:65536,65536','/out:'+str(out/name),app,rt,*([share_hash] if name=='FTPSRV.EXE' else []),str(out/'KERNEL32.lib'),str(out/'WS2_32.lib')],check=True)
    defs=('-DREDE_NETWORK70=1','-DREDE_SHELL54=1','-DREDE_TEXTUI_MODULE=1','-DREDE_FREESTANDING=1','-DREDE_EMBEDDED_HELP=1','-I'+str(out))
    objs=[compile(src/'native/textui/textui30.c','shell32',*defs),compile(shell/'fsproxy54.c','fsproxy54',*defs),compile(src/'native/runtime.c','runtime54',*defs),share_hash]
    subprocess.run([*link,'/entry:shell_entry','/subsystem:console','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:0x62000000','/stack:65536,65536','/out:'+str(out/'SHELL32.EXE'),*objs,str(out/'KERNEL32.lib'),str(out/'TVISION.lib')],check=True)
    if pack:
        try:
            from .pack_pe120 import pack_directory
        except ImportError:
            from pack_pe120 import pack_directory
        pack_directory(out,(*NAMES,*NET_NAMES))
    return out
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--cc');p.add_argument('--link');p.add_argument('--output',type=Path);p.add_argument('--pack-pe',action='store_true');a=p.parse_args();print(build(a.cc,a.link,a.output,a.pack_pe))
