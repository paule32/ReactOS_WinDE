"""Build dBASE PE32 programs, DLLs and optional Project 299 full-section compression."""
try:
    from .build_report227 import install as _install_report227
except ImportError:
    from build_report227 import install as _install_report227
_install_report227()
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
GUI_KERNEL386='K32GUI.DLL'
NET_APPS={'PING.EXE':'ping.c','IPCONFIG.EXE':'ipconfig.c','NETSTAT.EXE':'netstat.c','TELNET.EXE':'telnet.c','FTP.EXE':'ftp.c','FTPSRV.EXE':'ftpsrv.c','TRACERT.EXE':'tracert.c','ARP.EXE':'arp.c','ROUTE.EXE':'route.c','NSLOOKUP.EXE':'nslookup.c','NETDUMP.EXE':'netdump.c','DISKINFO.EXE':'diskinfo.c','CHKDSK.EXE':'chkdsk.c','MEM.EXE':'mem.c','AUDIOTST.EXE':'audiotst.c','MODPLAY.EXE':'music190.c','SIDPLAY.EXE':'music190.c','PRINT.EXE':'print207.c','SPOOLSV.EXE':'print207.c','PRINTMGR.EXE':'print207.c'}
GUI_APPS={'DNSSET.EXE':1,'NICSET.EXE':2,'FTPSET.EXE':4,'TBLDSG.EXE':5,'TBLEDIT.EXE':6,'CONSOLE.EXE':7,'EDIT.EXE':8,'DBASEC.EXE':9,'PRINTSET.EXE':10,'DBRUN.EXE':11,'NCT32.EXE':7}
GUI_NAMES=tuple(GUI_APPS)
DESKTOP_NAMES=('WDM.DLL','USER32.DLL','WDMHOST.EXE','GDI32.DLL','ADVAPI32.DLL')
GRAPH_APPS=(('GEDIT.EXE','EDIT.EXE',1,'Text Editor'),('GSET.EXE','SETTINGS.EXE',3,'Network Settings'),('GHELP.EXE','HELP.EXE',20,'ReactOS DE Help'),('REGEDIT.EXE','REGEDIT.EXE',5,'Registry Editor'),('EXPLORER.EXE','EXPLORER.EXE',6,'Explorer'),('CMD.EXE','CMD.EXE',7,'DOS Prompt'),('NC32.EXE','NC32.EXE',7,'DOS Prompt - NC32'),('FONTVIEW.EXE','FONTVIEW.EXE',8,'Font Viewer'),('CALC.EXE','CALC.EXE',9,'Calculator'),('SYSINFO.EXE','SYSINFO.EXE',10,'System Information'),('DEVMGR.EXE','DEVMGR.EXE',10,'Device Manager'),('GFXMON.EXE','GFXMON.EXE',10,'Graphics Performance Monitor'),('DISPLAY.EXE','DISPLAY.EXE',23,'Display Settings'),('WINDOW.EXE','WINDOW.EXE',11,'New Window'),('NETWORK.EXE','NETWORK.EXE',12,'Network Neighborhood'),('RECYCLE.EXE','RECYCLE.EXE',13,'Recycle Bin'),('SNDVOL32.EXE','SNDVOL32.EXE',15,'Volume Control'),('GPRINT.EXE','PRINTMGR.EXE',16,'Print Manager'),
            ('DBIDE.EXE','DBIDE.EXE',17,'dBASE Project Manager'),
            ('GTBLEDIT.EXE','TBLEDIT.EXE',17,'dBASE Table Editor'),
            ('DBASEW.EXE','DBASEW.EXE',18,'dBASE Windows'),
            ('GDBRUN.EXE','DBRUN.EXE',21,'dBASE Bytecode Runtime'),
            ('PAINT.EXE','PAINT.EXE',19,'untitled - Paint'),
            ('HWNDEMO.EXE','HWNDEMO.EXE',22,'Win32 Controls Demo'),
            ('SAVEFILE.EXE','SAVEFILE.EXE',24,'Save File'),
            ('WORDPAD.EXE','WORDPAD.EXE',1,'WordPad'))
GRAPH_DBASE350 = ('DBIDE.EXE','DBASEW.EXE','GDBRUN.EXE','GTBLEDIT.EXE')
GRAPH_FORMAT='FORMAT.EXE'
FILE_TOOLS261 = {'MD.EXE':1, 'MKDIR.EXE':1, 'COPY.EXE':2, 'MOVE.EXE':3,
                 'DEL.EXE':4, 'DELETE.EXE':4, 'RM.EXE':4}
