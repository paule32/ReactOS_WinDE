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
NET_APPS={'PING.EXE':'ping.c','IPCONFIG.EXE':'ipconfig.c','NETSTAT.EXE':'netstat.c','TELNET.EXE':'telnet.c','FTP.EXE':'ftp.c','FTPSRV.EXE':'ftpsrv.c','TRACERT.EXE':'tracert.c','ARP.EXE':'arp.c','ROUTE.EXE':'route.c','NSLOOKUP.EXE':'nslookup.c','NETDUMP.EXE':'netdump.c','DISKINFO.EXE':'diskinfo.c','CHKDSK.EXE':'chkdsk.c','MEM.EXE':'mem.c','AUDIOTST.EXE':'audiotst.c','MODPLAY.EXE':'music190.c','SIDPLAY.EXE':'music190.c'}
GUI_APPS={'DNSSET.EXE':1,'NICSET.EXE':2,'FTPSET.EXE':4,'TBLDSG.EXE':5,'TBLEDIT.EXE':6,'CONSOLE.EXE':7,'EDIT.EXE':8,'DBASEC.EXE':9}
GUI_NAMES=tuple(GUI_APPS)
DESKTOP_NAMES=('WDM.DLL','USER32.DLL','WDMHOST.EXE')
GRAPH_APPS=(('GEDIT.EXE','EDIT.EXE',1,'Text Editor'),('GSET.EXE','SETTINGS.EXE',3,'Network Settings'),('GHELP.EXE','HELP.EXE',4,'ReactOS DE Help'),('REGEDIT.EXE','REGEDIT.EXE',5,'Registry Editor'),('EXPLORER.EXE','EXPLORER.EXE',6,'Explorer'),('CMD.EXE','CMD.EXE',7,'DOS Prompt'),('FONTVIEW.EXE','FONTVIEW.EXE',8,'Font Viewer'),('CALC.EXE','CALC.EXE',9,'Calculator'),('SYSINFO.EXE','SYSINFO.EXE',10,'System Information'),('WINDOW.EXE','WINDOW.EXE',11,'New Window'),('NETWORK.EXE','NETWORK.EXE',12,'Network Neighborhood'),('RECYCLE.EXE','RECYCLE.EXE',13,'Recycle Bin'),('SNDVOL32.EXE','SNDVOL32.EXE',15,'Volume Control'))
GRAPH_FORMAT='FORMAT.EXE'
GRAPH_IPCONFIG='GIPCFG.EXE'  # Internal build/USB name, published as IPCONFIG.EXE.
AMIGA_APPS={'AMISHELL.EXE':'AMISHELL.EXE','AWDM.DLL':'WDM.DLL','AFORMAT.EXE':'FORMAT.EXE','AMKDIR.EXE':'MKDIR.EXE','ADIR.EXE':'DIR.EXE','ADF.DLL':'ADF.DLL','AMOUNT.EXE':'MOUNT.EXE','AFILEOP.EXE':'FILEOP.EXE','ACLOCK.EXE':'CLOCK.EXE','ACALC.EXE':'CALC.EXE'}
NET_NAMES=(*AMIGA_APPS,'WS2_32.DLL','WINMM.DLL','DSOUND.DLL','CRYPTO.DLL','CABINET.DLL',*NET_APPS,GRAPH_IPCONFIG,GRAPH_FORMAT,*GUI_NAMES,*DESKTOP_NAMES,*(a[0] for a in GRAPH_APPS))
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
    dll('CABINET',0x61400000,compile(src/'userland/cabinet/cabinet.c','cabinet120'))
    dll('TVISION',0x61000000,compile(tv/'tvision.c','tvision54','-DTV_BUILD'))
    dll('KERNEL32',0x61100000,compile(src/'userland/kernel32/kernel32.c','kernel3254','-DREDE_K32_BUILD'))
    mm=compile(src/'userland/winmm/winmm.c','winmm189','-DREDE_WINMM_BUILD')
    subprocess.run([*link,'/dll','/noentry','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:0x61700000','/def:'+str(src/'userland/winmm/winmm.def'),'/out:'+str(out/'WINMM.DLL'),'/implib:'+str(out/'WINMM.lib'),mm,str(out/'KERNEL32.lib')],check=True)
    ds=compile(src/'userland/dsound/dsound.c','dsound190','-DREDE_DSOUND_BUILD')
    ds_rt=compile(src/'native/runtime.c','dsound_runtime190','-DREDE_FREESTANDING=1')
    subprocess.run([*link,'/dll','/noentry','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:0x61800000','/def:'+str(src/'userland/dsound/dsound.def'),'/out:'+str(out/'DSOUND.DLL'),'/implib:'+str(out/'DSOUND.lib'),ds,ds_rt,str(out/'KERNEL32.lib')],check=True)
    dll('WDM',0x61500000,compile(src/'userland/wdm/policy.c','wdm153','-DREDE_WDM_BUILD'),str(out/'KERNEL32.lib'))
    dll('USER32',0x61600000,compile(src/'userland/user32/user32.c','user32153','-DREDE_USER32_BUILD'),'/def:'+str(src/'userland/user32/user32.def'),str(out/'WDM.lib'))
    desktop=compile(src/'userland/wdm/host.c','wdmhost153')
    subprocess.run([*link,'/entry:desktop_entry','/subsystem:windows','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:0x62500000','/stack:65536,65536','/out:'+str(out/'WDMHOST.EXE'),desktop,str(out/'USER32.lib')],check=True)
    rt=compile(src/'native/runtime.c','netapp_runtime','-DREDE_FREESTANDING=1')
    share_hash=compile(src/'common/sha25675.c','share122_hash')
    dll('WS2_32',0x61200000,compile(src/'userland/ws2_32/ws2_32.c','ws2_32_70','-DREDE_WS2_BUILD'),rt,str(out/'KERNEL32.lib'))
    dll('CRYPTO',0x61300000,compile(src/'userland/crypto/crypto.c','crypto75'),compile(src/'common/sha25675.c','sha25675'),rt)
    for i,(name,source) in enumerate(NET_APPS.items()):
        app=compile(src/'userland/netapps'/source,'netapp_'+name.split('.')[0],*(['-DMUSIC190_SID=1'] if name=='SIDPLAY.EXE' else []))
        subprocess.run([*link,'/entry:app_entry','/subsystem:console','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:'+hex({'AUDIOTST.EXE':0x64e00000,'MODPLAY.EXE':0x64c00000,'SIDPLAY.EXE':0x64d00000}.get(name,0x63000000+i*0x100000)),'/stack:65536,65536','/out:'+str(out/name),app,rt,*([share_hash] if name=='FTPSRV.EXE' else []),str(out/'KERNEL32.lib'),str(out/'WS2_32.lib'),*([str(out/'WINMM.lib')] if name=='AUDIOTST.EXE' else [])],check=True)
    fmt=compile(src/'userland/netapps/format197.c','graph_format197')
    subprocess.run([*link,'/entry:app_entry','/subsystem:console','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:0x64f00000','/stack:65536,65536','/out:'+str(out/GRAPH_FORMAT),fmt,rt,str(out/'KERNEL32.lib')],check=True)
    # Separate PE image and preferred base; command implementation is shared.
    app=compile(src/'userland/netapps/ipconfig.c','graph_ipconfig170')
    subprocess.run([*link,'/entry:app_entry','/subsystem:console','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:0x63e00000','/stack:65536,65536','/out:'+str(out/GRAPH_IPCONFIG),app,rt,str(out/'KERNEL32.lib'),str(out/'WS2_32.lib')],check=True)
    defs=('-DREDE_NETWORK70=1','-DREDE_SHELL54=1','-DREDE_TEXTUI_MODULE=1','-DREDE_FREESTANDING=1','-DREDE_EMBEDDED_HELP=1','-I'+str(out))
    objs=[compile(src/'native/textui/textui.c','shell32',*defs,'-DREDE_GUI_EXTERNAL=1','-DREDE_EDIT_EXTERNAL=1','-DREDE_DYNAMIC_CLIP=1','-Wno-unused-function','-Wno-unused-variable'),compile(shell/'fsproxy.c','fsproxy54',*defs),compile(src/'native/runtime.c','runtime54',*defs),share_hash]
    subprocess.run([*link,'/entry:shell_entry','/subsystem:console','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:0x62000000','/stack:65536,65536','/out:'+str(out/'SHELL32.EXE'),*objs,str(out/'KERNEL32.lib'),str(out/'TVISION.lib')],check=True)
    for i,(name,role) in enumerate(GUI_APPS.items()):
        if role==9:
            app=compile(src/'userland/dbasec/main.c','dbasec_main')
            parser=compile(src/'userland/dbasec/parser.c','dbasec_parser')
            subprocess.run([*link,'/entry:gui_entry','/subsystem:console','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/opt:ref','/base:'+hex(0x65000000+i*0x100000),'/stack:65536,65536','/out:'+str(out/name),app,parser,rt,str(out/'KERNEL32.lib'),str(out/'TVISION.lib')],check=True)
            continue
        app=compile(src/'userland/edit/main.c' if role==8 else src/'native/textui/textui.c','gui_'+name.split('.')[0],*defs,'-DREDE_GUI_CHILD=1','-DGUI_ROLE='+str(role),'-ffunction-sections','-fdata-sections','-Wno-unused-function','-Wno-unused-variable','-Wno-unused-parameter')
        subprocess.run([*link,'/entry:gui_entry','/subsystem:console','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/opt:ref','/base:'+hex(0x65000000+i*0x100000),'/stack:65536,65536','/out:'+str(out/name),app,*objs[1:],str(out/'KERNEL32.lib'),str(out/'TVISION.lib')],check=True)
    app=compile(src/'userland/win32/editor159.c','graph_editor159',*defs)
    subprocess.run([*link,'/entry:graph_editor_entry','/subsystem:windows','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:0x66000000','/stack:65536,65536','/out:'+str(out/'GEDIT.EXE'),app,*objs[1:],str(out/'KERNEL32.lib'),str(out/'USER32.lib')],check=True)
    for name,source in (('GSET.EXE','settings159.c'),('GHELP.EXE','help159.c'),('REGEDIT.EXE','regedit160.c')):
        obj=compile(src/'userland/win32'/source,source[:-2],*defs)
        subprocess.run([*link,'/entry:panel_entry159','/subsystem:windows','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:0x66000000','/stack:65536,65536','/out:'+str(out/name),obj,rt,str(out/'KERNEL32.lib')],check=True)
    for internal,name,role,title in GRAPH_APPS:
        if role<6: continue
        obj=compile(src/'userland/win32'/('sndvol190.c' if role==15 else 'apps160.c'),'graph_app160_'+str(role),*defs,'-DAPP160_ROLE='+str(role),'-Wno-unused-function','-Wno-unused-variable','-ffunction-sections','-fdata-sections')
        extra=[]
        if role==8:
            extra=[compile(src/'native'/file, 'graph_font160_'+Path(file).stem,*defs) for file in ('ttf.c','raster.c')]
        subprocess.run([*link,'/entry:panel_entry159','/subsystem:windows','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/opt:ref','/base:0x66000000','/stack:65536,65536','/out:'+str(out/internal),obj,rt,*extra,*([objs[1]] if role==7 else []),str(out/'KERNEL32.lib')],check=True)
    amiga=src/'userland/amiga'
    compile(amiga/'wdm.c','amiga_wdm174','-DAMIGA_WDM_BUILD')
    # The import name must match the published DLL, not the build filename.
    # Link with WDM.DLL basename in a separate directory.
    ad=out/'amiga174';ad.mkdir(exist_ok=True)
    subprocess.run([*link,'/dll','/noentry','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:0x67000000','/out:'+str(ad/'WDM.DLL'),'/implib:'+str(ad/'WDM.lib'),str(out/'amiga_wdm174.obj'),rt],check=True)
    (out/'AWDM.DLL').write_bytes((ad/'WDM.DLL').read_bytes())
    def amiga_exe(name,entry,base,objects):
        subprocess.run([*link,'/entry:'+entry,'/subsystem:console','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:'+hex(base),'/stack:65536,65536','/out:'+str(out/name),*objects],check=True)
    amiga_exe('AMISHELL.EXE','amiga_entry',0x67100000,[compile(amiga/'shell.c','amiga_shell174'),rt,str(ad/'WDM.lib'),str(out/'KERNEL32.lib')])
    dll('ADF',0x67500000,compile(amiga/'adf.c','amiga_adf176','-DADF176_BUILD'),rt)
    adf=str(out/'ADF.lib')
    for i,name in enumerate(('AFORMAT.EXE','AMKDIR.EXE','ADIR.EXE','AMOUNT.EXE','AFILEOP.EXE')):
        amiga_exe(name,'app_entry',(0x67600000+(i-3)*0x100000 if i>=3 else 0x67200000+i*0x100000),[compile(amiga/'tools.c','amiga_tool174_'+str(i),'-DAMIGA_TOOL_ROLE='+str(i+1)),adf,rt,str(out/'KERNEL32.lib')])
    for i,name in enumerate(('ACLOCK.EXE','ACALC.EXE')):
        amiga_exe(name,'amiga_utility_entry',0x67800000+i*0x100000,[compile(amiga/'util181.c','amiga_utility181_'+str(i),'-DAMIGA_UTIL_ROLE='+str(i+1)),rt])
    if pack:
        try:
            from .pack_pe120 import pack_directory
        except ImportError:
            from pack_pe120 import pack_directory
        pack_directory(out,(*NAMES,*NET_NAMES))
    return out
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--cc');p.add_argument('--link');p.add_argument('--output',type=Path);p.add_argument('--pack-pe',action='store_true');a=p.parse_args();print(build(a.cc,a.link,a.output,a.pack_pe))
