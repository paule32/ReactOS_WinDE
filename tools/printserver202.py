"""ReactOS DE authenticated LAN/loopback print bridge, persistent SQLite queue."""
import argparse
from contextlib import contextmanager
import hmac
import re
import os
import socketserver
import sqlite3
import threading
import time
from pathlib import Path
# Direct execution and package import both work.
if __package__ in (None, ""):
    import sys
    sys.path.insert(0,str(Path(__file__).resolve().parents[1]))

MAX_JOB = 1024 * 1024
QUEUE = re.compile(r'[A-Za-z0-9_-]{1,32}\Z')
TOKEN = re.compile(r'[A-Za-z0-9_-]{16,64}\Z')

class Spool:
    def __init__(self, path):
        self.path = str(path)
        with self.connect() as db:
            db.execute('CREATE TABLE IF NOT EXISTS jobs (id INTEGER PRIMARY KEY, queue TEXT, printer TEXT, mode TEXT, data BLOB, state TEXT, detail TEXT DEFAULT "", created REAL)')
            # A crash while handing the job to Windows has an ambiguous result.
            db.execute("UPDATE jobs SET state='uncertain' WHERE state='submitting'")
    @contextmanager
    def connect(self):
        db = sqlite3.connect(self.path, timeout=10)
        try:
            db.execute('PRAGMA synchronous=FULL')
            with db:
                yield db
        finally:
            db.close()
    def enqueue(self, queue, printer, mode, data):
        with self.connect() as db:
            count, total = db.execute("SELECT count(*), coalesce(sum(length(data)),0) FROM jobs").fetchone()
            if count >= 1024 or total + len(data) > 64*MAX_JOB:
                raise ValueError('queue full; purge finished jobs locally')
            return db.execute('INSERT INTO jobs(queue,printer,mode,data,state,created) VALUES(?,?,?,?,?,?)', (queue,printer,mode,data,'queued',time.time())).lastrowid
    def next(self):
        with self.connect() as db:
            db.execute('BEGIN IMMEDIATE')
            row = db.execute("SELECT id,printer,mode,data FROM jobs WHERE state='queued' ORDER BY id LIMIT 1").fetchone()
            if row:
                db.execute("UPDATE jobs SET state='submitting' WHERE id=?", (row[0],))
            return row
    def finish(self, job, state, detail=''):
        with self.connect() as db:
            db.execute('UPDATE jobs SET state=?,detail=? WHERE id=?', (state,detail[:512],job))
    def rows(self):
        with self.connect() as db:
            return db.execute('SELECT id,queue,mode,length(data),state,detail FROM jobs ORDER BY id').fetchall()
    def cancel(self, job):
        with self.connect() as db:
            return db.execute("UPDATE jobs SET state='cancelled' WHERE id=? AND state='queued'", (job,)).rowcount
    def purge(self):
        with self.connect() as db:
            return db.execute("DELETE FROM jobs WHERE state IN ('submitted','cancelled')").rowcount

class Handler(socketserver.StreamRequestHandler):
    def handle(self):
        self.request.settimeout(15)
        try:
            head = self.rfile.readline(257)
            if len(head)>256 or not head.endswith(b'\n'):
                raise ValueError('bad header')
            version, token, queue, mode, count = head.decode('ascii').strip().split(' ')
            if version != 'RP1' or not hmac.compare_digest(token, self.server.token):
                self.wfile.write(b'ERR authentication\n'); return
            if queue not in self.server.queues or mode not in ('TEXT','RAW','RICH') or not count.isdecimal():
                raise ValueError('bad queue or format')
            size = int(count)
            if not 0 < size <= MAX_JOB:
                raise ValueError('bad size')
            data = self.rfile.read(size)
            if len(data)!=size:
                raise ValueError('short job')
            if mode=='TEXT':
                data.decode('utf-8', errors='strict')
            elif mode=='RICH':
                from tools.richprint214 import parse
                parse(data)
            jid = self.server.spool.enqueue(queue,self.server.queues[queue],mode,data)
            self.wfile.write(f'OK {jid}\n'.encode('ascii'))
        except (ValueError, UnicodeError, OSError, sqlite3.Error):
            try: self.wfile.write(b'ERR job rejected\n')
            except OSError: pass

class Server(socketserver.TCPServer):
    allow_reuse_address = True
    def __init__(self, address, token, queues, spool):
        self.token, self.queues, self.spool = token, queues, spool
        super().__init__(address, Handler)

def windows_print(printer, mode, data, jid):
    from tools.winprint209 import WindowsPrinter
    api=WindowsPrinter()
    return api.raw(printer,data,jid) if mode=='RAW' else api.rich(printer,data,jid) if mode=='RICH' else api.text(printer,data,jid)

