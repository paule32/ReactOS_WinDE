"""Stage 117 tests: actual FTP C source, FAT32 operations and TCP wire capacity."""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import ctypes as C
import pathlib, subprocess, tempfile, unittest, struct as S
from tests import test_network30 as old
ROOT=pathlib.Path(__file__).resolve().parents[1]
class FTP117(unittest.TestCase):
 def test_server(self):
  with tempfile.TemporaryDirectory() as d:
   exe=pathlib.Path(d)/'ftp';subprocess.run(['gcc','-O2','-Wall','-Wextra','-Werror','-Wno-misleading-indentation','-fno-pie','-no-pie',str(ROOT/'tests/ftp117_host.c'),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
 def test_fat(self):
  with tempfile.TemporaryDirectory() as d:
   exe=pathlib.Path(d)/'fat';subprocess.run(['gcc','-DREDE_DOS_HOST','-Wall','-Wextra','-Werror',str(ROOT/'tests/fat117_host.c'),str(ROOT/'src/native/fat32.c'),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
class Wire117(old.Network30):
 def test_64_concurrent_tcp_streams(self):
  self.bound();L=self.L;s=self.s;P=C.c_void_p;I=C.c_int;U=C.c_uint32;H=C.c_uint16
  for name,args in {'net_tcp_listen71':[P,H],'net_tcp_accept71':[P,I,P,P],'net_tcp_status71':[P,I],'net_tcp_abort71':[P,I]}.items():
   f=getattr(L,name);f.argtypes=args;f.restype=I
  listeners=[L.net_tcp_listen71(s,2121+i) for i in range(35)];self.assertEqual(listeners,list(range(257,292)));self.assertEqual(L.net_tcp_listen71(s,3000),-1)
  streams=[]
  for i in range(64):
   p=2121 if i<32 else 2122+(i-32);h=listeners[p-2121];remote=5000+i;seq=1000+i*10
   self.assertEqual(self.inject(old.tcp(remote,p,seq,0,2)),0);ss=(S.unpack_from('!I',self.frames[-1],38)[0]+1)&0xffffffff
   self.assertEqual(self.inject(old.tcp(remote,p,seq+1,ss,16)),0);stream=L.net_tcp_accept71(s,h,None,None);self.assertGreater(stream,0);streams.append(stream)
  self.assertEqual(len(set(streams)),64);self.assertTrue(all(L.net_tcp_status71(s,h)==2 for h in streams))
  for h in streams+listeners:self.assertEqual(L.net_tcp_abort71(s,h),0)
if __name__=='__main__':unittest.main()
