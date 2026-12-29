"""Unified registry recovery and opt-in rich printing."""
import _repo  # Set up project imports for direct test execution.
import ctypes as C
import socket, threading, tempfile, subprocess, shutil, platform, unittest
from pathlib import Path
from tools.richprint214 import parse, colorref
from tools.printserver202 import Server, Spool, ArchivePrinter
from tools.winprint209 import WindowsPrinter, W
ROOT=Path(__file__).resolve().parents[1]
RICH=b'<print>black<b>B<i>I</i></b><u>U</u><s>S</s>H<sub>2</sub>O x<sup>2</sup><color value="#0080FF">C</color><br/>end</print>'
class Stage214(unittest.TestCase):
    @unittest.skipUnless(platform.system()=='Linux' and shutil.which('gcc'),'Linux GCC required')
    def test_unified_registry(self):
        k=ROOT/'src/kernel/userland';n=ROOT/'src/native'
        with tempfile.TemporaryDirectory() as d:
            exe=Path(d)/'registry'
            subprocess.run(['gcc','-DREDE_DOS_HOST','-DREDE_REGISTRY_TEST336','-O1','-Wall','-Wextra','-Werror','-Wno-misleading-indentation',str(ROOT/'src/tests/registry214_host.c'),str(ROOT/'src/userland/advapi32/advapi32.c'),*map(str,sorted(k.glob('*.c'))),str(n/'fat32.c'),*[str(n/'network'/f) for f in ('network.c','dns.c','net.c')],'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True,timeout=20)
    def test_markup(self):
        r=dict(parse(RICH)); self.assertTrue(r['I'].bold and r['I'].italic); self.assertTrue(r['U'].underline);self.assertTrue(r['S'].strike)
        self.assertEqual([s.script for t,s in parse(RICH) if t=='2'],[-1,1]);self.assertEqual(r['C'].color,0xff8000);self.assertEqual(r['black'].color,0)
        for invalid in [b'<print><img/></print>',b'<print><color value="wat">x</color></print>',b'<!DOCTYPE print><print/>',b'<print><b></print>',b'<print><br>x</br></print>']:
            with self.assertRaises(ValueError):parse(invalid)
    def test_server(self):
        class Mock:
            def __init__(self):self.calls=[]
            def rich(self,printer,data,jid,output=None):
                self.calls.append((printer,parse(data)))
                if output:Path(output).write_bytes(b'%PDF-1.4\n%%EOF\n')
                return 'GDI accepted'
        with tempfile.TemporaryDirectory() as d:
            spool=Spool(Path(d)/'jobs.db');api=Mock();token='abcdefghijklmnop'
            with Server(('127.0.0.1',0),token,{'office':'Physical'},spool) as server:
                th=threading.Thread(target=server.serve_forever);th.start()
                try:
                    for data,mode,expected in [(RICH,'RICH',b'OK 1\n'),(b'<print><bad/></print>','RICH',b'ERR job rejected\n'),(b'if a < b','TEXT',b'OK 2\n')]:
                        with socket.create_connection(server.server_address,timeout=2) as s:
                            s.sendall(f'RP1 {token} office {mode} {len(data)}\n'.encode()+data)
                            self.assertEqual(s.makefile('rb').readline(),expected)
                finally:server.shutdown();th.join()
            jid,printer,mode,data=spool.next();out=Path(d)/'out';archive=ArchivePrinter(spool,out,api,'PDF');archive(printer,mode,data,jid)
            self.assertEqual([x[0] for x in api.calls],['PDF','Physical']);self.assertEqual(api.calls[0][1],api.calls[1][1]);self.assertEqual(len(list(out.glob('*_test.pdf'))),1)
    def test_gdi_styles(self):
        api=object.__new__(WindowsPrinter); fonts={};writes=[];state={'font':99,'color':0};api.CreateDCW=lambda *a:1;api.DeleteDC=lambda *a:1
        api.GetDeviceCaps=lambda dc,key:{90:720,88:720,8:6000,10:8000}[key]
        def font(*a):
            k=len(fonts)+100;fonts[k]=a;return k
        def select(dc,f):old=state['font'];state['font']=f;return old
        def color(dc,c):state['color']=c;return 0
        def measure(dc,text,units,p):C.cast(p,C.POINTER(W.SIZE)).contents.cx=units*50;return 1
        def text(dc,x,y,t,n):writes.append((t,y,fonts[state['font']],state['color']));return 1
        api.CreateFontW=font;api.SelectObject=select;api.SetTextColor=color;api.GetTextExtentPoint32W=measure;api.TextOutW=text
        for name in ('StartDocW','StartPage','EndPage','EndDoc','AbortDoc','SetBkMode','SetTextAlign','DeleteObject'):setattr(api,name,lambda *a:1)
        api.rich('PDF',RICH,1,'test.pdf');r={t:(y,f,c) for t,y,f,c in writes};self.assertEqual(r['I'][1][4:6],(700,True));self.assertTrue(r['U'][1][6]);self.assertTrue(r['S'][1][7]);self.assertEqual(r['C'][2],colorref('#0080FF'))
        scripts=[(y,f[0]) for t,y,f,c in writes if t=='2'];self.assertGreater(scripts[0][0],r['black'][0]);self.assertLess(scripts[1][0],r['black'][0]);self.assertEqual(scripts[0][1],-70)
if __name__=='__main__':unittest.main()
