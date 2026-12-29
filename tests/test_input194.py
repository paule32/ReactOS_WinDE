"""Execute the actual 32-bit queue/PS2 instructions via GNU as in user mode.
CLI is removed for this single-threaded host harness only; no IRQ/QEMU claim.
"""
import _repo  # Set up project imports for direct test execution.
import errno, pathlib, platform, re, shutil, subprocess, tempfile, unittest
from test_resize_cursor import gas, stage30
ROOT=pathlib.Path(__file__).resolve().parents[1]

@unittest.skipUnless(platform.system()=='Linux' and platform.machine() in ('x86_64','i686','i386') and shutil.which('as') and shutil.which('ld'), 'Linux x86 GNU assembler required')
class Input194(unittest.TestCase):
    def test_real_ring_and_ps2_break(self):
        raw=(ROOT/'src/drivers/input/input.asm').read_text()
        code=gas(stage30(raw.split('input_map:')[0])).replace('add esi,input_queue','add esi,OFFSET FLAT:input_queue')
        code=code.replace('\ncli\n','\n')
        harness=(ROOT/'src/tests/input194_host.S').read_text()
        with tempfile.TemporaryDirectory() as d:
            p=pathlib.Path(d); (p/'h.s').write_text('.intel_syntax noprefix\n.code32\n.text\n'+code+'\n'+harness)
            subprocess.run(['as','--32',str(p/'h.s'),'-o',str(p/'h.o')],check=True)
            subprocess.run(['ld','-m','elf_i386',str(p/'h.o'),'-o',str(p/'h')],check=True)
            try:
                subprocess.run([str(p/'h')],check=True,timeout=5)
            except OSError as exc:
                if exc.errno!=errno.ENOEXEC or platform.machine()!='x86_64': raise
                # The host may not permit ELF32 execution. Use the same
                # 32-bit register operations with 64-bit register save/restore.
                text=(p/'h.s').read_text().replace('.code32','.code64').replace('pushfd','pushfq').replace('popfd','popfq')
                regs=('rax','rcx','rdx','rbx','rbp','rsi','rdi')
                text=re.sub(r'\bpushad\b','\n'.join('push '+r for r in regs),text)
                text=re.sub(r'\bpopad\b','\n'.join('pop '+r for r in reversed(regs)),text)
                text=text.replace('exit: mov eax,1\n int 0x80','exit: mov edi,ebx\n mov eax,60\n syscall')
                (p/'h.s').write_text(text)
                subprocess.run(['as','--64',str(p/'h.s'),'-o',str(p/'h.o')],check=True)
                subprocess.run(['ld','-m','elf_x86_64',str(p/'h.o'),'-o',str(p/'h')],check=True)
                subprocess.run([str(p/'h')],check=True,timeout=5)

if __name__=='__main__': unittest.main()
