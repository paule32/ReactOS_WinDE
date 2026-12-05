"""Independent PE directory and FAT checks for Stage 20."""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import struct
import unittest
from pathlib import Path
from make_user20 import make_module, profile_text, BASES
from make_fat import volume, PAYLOAD
from make_pe import make_pe
from make_sys import make_sys
from export_fixtures import extract_fixtures


def u32(b,p): return struct.unpack_from('<I',b,p)[0]
def u16(b,p): return struct.unpack_from('<H',b,p)[0]
def file_offset(rva):
    if not 0x1000 <= rva < 0x1400: raise ValueError('RVA outside fixture')
    return rva-0x1000+512

def string(b,rva):
    p=file_offset(rva)
    return b[p:b.index(0,p)].decode('ascii')


def exports(b):
    rva=u32(b,0x98+96)
    if not rva: return {}
    e=file_offset(rva)
    count=u32(b,e+24)
    eat=file_offset(u32(b,e+28)); names=file_offset(u32(b,e+32)); ords=file_offset(u32(b,e+36))
    return {string(b,u32(b,names+i*4)):u32(b,eat+u16(b,ords+i*2)*4) for i in range(count)}


def imports(b):
    rva=u32(b,0x98+104)
    if not rva: return {}
    desc=file_offset(rva); result={}
    while u32(b,desc):
        ilt=file_offset(u32(b,desc)); iat=file_offset(u32(b,desc+16)); names=[]
        while u32(b,ilt):
            value=u32(b,ilt)
            if u32(b,iat)!=value: raise ValueError('ILT/IAT mismatch')
            names.append((string(b,value+2),iat))
            ilt+=4; iat+=4
        if u32(b,iat): raise ValueError('IAT missing terminator')
        result[string(b,u32(b,desc+12))]=names
        desc+=20
    return result


class User20Test(unittest.TestCase):
    def test_headers(self):
        for name,base in BASES.items():
            b=make_module(name)
            self.assertEqual(len(b),1536)
            self.assertEqual(b[:2],b'MZ')
            self.assertEqual(b[u32(b,0x3c):u32(b,0x3c)+4],b'PE\0\0')
            self.assertEqual((u16(b,0x84),u16(b,0x86),u32(b,0x98+28),u32(b,0x98+56)),(0x14c,1,base,8192))
            self.assertEqual(u16(b,0x84+18),0x103 if name=='hello' else 0x2103)
            self.assertEqual(u32(b,0x98+224+36),0x60000020)
    def test_exports_and_bindings(self):
        n=make_module('ntdll'); k=make_module('kernel32'); h=make_module('hello')
        self.assertEqual(exports(n),{'NtWriteFile':0x1000,'NtQueryTickCount':0x1020,'NtTerminateProcess':0x1040,'NtQueryInformationProcess':0x1060,'NtClose':0x1080})
        self.assertEqual(exports(k),{'GetStdHandle':0x1000,'WriteFile':0x1040,'GetTickCount':0x1080,'ExitProcess':0x10c0})
        self.assertEqual(imports(n),{})
        modules={'NTDLL.DLL':(n,BASES['ntdll']),'KERNEL32.DLL':(k,BASES['kernel32'])}
        bound=[]
        for b in (k,h):
            patched=bytearray(b)
            for mod,entries in imports(b).items():
                target,base=modules[mod]
                for name,off in entries:
                    address=base+exports(target)[name]
                    struct.pack_into('<I',patched,off,address)
                    bound.append(address)
            self.assertEqual(len(patched),len(b))
        self.assertEqual(len(bound),10)
        self.assertEqual(list(imports(h)),['KERNEL32.DLL','NTDLL.DLL'])
        self.assertEqual([x[0] for x in imports(k)['NTDLL.DLL']],['NtWriteFile','NtQueryTickCount','NtTerminateProcess'])
    def test_fat_and_profile(self):
        n=make_module('ntdll'); k=make_module('kernel32'); h=make_module('hello')
        files={'ntdll.dll':n,'kernel32.dll':k}
        pe=make_pe(); sys=make_sys()
        disk=bytes(81*512)+volume(12,pe=pe,sys=sys,exe=h,dlls=files)
        self.assertEqual(extract_fixtures(disk,20),{'hello.txt':PAYLOAD,'demo.dll':pe,'demo.sys':sys,'hello.exe':h,**files})
        self.assertEqual(Path(__file__).resolve().parents[1].joinpath('src').joinpath('include','user20_profile.inc').read_text(),profile_text())
    def test_reject_bad_code(self):
        for name in BASES:
            with self.assertRaises(ValueError): make_module(name,b'\xc3')
