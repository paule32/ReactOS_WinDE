"""Stage 130 host UI tests using a real, temporary FAT32 image."""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

from tests.test_open36 import OpenTests as Base
import unittest
import struct
from tools.repair_fat import Geometry

class Directory130(Base):
    def context(self,x=9,y=7):
        self.mouse(x,y,2);self.mouse(x,y,0)
        self.assertIn('Create Directory',self.screen())
    def choose(self,row,x=9,y=7):
        self.click(x+2,y+row)
    def test_create_rename_delete130(self):
        self.start();self.dialog();self.type('ALPHA');self.context();self.choose(1)
        self.assertIn('Folder created.',self.screen());self.assertIn('ALPHA',self.row(7))
        self.click(18,4)
        for _ in range(5):self.key(8)
        self.type('BETA');self.context();self.choose(4)
        self.assertIn('Directory renamed.',self.screen());self.assertIn('BETA',self.row(7))
        self.context();self.choose(2);self.assertIn('Delete directory?',self.screen())
        self.click(35,13);self.assertIn('BETA',self.row(7))
        self.context();self.choose(2);self.click(22,13)
        self.assertIn('Directory deleted.',self.screen());self.assertNotIn('BETA',self.row(7))
    def test_file_columns130(self):
        self.start();self.putfile('HI.TXT',b'12345');g=Geometry.read(self.disk);b=bytearray(self.block(g.data));i=b.find(b'HI      TXT');self.assertGreaterEqual(i,0);struct.pack_into('<H',b,i+16,(2025-1980)*512+12*32+31);struct.pack_into('<H',b,i+24,(2026-1980)*512+1*32+2);self.put(g.data,b);self.dialog()
        r=self.row(7)
        self.assertEqual(r[26:38],'HI      .TXT');self.assertEqual(r[39:49],'2025-12-31');self.assertEqual(r[50:60],'2026-01-02');self.assertEqual(r[61:71],'         5')
    def test_nonempty130(self):
        self.start();self.open();self.cmd('mkdir ALPHA');self.cmd('mkdir ALPHA\\BETA');self.cmd('exit');self.dialog()
        self.context();self.choose(2);self.click(22,13)
        self.assertIn('Cannot delete',self.screen());self.assertIn('ALPHA',self.row(7))
    def test_help130(self):
        self.start();self.open();self.cmd('mkdir ALPHA');self.cmd('exit');self.dialog()
        self.context();self.choose(2);self.click(52,13)
        self.assertNotIn('Directory deleted.',self.screen());self.assertEqual(self.cell(10,4)>>8 & 0x70,0x30)

# Run only newly added methods, not imported base suite or inherited tests.
del Base
for n in list(dir(Directory130)):
    if n.startswith('test_') and n not in Directory130.__dict__:setattr(Directory130,n,None)
