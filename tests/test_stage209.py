"""Stage 209: noninteractive bridge, persistent printing registry and both managers."""
import _repo  # Set up project imports for direct test execution.
import tempfile, unittest, threading, shutil, subprocess, platform
from pathlib import Path
from datetime import datetime
from tools.printserver202 import Spool, ArchivePrinter, worker
from tools.winprint209 import DOCINFO, DOC_INFO_1, WindowsPrinter
ROOT=Path(__file__).resolve().parents[1]

class Stage209(unittest.TestCase):
    def test_archive_and_worker(self):
        class MockWindows:
            def __init__(self): self.calls=[]
            def text(self,printer,data,jid,output=None):
                self.calls.append((printer,data,jid,output))
                if output:
                    Path(output).write_bytes(b'%PDF-1.4\n%%EOF\n')
                else:
                    assert any(x[2]==jid and x[3] and Path(x[3]).exists() for x in self.calls)
                return 'GDI accepted'
            def raw(self,printer,data,jid):
                self.calls.append((printer,data,jid,None));return 'RAW accepted'
        with tempfile.TemporaryDirectory() as d:
            base=Path(d);spool=Spool(base/'jobs.db');api=MockWindows();archive=ArchivePrinter(spool,base/'printouts',api,'PDF')
            received=datetime(2026,12,10,18,54,12).timestamp()
            ids=[spool.enqueue('office','Office','TEXT','Grüße\n'.encode()),spool.enqueue('office','PDF','TEXT',b'two'),spool.enqueue('office','Office','RAW',b'\0\xff')]
            with spool.connect() as db: db.execute('UPDATE jobs SET created=?',(received,))
            for i in ids:
                jid,printer,mode,data=spool.next(); self.assertEqual(i,jid)
                spool.finish(jid,'submitted',archive(printer,mode,data,jid))
            name='2026-12-10_18_54_12_test.pdf'
            self.assertTrue((base/'printouts'/name).is_file())
            self.assertTrue((base/'printouts/job-2'/name).is_file())
            self.assertEqual((base/'printouts/2026-12-10_18_54_12_test.prn').read_bytes(),b'\0\xff')
            self.assertEqual([x[0] for x in api.calls],['PDF','Office','PDF','Office'])
            self.assertEqual([r[4] for r in spool.rows()],['submitted']*3)
            # Worker picks up a queued job without any operator action.
            spool.enqueue('office','PDF','TEXT',b'auto')
            stop=threading.Event()
            def send(*args):
                result=archive(*args);stop.set();return result
            worker(spool,stop,send)
            self.assertEqual(spool.rows()[-1][4],'submitted')
    def test_invalid_archive_blocks_physical(self):
        class FailPDF:
            def __init__(self):self.calls=[]
            def text(self,printer,data,jid,output=None):
                self.calls.append(printer);raise OSError('PDF driver unavailable')
        with tempfile.TemporaryDirectory() as d:
            spool=Spool(Path(d)/'jobs.db');api=FailPDF();archive=ArchivePrinter(spool,Path(d)/'out',api,'PDF')
            spool.enqueue('office','Physical','TEXT',b'abc')
            jid,printer,mode,data=spool.next()
            with self.assertRaises(OSError):archive(printer,mode,data,jid)
            self.assertEqual(api.calls,['PDF'])
    @unittest.skipUnless(platform.system()=='Linux' and shutil.which('gcc'),'Linux GCC required')
    def test_registry(self):
        k=ROOT/'src/kernel/userland';n=ROOT/'src/native'
        with tempfile.TemporaryDirectory() as d:
            exe=Path(d)/'registry'
            subprocess.run(['gcc','-DREDE_DOS_HOST','-O1','-Wall','-Wextra','-Werror','-Wno-misleading-indentation',str(ROOT/'src/tests/print_registry209_host.c'),*map(str,sorted(k.glob('*.c'))),str(n/'fat32.c'),*[str(n/'network'/f) for f in ('network.c','dns.c','net.c')],'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True,timeout=10)
    @unittest.skipUnless(platform.system()=='Linux' and shutil.which('clang'),'Linux clang required')
    def test_both_managers(self):
        with tempfile.TemporaryDirectory() as d:
            exe=Path(d)/'ui'; sources=['src/tests/print_ui209_host.c','src/userland/printing/printset209.c','src/userland/win32/printmgr207.c']
            subprocess.run(['clang','-O1','-Wall','-Wextra','-Werror',*[str(ROOT/s) for s in sources],'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True,timeout=10)
    def test_ctypes_module(self):
        # Importing does not load Windows DLLs until the backend is instantiated.
        self.assertIn('lpszOutput',dict(DOCINFO._fields_)); self.assertIn('pDatatype',dict(DOC_INFO_1._fields_))
        self.assertTrue(callable(WindowsPrinter.text))
if __name__=='__main__':unittest.main()
