"""Stage 160 Fix 2 tests. ISO fixtures are synthetic; no BIOS/guest execution."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import shutil, subprocess, tempfile, unittest
from boot_layout import kernel_bytes, kernel_disk_bytes, fat_lba, native_lba, KERNEL_BASE_30, KERNEL_STAGE_BASE, SHELL_BOOT_API_SIGNATURE
from tools.pack_kernel import pack_kernel_image, unpack_kernel_image
from tools.build_shell54 import GRAPH_APPS
from build_iso import stage_win32_apps
from tools.build_shell54 import NET_IMAGES232, NET_DIRS232
from test_iso55 import BLOCK, both, record, directory
ROOT=Path(__file__).resolve().parents[1]
K=ROOT/'src/kernel/userland'
PE=ROOT/'dist/shell54'


def ping_iso(tamper=False):
    """Nested directories and exact, real PE binaries in a primary ISO."""
    payloads={name:(PE/name).read_bytes() for name in ('PING.EXE','KERNEL32.DLL','WS2_32.DLL','CABINET.DLL')}
    payloads['PING.EXE']=(PE/NET_IMAGES232['PING.EXE'][1]).read_bytes()
    if tamper:
        bad=bytearray(payloads['PING.EXE']);bad[-1]^=1;payloads['PING.EXE']=bytes(bad)
    root,dbase,win,apps,net=21,22,23,24,25
    first=26;ext={}
    for name,data in payloads.items():
        ext[name]=first;first+=(len(data)+BLOCK-1)//BLOCK
    image=bytearray(first*BLOCK)
    def put(lba,data):image[lba*BLOCK:lba*BLOCK+len(data)]=data
    def desc(kind):
        v=bytearray(BLOCK);v[:7]=bytes([kind])+b'CD001\1';return v
    p=desc(1);p[80:88]=both(first);p[120:124]=both(1,2);p[124:128]=both(1,2);p[128:132]=both(BLOCK,2);p[156:190]=record(b'\0',root,BLOCK,2);p[881]=1
    put(16,p);put(17,desc(255))
    def dr(lba,parent,*entries):put(lba,directory([record(b'\0',lba,BLOCK,2),record(b'\1',parent,BLOCK,2),*entries]))
    dr(root,root,record(b'DBASE',dbase,BLOCK,2),record(b'WIN32',win,BLOCK,2))
    dr(dbase,root,*[record((n+';1').encode(),ext[n],len(payloads[n])) for n in ('KERNEL32.DLL','WS2_32.DLL','CABINET.DLL')])
    dr(win,root,record(b'NET',net,BLOCK,2))
    dr(net,win,record(b'PING.EXE;1',ext['PING.EXE'],len(payloads['PING.EXE'])))
    for n,data in payloads.items():put(ext[n],data)
    return image


class Fix160_2(unittest.TestCase):
    def test_kernel_disk_slot_and_execution_size(self):
        self.assertEqual(kernel_bytes(30),458752);self.assertEqual(kernel_disk_bytes(30),212992)
        self.assertEqual((fat_lba(30),native_lba(30)),(433,497))
        self.assertEqual(KERNEL_STAGE_BASE+kernel_disk_bytes(30),0x40000)
        self.assertEqual(KERNEL_BASE_30+kernel_bytes(30),0x170000)
        loader=(ROOT/'src/loader.asm').read_text()
        self.assertIn('mov edi,KERNEL_STAGE_BASE\n mov ecx,KERNEL_DISK_BYTES/4',loader)
        self.assertEqual(loader.count('cmp eax,KERNEL_DISK_BYTES'),2)
        self.assertIn('cmp dword [KERNEL_STAGE_BASE+4],KERNEL_BYTES',loader)
        self.assertGreater(kernel_bytes(30)-107840,96409)
    def test_actual_supervisor_fits_reported_base(self):
        mod=ROOT/'dist/shell-kernel54/boot50.bin'
        if not mod.exists():self.skipTest('build supervisor at 0x11a540 first')
        payload=mod.read_bytes();self.assertEqual(payload[:8],SHELL_BOOT_API_SIGNATURE)
        # The NASM bytes are intentionally not invented; use a zero prefix solely to test packing the actual module.
        raw=(bytes(107840)+payload).ljust(kernel_bytes(30),b'\0')
        self.assertEqual(len(raw),kernel_bytes(30));packed=pack_kernel_image(raw)
        self.assertLessEqual(len(packed),kernel_disk_bytes(30));self.assertEqual(unpack_kernel_image(packed),raw)
    def test_stage_ping_in_net_not_dbase(self):
        files={name:name.encode() for row in NET_IMAGES232.values() for name in row}
        files.update({internal:internal.encode() for internal,_,_,_ in GRAPH_APPS});files.update({'PING.EXE':b'ping','EDIT.EXE':b'dbase editor','KERNEL32.DLL':b'dll'})
        with tempfile.TemporaryDirectory() as d:
            p=Path(d);stage_win32_apps(p,files)
            self.assertEqual((p/'WIN32/NET/PING.EXE').read_bytes(),NET_IMAGES232['PING.EXE'][1].encode())
            self.assertEqual((p/'WIN32/APPS/EDIT.EXE').read_bytes(),b'GEDIT.EXE')
            self.assertEqual(set(files),{'EDIT.EXE','KERNEL32.DLL'})
    @unittest.skipUnless(shutil.which('gcc'),'gcc required')
    def test_console_command_output_and_cancel(self):
        with tempfile.TemporaryDirectory() as d:
            exe=Path(d)/'console';subprocess.run(['gcc','-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-unused-variable','-Wno-misleading-indentation',str(ROOT/'src/tests/ping160_console_host.c'),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True)
    @unittest.skipUnless(shutil.which('gcc'),'gcc required')
    def test_real_iso_loader_and_hash(self):
        if not (PE/'PING.EXE').exists():self.skipTest('build_shell54.py required')
        from tools.net_manifest70 import header
        with tempfile.TemporaryDirectory() as d:
            p=Path(d);(p/'net_hashes70.h').write_text(header(PE))
            # Include the exact production image selection/hash function, not a rewritten test implementation.
            (p/'image.inc').write_text((K/'boot/netapps.inc').read_text().split('/* One cooperative foreground',1)[0])
            (p/'good.iso').write_bytes(ping_iso());(p/'bad.iso').write_bytes(ping_iso(True))
            exe=p/'loader'
            subprocess.run(['gcc','-DREDE_DOS_HOST','-Wall','-Wextra','-Werror','-I',str(p),'-I',str(K),str(ROOT/'src/tests/ping160_iso_host.c'),*map(str,sorted(K.glob('*.c'))),str(ROOT/'src/native/fat32.c'),str(ROOT/'src/common/sha25675.c'),'-o',str(exe)],check=True)
            subprocess.run([str(exe),str(p/'good.iso'),str(p/'bad.iso')],check=True)
