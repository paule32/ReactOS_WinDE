"""Link the opt-in ring-3 boot selftest at the aligned end of the NASM kernel."""
try:
    from .build_report227 import install as _install_report227
except ImportError:
    from build_report227 import install as _install_report227
_install_report227()
import argparse, os, pathlib, shlex, struct, subprocess, sys
ROOT=pathlib.Path(__file__).resolve().parents[1]
def build(base,cc=None,ld=None,objcopy=None,out=None,shell=False,iso_only=False,usb_storage=False,usb_boot=False):
    if iso_only and not shell:raise ValueError('ISO-only mode requires shell')
    if str(ROOT) not in sys.path:sys.path.insert(0,str(ROOT))
    from boot_layout import KERNEL_BASE_30, kernel_bytes, TEXTUI_BASE
    from tools.boot_api50 import validate_boot_api
    limit=KERNEL_BASE_30+kernel_bytes(30) if shell else TEXTUI_BASE
    if not 0x100000 <= base < limit or base&15:raise ValueError('invalid userland module base')
    cc=cc or os.getenv('NATIVE_CC','gcc');ld=ld or os.getenv('NATIVE_LD','ld');objcopy=objcopy or os.getenv('NATIVE_OBJCOPY','objcopy')
    out=pathlib.Path(out or ROOT/('dist/shell-kernel54' if shell else 'dist/userland-boot'));out.mkdir(parents=True,exist_ok=True)
    if shell:
        cache_mib=os.getenv('REDE_DISKCACHE_MIB','auto')
        if cache_mib not in ('auto','0','1','2','4','8','16'):
            raise ValueError('REDE_DISKCACHE_MIB must be auto, 0, 1, 2, 4, 8 or 16')
        cache_define='-DREDE_DISKCACHE_MIB291='+('-1' if cache_mib=='auto' else cache_mib)
        if str(ROOT) not in sys.path:sys.path.insert(0,str(ROOT))
        from tools.net_manifest70 import header
        from tools.build_shell54 import NET_NAMES,DOS21_IMAGES386,build as build_shell
        pe_dir=ROOT/'dist/shell54'
        if any(not (pe_dir/name).is_file() for name in (*NET_NAMES,*DOS21_IMAGES386)):build_shell()
        (out/'net_hashes70.h').write_text(header(pe_dir))
        from tools.build_peloader91 import build as build_peloader
        from tools.build_reloc_kmod91 import build_reloc
        kmod_dir=ROOT/'dist/kmods';kmod_dir.mkdir(parents=True,exist_ok=True)
        pe=build_peloader(kmod_dir/'peloader.kmod').read_bytes()
        probe=build_reloc();(kmod_dir/'probe_reloc.kmod').write_bytes(probe)
        from tools.build_subsystems91 import build_all
        from tools.kmod_manifest91 import header as kmod_header
        build_all(kmod_dir)
        from tools.build_driver105 import build as build_driver
        build_driver(kmod_dir/'rtl8139.sys')
        from tools.build_audio189 import build as build_audio
        build_audio(kmod_dir/'audio.sys')
        from tools.build_bochs263 import build as build_bochs
        build_bochs(kmod_dir/'bochs.sys')
        from tools.build_vmware267 import build as build_vmware
        build_vmware(kmod_dir/'vmware.sys')
        from tools.build_virtgpu285 import build as build_virtgpu
        build_virtgpu(kmod_dir/"virtgpu.sys")
        from tools.build_qxl294 import build as build_qxl
        build_qxl(kmod_dir/"qxl.sys")
        (out/'kmod_files91.h').write_text(kmod_header(kmod_dir))
        (out/'kmod_images91.h').write_text('\n'.join('static const unsigned char '+name+'[]={'+','.join(map(str,data))+'};' for name,data in [('kmod_peloader91',pe),('kmod_probe91',probe)]))
    if not shell:
        if __package__:
            from .build_probe50 import ensure, NAMES
        else:
            from build_probe50 import ensure, NAMES
        probe=ensure();names=NAMES
        rows=[]
        for name in names:
            data=(probe/name).read_bytes();h=2166136261
            for x in data:h=((h^x)*16777619)&0xffffffff
            a,b=name.split('.');rows.append(f'{{"{a:8s}{b:3s}",0x{h:08x}u,{len(data)}u}}')
        (out/'probe_hashes50.h').write_text('static const struct {char name[12];unsigned hash,size;} probe_hashes[]={'+','.join(rows)+'};\n')
    k=ROOT/'src/kernel/userland';native=ROOT/'src/native';objects=[]
    from tools.source_manifest import supervisor_sources
    if usb_boot:usb_storage=True
    sources=supervisor_sources(ROOT,shell,usb_storage)
    for src in sources:
        obj=out/(src.stem+'.o');objects.append(str(obj));flags=['-m32','-march=i386','-ffreestanding','-fno-pic','-fno-pie','-fno-stack-protector']
        if src.suffix=='.c':flags+=['-DREDE_FREESTANDING=1','-DREDE_TEXTUI_MODULE=1','-I',str(out.resolve()),'-I',str(ROOT/'src/userland/tvision'),'-fno-builtin','-fno-asynchronous-unwind-tables','-fno-unwind-tables','-ffunction-sections','-fdata-sections','-Oz' if 'clang' in cc.lower() else '-Os','-Wall','-Wextra','-Werror']
        if shell:flags+=['-DREDE_KMOD91=1','-DREDE_DISKCACHE291=1',cache_define]
        if iso_only:flags+=['-DREDE_ISO_ONLY55=1']
        if usb_storage:flags+=['-DREDE_USB_STORAGE66=1','-DREDE_USB_KERNEL69=1']
        if usb_boot:flags+=['-DREDE_USB_BOOT69=1']
        subprocess.run([*shlex.split(cc),*flags,'-c',str(src),'-o',str(obj)],check=True)
    # Keep the PE parser, import resolver and automatic loader in a separate
    # relocatable kernel component. Final addresses are resolved at boot-image
    # link time; no user-mode code is involved in loading this component.
    loader_stems=('pe_image','dll','pe_loader')
    loader_objects=[str(out/(name+'.o')) for name in loader_stems]
    loader_module=out/'pe_loader.kmod.o'
    subprocess.run([*shlex.split(ld),'-m','elf_i386','-r',*loader_objects,'-o',str(loader_module)],check=True)
    objects=[o for o in objects if o not in loader_objects]+[str(loader_module)]
    script=out/'boot50.ld';script.write_text(f'''OUTPUT_FORMAT(elf32-i386)
ENTRY(ul_boot_api)
SECTIONS {{ . = 0x{base:x}; .ul_api : {{ KEEP(*(.ul_api)) }} .text : {{ KEEP(*(.text.vmware_activate275)) KEEP(*(.text.vmware_stop276)) KEEP(*(.text.vmware_start278)) KEEP(*(.text.vmware_end278)) KEEP(*(.text.vmware_present279)) *(EXCLUDE_FILE (*pe_loader.kmod.o) .text*) }} .rodata : {{ *(EXCLUDE_FILE (*pe_loader.kmod.o) .rodata*) }} .data : {{ *(EXCLUDE_FILE (*pe_loader.kmod.o) .data*) *(EXCLUDE_FILE (*pe_loader.kmod.o) .bss*) *(EXCLUDE_FILE (*pe_loader.kmod.o) COMMON) BYTE(0) }} .pe_loader : {{ *pe_loader.kmod.o(.text* .rodata* .data* .bss* COMMON) BYTE(0) }} /DISCARD/ : {{ *(.comment*) *(.note*) *(.eh_frame*) }} }}\n''')
    elf=out/'boot50.elf';binary=out/'boot50.bin'
    subprocess.run([*shlex.split(ld),'-m','elf_i386','--gc-sections','-T',str(script),'-Map',str(out/'boot50.map'),*objects,'-o',str(elf)],check=True)
    subprocess.run([*shlex.split(objcopy),'-O','binary',str(elf),str(binary)],check=True)
    supervisor=out/'supervisor.kmod.bin'
    loader_payload=out/'pe_loader.kmod.bin'
    subprocess.run([*shlex.split(objcopy),'-O','binary','--remove-section=.pe_loader',str(elf),str(supervisor)],check=True)
    subprocess.run([*shlex.split(objcopy),'-O','binary','--only-section=.pe_loader',str(elf),str(loader_payload)],check=True)
    # objcopy starts at the first allocated section and drops leading
    # alignment gaps. The API label must exactly match the NASM append site.
    linked_base=struct.unpack_from('<I',elf.read_bytes(),24)[0]  # ELF32 e_entry
    if linked_base != base:
        raise ValueError(f'Boot API linked at {linked_base:#x}, expected {base:#x}')
    data=binary.read_bytes()
    core=supervisor.read_bytes();loader_data=loader_payload.read_bytes()
    loader_offset=len(data)-len(loader_data)
    if len(loader_data)<2 or loader_offset<len(core) or data!=core.ljust(loader_offset,b'\0')+loader_data:
        raise ValueError('PE loader module layout mismatch')
    (out/'pe_loader.kmod.map').write_text(f'Supervisor base: 0x{base:08x}\nSupervisor size: {len(core)}\nPE loader base: 0x{base+loader_offset:08x}\nPE loader size: {len(loader_data)}\n',encoding='ascii')
    validate_boot_api(data, base, shell=shell)
    if len(data)>limit-base:raise ValueError(f'Ring-3 module needs {len(data)} bytes; only {limit-base} remain')
    return data
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--base',type=lambda x:int(x,0),default=0x110000);p.add_argument('--cc');p.add_argument('--ld');p.add_argument('--objcopy');p.add_argument('--shell',action='store_true');p.add_argument('--iso-only',action='store_true');p.add_argument('--usb-storage',action='store_true');p.add_argument('--usb-boot',action='store_true');a=p.parse_args();print(f'Userland boot module: {len(build(a.base,a.cc,a.ld,a.objcopy,shell=a.shell,iso_only=a.iso_only,usb_storage=a.usb_storage,usb_boot=a.usb_boot))} bytes at {a.base:#x}')
