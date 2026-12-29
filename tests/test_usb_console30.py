"""Host tests for the real HID decoder, console and FAT32 command layer.
No privileged I/O is executed here; QEMU USB transactions are a separate test.
"""
import _repo  # Set up project imports for direct test execution.
import ctypes as C
import errno
import platform
import pathlib
import re
import shutil
import struct
import subprocess
import tempfile
import unittest
from test_native import IO, FS, File
from tools.make_hdd import create
from test_compositor import constants

ROOT=pathlib.Path(__file__).parents[1]
U32=C.c_uint32
U8=C.c_uint8

class Event(C.Structure):
    _fields_=[('type',U32),('scan',U32),('ascii',U32),('flags',U32)]
class HID(C.Structure):
    _fields_=[('previous',U8*8),('caps',U8),('repeat',U8),('deadline',U32),('queue',Event*16),('head',U8),('tail',U8),('expired',U8),('last_report',U32)]
class Interface(C.Structure):
    _fields_=[(x,U8) for x in ('config','iface','endpoint','maxpacket','interval')]
class NetJob(C.Structure):
    _fields_=[(n,U32) for n in ('phase','target','deadline','next','sent','received','attempts','total')]+[('socket',C.c_int),('dns_id',C.c_uint16),('host',C.c_char*128)]
class State(C.Structure):
    _fields_=[('start',U32),('count',U32),('scroll',U32),('input_len',U32),('history',(C.c_char*128)*256),('input',C.c_char*128),('path',C.c_char*193),('edit',U32),('cmd_start',U32),('cmd_count',U32),('cmd_nav',U32),('commands',(C.c_char*128)*32),('draft',C.c_char*128)]+[(n,U32) for n in ('view_cols','view_rows','view_scroll','sel_a','sel_b','sel_active')]+[('job',NetJob)]
class Clipboard(C.Structure):
    _fields_=[('len',U32),('text',C.c_char*(64*129+1))]

