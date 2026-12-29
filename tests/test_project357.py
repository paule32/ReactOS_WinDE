"""Cooperative desktop I/O and cursor queue regressions."""
import _repo  # Set up project imports for direct test execution.
import subprocess
import tempfile
from pathlib import Path
from test_desktop155 import gas155

ROOT=Path(__file__).resolve().parents[1]


def run():
    with tempfile.TemporaryDirectory() as d:
        path=Path(d)
        iso=ROOT/'src/kernel/userland/iso9660.c'
        harness=ROOT/'tests/iso_yield357_host.c'
        subprocess.run(['gcc','-O2','-Wall','-Wextra','-Werror',
                        str(iso),str(harness),'-o',str(path/'iso')],check=True)
        subprocess.run([str(path/'iso')],check=True,timeout=10)
        source=(ROOT/'src/drivers/input/inputtest.asm').read_text()
        take=source[source.index('input_take_motion357:'):source.index('\nalign 4\ninput_yield_event357')]
        queue=(ROOT/'src/drivers/input/input.asm').read_text()
        pop=queue[queue.index('input_pop:'):queue.index('; Called with interrupts disabled. Consume')]
        pop=pop.replace('pushfd','pushfq').replace('popfd','popfq').replace(' cli',' nop')
        asm=gas155(take+'\n'+pop).replace('add esi,input_queue','add esi,OFFSET FLAT:input_queue')
        (path/'motion.s').write_text('.intel_syntax noprefix\n.code64\n.text\n'+asm+'\n'
                                     +(ROOT/'tests/mouse_yield357_host.S').read_text())
        subprocess.run(['as','--64',str(path/'motion.s'),'-o',str(path/'motion.o')],check=True)
        subprocess.run(['ld','-m','elf_x86_64',str(path/'motion.o'),'-o',str(path/'motion')],check=True)
        subprocess.run([str(path/'motion')],check=True,timeout=10)
    print('Project 357: cursor-only yield preserves queued keys, buttons and wheel events')


if __name__=='__main__':
    run()
