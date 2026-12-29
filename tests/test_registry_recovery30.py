"""Real FAT32 and hive I/O with injected failures; ATA task-file model;
NASM retry instructions through the existing GNU x86 host bridge.
No physical device or complete guest kernel is emulated by these tests.
"""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import ctypes as C
import platform
import re
import shutil
import struct
import subprocess
import tempfile
import unittest
from test_native import IO, FS, File
from tools.make_hdd import create
from test_resize_cursor import gas

ROOT=Path(__file__).resolve().parents[1]
BRIDGE=(ROOT/'src/kernel/wm/nativebridge.asm').read_text()
CM_BYTES=32*40+32*108

def boot_registry():
    # The default tree from registry.asm; CM/ABI selftests leave two deleted
    # keys, so the first unallocated monotonic key ID is 15.
    b=bytearray(CM_BYTES)
    struct.pack_into('<I',b,0,0xffffffff)
    for i,(parent,name) in enumerate([(1,'HKEY_LOCAL_MACHINE'),(1,'HKEY_CURRENT_USER'),
        (2,'SYSTEM'),(2,'SOFTWARE'),(2,'HARDWARE'),(4,'CurrentControlSet'),
        (7,'Services'),(7,'Control'),(7,'Enum'),(3,'SOFTWARE'),(3,'Environment')],1):
        struct.pack_into('<I',b,i*40,parent)
        n=name.encode();b[i*40+4:i*40+4+len(n)]=n
    return b, C.c_uint32(15)