@unittest.skipUnless(shutil.which('gcc'),'gcc required')
class USBConsole(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory()
        dst=pathlib.Path(cls.tmp.name)/'console.so'
        subprocess.run(['gcc','-shared','-fPIC','-O2','-Wall','-Wextra','-Werror',
                        str(ROOT/'src/drivers/usb/hid_keyboard.c'),str(ROOT/'src/native/console.c'),str(ROOT/'src/native/fat32.c'),'-o',str(dst)],check=True)
        cls.lib=C.CDLL(str(dst))
        cls.lib.hid_find_boot.argtypes=[C.c_void_p,U32,C.POINTER(Interface)]
        cls.lib.hid_report.argtypes=[C.POINTER(HID),C.POINTER(U8),U32]
        cls.lib.hid_next.argtypes=[C.POINTER(HID),U32,C.POINTER(Event)]
        cls.lib.con_init.argtypes=[C.POINTER(State)];cls.lib.con_init.restype=None
        cls.lib.con_key.argtypes=[C.POINTER(State),U32,C.c_void_p,C.POINTER(FS)]
        cls.lib.con_scroll.argtypes=[C.POINTER(State),C.c_int];cls.lib.con_scroll.restype=None
        cls.lib.con_view.argtypes=[C.POINTER(State),U32,U32,C.c_void_p,C.POINTER(U32)];cls.lib.con_view.restype=None
        cls.lib.con_select.argtypes=[C.POINTER(State),U32,U32,U32];cls.lib.con_select.restype=None
        cls.lib.con_selection.argtypes=[C.POINTER(State),U32,C.POINTER(U32)]
        cls.lib.con_copy.argtypes=[C.POINTER(State),C.c_void_p,C.POINTER(Clipboard)]
        cls.lib.con_paste.argtypes=[C.POINTER(State),C.POINTER(Clipboard)]
        cls.lib.fat_mount.argtypes=[C.POINTER(FS),C.c_void_p,IO,IO,U32]
    @classmethod
    def tearDownClass(cls): cls.tmp.cleanup()
    def descriptor(self):
        # A non-keyboard interface first, then a boot keyboard at interface 2.
        b=bytearray([9,2,0,0,2,1,0,0x80,50,
                     9,4,0,0,1,3,1,2,0,7,5,0x81,3,4,0,10,
                     9,4,2,0,1,3,1,1,0,9,0x21,0x11,1,0,1,0x22,63,0,
                     7,5,0x82,3,8,0,10])
        struct.pack_into('<H',b,2,len(b));return b
    def test_hid_configuration_validation(self):
        desc=self.descriptor();i=Interface();f=self.lib.hid_find_boot
        self.assertEqual(f(bytes(desc),len(desc),C.byref(i)),0)
        self.assertEqual((i.config,i.iface,i.endpoint,i.maxpacket,i.interval),(1,2,2,8,10))
        for n in range(len(desc)):
            self.assertEqual(f(bytes(desc[:n]),n,C.byref(i)),-1)
        for off,val in [(9,0),(26,8),(32,2),(len(desc)-5,0x02),(len(desc)-4,2),(len(desc)-3,7),(len(desc)-1,0)]:
            b=desc.copy();b[off]=val
            self.assertEqual(f(bytes(b),len(b),C.byref(i)),-1,(off,val))
    def report(self,s,mod,keys,now):
        r=(U8*8)(mod,0,*keys,*([0]*(6-len(keys))))
        self.lib.hid_report(C.byref(s),r,now)
    def events(self,s,now):
        e=Event();out=[]
        while self.lib.hid_next(C.byref(s),now,C.byref(e)):
            out.append((e.type,e.scan,e.ascii,e.flags))
            self.assertLess(len(out),20)
        return out
    def test_hid_qwertz_modifiers_and_repeat(self):
        s=HID();self.report(s,0,[28],100)
        self.assertEqual(self.events(s,100),[(1,0x15,ord('z'),0)])
        self.report(s,0,[28],101);self.assertEqual(self.events(s,149),[])
        self.assertEqual(self.events(s,150)[0][2],ord('z'))
        self.report(s,2,[28],151);self.assertEqual(self.events(s,155)[0][2],ord('Z'))
        self.report(s,0,[],156);self.assertEqual(self.events(s,1000),[(1,0x15,0,1)])
        for mod,usage,ascii in [(2,55,':'),(0x40,45,'\\'),(0,48,'+'),(2,48,'*'),(0x40,20,'@'),(0,29,'y'),(2,36,'/'),(0,40,'\r'),(0,42,'\b'),(1,6,'\x03'),(0x10,25,'\x16')]:
            self.report(s,mod,[usage],2000);self.assertIn(ord(ascii),[e[2] for e in self.events(s,2000) if not e[3]&1]);self.report(s,0,[],2001);self.events(s,2001)
        self.report(s,0,[57],2100);self.events(s,2100);self.report(s,0,[],2101);self.events(s,2101)
        self.report(s,0,[4],2102);self.assertEqual(self.events(s,2102)[0][2],ord('A'))
        self.report(s,0,[1]*6,2103);self.assertEqual(self.events(s,3000),[])
        self.report(s,0,[],3001);self.events(s,3001);self.report(s,0,[75,78,40],3002)
        self.assertEqual(self.events(s,3002),[(1,0x49,0,2),(1,0x51,0,2),(1,0x1c,13,0)])
    def test_release_after_long_hold194(self):
        # Every ordinary symbol and extended cursor key emits a single break.
        for usage,scan,flags in [(4,0x1e,0),(79,0x4d,2),(80,0x4b,2),(81,0x50,2),(82,0x48,2)]:
            with self.subTest(usage=usage):
                s=HID(); self.report(s,0,[usage],0)
                self.assertEqual(self.events(s,0)[0][1],scan)
                count=0
                for tick in range(1,401):
                    for event in self.events(s,tick):
                        self.assertEqual((event[1],event[3]),(scan,flags|16))
                        count+=1
                self.assertGreater(count,50)
                self.report(s,0,[],401)
                self.assertEqual(self.events(s,401),[(1,scan,0,flags|1)])
                for tick in range(402,1001): self.assertEqual(self.events(s,tick),[])
                self.report(s,0,[usage],1001)
                self.assertEqual(self.events(s,1001)[0][3],flags)

    def test_stale_report_watchdog200(self):
        s=HID(); self.report(s,0,[79],0xfffffff0)
        self.assertEqual(self.events(s,0xfffffff0),[(1,0x4d,0,2)])
        # Periodic reports keep genuine long holds alive, including tick wrap.
        for age in range(50,801,50):
            now=(0xfffffff0+age)&0xffffffff
            self.report(s,0,[79],now)
            self.assertEqual(self.events(s,now),[(1,0x4d,0,18)])
        last=(0xfffffff0+800)&0xffffffff
        self.assertEqual(self.events(s,last+499),[(1,0x4d,0,18)])
        self.assertEqual(self.events(s,last+500),[(1,0x4d,0,3)])
        self.assertEqual(self.events(s,last+1500),[])
        self.report(s,0,[79],last+1501); self.assertEqual(self.events(s,last+1501),[])
        self.report(s,0,[],last+1502); self.assertEqual(self.events(s,last+1502),[])
        self.report(s,0,[79],last+1503); self.assertEqual(self.events(s,last+1503),[(1,0x4d,0,2)])

    def test_hid_editor_modifiers198(self):
        for mod in (2, 0x20):
            for usage, scan in ((79, 0x4d), (80, 0x4b), (81, 0x50), (82, 0x48), (73, 0x52)):
                s=HID(); self.report(s,mod,[usage],100)
                self.assertEqual(self.events(s,100),[(1,scan,0,10)])
                self.assertEqual(self.events(s,150),[(1,scan,0,26)])
                self.report(s,0,[usage],151)
                self.assertEqual(self.events(s,155),[(1,scan,0,18)])
                self.report(s,0,[],156)
                self.assertEqual(self.events(s,156),[(1,scan,0,3)])
        for mod in (1, 0x10):
            s=HID(); self.report(s,mod,[73],100)
            self.assertIn((1,0x52,0,0x22),self.events(s,100))
            self.report(s,0,[],101); self.events(s,101)
            self.report(s,0,[73],102)
            self.assertEqual(self.events(s,102),[(1,0x52,0,2)])
    def test_hid_alt_tab147(self):
        s=HID()
        for mod,ascii,flags in [(0,9,0),(4,0,4),(6,0,12),(0x24,0,12),(0x40,9,0)]:
            self.report(s,mod,[43],100)
            self.assertEqual(self.events(s,100),[(1,15,ascii,flags)])
            if flags:self.assertEqual(self.events(s,200),[])
            self.report(s,0,[],201)
            self.assertEqual(self.events(s,201),[(1,15,0,5),(1,56,0,1)] if flags else [(1,15,0,1)])
        self.report(s,4,[43],300);self.assertEqual(self.events(s,300),[(1,15,0,4)])
        self.report(s,0,[43],301);self.assertEqual(self.events(s,400),[(1,56,0,1)])
        self.report(s,0,[],401);self.assertEqual(self.events(s,401),[(1,15,0,1)])
        self.report(s,4,[43],500);self.assertEqual(self.events(s,500),[(1,15,0,4)])
        self.report(s,4,[],501);self.assertEqual(self.events(s,501),[(1,15,0,5)])
        self.report(s,4,[43],502);self.assertEqual(self.events(s,502),[(1,15,0,4)])
        self.report(s,0,[],503);self.assertEqual(self.events(s,503),[(1,15,0,5),(1,56,0,1)])
    def test_hid_function_keys_for_menu(self):
        s=HID()
        for usage,scan in zip(range(58,70),[*range(0x3b,0x45),0x57,0x58]):
            self.report(s,0,[usage],100)
            self.assertEqual(self.events(s,100),[(1,scan,0,0)])
            self.assertEqual(self.events(s,200),[])
            self.report(s,0,[],201);self.assertEqual(self.events(s,201),[(1,scan,0,1)])
    def command(self,s,cmd,fs=None,rtc=None):
        for k in cmd.encode():self.assertEqual(self.lib.con_key(C.byref(s),k,rtc,fs),0)
        return self.lib.con_key(C.byref(s),13,rtc,fs)
    def lines(self,s,cols=80,rows=20):
        out=C.create_string_buffer(128*rows);meta=(U32*4)()
        self.lib.con_view(C.byref(s),cols,rows,out,meta)
        return [out.raw[i*128:(i+1)*128].split(b'\0')[0].decode('cp1252') for i in range(rows)],list(meta)
    def test_commands_clock_scrollback(self):
        s=State();self.lib.con_init(C.byref(s));self.assertIn('C:\\>',self.lines(s)[0])
        self.command(s,'echo Hello World!');self.command(s,'date',rtc=bytes([0x59,0x30,0x13,0x29,0x11,0x26,2]))
        self.command(s,'time',rtc=bytes([0x59,0x30,0x91,0x29,0x11,0x26,0]))
        lines,_=self.lines(s);self.assertIn('Hello World!',lines);self.assertIn('29.11.26',lines);self.assertIn('23:30:59',lines)
        self.command(s,'dir');self.assertIn('C: drive not available',self.lines(s)[0]);self.command(s,'cls')
        for i in range(160):self.command(s,f'echo line {i:03d}')
        self.assertEqual(s.count,256);lines,m=self.lines(s,30,6);self.assertIn('line 159',lines);self.assertGreater(m[1],200)
        self.lib.con_scroll(C.byref(s),10000);lines,m=self.lines(s,30,6);self.assertEqual(m[0],m[1]);self.assertNotIn('line 159',lines);self.assertEqual(m[3],0xffffffff)
        self.lib.con_scroll(C.byref(s),-10000);lines,m=self.lines(s,8,6);self.assertEqual(m[0],0);self.assertIn('C:\\>',lines)
        self.assertEqual(self.command(s,'exit'),1)
    def test_fat32_dir_cd_type(self):
        with tempfile.TemporaryDirectory() as d:
            path=pathlib.Path(d)/'disk.img';create(path)
            with path.open('r+b') as fp:
                @IO
                def rd(_,l,p):fp.seek(l*512);C.memmove(p,fp.read(512),512);return 0
                @IO
                def wr(_,l,p):fp.seek(l*512);fp.write(C.string_at(p,512));return 0
                fs=FS();self.assertEqual(self.lib.fat_mount(C.byref(fs),None,rd,wr,1048576),0)
                self.assertEqual(self.lib.fat_mkdir(C.byref(fs),b'DOCS       '),0)
                f=File();self.assertEqual(self.lib.fat_create(C.byref(fs),b'DOCS       /HELLO   TXT',C.byref(f)),0)
                data=b'Hello World!\r\nSecond line\n';n=U32()
                self.assertEqual(self.lib.fat_write_extend(C.byref(f),data,len(data),C.byref(n)),0)
                s=State();self.lib.con_init(C.byref(s));ptr=C.byref(fs)
                self.command(s,'dir',ptr);self.assertTrue(any('DOCS' in x and '<DIR>' in x for x in self.lines(s)[0]))
                self.command(s,'cd docs',ptr);self.assertEqual(s.path,b'DOCS       ')
                self.command(s,'dir',ptr);self.assertTrue(any('HELLO.TXT' in x and str(len(data)) in x for x in self.lines(s)[0]))
                self.command(s,'type C:\\DOCS\\HELLO.TXT',ptr);self.assertIn('Hello World!',self.lines(s)[0]);self.assertIn('Second line',self.lines(s)[0]);self.command(s,'cd ..',ptr);self.assertEqual(s.path,b'')
                self.command(s,'cd D:\\',ptr);self.assertIn('Invalid C: path (8.3 names)',self.lines(s)[0]);self.assertEqual(s.path,b'')
    def test_hid_to_command(self):
        # ECHO USB typed through real USB usage reports, not a string API.
        s=State();self.lib.con_init(C.byref(s));k=HID()
        for usage in (8,6,11,18,44,24,22,5,40):
            self.report(k,0,[usage],0)
            for _,_,ascii,_ in self.events(k,0):self.lib.con_key(C.byref(s),ascii,None,None)
            self.report(k,0,[],0)
        self.assertIn('usb',self.lines(s)[0]);self.assertIn('C:\\>echo usb',self.lines(s)[0])
    def test_german_hid_console_history_clipboard(self):
        s=State();L=self.lib;L.con_init(C.byref(s));k=HID()
        self.command(s,'cls')
        for c in b'echo ':L.con_key(C.byref(s),c,None,None)
        text='\u00e4\u00f6\u00fc\u00c4\u00d6\u00dc\u00df'
        for mod,usage,expected in [(0,52,0xe4),(0,51,0xf6),(0,47,0xfc),(2,52,0xc4),(2,51,0xd6),(2,47,0xdc),(0,45,0xdf)]:
            self.report(k,mod,[usage],10);events=self.events(k,10)
            self.assertEqual(len(events),1);self.assertEqual(events[0][2],expected)
            L.con_key(C.byref(s),expected,None,None);self.report(k,0,[],11);self.events(k,11)
        L.con_key(C.byref(s),13,None,None)
        self.assertIn(text,self.lines(s)[0]);self.assertEqual(s.cmd_count,2)
        L.con_key(C.byref(s),0x100,None,None)
        self.assertEqual(s.input,b'echo '+text.encode('cp1252'))
        L.con_key(C.byref(s),27,None,None)
        view=C.create_string_buffer(128*12);meta=(U32*4)();L.con_view(C.byref(s),40,12,view,meta)
        row=next(i for i in range(12) if view.raw[i*128:i*128+7]==text.encode('cp1252'))
        L.con_select(C.byref(s),1,0,row);L.con_select(C.byref(s),2,7,row)
        clip=Clipboard();self.assertEqual(L.con_copy(C.byref(s),view,C.byref(clip)),1)
        self.assertEqual(clip.text,text.encode('cp1252'))
        self.assertEqual(L.con_paste(C.byref(s),C.byref(clip)),7);self.assertEqual(s.input,clip.text)
        # AltGr and shifted sharp-s retain their ordinary keyboard functions.
        for mod,value in [(0x40,92),(2,63)]:
            self.report(k,mod,[45],20);self.assertEqual(self.events(k,20)[0][2],value);self.report(k,0,[],21);self.events(k,21)
        self.report(k,0,[57],22);self.events(k,22);self.report(k,0,[],23);self.events(k,23)
        self.report(k,0,[52],24);self.assertEqual(self.events(k,24)[0][2],0xc4)

    def test_command_history_and_line_edit(self):
        s=State();L=self.lib;L.con_init(C.byref(s))
        key=lambda k:L.con_key(C.byref(s),k,None,None)
        for i in range(40):self.command(s,f'echo command {i}')
        self.assertEqual(s.cmd_count,32)
        for k in b'draft':key(k)
        key(0x100);self.assertEqual(s.input,b'echo command 39')
        key(0x100);self.assertEqual(s.input,b'echo command 38')
        key(0x101);key(0x101);self.assertEqual(s.input,b'draft')
        key(0x104);key(ord('X'));key(0x106);self.assertEqual(s.input,b'Xraft')
        key(0x105);key(8);self.assertEqual(s.input,b'Xraf')
        key(0x102);key(ord('!'));self.assertEqual(s.input,b'Xra!f')
        lines,meta=self.lines(s);self.assertEqual(meta[2],4+4)
        key(27);self.assertEqual(s.input,b'');self.assertEqual(s.cmd_nav,32)
        for _ in range(50):key(0x100)
        self.assertEqual(s.input,b'echo command 8')
        key(13);self.assertIn('command 8',self.lines(s)[0]);self.assertEqual(s.cmd_count,32)
        self.command(s,'echo command 8');self.assertEqual(s.cmd_count,32)
        key(0x100);self.assertEqual(s.input,b'echo command 8')
    def test_selection_copy_paste_and_reflow(self):
        s=State();L=self.lib;L.con_init(C.byref(s));self.command(s,'cls');self.command(s,'echo alpha beta');self.command(s,'echo gamma delta')
        out=C.create_string_buffer(128*12);meta=(U32*4)();clip=Clipboard()
        L.con_view(C.byref(s),40,12,out,meta)
        rows=[out.raw[i*128:(i+1)*128].split(b'\0')[0] for i in range(12)]
        a=rows.index(b'alpha beta');b=rows.index(b'gamma delta')
        # Reverse multi-line drag, starting at an exclusive end position.
        L.con_select(C.byref(s),1,5,b);L.con_select(C.byref(s),2,6,a)
        r=(U32*2)();self.assertEqual(L.con_selection(C.byref(s),a,r),1);self.assertEqual(list(r),[6,34]);self.assertEqual(L.con_copy(C.byref(s),out,C.byref(clip)),1)
        self.assertEqual(clip.text,b'beta\r\nC:\\>echo gamma delta\r\ngamma')
        saved=clip.text
        L.con_view(C.byref(s),40,12,out,meta);self.assertEqual(L.con_copy(C.byref(s),out,C.byref(clip)),1);self.assertEqual(clip.text,saved)
        L.con_view(C.byref(s),30,12,out,meta);self.assertEqual(L.con_copy(C.byref(s),out,C.byref(clip)),0);self.assertEqual(clip.text,saved)
        self.assertGreater(L.con_paste(C.byref(s),C.byref(clip)),0);self.assertEqual(s.input,saved.replace(b'\r\n',b' '));self.assertEqual(s.count,4)
        L.con_init(C.byref(s));self.assertEqual(clip.text,saved)
        # Clipboard is separate from shell lifetime; pasting never executes.
        self.assertGreater(L.con_paste(C.byref(s),C.byref(clip)),0);self.assertEqual(s.cmd_count,0)
        clip.len=64*129+1;self.assertEqual(L.con_paste(C.byref(s),C.byref(clip)),0)
    def test_surface_and_font_layout(self):
        c=constants();self.assertEqual(c['COMP_WIN3'],c['COMP_BIG_WIN2']+0x100000)
        self.assertLessEqual(c['COMP_WIN3']+800*566*2,c['COMP_CON_STATE'])
        self.assertLessEqual(c['COMP_CON_STATE']+C.sizeof(State),c['COMP_CON_VIEW'])
        self.assertLessEqual(c['COMP_CON_VIEW']+64*128,c['COMP_CLIPBOARD'])
        self.assertLessEqual(c['COMP_CLIPBOARD']+C.sizeof(Clipboard),c['COMP_BASE']+c['COMP_EXT_BYTES'])
        font=(ROOT/'src/drivers/video/gfx.asm').read_text();extra=re.search(r'db ([0-9,]+) ; printable ASCII additions',font)[1]
        chars='ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!eact'+''.join(chr(int(v)) for v in extra.split(','))
        self.assertEqual(len(chars),95);self.assertEqual(set(chars),set(map(chr,range(32,127))))
        rows=re.findall(r'^ db (\d+(?:,\d+){6})',font.split('gfx_font_rows:',1)[1],re.M);self.assertEqual(len(rows),102)
        german=re.search(r'db ([0-9a-fx,]+) ; CP1252 German glyphs',font)[1]
        self.assertEqual(bytes(int(v,0) for v in german.split(',')), '\u00c4\u00d6\u00dc\u00df\u00e4\u00f6\u00fc'.encode('cp1252'))

    def test_uhci_register_dma_model(self):
        dst=pathlib.Path(self.tmp.name)/'uhci-host'
        subprocess.run(['gcc','-DREDE_USB_MOCK','-O2','-Wall','-Wextra','-Werror',
                        str(ROOT/'src/drivers/usb/uhci.c'),str(ROOT/'src/drivers/usb/hid_keyboard.c'),str(ROOT/'src/tests/uhci_host.c'),'-o',str(dst)],check=True)
        subprocess.run([str(dst)],check=True,timeout=10)

    @unittest.skipUnless(platform.system()=='Linux' and platform.machine() in ('x86_64','i686','i386') and shutil.which('as') and shutil.which('ld'),'Linux x86 GNU assembler required')
    def test_click_and_zorder_instructions(self):
        from test_resize_cursor import gas
        source=(ROOT/'src/kernel/wm/shell30.asm').read_text().split('wm_caption_icon:')[0]
        source=re.sub(r'%ifdef SHELL54\n.*?%endif\n','',source,flags=re.S)
        code='.intel_syntax noprefix\n.code32\n.equ WM_MAX155,12\n.text\n'+gas(source)+'\n'+(ROOT/'src/tests/shell30_host.S').read_text()
        p=pathlib.Path(self.tmp.name)
        def build(code,bits):
            (p/'shell.s').write_text(code)
            subprocess.run(['as','--'+bits,str(p/'shell.s'),'-o',str(p/'shell.o')],check=True)
            subprocess.run(['ld','-m','elf_i386' if bits=='32' else 'elf_x86_64',str(p/'shell.o'),'-o',str(p/'shell')],check=True)
            return subprocess.run([str(p/'shell')],timeout=5)
        try:r=build(code,'32')
        except OSError as exc:
            if exc.errno!=errno.ENOEXEC or platform.machine()!='x86_64':raise
            code=code.replace('.code32','.code64');regs=('rax','rcx','rdx','rbx','rbp','rsi','rdi')
            code=re.sub(r'\bpushad\b','\n'.join('push '+r for r in regs),code)
            code=re.sub(r'\bpopad\b','\n'.join('pop '+r for r in reversed(regs)),code)
            code=code.replace('exit: mov eax,1\n int 0x80','exit: mov edi,ebx\n mov eax,60\n syscall')
            r=build(code,'64')
        self.assertEqual(r.returncode,0)

if __name__=='__main__':unittest.main()
