"""Private account migration and in-memory RDP stream tests."""
import _repo  # Set up project imports for direct test execution.
import ctypes as C
from pathlib import Path
import shutil
import struct
import tempfile
import unittest
from unittest.mock import patch
import test_network30 as wire
from tools import build_rdp278 as build


class Accounts282(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        home = Path(tmp.name)
        self.store = home/'.rdp-local/codes.txt'
        self.work = home/'dist/shell54/rdp278'
        self.access = self.work/'access278.txt'

    def configure(self, n, cert=b'new test certificate'):
        build.config(self.work, n, (cert,[bytes(128)]*5), store=self.store)
        return self.access.read_bytes().splitlines()

    def test_import_reduce_restore(self):
        build.config(self.work,16,(b'old test certificate',[bytes(128)]*5))
        old = self.access.read_bytes().splitlines()
        with patch.object(build.secrets,'randbelow',side_effect=AssertionError):
            fewer = self.configure(4)
            self.assertTrue(old[1:5]==fewer[1:] and old[0]!=fewer[0])
            self.assertTrue(self.store.read_bytes().splitlines()==old[1:])
            header = (self.work/'config278.h').read_text()
            self.assertEqual(len(header.split('codes278[]={')[1].split('}')[0].split(',')),4*32)
            shutil.rmtree(self.work.parents[1])
            self.assertTrue(self.configure(16)[1:]==old[1:])

    def test_extend_and_repeat(self):
        first = self.configure(2)
        with patch.object(build.secrets,'randbelow',wraps=build.secrets.randbelow) as rand:
            second = self.configure(5)
            third = self.configure(5,b'another test certificate')
            self.assertEqual(rand.call_count,3*16)
        self.assertTrue(second[1:3]==first[1:] and second[1:]==third[1:])
        self.assertNotEqual(second[0],third[0])

    def test_invalid_store(self):
        self.configure(2)
        old = self.access.read_bytes()
        for bad in (b'',b'User 01   02'+b'1'*16,b'User 01   01'+b'a'*16,b'\xff'):
            self.store.write_bytes(bad)
            with self.assertRaisesRegex(ValueError,'Restore'):
                self.configure(16)
            self.assertTrue(self.access.read_bytes()==old and self.store.read_bytes()==bad)
        self.store.unlink()
        self.access.write_bytes(b'TLS SHA256 broken')
        with self.assertRaisesRegex(ValueError,'Restore'):
            self.configure(1)
        self.assertFalse(self.store.exists())

    def test_interrupted_write(self):
        self.configure(1)
        old = self.store.read_bytes()
        with patch.object(build.os,'replace',side_effect=OSError):
            with self.assertRaises(OSError):
                self.configure(3)
        self.assertTrue(self.store.read_bytes()==old)
        self.assertEqual(list(self.store.parent.iterdir()),[self.store])


@unittest.skipUnless(shutil.which('gcc'),'gcc required for the in-memory TCP test')
class Window282(unittest.TestCase):
    def test_window(self):
        w = wire.Network30()
        wire.Network30.setUpClass()
        self.addCleanup(wire.Network30.tearDownClass)
        w.setUp()
        w.bound()
        lib = w.L
        ptr, num = C.c_void_p, C.c_int
        lib.net_tcp_listen71.argtypes = [ptr,C.c_uint16]
        lib.net_tcp_accept71.argtypes = [ptr,num,ptr,ptr]
        lib.net_tcp_send71.argtypes = [ptr,num,ptr,C.c_uint32]
        for port in (3389,2121):
            listener = lib.net_tcp_listen71(w.s,port)
            self.assertGreater(listener,0)
            self.assertEqual(w.inject(wire.tcp(4000,port,500,0,2,window=8192)),0)
            start = struct.unpack_from('!I',w.frames[-1],38)[0]+1
            def ack(n, window=8192):
                return w.inject(wire.tcp(4000,port,501,(start+n)&0xffffffff,16,window=window))
            self.assertEqual(ack(0),0)
            h = lib.net_tcp_accept71(w.s,listener,None,None)
            self.assertGreater(h,0)
            def send(c):
                return lib.net_tcp_send71(w.s,h,bytes([c])*512,512)
            self.assertEqual(send(1),512)
            if port!=3389:
                self.assertEqual(send(2),-2)
                continue
            for i in range(2,5):
                self.assertEqual(send(i),512)
            self.assertEqual(send(5),-2)
            self.assertEqual(ack(2049),-1)
            self.assertEqual(ack(768),0)
            self.assertEqual(send(5),512)
            self.assertEqual(send(6),256)
            w.tick(153)
            self.assertEqual(w.frames[-1][54:],bytes([2])*256+bytes([3])*256)
            self.assertEqual(send(7),-2)
            self.assertEqual(ack(1280),0)
            self.assertEqual(w.frames[-1][54:],bytes([3])*256+bytes([4])*256)
            self.assertEqual(ack(2816,0),0)
            self.assertEqual(send(7),-2)
            self.assertEqual(ack(2816,100),0)
            self.assertEqual(send(7),100)


if __name__=='__main__':
    unittest.main()
