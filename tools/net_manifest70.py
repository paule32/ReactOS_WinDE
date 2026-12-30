"""Bind cooperative executable images to the trusted kernel build (SHA-256)."""
import hashlib
from pathlib import Path
from tools.shell_bundle54 import packed_name
from tools.build_shell54 import NET_APPS,NET_NAMES,GRAPH_APPS,GRAPH_DBASE350,NET_IMAGES232,DOS21_IMAGES386

def rdp_accounts(directory):
    marker = Path(directory)/'rdp278.on'
    if not marker.is_file():
        return 0
    try:
        accounts = int(marker.read_text(encoding='ascii'))
    except ValueError as exc:
        raise ValueError('Invalid RDP server build marker') from exc
    if not 1 <= accounts <= 16:
        raise ValueError('Invalid RDP account count in server build marker')
    return accounts

def files(directory, *, standalone=False):
    out={}
    extra=('RDPSRV.EXE',) if rdp_accounts(directory) else ()
    marker=Path(directory)/'gmp286.on'
    if marker.is_file():
        if marker.read_text().strip()!='286':raise ValueError('Invalid GMP32 build marker')
        extra+=('GMP32.DLL',)
    for name in ('KERNEL32.DLL','TVISION.DLL',*NET_NAMES,*extra,*(DOS21_IMAGES386 if standalone else ())):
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
    catalog=[]
    for internal,name,kind,title in GRAPH_APPS:
        packed=packed_name(name)[:-1].decode('ascii')
        source=packed_name(internal)[:-1].decode('ascii')
        launch_directory = 'DBASE      /GUI        /' if internal in GRAPH_DBASE350 else 'WIN32      /APPS       /'
        catalog.append('{'+str(kind)+',"'+title+'","'+launch_directory+packed+'","'+source+'","'+name+'"}')
    graph='static const struct graph_desc160 {unsigned kind;char title[40],path[36],internal[12],name[16];} graph_apps160[]={'+','.join(catalog)+'};\n'
    def packed232(n):
        return '"'+packed_name(n)[:-1].decode('ascii')+'"'
    sets=['{"'+name+'",{'+','.join(map(packed232,variants))+'}}'
          for name,variants in NET_IMAGES232.items()]
    net='static const struct net_desc232 {char name[13], packed[3][12];} net_apps232[]={'+','.join(sets)+'};\n'
    accounts = rdp_accounts(directory)
    option = f'#define REDE_RDP278 {accounts}\n' if accounts else ''
    return option+graph+net+'static const struct {char name[16],packed[12];unsigned size;unsigned char hash[32];int executable;} net_images70[]={'+','.join(rows)+'};\n'

def verify_kernel(directory,kernel):
    result=files(directory, standalone=True)
    for name,data in result.items():
        if name in DOS21_IMAGES386:
            continue  # sample programs use the isolated standalone loader
        if hashlib.sha256(data).digest() not in kernel:
            raise ValueError(f'Stale network image: {name}; rebuild with build.py')
    return {name:data for name,data in result.items() if name in NET_NAMES or name in DOS21_IMAGES386 or name in ('RDPSRV.EXE','GMP32.DLL')}
