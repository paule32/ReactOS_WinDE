"""Read-only ISO extensions, D: syscall and AHCI command-state tests."""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import pathlib, shutil, subprocess, tempfile, unittest
from tests.test_iso55 import BLOCK, both, record, directory
ROOT=pathlib.Path(__file__).resolve().parents[1]
K=ROOT/'src/kernel/userland'

def susp(sig,data=b''):
    return sig+bytes([4+len(data),1])+data

def rr_record(name,lba,size,flags=0,ext=b''):
    r=bytearray(record(name,lba,size,flags));r+=ext;r[0]=len(r);return bytes(r)

def nm(name,cont=0):
    return susp(b'NM',bytes([cont])+name)

def ce(lba,offset,length):
    return susp(b'CE',both(lba)+both(offset)+both(length))

def fixture(rock=False,bad=False):
    blocks=64;image=bytearray(blocks*BLOCK)
    def put(lba,data,offset=0):image[lba*BLOCK+offset:lba*BLOCK+offset+len(data)]=data
    def vd(kind,root):
        p=bytearray(BLOCK);p[:7]=bytes([kind])+b'CD001\1';p[80:88]=both(blocks);p[120:124]=both(1,2);p[124:128]=both(1,2);p[128:132]=both(BLOCK,2);p[156:190]=record(b'\0',root,BLOCK,2);p[881]=1;return p
    put(16,vd(1,21));j=vd(2,22);j[88:91]=b'%/E';put(17,j);put(18,vd(255,21))
    p=bytes((i*13+7)&255 for i in range(4100));put(40,p);put(44,b'xx')
    # Joliet tree independent of primary aliases.
    enc=lambda s:s.encode('utf-16-be')
    put(22,directory([record(b'\0',22,BLOCK,2),record(b'\1',22,BLOCK,2),record(enc('Donn\xe9es'),23,BLOCK,2)]))
    jname=enc('\u6771\u4eac.txt;1') if not bad or rock else b'\xd8\0'+enc('.txt;1')
    put(23,directory([record(b'\0',23,BLOCK,2),record(b'\1',22,BLOCK,2),record(jname,40,len(p))]))
    if rock:
        er=susp(b'ER',bytes([10,0,0,1])+b'RRIP_1991A')+susp(b'ST')
        put(30,er,2040) # crosses a sector boundary
        rootext=susp(b'SP',b'\xbe\xef\0')+ce(30,2040,len(er))+susp(b'ST')
        second=nm('äöü.txt'.encode())+susp(b'ST');put(32,second,2040)
        long=nm(b'Langer Dateiname ',1)+ce(64 if bad else 32,2040,len(second))+susp(b'ST')
        rr=lambda name,lba,size,flags,ext:rr_record(name,lba,size,flags,ext+susp(b'ST'))
        put(21,directory([rr_record(b'\0',21,BLOCK,2,rootext),record(b'\1',21,BLOCK,2),rr_record(b'LONG.TXT;1',40,len(p),0,long),rr(b'LINK;1',44,2,0,nm(b'link')+susp(b'SL',b'\0')),rr(b'TIEF',0,0,0,nm(b'Tief')+susp(b'CL',both(24))),rr(b'RR_MOVED',24,BLOCK,2,nm(b'RR_MOVED')+susp(b'RE')),rr(b'CASE1.TXT;1',40,len(p),0,nm(b'Case.TXT')),rr(b'CASE2.TXT;1',44,2,0,nm(b'case.TXT'))]))
        put(24,directory([record(b'\0',24,BLOCK,2),record(b'\1',21,BLOCK,2),rr(b'FILE.TXT;1',40,len(p),0,nm(b'FILE.TXT'))]))
    else:put(21,directory([record(b'\0',21,BLOCK,2),record(b'\1',21,BLOCK,2),record(b'ALIAS.TXT;1',40,len(p))]))
    return image

class Iso56(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory();cls.t=pathlib.Path(cls.tmp.name);cls.exe=cls.t/'iso56'
        subprocess.run(['cc','-DREDE_DOS_HOST','-Wall','-Wextra','-Werror','-I',str(K),str(ROOT/'tests/iso56_host.c'),*(str(p) for p in sorted(K.glob('*.c'))),str(ROOT/'src/native/fat32.c'),'-o',str(cls.exe)],check=True)
    @classmethod
    def tearDownClass(cls):cls.tmp.cleanup()
    def run_image(self,data,mode):
        path=self.t/'test.iso';path.write_bytes(data);subprocess.run([str(self.exe),str(path),mode],check=True)
    def test_joliet_utf8_and_d_abi(self):self.run_image(fixture(),'joliet')
    def test_rock_ridge_ce_cl_and_d_abi(self):self.run_image(fixture(True),'rock')
    def test_invalid_continuation(self):self.run_image(fixture(True,True),'badrock')
    def test_invalid_joliet_surrogate(self):self.run_image(fixture(False,True),'badjoliet')
    def test_ahci_packet_dma(self):
        exe=self.t/'ahci56';subprocess.run(['cc','-DREDE_AHCI56_HOST','-Wall','-Wextra','-Werror','-I',str(K),str(ROOT/'tests/ahci56_host.c'),str(K/'ahci.c'),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
    def test_cd_console(self):
        exe=self.t/'cdconsole';subprocess.run(['cc','-Wall','-Wextra','-Werror',str(ROOT/'tests/cd56_console_host.c'),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
    def test_public_dll_exports(self):
        d=ROOT/'dist/shell54';k=(d/'KERNEL32.DLL').read_bytes();s=(d/'SHELL32.EXE').read_bytes()
        for name in (b'RedeCdStat\0',b'RedeCdRead\0',b'RedeCdNext\0'):
            self.assertIn(name,k);self.assertIn(name,s)
