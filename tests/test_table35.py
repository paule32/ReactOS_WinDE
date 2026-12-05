"""Exercise the real text UI and read saved DBF bytes independently from FAT32."""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import ctypes as C
import struct
import unittest
from tests import test_dos30 as dos
from tools.repair_fat import Geometry, read_mirrors, entry

class DesignerTests(dos.DosUI):
    # Inherit the disk harness, but do not duplicate its existing test methods.
    def start_designer(self,name='TABLE'):
        self.open();self.format();self.cmd('exit');self.key(scan=0x43)
        self.assertIn('dBASE Tabellen Designer',self.screen());self.type(name);self.key(9)
    def root_file(self,name):
        g=Geometry.read(self.disk);fat=read_mirrors(self.disk,g)[0]
        self.disk.seek(g.cluster_offset(g.root));directory=self.disk.read(g.cb)
        for p in range(0,len(directory),32):
            e=directory[p:p+32]
            if e[:11]!=name:continue
            c=(struct.unpack_from('<H',e,20)[0]<<16)|struct.unpack_from('<H',e,26)[0]
            n=struct.unpack_from('<I',e,28)[0];out=b''
            while len(out)<n:
                self.disk.seek(g.cluster_offset(c));out+=self.disk.read(g.cb);c=entry(fat,c)
            return out[:n]
        self.fail('missing file '+repr(name))
    def select_type(self,k):
        self.key(9);self.key(13)
        for _ in range(k):self.key(scan=0x50)
        self.key(13)
    def set_value(self,value):
        self.key(9);self.key(scan=0x47)
        for _ in range(3):self.key(scan=0x53)
        self.type(str(value))
    def test_table_all_types_and_raw_file(self):
        self.start_designer();self.type('test');self.select_type(0);self.set_value(254)
        self.key(9);self.key(9);self.key(' ')
        for k,name,width,dec in [(1,'PRICE',15,7),(2,'FLOATVAL',12,2),(3,'DATE',8,0),(4,'ACTIVE',1,0),(5,'NOTES',10,0)]:
            self.key(scan=0x52);self.type(name);self.select_type(k)
            if k<3:self.set_value(width);self.set_value(dec)
        self.key(scan=0x3c);self.assertIn('Save file',self.screen());self.key(13);self.assertIn('DBF gespeichert',self.screen())
        b=self.root_file(b'TABLE   DBF');self.assertEqual(b[:4],bytes([0x8b,126,12,1]));self.assertEqual(struct.unpack_from('<IHH',b,4),(0,225,301));self.assertEqual(b[-2:],b'\r\x1a');self.assertEqual(len(b),226)
        for i,(name,kind,width,dec) in enumerate([(b'TEST',b'C',254,0),(b'PRICE',b'N',15,7),(b'FLOATVAL',b'F',12,2),(b'DATE',b'D',8,0),(b'ACTIVE',b'L',1,0),(b'NOTES',b'M',10,0)]):
            e=b[32+i*32:64+i*32];self.assertEqual(e[:11].rstrip(b'\0'),name);self.assertEqual(e[11:12],kind);self.assertEqual(e[16:18],bytes([width,dec]));self.assertEqual(e[31],i==0)
        memo=self.root_file(b'TABLE   DBT');self.assertEqual(len(memo),512);self.assertEqual(struct.unpack_from('<I',memo)[0],1)
        old=len(self.writes);self.key(scan=0x3c);self.key(13);self.assertIn('Overwrite file',self.screen());self.key(27);self.assertEqual(len(self.writes),old)
    def test_sort_combo_and_sidecar(self):
        self.start_designer('SORTED');self.type('NAME')
        for _ in range(5):self.key(9)
        self.key(13);self.assertIn('ASSOC',self.screen());self.assertIn('DESC',self.screen())
        self.key(scan=0x50);self.key(13);self.assertIn('DESC',self.row(6))
        self.key(scan=0x3c);self.key(13)
        self.assertEqual(self.root_file(b'SORTED  SRT'),b'NAME DESC\r\n')
    def test_save_button_press_horizontal(self):
        self.start_designer('BUTTON');self.type('NAME');self.key(scan=0x3c)
        self.mouse(79,24);self.assertEqual(self.cell(26,20)&255,0xdc)
        self.mouse(22,20,1);self.assertEqual(self.cell(21,20)&255,ord('['));self.assertNotEqual(self.cell(23,21)&255,0xdf)
        self.mouse(79,24,1);self.mouse(79,24);self.assertEqual(self.cell(26,20)&255,0xdc)
        self.assertIn('Save file',self.screen())
    def test_table_name_limits_and_editing(self):
        self.start_designer('INVALID');self.lib.textui_table_beeps.restype=C.c_uint
        self.type('abä!c');self.assertEqual(self.lib.textui_table_beeps(),2);self.assertIn('ABC',self.screen())
        self.key(scan=0x4b);self.key(scan=0x53);self.type('d');self.assertIn('ABD',self.screen())
        self.type('x'*8);self.type('z');self.assertEqual(self.lib.textui_table_beeps(),3)
        old=len(self.writes);self.key(scan=0x3c);self.assertIn('1 bis 10',self.screen());self.assertEqual(len(self.writes),old)
    def test_save_dialog_overwrite_and_cancel(self):
        self.start_designer('REPLACE');self.type('NAME');self.key(scan=0x3c)
        self.assertIn('Save file',self.screen());old=len(self.writes);self.key(27);self.assertEqual(len(self.writes),old)
        self.key(scan=0x3c);self.key(13);original=self.root_file(b'REPLACE DBF')
        self.key(scan=0x52);self.type('SECOND');self.key(scan=0x3c);self.key(13)
        self.assertIn('Overwrite file',self.screen());old=len(self.writes);self.key(13);self.assertEqual(len(self.writes),old)
        self.assertEqual(self.root_file(b'REPLACE DBF'),original)
        self.key(scan=0x3c);self.key(13);self.key(scan=0x4b);self.key(13)
        self.assertIn('DBF gespeichert',self.screen());self.assertEqual(len(self.root_file(b'REPLACE DBF')),98)
    def test_create_folder_and_move_save(self):
        self.start_designer('NEWDIR');self.type('NAME');self.key(scan=0x3c)
        for _ in range(4):self.key(8)
        self.click(9,3);self.assertIn('Folder created',self.screen());self.assertIn('Save file',self.screen())
        old=len(self.writes);self.click(9,3);self.assertIn('already exists',self.screen());self.assertEqual(len(self.writes),old)
        self.mouse(5,2,1);self.mouse(79,24,1);self.mouse(79,24)
        self.assertEqual(self.cell(78,23)&255,218)
        self.mouse(78,23,1);self.mouse(5,2,1);self.mouse(5,2)
        self.click(9,7);self.assertIn('C:\\NEWDIR',self.screen())
        self.click(18,4)
        for _ in range(6):self.key(8)
        self.type('TABLE.DBF');self.click(22,20);self.assertIn('DBF gespeichert',self.screen())
        self.key(27);self.open();self.cmd('dir NEWDIR');self.assertIn('TABLE.DBF',self.screen())
    def test_save_selected_directory(self):
        self.open();self.format();self.cmd('mkdir DATA');self.cmd('exit');self.key(scan=0x43)
        self.type('TABLE');self.key(9);self.type('NAME');self.key(scan=0x3c)
        self.click(9,7);self.assertIn('C:\\DATA',self.screen());self.assertIn('TABLE.DBF',self.screen());self.click(22,20)
        self.assertIn('DBF gespeichert',self.screen());self.key(27);self.open();self.cmd('dir DATA');self.assertIn('TABLE.DBF',self.screen())
    def test_table_width_validation(self):
        self.start_designer('LIMIT');self.type('NAME');self.select_type(0);self.set_value(0);old=len(self.writes)
        self.key(scan=0x3c);self.assertIn('1-254',self.screen());self.assertEqual(len(self.writes),old)
    def test_numeric_limits_and_duplicate(self):
        self.start_designer('NUMBERS');self.type('VALUE');self.select_type(1);self.set_value(16);old=len(self.writes)
        self.key(scan=0x3c);self.assertIn('Numerische Laenge: 1-15',self.screen());self.assertEqual(len(self.writes),old)
        self.key(scan=0x47);self.key(scan=0x53);self.key(scan=0x53);self.type('15');self.set_value(8)
        self.key(scan=0x3c);self.assertIn('Dezimalstellen: 0-7',self.screen());self.assertEqual(len(self.writes),old)
        self.key(scan=0x47);self.key(scan=0x53);self.type('7');self.key(scan=0x52);self.type('VALUE')
        self.key(scan=0x3c);self.assertIn('Feldname bereits vorhanden',self.screen());self.assertEqual(len(self.writes),old)
    def test_strict_character_limit_and_nonmemo_dbf(self):
        self.start_designer('CHARMAX');self.type('TEST');self.select_type(0);self.set_value(255);old=len(self.writes)
        self.key(scan=0x3c);self.assertIn('1-254',self.screen());self.assertEqual(len(self.writes),old)
        self.key(scan=0x4f);self.key(8);self.type('4');self.key(scan=0x3c);self.assertIn('Save file',self.screen());self.key(13);self.assertIn('DBF gespeichert',self.screen())
        b=self.root_file(b'CHARMAX DBF');self.assertEqual(b[0],3);self.assertEqual(struct.unpack_from('<IHH',b,4),(0,65,255));self.assertEqual(b[48:50],bytes([254,0]));self.assertEqual(b[28],0)
    def test_dropdown_and_scrollbar(self):
        self.key(scan=0x43);self.click(29,6);self.assertIn('Memo',self.screen());self.click(22,10);self.assertIn('Datum',self.row(6))
        for i in range(20):self.key(scan=0x52);self.type('F'+str(i))
        self.assertIn('F19',self.screen());self.click(76,4);self.mouse(79,24);self.assertNotIn('F19',self.screen())
        self.mouse(76,20,1);self.mouse(43,15,1);self.mouse(43,15);self.mouse(79,24)
        self.assertEqual(self.cell(43,15)&255,217);self.click(42,15);self.mouse(79,24)
    def test_attrib_current_readonly(self):
        self.open();self.format();self.cmd('mkdir DATA');self.cmd('cd DATA');self.cmd('echo x > A.TXT');self.cmd('echo y > B.TXT');self.cmd('attrib +r +h B.TXT');self.cmd('mkdir INNER');self.cmd('cls');old=len(self.writes);self.cmd('attrib');out=self.screen();self.assertIn('A--- A.TXT',out);self.assertIn('ARH- B.TXT',out);self.assertNotIn('INNER',out);self.assertEqual(len(self.writes),old)
    def test_table_mouse_move_resize_close(self):
        self.key(scan=0x43);self.mouse(25,3,1);self.mouse(26,4,1);self.mouse(26,4);self.assertEqual(self.cell(4,4)&255,218)
        self.mouse(77,21,1);self.mouse(52,15,1);self.mouse(52,15);self.mouse(79,24);self.assertEqual(self.cell(52,15)&255,217)
        self.click(6,4);self.assertNotIn('Tabellen Designer',self.screen())

# Use the base harness without repeating its test methods in this suite.
for _name in dir(dos.DosUI):
    if _name.startswith('test_') and _name not in DesignerTests.__dict__:setattr(DesignerTests,_name,None)

if __name__=='__main__':unittest.main()
