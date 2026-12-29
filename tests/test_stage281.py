"""Build-time TLS identity regression tests. No credentials are printed."""
import _repo  # Set up project imports for direct test execution.
import hashlib
from pathlib import Path
import shutil
import tempfile
import unittest
from unittest.mock import patch

from tools import build_rdp278 as rdp


class BuildRdp281(unittest.TestCase):
    def test_missing_dependencies(self):
        with patch.object(rdp, '_python_identity', side_effect=ModuleNotFoundError), \
             patch.object(rdp.shutil, 'which', return_value=None):
            with self.assertRaisesRegex(SystemExit, 'pacman -S --needed openssl'):
                rdp.identity281()

    def test_malformed_key_rejected(self):
        for bad in (b'', b'-----BEGIN PRIVATE KEY-----\nMAE=\n-----END PRIVATE KEY-----'):
            with self.assertRaises(ValueError):
                rdp._rsa_parts(bad)

    @unittest.skipUnless(shutil.which('openssl'), 'OpenSSL CLI required')
    def test_openssl_fallback(self):
        with patch.object(rdp, '_python_identity', side_effect=ModuleNotFoundError):
            cert,parts = rdp.identity281()
        self.assertEqual(list(map(len,parts)),[128]*5)
        with tempfile.TemporaryDirectory(prefix='test rdp 281 ') as tmp:
            out=Path(tmp)
            rdp.config(out,16,(cert,parts))
            lines=(out/'access278.txt').read_text().splitlines()
            self.assertEqual(len(lines),17)
            self.assertEqual(lines[0].split()[-1],hashlib.sha256(cert).hexdigest().upper())
            self.assertEqual({p.name for p in out.iterdir()},
                             {'config278.h','ReactOS-DE.rdp','access278.txt'})
            self.assertTrue(all(len(line.split()[-1])==18 for line in lines[1:]))

    @unittest.skipUnless(shutil.which('openssl'), 'OpenSSL CLI required')
    def test_crosscheck(self):
        try:
            from cryptography import x509
            from cryptography.hazmat.primitives.asymmetric import rsa
            from cryptography.hazmat.primitives import serialization as enc
        except ImportError:
            self.skipTest('Optional cross-check requires cryptography')
        cert,parts=rdp._openssl_identity(shutil.which('openssl'))
        doc=x509.load_der_x509_certificate(cert)
        self.assertEqual(doc.public_key().public_numbers().n,
                         int.from_bytes(parts[0],'big')*int.from_bytes(parts[1],'big'))
        names=doc.extensions.get_extension_for_class(x509.SubjectAlternativeName).value
        self.assertEqual(names.get_values_for_type(x509.DNSName),['localhost'])
        self.assertEqual([str(a) for a in names.get_values_for_type(x509.IPAddress)],['127.0.0.1'])
        self.assertIn(x509.oid.ExtendedKeyUsageOID.SERVER_AUTH,
                      doc.extensions.get_extension_for_class(x509.ExtendedKeyUsage).value)
        k=rsa.generate_private_key(public_exponent=65537,key_size=2048)
        for fmt in (enc.PrivateFormat.PKCS8,enc.PrivateFormat.TraditionalOpenSSL):
            pem=k.private_bytes(enc.Encoding.PEM,fmt,enc.NoEncryption())
            self.assertTrue(rdp._rsa_parts(pem.replace(b'\n',b'\r\n')) ==
                            tuple(getattr(k.private_numbers(),n).to_bytes(128,'big') for n in rdp._FIELDS))

    def test_default(self):
        with tempfile.TemporaryDirectory() as tmp:
            rdp.config(Path(tmp),1)
            self.assertEqual(len((Path(tmp)/'access278.txt').read_text().splitlines()),2)


if __name__=='__main__':
    unittest.main()
