"""Graphical editor: real FAT32 host fixture, document state and disk failures."""
import _repo  # Set up project imports for direct test execution.
import ctypes as C
import unittest
from test_native import NativeTests, FS, File, IO

class Editor(C.Structure):
    _fields_ = [(x,C.c_uint32) for x in ('len','cursor','dirty','mode','pending','closed','nd','nf','dp','fp')] + [
        ('path',C.c_char*128),('dir',C.c_char*128),('name',C.c_char*16),('status',C.c_char*64),
        ('dirs',(C.c_char*16)*5),('files',(C.c_char*16)*5),('data',C.c_char*4096)] + [(x,C.c_uint32) for x in ('view','row','col')]

class GraphicalEditor158(NativeTests):
    def setUp(self):
        super().setUp()
        self.lib.editor158_dispatch.argtypes=[C.POINTER(FS),C.c_uint32,C.c_uint32,C.c_uint32,C.c_uint32]
        self.lib.editor158_dispatch.restype=C.POINTER(Editor)
        self.e=self.call(0)
        self.call(0,slot=5)
    def call(self,op,a=0,b=0,slot=4):
        return self.lib.editor158_dispatch(C.byref(self.fs),op,slot,a,b).contents
    def type(self,text,slot=4):
        for c in text.encode('ascii'):
            self.call(2,c,slot=slot)
    def cmd(self,cmd):return self.call(3,cmd)
    def click(self,id):return self.call(4,id)
    def disk_bytes(self,name):
        file=self.open(name);out=C.create_string_buffer(file.size);n=C.c_uint32()
        self.assertEqual(self.lib.fat_read(C.byref(file),out,file.size,C.byref(n)),0)
        self.assertEqual(n.value,file.size);return out.raw
    def save_new(self):
        self.type('Hello');self.call(2,13);self.type('World')
        self.assertEqual(self.cmd(3).mode,2);self.type('NOTE.TXT');self.click(1)
        self.assertEqual(self.e.mode,0);self.assertEqual(self.e.dirty,0)
        self.assertEqual(self.disk_bytes(b'NOTE    TXT'),b'Hello\r\nWorld')
    def test_create_save_skip_and_truncate(self):
        self.save_new();before={k:bytes(v) for k,v in self.disk.items()}
        self.cmd(3);self.assertEqual(before,{k:bytes(v) for k,v in self.disk.items()})
        self.assertIn(b'skipped',self.e.status)
        self.call(2,8);self.cmd(3)
        self.assertEqual(self.disk_bytes(b'NOTE    TXT'),b'Hello\r\nWorl')
        self.assertEqual(self.e.dirty,0)
    def test_open_new_and_independent_documents(self):
        self.save_new();self.type('Independent',slot=5)
        self.cmd(1);self.assertEqual(self.e.data,b'');self.assertEqual(self.e.path,b'')
        self.cmd(2);self.assertEqual(self.e.mode,1)
        names=[x.value for x in self.e.files];i=names.index(b'NOTE.TXT');self.click(20+i);self.click(1)
        self.assertEqual(self.e.data,b'Hello\nWorld');self.assertEqual(self.e.dirty,0)
        self.assertEqual(self.call(1,slot=5).data,b'Independent')
    def test_close_confirmation_and_save_failure(self):
        self.type('Unsaved');self.cmd(5);self.assertEqual(self.e.mode,3)
        self.click(3);self.assertEqual((self.e.mode,self.e.closed,self.e.dirty),(0,0,1))
        self.cmd(5);self.click(1);self.assertEqual(self.e.mode,2);self.type('FAIL.TXT')
        writer=self.w;self.fs.write=IO();self.click(1)
        self.assertEqual((self.e.closed,self.e.dirty,self.e.mode),(0,1,2))
        self.assertIn(b'WARNING',self.e.status);self.assertEqual(self.e.data,b'Unsaved')
        self.fs.write=writer;self.click(1);self.assertEqual((self.e.closed,self.e.dirty),(1,0))
        self.assertEqual(self.disk_bytes(b'FAIL    TXT'),b'Unsaved')
        self.call(0);self.type('Discard');self.cmd(5);self.click(2);self.assertEqual(self.e.closed,1)
    def test_save_as_overwrite_confirmation(self):
        self.save_new();self.type('!');self.cmd(4);self.click(1);self.assertEqual(self.e.mode,4)
        self.click(2);self.assertEqual(self.e.mode,2);self.assertEqual(self.disk_bytes(b'NOTE    TXT'),b'Hello\r\nWorld')
        self.click(1);self.click(1);self.assertEqual(self.disk_bytes(b'NOTE    TXT'),b'Hello\r\nWorld!')
        self.assertEqual(self.e.dirty,0)
    def test_directory_selection_and_open_failure(self):
        self.assertEqual(self.lib.fat_mkdir(C.byref(self.fs),b'DOCS       '),0)
        self.type('Folder');self.cmd(3);self.assertIn(b'DOCS',[x.value for x in self.e.dirs])
        self.click(10+[x.value for x in self.e.dirs].index(b'DOCS'));self.assertEqual(self.e.dir,b'DOCS')
        self.type('A.TXT');self.click(1);self.assertEqual(self.disk_bytes(b'DOCS       /A       TXT'),b'Folder')
        self.cmd(2);self.assertEqual(self.e.dir,b'DOCS');self.click(4);self.assertEqual(self.e.dir,b'')
        self.e.name=b'MISSING.TXT';self.click(1);self.assertEqual(self.e.data,b'Folder');self.assertIn(b'WARNING',self.e.status)
    def test_layout_and_keyboard(self):
        self.type('ABCDEF');self.call(2,0,0x4b);self.call(2,8);self.type('x');self.assertEqual(self.e.data,b'ABCDxF')
        self.call(5,2,2);self.assertEqual((self.e.view,self.e.row,self.e.col),(2,1,1))
        self.call(2,0,0x47);self.assertEqual(self.e.cursor,0)
        self.call(2,0,0x53);self.assertEqual(self.e.data,b'BCDxF')
        self.assertEqual(Editor.data.offset,536);self.assertEqual(Editor.view.offset,4632)

if __name__=='__main__':unittest.main()
