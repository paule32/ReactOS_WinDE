"""Native Win32 printing via ctypes; no pywin32/MFC or interactive shell verb."""
import ctypes as C
from ctypes import wintypes as W
from pathlib import Path

class DOCINFO(C.Structure):
    _fields_ = [('cbSize', C.c_int), ('lpszDocName', W.LPCWSTR),
                ('lpszOutput', W.LPCWSTR), ('lpszDatatype', W.LPCWSTR), ('fwType', W.DWORD)]

class DOC_INFO_1(C.Structure):
    _fields_ = [('pDocName', W.LPWSTR), ('pOutputFile', W.LPWSTR), ('pDatatype', W.LPWSTR)]

class PRINTER_INFO_5(C.Structure):
    _fields_ = [('pPrinterName', W.LPWSTR), ('pPortName', W.LPWSTR),
                ('Attributes', W.DWORD), ('DeviceNotSelectedTimeout', W.DWORD), ('TransmissionRetryTimeout', W.DWORD)]

class WindowsPrinter:
    def __init__(self):
        self.spool = C.WinDLL('winspool.drv', use_last_error=True)
        self.gdi = C.WinDLL('gdi32.dll', use_last_error=True)
        H = W.HANDLE; I = C.c_int; D = W.DWORD; B = W.BOOL; P = C.c_void_p
        def bind(lib, name, result, *args):
            f = getattr(lib, name); f.restype = result; f.argtypes = args; setattr(self, name, f)
        for name, result, args in [
            ('GetDefaultPrinterW', B, (W.LPWSTR,C.POINTER(D))),
            ('OpenPrinterW', B, (W.LPWSTR,C.POINTER(H),P)),
            ('ClosePrinter', B, (H,)), ('GetPrinterW', B, (H,D,P,D,C.POINTER(D))),
            ('StartDocPrinterW', D, (H,D,P)), ('StartPagePrinter', B, (H,)),
            ('WritePrinter', B, (H,P,D,C.POINTER(D))), ('EndPagePrinter', B,(H,)),
            ('EndDocPrinter', B,(H,)), ('AbortPrinter', B,(H,))]: bind(self.spool,name,result,*args)
        for name, result, args in [
            ('CreateDCW', H, (W.LPCWSTR,W.LPCWSTR,W.LPCWSTR,P)), ('DeleteDC', B,(H,)),
            ('CreateFontW', H, (I,I,I,I,I,D,D,D,D,D,D,D,D,W.LPCWSTR)),
            ('SelectObject', H,(H,H)), ('DeleteObject', B,(H,)),
            ('GetDeviceCaps', I,(H,I)), ('StartDocW', I,(H,C.POINTER(DOCINFO))),
            ('StartPage', I,(H,)), ('EndPage', I,(H,)), ('EndDoc', I,(H,)), ('AbortDoc', I,(H,)),
            ('TextOutW', B,(H,I,I,W.LPCWSTR,I)), ('GetTextExtentPoint32W',B,(H,W.LPCWSTR,I,C.POINTER(W.SIZE))),
            ('SetBkMode', I,(H,I)), ('SetTextColor',D,(H,D)), ('SetTextAlign',D,(H,D))]: bind(self.gdi,name,result,*args)
    @staticmethod
    def check(value, operation):
        if not value or isinstance(value,int) and value < 0:
            raise OSError(C.get_last_error(), operation)
        return value
    def default(self):
        n=W.DWORD(); self.GetDefaultPrinterW(None,C.byref(n))
        if not n.value: raise OSError('No Windows default printer')
        buf=C.create_unicode_buffer(n.value)
        self.check(self.GetDefaultPrinterW(buf,C.byref(n)),'GetDefaultPrinterW'); return buf.value
    def open(self, name):
        h=W.HANDLE(); self.check(self.OpenPrinterW(name,C.byref(h),None),'OpenPrinterW '+name); return h
    def port(self,name):
        h=self.open(name)
        try:
            n=W.DWORD(); self.GetPrinterW(h,5,None,0,C.byref(n))
            if not n.value: raise OSError('GetPrinterW size')
            buf=C.create_string_buffer(n.value)
            self.check(self.GetPrinterW(h,5,buf,n,C.byref(n)),'GetPrinterW')
            return C.cast(buf,C.POINTER(PRINTER_INFO_5)).contents.pPortName or ''
        finally: self.ClosePrinter(h)
    def validate_physical(self,name):
        port=self.port(name).upper()
        if any(p.strip() in ('FILE:','PORTPROMPT:','NUL:') for p in port.split(',')):
            raise ValueError('Interactive/file printer not allowed as physical destination: '+name)
        if any(x in name.casefold() for x in ('print to pdf','xps document writer','onenote','fax')):
            raise ValueError('Interactive virtual printer not allowed: '+name)
    def raw(self,name,data,jid):
        self.validate_physical(name); h=self.open(name); started=False
        try:
            info=DOC_INFO_1(f'ReactOS DE {jid}',None,'RAW')
            job=self.check(self.StartDocPrinterW(h,1,C.byref(info)),'StartDocPrinterW'); started=True
            self.check(self.StartPagePrinter(h),'StartPagePrinter')
            buf=C.create_string_buffer(data); written=W.DWORD()
            self.check(self.WritePrinter(h,buf,len(data),C.byref(written)),'WritePrinter')
            if written.value != len(data): raise OSError('short WritePrinter')
            self.check(self.EndPagePrinter(h),'EndPagePrinter'); self.check(self.EndDocPrinter(h),'EndDocPrinter'); started=False
            return f'Windows job {job}'
        finally:
            if started: self.AbortPrinter(h)
            self.ClosePrinter(h)
    def text(self,name,data,jid,output=None):
        if output is None: self.validate_physical(name)
        else: output=str(Path(output).resolve())
        dc=self.check(self.CreateDCW('WINSPOOL',name,None,None),'CreateDCW')
        font=old=None; started=False
        try:
            dpi=self.GetDeviceCaps(dc,90); dx=max(1,self.GetDeviceCaps(dc,88)//4); dy=max(1,dpi//4)
            width=self.GetDeviceCaps(dc,8); height=self.GetDeviceCaps(dc,10)
            step=max(1,dpi*13//72)
            if dpi<=0 or width<=2*dx or height<=2*dy+step: raise OSError('Invalid printer geometry')
            font=self.check(self.CreateFontW(-max(1,dpi*10//72),0,0,0,400,0,0,0,1,0,0,0,0,'Consolas'),'CreateFontW')
            old=self.check(self.SelectObject(dc,font),'SelectObject')
            doc=DOCINFO(C.sizeof(DOCINFO),f'ReactOS DE {jid}',output,None,0)
            job=self.check(self.StartDocW(dc,C.byref(doc)),'StartDocW'); started=True
            def start():
                self.check(self.StartPage(dc),'StartPage'); self.check(self.SelectObject(dc,font),'SelectObject'); self.SetBkMode(dc,1)
            def units(s): return len(s.encode('utf-16-le'))//2
            def measure(s):
                z=W.SIZE(); self.check(self.GetTextExtentPoint32W(dc,s,units(s),C.byref(z)),'GetTextExtentPoint32W'); return z.cx
            start(); y=dy
            for part_no,part in enumerate(data.decode('utf-8').replace('\r\n','\n').replace('\r','\n').split('\f')):
                if part_no: self.check(self.EndPage(dc),'EndPage'); start(); y=dy
                for line in part.split('\n'):
                    line=line.expandtabs(8).replace('\x00','\ufffd')
                    while True:
                        if y+step>height-dy: self.check(self.EndPage(dc),'EndPage'); start(); y=dy
                        cut=len(line)
                        while cut>1 and measure(line[:cut])>width-2*dx: cut=max(1,cut//2)
                        if cut: self.check(self.TextOutW(dc,dx,y,line[:cut],units(line[:cut])),'TextOutW')
                        y+=step
                        if cut==len(line): break
                        line=line[cut:]
            self.check(self.EndPage(dc),'EndPage'); self.check(self.EndDoc(dc),'EndDoc'); started=False
            return f'Windows GDI job {job}'
        finally:
            if started: self.AbortDoc(dc)
            if old: self.SelectObject(dc,old)
            if font: self.DeleteObject(font)
            self.DeleteDC(dc)

    def rich(self,name,data,jid,output=None):
        from tools.richprint214 import parse, Style
        runs=parse(data)  # validation before opening a printer or creating a file
        if output is None: self.validate_physical(name)
        else: output=str(Path(output).resolve())
        dc=self.check(self.CreateDCW('WINSPOOL',name,None,None),'CreateDCW')
        fonts={};old=None;started=False
        try:
            dpi=self.GetDeviceCaps(dc,90);dx=max(1,self.GetDeviceCaps(dc,88)//4);dy=max(1,dpi//4)
            width=self.GetDeviceCaps(dc,8);height=self.GetDeviceCaps(dc,10)
            step=max(1,dpi*17//72);baseline=max(1,dpi*12//72);shift=max(1,dpi*3//72)
            if dpi<=0 or width<=2*dx or height<=2*dy+step: raise OSError('Invalid printer geometry')
            def select(style):
                nonlocal old
                key=(style.bold,style.italic,style.underline,style.strike, bool(style.script))
                if key not in fonts:
                    fonts[key]=self.check(self.CreateFontW(-max(1,dpi*(7 if style.script else 10)//72),0,0,0,
                        700 if style.bold else 400,style.italic,style.underline,style.strike,1,0,0,0,0,'Consolas'),'CreateFontW')
                prev=self.check(self.SelectObject(dc,fonts[key]),'SelectObject')
                if prev==C.c_void_p(-1).value: raise OSError('SelectObject')
                if old is None: old=prev
                if self.SetTextColor(dc,style.color)==0xffffffff: raise OSError('SetTextColor')
            def units(s): return len(s.encode('utf-16-le'))//2
            def measure(s):
                z=W.SIZE();self.check(self.GetTextExtentPoint32W(dc,s,units(s),C.byref(z)),'GetTextExtentPoint32W');return z.cx
            doc=DOCINFO(C.sizeof(DOCINFO),f'ReactOS DE {jid}',output,None,0)
            job=self.check(self.StartDocW(dc,C.byref(doc)),'StartDocW');started=True
            x=dx;y=dy+baseline;column=0
            def start():
                self.check(self.StartPage(dc),'StartPage');self.check(self.SetBkMode(dc,1),'SetBkMode')
                if self.SetTextAlign(dc,24)==0xffffffff: raise OSError('SetTextAlign') # TA_BASELINE
            def page():
                nonlocal x,y,column
                self.check(self.EndPage(dc),'EndPage');start();x=dx;y=dy+baseline;column=0
            def newline():
                nonlocal x,y,column
                x=dx;y+=step;column=0
                if y+step-baseline>height-dy: page()
            start()
            import re
            for text,style in runs:
                for part in re.split(r'([\n\f\t])',text):
                    if part=='\n': newline();continue
                    if part=='\f': page();continue
                    if part=='\t': part=' '*(8-column%8)
                    if not part: continue
                    while part:
                        select(style)
                        room=width-dx-x
                        lo,hi=0,len(part)
                        while lo<hi:
                            mid=(lo+hi+1)//2
                            if measure(part[:mid])<=room:lo=mid
                            else:hi=mid-1
                        if not lo:
                            if x==dx: raise OSError('Glyph wider than printable area')
                            newline();continue
                        chunk=part[:lo];advance=measure(chunk)
                        self.check(self.TextOutW(dc,x,y-style.script*shift,chunk,units(chunk)),'TextOutW')
                        x+=advance;column+=len(chunk);part=part[lo:]
                        if part: newline()
            self.check(self.EndPage(dc),'EndPage');self.check(self.EndDoc(dc),'EndDoc');started=False
            return f'Windows GDI rich job {job}'
        finally:
            if started:self.AbortDoc(dc)
            if old:self.SelectObject(dc,old)
            for font in fonts.values():self.DeleteObject(font)
            self.DeleteDC(dc)