GRAPH_IPCONFIG='GIPCFG.EXE'  # Internal build/USB name, published as IPCONFIG.EXE.
AMIGA_APPS={'AMISHELL.EXE':'AMISHELL.EXE','AWDM.DLL':'WDM.DLL','AFORMAT.EXE':'FORMAT.EXE','AMKDIR.EXE':'MKDIR.EXE','ADIR.EXE':'DIR.EXE','ADF.DLL':'ADF.DLL','AMOUNT.EXE':'MOUNT.EXE','AFILEOP.EXE':'FILEOP.EXE','ACLOCK.EXE':'CLOCK.EXE','ACALC.EXE':'CALC.EXE'}
# Canonical public names. Every environment links its own PE and keeps its
# own hash. Short internal names also work on the legacy flat USB medium.
NETWORK232 = ('PING.EXE','IPCONFIG.EXE','NETSTAT.EXE','TELNET.EXE','FTP.EXE',
              'FTPSRV.EXE','TRACERT.EXE','ARP.EXE','ROUTE.EXE','NSLOOKUP.EXE','NETDUMP.EXE')
NET_DIRS232 = ('DBASE','WIN32','AMIGA')
NET_IMAGES232 = {
    name: (name, GRAPH_IPCONFIG if name == 'IPCONFIG.EXE' else f'GNET{i:02}.EXE',
           f'ANET{i:02}.EXE') for i,name in enumerate(NETWORK232)
}
NET_VARIANTS232 = tuple(n for row in NET_IMAGES232.values() for n in row[1:])
# These import-free standalone PE programs use INT21 directly. P299
# preserves their import-free contract and original entry point.
DOS21_APPS288 = {'DOS21T.EXE':(3,False), 'DOS21G.EXE':(2,False),
                 'TSR21T.EXE':(3,True), 'TSR21G.EXE':(2,True)}
DOS21_PROCESS386 = {'PROC386.EXE': None, 'RET386.EXE': 'REDE_DOS_CHILD386',
                    'RET8.EXE': 'REDE_DOS_CHILD8'}
DOS21_IMAGES386 = {**DOS21_APPS288, **dict.fromkeys(DOS21_PROCESS386, (3, False))}

def build_dos21_288(out,cc,link):
    source=ROOT/'src/userland/dos21/demo288.S'
    for name,(sub,tsr) in DOS21_APPS288.items():
        obj=Path(out)/(name+'.obj')
        subprocess.run([*cc,'--target=i686-pc-windows-msvc','-march=i386',
                        *(['-DDOS_TSR288=1'] if tsr else []),'-c',str(source),'-o',str(obj)],check=True)
        subprocess.run([*link,'/entry:dos_entry','/subsystem:'+('windows' if sub==2 else 'console'),
                        '/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/fixed',
                        '/timestamp:0','/base:0x64000000','/stack:65536,65536',
                        '/out:'+str(Path(out)/name),str(obj)],check=True)
NET_NAMES=(GUI_KERNEL386,*AMIGA_APPS,'WS2_32.DLL','WINSPOOL.DRV','WINMM.DLL','DSOUND.DLL','CRYPTO.DLL','CABINET.DLL',*NET_APPS,*NET_VARIANTS232,GRAPH_FORMAT,*FILE_TOOLS261,*GUI_NAMES,*DESKTOP_NAMES,*(a[0] for a in GRAPH_APPS))
# Detect an older GUI manifest before starting a partial PE build. This is
# a consistency check only. The manifest remains the compiler allowlist.
GUI_PE_REQUIRED = (
    'src/userland/advapi32/advapi32.c',
    'src/userland/gdi32/gdi32.c',
    'src/userland/user32/controls356.c',
    'src/userland/user32/window357.c',
    'src/userland/win32/hostwin357.c',
    'src/userland/win32/display359.c',
    'src/userland/user32/savefile362.c',
    'src/userland/win32/savefile362.c',
)


class Stage309SourceManifestError(ValueError):
    """The PE build inputs are from different source releases."""


