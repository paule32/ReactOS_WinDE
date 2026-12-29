"""Read-only check of the actual El Torito boot kernel inside a Stage 30 ISO."""
import _repo  # Set up project imports for direct test execution.
import argparse
import hashlib
from pathlib import Path
import struct
import unittest
from unittest.mock import patch
from boot_layout import KERNEL_LBA, SECTOR_BYTES, kernel_disk_bytes, kernel_bytes
from tools.pack_kernel import unpack_kernel_image, packed_info


def inspect_iso(path):
    data = path.read_bytes()
    record = data[17*2048:18*2048]
    if not record.startswith(b'\x00CD001\x01EL TORITO SPECIFICATION'):
        raise ValueError('Kein passendes ReactOS-DE-Bootmedium')
    catalog = struct.unpack_from('<I',record,71)[0]*2048
    entry = data[catalog+32:catalog+64]
    if not entry.startswith(b'\x88\x02'):
        raise ValueError('Kein bootfaehiges 1,44-MiB-Abbild')
    boot = struct.unpack_from('<I',entry,8)[0]*2048
    if data[boot+510:boot+512] != b'\x55\xaa':
        raise ValueError('Startsektor fehlt')
    at = boot+KERNEL_LBA*SECTOR_BYTES
    blob = data[at:at+kernel_disk_bytes(30)]
    info = packed_info(blob)
    kernel = unpack_kernel_image(blob[:info.packed_size])
    if len(kernel)!=kernel_bytes(30):
        raise ValueError('Kein Stage-30-Kernel')
    print(path.resolve())
    print('ISO SHA256',hashlib.sha256(data).hexdigest())
    print('Kernel',info.method)
    tray280 = b'RDP280 TRAY PIXEL OK' in kernel
    tray279 = b'RDP279 STOP' in kernel
    listener = b'RDP278 LISTEN 3389' in kernel
    print('RDP-Symbol', 'Project 280' if tray280 else 'Project 279' if tray279 else 'fehlt')
    print('RDP-Server im Kernel', 'aktiviert' if listener else 'deaktiviert')
    print('RDPSRV.EXE im Kernelkatalog', 'ja' if b'RDPSRV.EXE' in kernel else 'nein')
    return tray280 or tray279,listener


class Rebuild280(unittest.TestCase):
    def test_explicit_and_stale(self):
        from build_iso import rdp_rebuild280
        with patch('build_iso.verify',side_effect=ValueError('stale')):
            self.assertEqual(rdp_rebuild280(None,None,None),0)
            for count in (0,1,16):
                self.assertEqual(rdp_rebuild280(None,None,count),count)

    def test_matching_profile(self):
        from build_iso import rdp_rebuild280
        with patch('build_iso.verify',return_value={'rdp_accounts':16}), \
             patch('build_iso.packed_info'),patch('build_iso.unpack_kernel_image') as unpack, \
             patch.object(Path,'read_bytes',return_value=b''):
            unpack.return_value=b'RDP278 LISTEN 3389'
            self.assertEqual(rdp_rebuild280(None,Path('test.img'),None),16)
            self.assertEqual(rdp_rebuild280(None,Path('test.img'),0),0)
            unpack.return_value=b'no listener'
            self.assertEqual(rdp_rebuild280(None,Path('test.img'),None),0)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('iso',type=Path,nargs='?',default=Path('dist/reactos-de-stage30.iso'))
    args=parser.parse_args()
    try:
        inspect_iso(args.iso)
    except (OSError,ValueError,struct.error) as error:
        parser.error(str(error))
