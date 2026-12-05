# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import struct
from pathlib import Path
from tests import test_dos30 as dos
from tools.import_file import import_root

class OpenTests(dos.DosUI):
    def start(self):
        self.open();self.format();self.cmd('exit')
    def putfile(self,name,data):
        p=Path(self.temp.name)/'source.bin';p.write_bytes(data);import_root(self.path,p,name)
    def dialog(self):
        self.click(2,0);self.click(6,3);self.assertIn('Open file',self.screen())
    def test_move_open_clipped_and_recover(self):
        self.start();self.dialog();status=self.row(24)[:78]
        self.mouse(5,2,1);self.mouse(79,24,1);self.mouse(79,24)
        self.assertEqual(self.cell(78,23)&255,218)
        self.assertEqual(self.row(24)[:78],status)
        self.assertEqual(self.caret,-1)
        self.mouse(78,23,1);self.mouse(9,3,1);self.mouse(9,3);self.mouse(79,24)
        self.assertIn('Open file',self.screen());self.assertEqual(self.cell(9,3)&255,218)
        self.type('NO.TXT');self.click(26,21);self.assertIn('File not found',self.screen())
    def test_txt(self):
        self.start();self.putfile('HELLO.TXT',b'Hello\r\nWorld');self.dialog();self.type('HELLO.TXT');self.key(13);self.assertIn('Hello',self.screen());self.assertIn('World',self.screen());self.type('X');self.assertIn('XHello',self.screen())
    def test_txt_utf8_and_controls(self):
        self.start();self.putfile('UTF8.TXT',b'A\xc3\xa4\x00\t\r\nB\xc3\x9f\xff');self.dialog();self.type('UTF8.TXT');self.key(13)
        # Fix 61 deliberately defaults to hidden EOL markers. Test both states.
        self.assertNotIn('\\x0D\\x0A',self.screen());self.key(scan=0x57)
        self.assertIn('Aä\\x00\\x09\\x0D\\x0A',self.screen());self.assertIn('Bß\\xFF',self.screen())
        self.key(scan=0x4d);self.key(scan=0x53);self.assertIn('A\\x00\\x09',self.screen());self.key(0xe4);self.assertIn('Aä\\x00',self.screen())
        self.key(scan=0x57);self.assertNotIn('\\x0D\\x0A',self.screen());self.assertIn('\\x00',self.screen())
    def test_missing(self):
        self.start();self.dialog();self.type('NO.TXT');self.key(13);self.assertIn('File not found',self.screen());self.key(27);self.assertNotIn('Open file',self.screen())
    def test_dbf(self):
        self.start();h=bytearray(65);h[0]=3;struct.pack_into('<IHH',h,4,2,65,6);h[32:36]=b'NAME';h[43]=ord('C');h[48]=5;h[64]=13
        self.putfile('DATA.DBF',h+b' ALICE BOB  '+b'\x1a');self.dialog();self.type('DATA.DBF');self.key(13);self.assertIn('ALICE',self.screen());self.assertIn('1 / 2',self.screen());self.key(scan=0x50);self.assertIn('2 / 2',self.screen());self.type('J');self.key(scan=0x3c);self.assertIn('Saved.',self.screen());self.key(27);self.dialog();self.type('DATA.DBF');self.key(13);self.assertIn('JOB',self.screen())
    def test_legacy_index_hint_is_writable_but_real_mdx_is_not(self):
        self.start();h=bytearray(65);h[0]=3;struct.pack_into('<IHH',h,4,0,65,6);h[32:36]=b'NAME';h[43]=ord('C');h[48]=5;h[63]=1;h[64]=13
        self.putfile('HINT.DBF',h+b'\x1a');self.dialog();self.type('HINT.DBF');self.key(13)
        self.key(scan=0x52);self.type('ALICE');self.key(scan=0x3c);self.assertIn('Saved.',self.screen());self.key(27)
        self.dialog();self.type('HINT.DBF');self.key(13);self.assertIn('ALICE',self.screen());self.key(27)
        self.putfile('HINT.MDX',b'index');self.dialog();self.type('HINT.DBF');self.key(13);self.key(scan=0x52);self.assertIn('read-only',self.screen())
    def test_fat_readonly_still_protected(self):
        self.start();h=bytearray(65);h[0]=3;struct.pack_into('<IHH',h,4,0,65,6);h[32:36]=b'NAME';h[43]=ord('C');h[48]=5;h[64]=13
        self.putfile('LOCK.DBF',h+b'\x1a');self.open();self.cmd('attrib +r LOCK.DBF');self.cmd('exit');self.dialog();self.type('LOCK.DBF');self.key(13)
        self.key(scan=0x52);self.assertIn('read-only',self.screen())
    def test_dbf_append_types_resize_and_reopen(self):
        self.start();fields=[(b'NAME',b'C',5,0),(b'PRICE',b'N',6,2),(b'DATE',b'D',8,0),(b'ACTIVE',b'L',1,0)]
        h=bytearray(33+32*len(fields));h[0]=3;struct.pack_into('<IHH',h,4,0,len(h),21)
        for i,(name,kind,width,dec) in enumerate(fields):
            at=32+i*32;h[at:at+len(name)]=name;h[at+11:at+12]=kind;h[at+16:at+18]=bytes([width,dec])
        h[-1]=13;self.putfile('TYPES.DBF',h+b'\x1a');self.dialog();self.type('TYPES.DBF');self.key(13);self.assertIn('0 / 0',self.screen())
        self.key(scan=0x52);self.assertIn('1 / 1',self.screen());self.type('ALICE');self.key(9);self.type('123.45');self.key(9);self.type('20260230');self.key(9);self.type('t');old=len(self.writes);self.key(scan=0x3c);self.assertIn('Invalid field value',self.screen());self.assertEqual(len(self.writes),old)
        self.key(9);self.key(9);self.key(9);self.type('20260228');self.key(scan=0x3c);self.assertIn('Saved.',self.screen())
        self.mouse(78,23,1);self.mouse(60,17,1);self.mouse(60,17);self.mouse(79,24);self.assertEqual(self.cell(60,17)&255,217)
        self.mouse(1,1,1);self.mouse(79,24,1);self.mouse(79,24);self.assertEqual(self.cell(78,23)&255,218)
        self.mouse(78,23,1);self.mouse(1,1,1);self.mouse(1,1);self.mouse(79,24);self.assertIn('ALICE',self.screen())
        self.key(27);self.dialog();self.type('TYPES.DBF');self.key(13);self.assertIn('ALICE',self.screen());self.assertIn('123.45',self.screen());self.assertIn('20260228',self.screen());self.assertIn('1 / 1',self.screen())
for n in dir(dos.DosUI):
    if n.startswith('test_') and n not in OpenTests.__dict__:setattr(OpenTests,n,None)
