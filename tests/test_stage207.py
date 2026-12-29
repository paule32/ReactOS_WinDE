"""Printing: bridge framing, persistent queue, cancellation and PE catalog."""
import _repo  # Set up project imports for direct test execution.
import socket, tempfile, threading, unittest, platform, shutil, subprocess
from pathlib import Path
from tools.printserver202 import Server, Spool, worker

class Stage207(unittest.TestCase):
    def test_bridge(self):
        with tempfile.TemporaryDirectory() as d:
            db=Path(d)/'jobs.db'; spool=Spool(db)
            token='test_token_1234567890'
            with Server(('127.0.0.1',0),token,{'office':'test printer'},spool) as server:
                t=threading.Thread(target=server.serve_forever); t.start()
                try:
                    def send(header,body):
                        with socket.create_connection(server.server_address,timeout=2) as s:
                            s.sendall(header+body);s.shutdown(socket.SHUT_WR)
                            return s.makefile('rb').readline()
                    self.assertTrue(send(f'RP1 bad office TEXT 3\n'.encode(),b'abc').startswith(b'ERR'))
                    self.assertTrue(send(f'RP1 {token} nope TEXT 3\n'.encode(),b'abc').startswith(b'ERR'))
                    self.assertTrue(send(f'RP1 {token} office TEXT 5\n'.encode(),b'abc').startswith(b'ERR'))
                    self.assertTrue(send(f'RP1 {token} office TEXT 1\n'.encode(),b'\xff').startswith(b'ERR'))
                    data='Grüße\n'.encode()
                    self.assertEqual(send(f'RP1 {token} office TEXT {len(data)}\n'.encode(),data),b'OK 1\n')
                    self.assertEqual(send(f'RP1 {token} office RAW 3\n'.encode(),b'\x00\xff\x01'),b'OK 2\n')
                finally: server.shutdown();t.join()
            spool=Spool(db); self.assertEqual(len(spool.rows()),2)
            self.assertEqual(spool.cancel(2),1)
            job=spool.next(); self.assertEqual(job,(1,'test printer','TEXT',data))
            spool=Spool(db); self.assertEqual(spool.rows()[0][4],'uncertain');self.assertIsNone(spool.next())
            self.assertEqual(spool.enqueue('office','test printer','TEXT',data),3)
            stop=threading.Event()
            def submit(*args): stop.set();return 'mock Windows accepted'
            worker(spool,stop,submit);self.assertEqual(spool.rows()[2][4],'submitted')
            self.assertEqual(spool.purge(),2)
    @unittest.skipUnless(platform.system()=='Linux' and platform.machine()=='x86_64' and shutil.which('clang'),'x86-64 Linux clang required')
    def test_guest(self):
        root=Path(__file__).resolve().parents[1]
        with tempfile.TemporaryDirectory() as d:
            exe=Path(d)/'guest'
            sources=['src/tests/print207_host.c','src/userland/netapps/print207.c','src/userland/printing/spool207.c','src/userland/dbasec/parser.c']
            subprocess.run(['clang','-O1','-Wall','-Wextra','-Werror','-fno-pie','-no-pie','-pthread','-DREDE_PRINT207',*(str(root/s) for s in sources),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True,timeout=10)
    @unittest.skipUnless(platform.system()=='Linux' and platform.machine()=='x86_64' and shutil.which('clang'),'x86-64 Linux clang required')
    def test_editor_print(self):
        from tools.build_help import embed, DEFAULT
        root=Path(__file__).resolve().parents[1]
        with tempfile.TemporaryDirectory() as d:
            out=Path(d); embed(DEFAULT,out/'help_catalog.inc')
            cc=['clang','-O1','-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-unused-variable','-Wno-unused-parameter','-fno-pie','-I'+d]
            defs=['-DREDE_SHELL54=1','-DREDE_NETWORK70=1','-DREDE_TEXTUI_MODULE=1','-DREDE_EMBEDDED_HELP=1','-DREDE_PRINT207=1']
            def build(*args): subprocess.run([*cc,*map(str,args)],cwd=root,check=True)
            objs=[]
            for name,role,source in [('edit_a',8,'src/userland/edit/main.c'),('console207',7,'src/native/textui/textui.c')]:
                obj=out/(name+'.o'); objs.append(obj)
                rename=['-D'+sym+'='+name+'_'+sym for sym in ['textui_init','textui_event','textui_present']]
                build(*defs,'-DREDE_GUI_CHILD=1','-DGUI_ROLE='+str(role),'-Dgui_entry='+name+'_entry',*rename,'-c',source,'-o',obj)
            db=out/'dbasec.o';build('-Dgui_entry=dbasec_entry','-c','src/userland/dbasec/main.c','-o',db)
            mock=out/'mock.o';build('-c','tests/share122_fatmock.c','-o',mock)
            exe=out/'editorprint';build('-DREDE_SHELL54=1','-DREDE_TEXTUI_MODULE=1','-no-pie','src/tests/editor_print207_host.c',*objs,db,mock,'src/userland/dbasec/parser.c','src/userland/tvision/tvision.c','src/userland/shell32/fsproxy.c','src/common/sha25675.c','src/userland/printing/spool207.c','-o',exe)
            for args in ([],['menu'],['syntax']): subprocess.run([str(exe),*args],check=True,timeout=10)
    def test_catalog(self):
        from tools.build_shell54 import NET_APPS,NET_NAMES,GRAPH_APPS
        from build_iso import stage_win32_apps
        self.assertIn('WINSPOOL.DRV',NET_NAMES)
        self.assertIn('PRINT.EXE',NET_APPS);self.assertIn('SPOOLSV.EXE',NET_APPS)
        with tempfile.TemporaryDirectory() as d:
            files={name:name.encode() for name in NET_NAMES};stage_win32_apps(Path(d),files)
            for name in ('PRINT.EXE','SPOOLSV.EXE','PRINTMGR.EXE'):
                self.assertTrue((Path(d)/'WIN32/APPS'/name).is_file())
            self.assertEqual((Path(d)/'WIN32/APPS/PRINTMGR.EXE').read_bytes(),b'GPRINT.EXE')
            self.assertIn('PRINTMGR.EXE',files);self.assertIn('WINSPOOL.DRV',files)
if __name__=='__main__': unittest.main()
