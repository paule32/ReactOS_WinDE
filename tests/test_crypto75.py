# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import ctypes as C, hashlib, hmac, pathlib, subprocess, tempfile, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class Crypto75(unittest.TestCase):
    def test_hash_and_hmac(self):
        with tempfile.TemporaryDirectory() as d:
            so=pathlib.Path(d)/'crypto.so';subprocess.run(['gcc','-shared','-fPIC','-O2','-Wall','-Wextra','-Werror',str(ROOT/'src/common/sha25675.c'),'-o',str(so)],check=True)
            l=C.CDLL(str(so));p=C.c_void_p;z=C.c_size_t;l.sha256_sum75.argtypes=[p,z,p];l.hmac_sha25675.argtypes=[p,z,p,z,p]
            for n in (0,1,55,56,63,64,65,127,128,1000,65537):
                b=bytes(i%251 for i in range(n));out=C.create_string_buffer(32);l.sha256_sum75(b,n,out);self.assertEqual(out.raw,hashlib.sha256(b).digest())
                for k in (b'',b'key',b'x'*64,b'x'*100):
                    l.hmac_sha25675(k,len(k),b,n,out);self.assertEqual(out.raw,hmac.digest(k,b,'sha256'))