@unittest.skipUnless(shutil.which('gcc'),'gcc required')
class RegistryRecovery(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory();p=Path(cls.tmp.name)/'native.so'
        subprocess.run(['gcc','-shared','-fPIC','-Wall','-Wextra','-Werror',
            *map(str,(ROOT/'src/native').glob('*.c')),'-o',str(p)],check=True)
        cls.lib=C.CDLL(str(p))
        cls.lib.native_attach.argtypes=[C.c_void_p,IO,IO,C.c_uint32,C.c_void_p,C.POINTER(C.c_uint32)]
        cls.lib.native_sync.argtypes=[C.c_void_p,C.c_uint32]
        cls.lib.fat_mount.argtypes=[C.POINTER(FS),C.c_void_p,IO,IO,C.c_uint32]
        cls.lib.fat_open.argtypes=[C.POINTER(FS),C.c_char_p,C.POINTER(File)]
        cls.lib.fat_read.argtypes=[C.POINTER(File),C.c_void_p,C.c_uint32,C.POINTER(C.c_uint32)]
        cls.lib.hive_load.argtypes=[C.POINTER(File),C.POINTER(File),C.c_void_p,C.c_uint32,C.POINTER(C.c_uint32)]
    @classmethod
    def tearDownClass(cls):cls.tmp.cleanup()
    def setUp(self):
        self.tmpdir=tempfile.TemporaryDirectory();self.addCleanup(self.tmpdir.cleanup)
        self.path=Path(self.tmpdir.name)/'disk.img';create(self.path)
        self.fp=self.path.open('r+b');self.addCleanup(self.fp.close)
        self.writes=0;self.fail_write=0;self.fail_read=None
        @IO
        def rd(_,l,p):
            if l==self.fail_read:return -1
            self.fp.seek(l*512);data=self.fp.read(512)
            if len(data)!=512:return -1
            C.memmove(p,data,512);return 0
        @IO
        def wr(_,l,p):
            self.writes+=1
            if self.writes==self.fail_write:return -1
            self.fp.seek(l*512);self.fp.write(C.string_at(p,512));return 0
        self.rd,self.wr=rd,wr
        self.reg,self.next=boot_registry();self.buf=(C.c_uint8*CM_BYTES).from_buffer(self.reg)
        self.assertEqual(self.attach(),0)
        self.assertEqual(self.lib.native_sync(self.buf,self.next.value),1)
    def attach(self):
        return self.lib.native_attach(None,self.rd,self.wr,1048576,self.buf,C.byref(self.next))
    def hives(self):
        fs=FS();self.assertEqual(self.lib.fat_mount(C.byref(fs),None,self.rd,self.wr,1048576),0)
        a,b=File(),File()
        for name,f in [(b'HIVEA   DAT',a),(b'HIVEB   DAT',b)]:
            self.assertEqual(self.lib.fat_open(C.byref(fs),name,C.byref(f)),0)
        return fs,a,b
    def loaded(self):
        fs,a,b=self.hives();out=C.create_string_buffer(CM_BYTES+4);seq=C.c_uint32()
        self.assertEqual(self.lib.hive_load(C.byref(a),C.byref(b),out,len(out),C.byref(seq)),0)
        return seq.value,out.raw
    def save_failure(self,at,error):
        old_seq,old=self.loaded();self.assertEqual(old_seq,1)
        self.reg[4*40+4:4*40+12]=b'NEW_NAME' # rename key 5 (SOFTWARE)
        self.writes=0;self.fail_write=at
        self.assertEqual(self.lib.native_sync(self.buf,self.next.value),error)
        self.assertEqual(self.loaded(),(old_seq,old))
        self.fail_write=0
        self.assertEqual(self.lib.native_sync(self.buf,self.next.value),1)
        self.assertEqual(self.loaded(),(2,struct.pack('<I',self.next.value)+self.reg))
        writes=self.writes
        self.assertEqual(self.lib.native_sync(self.buf,self.next.value),0)
        self.assertEqual(self.writes,writes)
        self.reg[:]=bytes(CM_BYTES);self.next.value=2
        self.assertEqual(self.attach(),1)
        self.assertEqual(self.reg[4*40+4:4*40+12],b'NEW_NAME')
    def test_header_failure_and_retry(self):self.save_failure(1,-3)
    def test_payload_failure_and_retry(self):self.save_failure(6,-4)
    def test_commit_failure_and_retry(self):self.save_failure(12,-5)
    def test_invalid_ram_snapshot_does_not_write(self):
        old=self.loaded();self.writes=0
        self.reg[0]=0
        self.assertEqual(self.lib.native_sync(self.buf,self.next.value),-1)
        self.assertEqual(self.writes,0);self.assertEqual(self.loaded(),old)
    def test_unreadable_hive_at_boot_is_not_overwritten(self):
        old=self.loaded();fs,a,b=self.hives()
        self.fail_read=fs.data+(b.first-2)*fs.spc
        self.writes=0
        self.assertEqual(self.attach(),0)
        self.assertEqual(self.lib.native_sync(self.buf,self.next.value),-7)
        self.assertEqual(self.writes,0)
        self.fail_read=None
        self.assertEqual(self.loaded(),old)
        self.assertEqual(self.attach(),1)
        self.assertEqual(self.lib.native_sync(self.buf,self.next.value),0)
        self.assertEqual(self.writes,0)

    def test_ata_latched_error_and_flush(self):
        exe=Path(self.tmpdir.name)/'ata-test'
        subprocess.run(['gcc','-O2','-Wall','-Wextra','-Werror','-DREDE_ATA_HOST_TEST','-DREDE_FAT_ATA_TEST',
                        '-DREDE_TEXTUI_MODULE','-DREDE_KMOD91','-DREDE_FREESTANDING',
                        str(ROOT/'src/native/ata_pio.c'),str(ROOT/'src/native/fat32.c'),
                        str(ROOT/'src/tests/ata_pio30_host.c'),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True,timeout=10)

@unittest.skipUnless(platform.system()=='Linux' and platform.machine()=='x86_64' and shutil.which('as') and shutil.which('ld'),'Linux x86-64 GNU tools required')
class RegistryRetryInstructions(unittest.TestCase):
    def test_primary_ide_boot_recovery(self):
        from test_ui_font30 import run_x86

        ata=(ROOT/'src/drivers/storage/ata.asm').read_text()
        kernel=(ROOT/'src/kernel/kernel.asm').read_text()
        self.assertLess(kernel.index(' call irq_selftest'),kernel.index(' call ata_boot_recover381'))
        for entry in (' call fs_selftest',' call native_boot',' call ul_boot_test50'):
            self.assertLess(kernel.index(' call ata_boot_recover381'),kernel.index(entry))
        code=ata[ata.index('ata_boot_recover381:'):ata.index('ata_boot_reset381 db')]
        code=(code.replace(' in al,dx',' call read_status')
                  .replace(' out dx,al',' call control')
                  .replace(' pushfd',' pushfq')
                  .replace(' popfd',' popfq')
                  .replace(' sti','')
                  .replace(' mov esi,ata_boot_reset_msg381',' mov esi,OFFSET FLAT:ata_boot_reset_msg381')
                  .replace(' mov eax,[timer_ticks]',' inc dword [timer_ticks]\n mov eax,[timer_ticks]'))
        data="""
timer_ticks: .long 0
write_count: .long 0
assert_tick: .long 0
release_tick: .long 0
log_count: .long 0
status: .byte 0
transient: .byte 0
ata_boot_reset381: .byte 0
ata_boot_reset_msg381: .asciz "ATA381 PRIMARY IDE RESET AFTER STALE BOOT DRQ"
"""
        harness="""
.global _start
_start:
 mov BYTE PTR [status],0xff
 call ata_boot_recover381
 mov BYTE PTR [status],0x00
 call ata_boot_recover381
 mov BYTE PTR [status],0x50
 call ata_boot_recover381
 mov BYTE PTR [status],0x88
 call ata_boot_recover381
 mov BYTE PTR [status],0x78
 call ata_boot_recover381
 mov BYTE PTR [status],0x59
 call ata_boot_recover381
 cmp DWORD PTR [write_count],0
 jne fail
 cmp DWORD PTR [timer_ticks],0
 jne fail
 mov BYTE PTR [status],0x58
 mov BYTE PTR [transient],1
 call ata_boot_recover381
 cmp DWORD PTR [write_count],0
 jne fail
 cmp DWORD PTR [timer_ticks],2
 jne fail
 mov BYTE PTR [transient],0
 mov BYTE PTR [status],0x58
 mov eax,0x12345678
 mov ecx,0xaabbccdd
 mov edx,0x87654321
 call ata_boot_recover381
 jnc fail
 cmp eax,0x12345678
 jne fail
 cmp ecx,0xaabbccdd
 jne fail
 cmp edx,0x87654321
 jne fail
 cmp DWORD PTR [write_count],2
 jne fail
 cmp DWORD PTR [assert_tick],4
 jne fail
 cmp DWORD PTR [release_tick],6
 jne fail
 cmp DWORD PTR [timer_ticks],8
 jne fail
 call ata_boot_recover381
 jc fail
 cmp DWORD PTR [write_count],2
 jne fail
 cmp DWORD PTR [log_count],1
 jne fail
 xor edi,edi
 jmp exit
fail: mov edi,1
exit: mov eax,60
 syscall

read_status:
 cmp dx,0x3f6
 jne fail
 mov al,[status]
 cmp BYTE PTR [transient],0
 je read_done
 mov BYTE PTR [status],0x50
read_done:
 ret

control:
 cmp dx,0x3f6
 jne fail
 inc DWORD PTR [write_count]
 cmp DWORD PTR [write_count],1
 jne release_reset
 cmp al,6
 jne fail
 mov eax,[timer_ticks]
 mov [assert_tick],eax
 ret
release_reset:
 cmp al,2
 jne fail
 mov eax,[timer_ticks]
 mov [release_tick],eax
 ret

debug_string:
 cmp esi,OFFSET FLAT:ata_boot_reset_msg381
 jne fail
 inc DWORD PTR [log_count]
 ret
"""
        self.assertEqual(run_x86(code,data,harness),0)

    def test_retry_backoff_and_diagnostics(self):
        code=BRIDGE[BRIDGE.index('native_save_result:'):BRIDGE.index('; F opens')]
        code=re.sub(r'\bmov esi,(native_save_\w+)\b',r'mov esi,OFFSET FLAT:\1',code)
        code=gas(code)
        regs=('rax','rcx','rdx','rbx','rbp','rsi','rdi')
        code=code.replace('pushad','\n'.join('push '+r for r in regs)).replace('popad','\n'.join('pop '+r for r in reversed(regs)))
        code=code.replace('push eax','push rax').replace('pop eax','pop rax')
        # Execute actual integer/control-flow code. Only native_save (C ABI
        # and stack switch) and debug I/O are instrumented in this bridge.
        source='.intel_syntax noprefix\n.code64\n.text\n.global _start\n'+code+'\n'
        source+='''
_start:
 mov eax,-3
 call native_save_result
 cmp DWORD PTR [native_save_interval],500
 jne fail
 cmp DWORD PTR [logs],1
 jne fail
 cmp DWORD PTR [last_msg],OFFSET FLAT:native_reg_header
 jne fail
 mov eax,-3
 call native_save_result
 cmp DWORD PTR [native_save_interval],1000
 jne fail
 cmp DWORD PTR [logs],1
 jne fail
 mov eax,-4
 call native_save_result
 cmp DWORD PTR [native_save_interval],2000
 jne fail
 cmp DWORD PTR [logs],2
 jne fail
 cmp DWORD PTR [last_msg],OFFSET FLAT:native_reg_payload
 jne fail
 mov eax,-4
 call native_save_result
 call native_save_result
 call native_save_result
 cmp DWORD PTR [native_save_interval],6000
 jne fail
 cmp DWORD PTR [logs],2
 jne fail
 mov DWORD PTR [native_last],0xffffff80
 mov DWORD PTR [timer_ticks],0x16ef
 call native_idle
 cmp DWORD PTR [save_calls],0
 jne fail
 inc DWORD PTR [timer_ticks]
 call native_idle
 cmp DWORD PTR [save_calls],1
 jne fail
 call native_idle
 cmp DWORD PTR [save_calls],1
 jne fail
 mov eax,1
 call native_save_result
 cmp DWORD PTR [native_save_interval],100
 jne fail
 cmp DWORD PTR [native_last_error],0
 jne fail
 cmp DWORD PTR [logs],4
 jne fail
 cmp DWORD PTR [last_msg],OFFSET FLAT:native_save_msg
 jne fail
 xor eax,eax
 call native_save_result
 cmp DWORD PTR [logs],4
 jne fail
 mov BYTE PTR [native_ready],0
 add DWORD PTR [timer_ticks],1000
 call native_idle
 cmp DWORD PTR [save_calls],1
 jne fail
 xor edi,edi
 jmp exit
fail: mov edi,1
exit: mov eax,60
 syscall
native_save:
 inc DWORD PTR [save_calls]
 add DWORD PTR [timer_ticks],200
 mov eax,[timer_ticks]
 mov [native_last],eax
 ret
debug_string:
 inc DWORD PTR [logs]
 mov [last_msg],esi
 xor eax,eax
 ret
.data
native_ready: .byte 1
native_last: .long 0
native_last_error: .long 0
native_save_interval: .long 100
timer_ticks: .long 0
logs: .long 0
last_msg: .long 0
save_calls: .long 0
'''
        for name in ('native_save_error','native_save_recovered','native_save_msg','native_reg_invalid','native_reg_sequence','native_reg_header','native_reg_payload','native_reg_commit','native_reg_capacity','native_reg_load','native_reg_unmounted','native_reg_locked'):
            source+=name+': .byte 0\n'
        source+='native_save_errors: .long native_reg_invalid,native_reg_sequence,native_reg_header,native_reg_payload,native_reg_commit,native_reg_capacity,native_reg_load,native_reg_unmounted,native_reg_locked\n'
        with tempfile.TemporaryDirectory() as d:
            p=Path(d);(p/'test.S').write_text(source)
            subprocess.run(['as','--64',str(p/'test.S'),'-o',str(p/'test.o')],check=True)
            subprocess.run(['ld','-m','elf_x86_64',str(p/'test.o'),'-o',str(p/'test')],check=True)
            subprocess.run([str(p/'test')],check=True,timeout=5)
        save=BRIDGE.split('native_save:',1)[1].split('native_save_result:',1)[0]
        self.assertLess(save.index('call native_save_result'),save.index('mov [native_last],eax'))

if __name__=='__main__':unittest.main()
