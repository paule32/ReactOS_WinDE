"""Run actual NASM console routines (GNU Intel-syntax translation) and real
freestanding C console callbacks in an isolated Linux x86 process (i386 or x86-64 ABI adapter).
This is not a complete NASM kernel or QEMU guest test."""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

from pathlib import Path
import platform
import errno
import re
import shutil
import subprocess
import tempfile
import unittest
from tests.test_resize_cursor import gas
ROOT=Path(__file__).resolve().parents[1]
@unittest.skipUnless(platform.system()=='Linux' and platform.machine() in ('x86_64','i686','i386') and all(shutil.which(x) for x in ('gcc','as','ld')), 'Linux x86 GNU tools required')
class ConsoleUI30(unittest.TestCase):
    def test_native_mouse_clipboard_keyboard_and_blink(self):
        source=(ROOT/'src/kernel/wm/console30.asm').read_text()
        code, data=source.split('console_scroll_capture db',1)
        # GAS syntax needs explicit OFFSET for the immediate addresses and
        # does not accept NASM's `push dword immediate` syntax.
        code=re.sub(r'push dword (?!\[)([\w]+)',r'push OFFSET FLAT:\1',code)
        code=re.sub(r'mov (edi|esi),(wm_windows\+2\*WM_SIZE|rtc_data|console_\w+)',r'mov \1,OFFSET FLAT:\2',code)
        code=code.replace('mov dword [edi+WM_TITLE],console_title','mov dword [edi+WM_TITLE],OFFSET FLAT:console_title')
        code=gas(code)
        fields=['.data']
        for ln in ('console_scroll_capture db'+data).splitlines():
            if not ln.strip():continue
            if ln.startswith('align '):fields.append('.balign '+ln.split()[1]);continue
            m=re.fullmatch(r'(\w+) times (\d+) dd (\d+)',ln)
            if m:fields.append(f'{m[1]}: .fill {m[2]},4,{m[3]}');continue
            m=re.fullmatch(r"(\w+) db '([^']*)',([0-9,]+)",ln)
            if m:fields.extend((f'{m[1]}: .ascii "{m[2]}"',f'.byte {m[3]}'));continue
            fields.append(gas(ln))
        # Macro and .equ declarations must precede translated routines.
        harness=(ROOT/'tests/console30_host.S').read_text()
        prefix,harness=harness.split('.text\n_start:',1)
        complete='.intel_syntax noprefix\n.code32\n'+prefix+'\n.text\n'+code+'\n'+'\n'.join(fields)+'\n.text\n_start:'+harness
        with tempfile.TemporaryDirectory() as d:
            p=Path(d);asm=p/'test.S'
            def run(source,bits):
                asm.write_text(source)
                subprocess.run(['as','--'+bits,str(asm),'-o',str(p/'test.o')],check=True)
                objs=[str(p/'test.o')]
                for name in ('console30','fat32','runtime'):
                    obj=p/(name+'.o');subprocess.run(['gcc','-m'+bits,'-march=i386' if bits=='32' else '-march=x86-64','-ffreestanding','-DREDE_FREESTANDING=1','-fno-builtin','-fno-pic','-fno-pie','-fno-stack-protector','-Os','-Wall','-Wextra','-Werror','-c',str(ROOT/'src/native'/(name+'.c')),'-o',str(obj)],check=True);objs.append(str(obj))
                subprocess.run(['ld','-m','elf_i386' if bits=='32' else 'elf_x86_64','-o',str(p/'test'),*objs],check=True)
                return subprocess.run([str(p/'test')],timeout=5)
            try:r=run(complete,'32')
            except OSError as exc:
                if exc.errno!=errno.ENOEXEC or platform.machine()!='x86_64':raise
                # The sandbox can disable ELF32 execution. Preserve the same
                # integer instructions and use explicit SysV argument adapters.
                code64=complete.replace('.code32','.code64')
                code64=code64.replace('mov ebp,esp','mov rbp,rsp').replace('mov esp,OFFSET FLAT:NATIVE_STACK','mov rsp,OFFSET FLAT:NATIVE_STACK').replace('mov esp,ebp','mov rsp,rbp').replace('mov [esp+28],eax','mov [rsp+48],rax')
                regs=('rax','rcx','rdx','rbx','rbp','rsi','rdi')
                code64=re.sub(r'\bpushad\b','\n'.join('push '+r for r in regs),code64)
                code64=re.sub(r'\bpopad\b','\n'.join('pop '+r for r in reversed(regs)),code64)
                code64=re.sub(r'\b(push|pop) e(ax|bx|cx|dx|si|di|bp)\b',r'\1 r\2',code64)
                code64=code64.replace('push DWORD PTR [','push QWORD PTR [')
                code64=re.sub(r'add esp,(\d+)',lambda m:'add rsp,'+str(2*int(m[1])),code64)
                code64=code64.replace('exit: mov eax,1\n int 0x80','exit: mov edi,ebx\n mov eax,60\n syscall')
                code64=re.sub(r'con_test_key:\n.*?\n ret\n','con_test_key: ret\n',code64,flags=re.S)
                adapters={'INIT':('con_init',1),'KEY':('con_key',3),'SCROLL':('con_scroll',2),'VIEW':('con_view',5),'TICK':('con_test_tick',2),'SELECT':('con_select',4),'SELECTION':('con_selection',3),'COPY':('con_copy',3),'PASTE':('con_paste',2),'CANCEL':('con_test_cancel',1),'KEY4':('con_key',4)}
                for k in adapters:code64=code64.replace(f'call [CON_{k}]',f'call wrap_{k}')
                code64=code64.replace('call con_init\n','call wrap_INIT\n').replace('call con_key\n','call wrap_KEY4\n')
                adapters_asm=['.text']
                for name,(fn,n) in adapters.items():
                    adapters_asm.extend([f'wrap_{name}:','push rbp','mov rbp,rsp','push rsi','push rdi','and rsp,-16'])
                    for i,reg in enumerate(('rdi','rsi','rdx','rcx','r8')[:n]):adapters_asm.append(f'mov {reg},[rbp+{16+8*i}]')
                    if name=='KEY':adapters_asm.append('xor ecx,ecx')
                    adapters_asm.extend([f'call {fn}','lea rsp,[rbp-16]','pop rdi','pop rsi','pop rbp','ret'])
                r=run(code64+'\n'+'\n'.join(adapters_asm)+'\n','64')
            self.assertEqual(r.returncode,0,'console UI integration test case failed')
if __name__=='__main__':unittest.main()