def check_stage309_sources(root=ROOT):
    try:
        from .source_manifest import shell_sources
    except ImportError:
        from source_manifest import shell_sources
    root = Path(root).resolve()
    allowed = {path.resolve() for path in shell_sources(root)}
    missing = [source for source in GUI_PE_REQUIRED
               if (root/source).resolve() not in allowed]
    if missing:
        manifest = root/'manifests/reactos_gui.json'
        raise Stage309SourceManifestError(
            f'Incompatible PE source manifest {manifest}. '
            f'Missing registrations: {", ".join(missing)}. '
            'Use manifests/reactos_gui.json from the same source release '
            'or extract the complete source archive into a new directory.'
        )
    return allowed


def build(cc=None,link=None,out=None,pack=False,rdp=0,gmp=False):
    allowed=check_stage309_sources(ROOT)
    # Resolve TLS prerequisites before compiling the PE applications.
    if rdp:
        from tools.build_rdp278 import build as build_endpoint, identity281
        identity = identity281()
    cc,link=pe_tools(cc,link)
    out=Path(out or ROOT/'dist/shell54').resolve();out.mkdir(parents=True,exist_ok=True)
    gmpdir=ROOT/'src/userland/gmp32'
    gmpflags=[]; gmplibs=[]
    gmp_marker=out/'gmp286.on'
    gmp_marker.unlink(missing_ok=True)
    if gmp:
        try:
            from .build_gmp32 import build as build_gmp32
        except ImportError:
            from build_gmp32 import build as build_gmp32
        build_gmp32(out,link=link)
        gmpflags=['-DREDE_GMP285=1','-I'+str(gmpdir)]
        gmplibs=[str(out/'GMP32.lib')]
    else:
        for name in ('GMP32.DLL','GMP32.lib','gmp32.obj'):
            (out/name).unlink(missing_ok=True)
    src=ROOT/'src';tv=src/'userland/tvision';shell=src/'userland/shell32'
    embed(DEFAULT,out/'help_catalog.inc')
    def compile(source,stem,*extra):
        if source.resolve() not in allowed: raise ValueError(f"Unregistered PE source: {source}")
        obj=out/(stem+'.obj')
        subprocess.run([*cc,'--target=i686-pc-windows-msvc','-march=i386','-ffreestanding','-fno-builtin','-fno-stack-protector','-mno-stack-arg-probe','-Oz','-Wall','-Wextra','-Werror',*extra,'-c',str(source),'-o',str(obj)],check=True)
        return str(obj)
    def dll(name,base,obj,*deps):
        subprocess.run([*link,'/dll','/noentry','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:'+hex(base),'/out:'+str(out/(name+'.DLL')),'/implib:'+str(out/(name+'.lib')),obj,*deps],check=True)
    dll('CABINET',0x61400000,compile(src/'userland/cabinet/cabinet.c','cabinet120'))
    dll('TVISION',0x61000000,compile(tv/'tvision.c','tvision54','-DTV_BUILD'))
    k32=src/'userland/kernel32'
    exports='/def:'+str(k32/'kernel32_218.def')
    dll('KERNEL32',0x61100000,compile(k32/'kernel32.c','kernel3254','-DREDE_K32_BUILD'),exports)
    gui_kernel=out/'win32'
    gui_kernel.mkdir(exist_ok=True)
    dll('win32/KERNEL32',0x61100000,
        compile(k32/'kernel32.c','kernel32386_gui','-DREDE_K32_BUILD','-DREDE_K32_GUI386'),exports)
    (out/GUI_KERNEL386).write_bytes((gui_kernel/'KERNEL32.DLL').read_bytes())
    mm=compile(src/'userland/winmm/winmm.c','winmm189','-DREDE_WINMM_BUILD')
    subprocess.run([*link,'/dll','/noentry','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:0x61700000','/def:'+str(src/'userland/winmm/winmm.def'),'/out:'+str(out/'WINMM.DLL'),'/implib:'+str(out/'WINMM.lib'),mm,str(out/'KERNEL32.lib')],check=True)
    ds=compile(src/'userland/dsound/dsound.c','dsound190','-DREDE_DSOUND_BUILD')
    ds_rt=compile(src/'native/runtime.c','dsound_runtime190','-DREDE_FREESTANDING=1')
    subprocess.run([*link,'/dll','/noentry','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:0x61800000','/def:'+str(src/'userland/dsound/dsound.def'),'/out:'+str(out/'DSOUND.DLL'),'/implib:'+str(out/'DSOUND.lib'),ds,ds_rt,str(out/'KERNEL32.lib')],check=True)
    dll('WDM',0x61500000,compile(src/'userland/wdm/policy.c','wdm153','-DREDE_WDM_BUILD'),str(out/'KERNEL32.lib'))
    rt=compile(src/'native/runtime.c','netapp_runtime','-DREDE_FREESTANDING=1')
    advapi=src/'userland/advapi32'
    dll('ADVAPI32',0x61c00000,compile(advapi/'advapi32.c','advapi32336','-DREDE_ADVAPI32_BUILD'),
        '/def:'+str(advapi/'advapi32.def'),rt)
    gdi=src/'userland/gdi32'
    dll('GDI32',0x61b00000,compile(gdi/'gdi32.c','gdi32356'),
        '/def:'+str(gdi/'gdi32.def'),rt,str(out/'KERNEL32.lib'))
    user32=src/'userland/user32'
    controls=compile(user32/'controls356.c','controls356','-DREDE_USER32_BUILD')
    windows=compile(user32/'window357.c','window357','-DREDE_USER32_BUILD')
    dll('USER32',0x61600000,compile(user32/'user32.c','user32153','-DREDE_USER32_BUILD'),
        controls,windows,compile(user32/'savefile362.c','savefile_api362','-DREDE_USER32_BUILD'),rt,'/def:'+str(user32/'user32.def'),str(out/'WDM.lib'),str(out/'GDI32.lib'),str(out/'KERNEL32.lib'))
    desktop=compile(src/'userland/wdm/host.c','wdmhost153')
    subprocess.run([*link,'/entry:desktop_entry','/subsystem:windows','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:0x62500000','/stack:65536,65536','/out:'+str(out/'WDMHOST.EXE'),desktop,str(out/'USER32.lib')],check=True)
    share_hash=compile(src/'common/sha25675.c','share122_hash')
    dll('WS2_32',0x61200000,compile(src/'userland/ws2_32/ws2_32.c','ws2_32_70','-DREDE_WS2_BUILD'),rt,str(out/'KERNEL32.lib'))
    dll('CRYPTO',0x61300000,compile(src/'userland/crypto/crypto.c','crypto75'),compile(src/'common/sha25675.c','sha25675'),rt)
    spool=compile(src/'userland/printing/spool207.c','spool207','-DREDE_SPOOL_BUILD')
    subprocess.run([*link,'/dll','/noentry','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:0x61900000','/def:'+str(src/'userland/printing/winspool.def'),'/out:'+str(out/'WINSPOOL.DRV'),'/implib:'+str(out/'WINSPOOL.lib'),spool,rt,str(out/'KERNEL32.lib')],check=True)
    for i,(name,source) in enumerate(NET_APPS.items()):
        app=compile(src/'userland/netapps'/source,'netapp_'+name.split('.')[0],*(['-DMUSIC190_SID=1'] if name=='SIDPLAY.EXE' else []),*(['-DREDE_REGISTRY214=1'] if name=='FTPSRV.EXE' else []))
        bases={'AUDIOTST.EXE':0x64e00000,'MODPLAY.EXE':0x64c00000,'SIDPLAY.EXE':0x64d00000,
               'PRINT.EXE':0x64000000,'SPOOLSV.EXE':0x64100000,'PRINTMGR.EXE':0x64200000}
        targets=[(name,bases.get(name,0x63000000+i*0x100000))]
        if name in NET_IMAGES232:
            _,gui,amiga=NET_IMAGES232[name]
            offset=NETWORK232.index(name)*0x80000
            targets += [(gui,0x63e00000 if gui==GRAPH_IPCONFIG else 0x64300000+offset),
                        (amiga,0x66080000+offset)]
        for internal,base in targets:
            subprocess.run([*link,'/entry:app_entry','/subsystem:console','/machine:x86',
                            '/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:'+hex(base),
                            '/stack:65536,65536','/out:'+str(out/internal),app,rt,
                            *([share_hash] if name=='FTPSRV.EXE' else []),
                            str(out/'KERNEL32.lib'),str(out/'WS2_32.lib'),
                            *([str(out/'WINMM.lib')] if name=='AUDIOTST.EXE' else [])],check=True)
    for index,(name,role) in enumerate(FILE_TOOLS261.items()):
        app=compile(src/'userland/netapps/file261.c','dos_'+name.split('.')[0],'-DFILE_ROLE261='+str(role))
        subprocess.run([*link,'/entry:app_entry','/subsystem:console','/machine:x86',
                        '/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:'+hex(0x64f10000+index*0x10000),
                        '/stack:65536,65536','/out:'+str(out/name),app,rt,str(out/'KERNEL32.lib')],check=True)
    fmt=compile(src/'userland/netapps/format197.c','graph_format197')
    subprocess.run([*link,'/entry:app_entry','/subsystem:console','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:0x64f00000','/stack:65536,65536','/out:'+str(out/GRAPH_FORMAT),fmt,rt,str(out/'KERNEL32.lib')],check=True)
    defs=('-DREDE_REGISTRY214=1','-DREDE_NETWORK70=1','-DREDE_SHELL54=1','-DREDE_TEXTUI_MODULE=1','-DREDE_FREESTANDING=1','-DREDE_EMBEDDED_HELP=1','-I'+str(out))
    objs=[compile(src/'native/textui/textui.c','shell32',*defs,'-DREDE_GUI_EXTERNAL=1','-DREDE_PRINT207=1','-DREDE_EDIT_EXTERNAL=1','-DREDE_DYNAMIC_CLIP=1','-Wno-unused-function','-Wno-unused-variable'),compile(shell/'fsproxy.c','fsproxy54',*defs),compile(src/'native/runtime.c','runtime54',*defs),share_hash]
    subprocess.run([*link,'/entry:shell_entry','/subsystem:console','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:0x62000000','/stack:65536,65536','/out:'+str(out/'SHELL32.EXE'),*objs,str(out/'KERNEL32.lib'),str(out/'TVISION.lib')],check=True)
    for i,(name,role) in enumerate(GUI_APPS.items()):
        if role==10:
            app=compile(src/'userland/printing/printset209.c','printset209',*defs)
            subprocess.run([*link,'/entry:gui_entry','/subsystem:console','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:0x65800000','/stack:65536,65536','/out:'+str(out/name),app,rt,str(out/'KERNEL32.lib')],check=True)
            continue
        if role in (9,11):
            unit='dbasec' if role==9 else 'dbrun'
            bc=['-DREDE_BC267','-ffunction-sections','-fdata-sections',*gmpflags]
            if role==11: bc.append('-DREDE_DBRUN267')
            app=compile(src/'userland/dbasec/main.c',unit+'_main','-DREDE_PP218=1','-Wno-unused-function','-Wno-unused-variable',*bc)
            pp=compile(src/'userland/dbasec/preproc218.c',unit+'_pp218',*bc)
            parser=compile(src/'userland/dbasec/parser.c',unit+'_parser','-DREDE_PRINT207','-DREDE_SCRIPT_WIN32218',*bc)
            subprocess.run([*link,'/entry:gui_entry','/subsystem:console','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/opt:ref','/base:'+hex(0x65000000+i*0x100000),'/stack:2097152,2097152','/out:'+str(out/name),app,parser,pp,rt,*gmplibs,str(out/'KERNEL32.lib'),str(out/'TVISION.lib'),str(out/'WINSPOOL.lib')],check=True)
            continue
        app=compile(src/'userland/edit/main.c' if role==8 else src/'native/textui/textui.c','gui_'+name.split('.')[0],*defs,*(['-DREDE_PRINT207=1'] if role in (7,8) else []),'-DREDE_GUI_CHILD=1','-DGUI_ROLE='+str(role),*(['-DREDE_NC296_START=1'] if name=='NCT32.EXE' else []),'-ffunction-sections','-fdata-sections','-Wno-unused-function','-Wno-unused-variable','-Wno-unused-parameter')
        subprocess.run([*link,'/entry:gui_entry','/subsystem:console','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/opt:ref','/base:'+hex(0x65000000+i*0x100000),'/stack:65536,65536','/out:'+str(out/name),app,*objs[1:],str(out/'KERNEL32.lib'),str(out/'TVISION.lib'),*([str(out/'WINSPOOL.lib')] if role==8 else [])],check=True)
    app=compile(src/'userland/win32/editor159.c','graph_editor159',*defs,'-DREDE_RICH215=1')
    subprocess.run([*link,'/entry:graph_editor_entry','/subsystem:windows','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:0x66000000','/stack:65536,65536','/out:'+str(out/'GEDIT.EXE'),app,*objs[1:],str(out/'KERNEL32.lib'),str(out/'USER32.lib'),str(out/'WINSPOOL.lib')],check=True)
    app=compile(src/'userland/win32/editor159.c','wordpad367',*defs,'-DREDE_RICH215=1','-DREDE_WORDPAD367=1')
    codec=compile(src/'userland/win32/wordpad_doc.c','wordpad_doc367',*defs)
    rtf=compile(src/'userland/win32/wordpad_rtf.c','wordpad_rtf368',*defs)
    docx=compile(src/'userland/win32/wordpad_docx.c','wordpad_docx369',*defs)
    fonts=compile(src/'userland/win32/wordpad_ttf371.c','wordpad_ttf371',*defs)
    font_render=[compile(src/'native'/file, 'wordpad_'+Path(file).stem,*defs)
                 for file in ('ttf.c','raster.c')]
    kerning=compile(src/'userland/win32/wordpad_kern373.c','wordpad_kern373',*defs)
    subprocess.run([*link,'/entry:wordpad_entry','/subsystem:windows','/machine:x86',
                    '/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:0x66000000',
                    '/stack:65536,65536','/out:'+str(out/'WORDPAD.EXE'),app,codec,rtf,docx,fonts,kerning,*font_render,*objs[1:],
                    str(out/'KERNEL32.lib'),str(out/'USER32.lib'),str(out/'WINSPOOL.lib')],check=True)
    for name,source in (('GSET.EXE','settings159.c'),('REGEDIT.EXE','regedit160.c')):
        obj=compile(src/'userland/win32'/source,source[:-2],*defs,*(['-DREDE_FTP233=1'] if name=='GSET.EXE' else []))
        subprocess.run([*link,'/entry:panel_entry159','/subsystem:windows','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:0x66000000','/stack:65536,65536','/out:'+str(out/name),obj,rt,*([share_hash] if name=='GSET.EXE' else []),*([str(out/'USER32.lib')] if name=='REGEDIT.EXE' else []),str(out/'KERNEL32.lib')],check=True)
    for internal,name,role,title in GRAPH_APPS:
        if role<6: continue
        bc=['-DREDE_DBASEW262','-DREDE_BC267',*gmpflags] if role in (18,21) else (gmpflags[:] if role==9 else [])
        if role==21: bc.append('-DREDE_DBRUN267')
        if internal=='GTBLEDIT.EXE': bc.append('-DREDE_TABLE_EDITOR350')
        stem = {'GTBLEDIT.EXE':'tbledit', 'NC32.EXE':'nc296', 'DEVMGR.EXE':'devmgr295',
                'GFXMON.EXE':'gfxmon296'}.get(internal,str(role))
        obj=compile(src/'userland/win32'/('savefile362.c' if role==24 else 'display359.c' if role==23 else 'hostwin357.c' if role==22 else 'help254.c' if role==20 else 'paint247.c' if role==19 else 'mdi240.c' if role in (17,18,21) else 'printmgr207.c' if role==16 else 'sndvol190.c' if role==15 else 'apps160.c'),'graph_app160_'+stem,*defs,*(['-DREDE_DEVMGR295'] if internal=='DEVMGR.EXE' else []),*(['-DREDE_GFXMON296'] if internal=='GFXMON.EXE' else []),*(['-DREDE_NC296_START=1'] if internal=='NC32.EXE' else []),'-DAPP160_ROLE='+str(18 if role==21 else role),*bc,'-Wno-unused-function','-Wno-unused-variable','-ffunction-sections','-fdata-sections')
        extra=[]
        if role in (18,21):
            unit='dbasew' if role==18 else 'gdbrun'
            bc+=['-ffunction-sections','-fdata-sections']
            extra=[compile(src/'userland/dbasec/preproc218.c',unit+'_pp248',*bc),
                   compile(src/'userland/dbasec/parser.c',unit+'_parser',*bc,'-DREDE_SCRIPT_WIN32218')]
        if role==8:
            extra=[compile(src/'native'/file, 'graph_font160_'+Path(file).stem,*defs) for file in ('ttf.c','raster.c')]
        subprocess.run([*link,'/entry:panel_entry159','/subsystem:windows','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/opt:ref','/base:0x66000000',('/stack:2097152,2097152' if role in (18,19,20,21,22,23,24) else '/stack:65536,65536'),'/out:'+str(out/internal),obj,rt,*extra,*(gmplibs if role in (9,18,21) else []),*([str(out/'TVISION.lib'),str(out/'WDM.lib')] if role in (17,18,20,21) else []),*([objs[1]] if role==7 else []),*([str(out/'USER32.lib')] if role in (16,19,22,23,24) else []),*([str(out/'GDI32.lib')] if role in (22,23) else []),str(out/'KERNEL32.lib')],check=True)
    amiga=src/'userland/amiga'
    compile(amiga/'wdm.c','amiga_wdm174','-DAMIGA_WDM_BUILD')
    # The import name must match the published DLL, not the build filename.
    # Link with WDM.DLL basename in a separate directory.
    ad=out/'amiga174';ad.mkdir(exist_ok=True)
    subprocess.run([*link,'/dll','/noentry','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:0x67000000','/out:'+str(ad/'WDM.DLL'),'/implib:'+str(ad/'WDM.lib'),str(out/'amiga_wdm174.obj'),rt],check=True)
    (out/'AWDM.DLL').write_bytes((ad/'WDM.DLL').read_bytes())
    def amiga_exe(name,entry,base,objects):
        subprocess.run([*link,'/entry:'+entry,'/subsystem:console','/machine:x86','/nodefaultlib','/safeseh:no','/dynamicbase:no','/base:'+hex(base),'/stack:65536,65536','/out:'+str(out/name),*objects],check=True)
    amiga_exe('AMISHELL.EXE','amiga_entry',0x67100000,[compile(amiga/'shell.c','amiga_shell174','-DREDE_FTP233=1','-DREDE_REGISTRY214=1'),share_hash,rt,str(ad/'WDM.lib'),str(out/'KERNEL32.lib')])
    dll('ADF',0x67500000,compile(amiga/'adf.c','amiga_adf176','-DADF176_BUILD'),rt,str(out/'KERNEL32.lib'))
    adf=str(out/'ADF.lib')
    for i,name in enumerate(('AFORMAT.EXE','AMKDIR.EXE','ADIR.EXE','AMOUNT.EXE','AFILEOP.EXE')):
        amiga_exe(name,'app_entry',(0x67600000+(i-3)*0x100000 if i>=3 else 0x67200000+i*0x100000),[compile(amiga/'tools.c','amiga_tool174_'+str(i),'-DAMIGA_TOOL_ROLE='+str(i+1)),adf,rt,str(out/'KERNEL32.lib')])
    for i,name in enumerate(('ACLOCK.EXE','ACALC.EXE')):
        amiga_exe(name,'amiga_utility_entry',0x67800000+i*0x100000,[compile(amiga/'util181.c','amiga_utility181_'+str(i),'-DAMIGA_UTIL_ROLE='+str(i+1)),rt])
    build_dos21_288(out,cc,link)
    for index,(name,role) in enumerate(DOS21_PROCESS386.items()):
        app=compile(src/'userland/dos21/process386.c',name.split('.')[0],
                    *(['-D'+role] if role else []))
        subprocess.run([*link,'/entry:process_entry','/subsystem:console','/machine:x86',
                        '/nodefaultlib','/safeseh:no','/dynamicbase:no',
                        '/base:'+hex(0x64010000+index*0x10000),'/stack:65536,65536',
                        '/out:'+str(out/name),app,rt,str(out/'KERNEL32.lib')],check=True)
    marker=out/'rdp278.on'
    marker.unlink(missing_ok=True)
    if rdp:
        build_endpoint(out,cc,link,rdp,identity)
        marker.write_text(str(rdp))
    if pack:
        try:
            from .pack_pe120 import pack_directory
        except ImportError:
            from pack_pe120 import pack_directory
        # GMP32 is linked plain above; pack exactly once before manifest hashing.
        pack_directory(out,(*NAMES,*NET_NAMES,*DOS21_IMAGES386,*(('RDPSRV.EXE',) if rdp else ()),
                            *(('GMP32.DLL',) if gmp else ()), 'amiga174/WDM.DLL'))
    if gmp:gmp_marker.write_text('286\n',encoding='ascii')
    return out
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--cc');p.add_argument('--link');p.add_argument('--output',type=Path);p.add_argument('--pack-pe',action='store_true');p.add_argument('--gmp',action='store_true');a=p.parse_args();print(build(a.cc,a.link,a.output,a.pack_pe,gmp=a.gmp))