class ArchivePrinter:
    """Use received time, never overwrite a previous document, archive before printing."""
    def __init__(self, spool, directory, api, pdf_printer):
        self.spool,self.directory,self.api,self.pdf_printer=spool,Path(directory),api,pdf_printer
        self.directory.mkdir(parents=True,exist_ok=True)
    def __call__(self,printer,mode,data,jid):
        from datetime import datetime
        with self.spool.connect() as db:
            received=db.execute('SELECT created FROM jobs WHERE id=?',(jid,)).fetchone()[0]
        name=datetime.fromtimestamp(received).strftime('%Y-%m-%d_%H_%M_%S_test')
        # RAW streams cannot generically be converted into valid PDF.
        suffix='.prn' if mode=='RAW' else '.pdf'
        target=self.directory/(name+suffix)
        if target.exists():
            folder=self.directory/('job-'+str(jid)); folder.mkdir(exist_ok=True)
            target=folder/(name+suffix)
        if target.exists(): raise OSError('Archive already exists; manual recovery required')
        if mode=='RAW':
            with target.open('xb') as f: f.write(data); f.flush(); os.fsync(f.fileno())
        else:
            # PDF driver receives an absolute output filename in DOCINFO, no Save As dialog.
            (self.api.rich if mode=='RICH' else self.api.text)(self.pdf_printer,data,jid,target)
            deadline=time.monotonic()+60
            while time.monotonic()<deadline:
                try:
                    with target.open('rb') as f:
                        if f.read(5)==b'%PDF-':
                            f.seek(max(0,target.stat().st_size-2048))
                            if b'%%EOF' in f.read(): break
                except OSError: pass
                time.sleep(.2)
            else: raise OSError('PDF output did not complete: '+str(target))
        if printer.casefold()==self.pdf_printer.casefold():
            if mode=='RAW': raise ValueError('RAW cannot be rendered by PDF printer')
            return 'PDF archived: '+str(target)
        result=self.api.raw(printer,data,jid) if mode=='RAW' else self.api.rich(printer,data,jid) if mode=='RICH' else self.api.text(printer,data,jid)
        return result+' | '+str(target)

def worker(spool, stop, submit=windows_print):
    while not stop.is_set():
        row=spool.next()
        if not row:
            stop.wait(0.5); continue
        jid,printer,mode,data=row
        try: spool.finish(jid,'submitted',submit(printer,mode,data,jid))
        except Exception as exc: spool.finish(jid,'uncertain',str(exc))

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--archive',type=Path,default=Path('printouts'))
    p.add_argument('--pdf-printer',default='Microsoft Print to PDF')
    p.add_argument('--default-printer',action='store_true')
    p.add_argument('--db',type=Path,default=Path('rede-print.sqlite3'))
    p.add_argument('--bind',default='127.0.0.1'); p.add_argument('--port',type=int,default=9200)
    p.add_argument('--queue',action='append',default=[],metavar='ALIAS=WINDOWS_PRINTER')
    p.add_argument('--list',action='store_true'); p.add_argument('--cancel',type=int); p.add_argument('--purge',action='store_true')
    a=p.parse_args()
    if a.default_printer:
        from tools.winprint209 import WindowsPrinter
        print(WindowsPrinter().default()); return
    # Only serving process performs recovery; admin commands must not mark live jobs uncertain.
    if a.list or a.cancel is not None or a.purge:
        if not a.db.exists(): p.error('queue database not found')
        spool=object.__new__(Spool); spool.path=str(a.db)
        if a.list:
            for r in spool.rows(): print(*r,sep=' | ')
        elif a.cancel is not None: print('cancelled' if spool.cancel(a.cancel) else 'not queued')
        else: print('purged',spool.purge())
        return
    token=os.environ.get('REDE_PRINT_TOKEN','')
    if not TOKEN.fullmatch(token): p.error('set REDE_PRINT_TOKEN to 16-64 ASCII letters/digits/_/-')
    queues={}
    for arg in a.queue:
        alias,sep,name=arg.partition('=')
        if not sep or not QUEUE.fullmatch(alias) or not name: p.error('invalid --queue')
        queues[alias]=name
    from tools.winprint209 import WindowsPrinter
    api=WindowsPrinter()
    if not queues: queues['office']=api.default()
    h=api.open(a.pdf_printer); api.ClosePrinter(h)
    for name in queues.values():
        if name.casefold()!=a.pdf_printer.casefold(): api.validate_physical(name)
    # Exclusive host process lock prevents two workers recovering the same database.
    import msvcrt
    with open(str(a.db)+'.lock','a+b') as lock:
        lock.seek(0); msvcrt.locking(lock.fileno(),msvcrt.LK_NBLCK,1)
        spool=Spool(a.db); stop=threading.Event()
        with Server((a.bind,a.port),token,queues,spool) as server:
            t=threading.Thread(target=worker,args=(spool,stop,ArchivePrinter(spool,a.archive,api,a.pdf_printer)),daemon=True); t.start()
            print(f'Listening on {a.bind}:{a.port}, queues: {", ".join(queues)}')
            try: server.serve_forever()
            except KeyboardInterrupt: pass
            finally: stop.set(); t.join()
if __name__=='__main__': main()
