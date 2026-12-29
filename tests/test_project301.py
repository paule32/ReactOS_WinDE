"""Project 301: run production C64 interpreter, FAT and renderer on host RAM.
The original Commodore ROM is not needed: use a synthetic A test glyph.
"""
import _repo  # Set up project imports for direct test execution.
import ctypes as C
import pathlib
import unittest
import test_c64185 as editor
import test_c64186 as stage186
import test_retro30 as r
from tools.c64asm301 import assemble, MODES

ROOT=pathlib.Path(__file__).resolve().parents[1]
EXAMPLES=ROOT/'examples/c64301'

class CPU301(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        stage186.C64Stage186.setUpClass.__func__(cls)
    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()
    def setUp(self):
        r.Renderers.setUp(self)
        glyphs=bytearray(4096)
        glyphs[8:16]=bytes((0x18,0x24,0x42,0x7e,0x42,0x42,0x42,0))
        self.rom=bytes(glyphs)
        self.assertEqual(self.lib.retro_c64_draw(self.rom,self.scene,self.fb,self.stride*2),0)
    key=editor.C64Editor185.key
    type=editor.C64Editor185.type
    enter=editor.C64Editor185.enter
    run_ticks=editor.C64Editor185.run_ticks
    lines=editor.C64Editor185.lines
    text=editor.C64Editor185.text
    def install(self, code, addr=0xc000):
        for i,b in enumerate(code): self.lib.poke186(addr+i,b)
    def test_poke_sys_basic_program_and_pixels(self):
        for line in (EXAMPLES/'LETTER.bas').read_text().splitlines(): self.enter(line)
        self.enter('RUN'); self.run_ticks(3)
        self.assertEqual(self.lib.running(),0)
        self.assertEqual((self.lib.cell(0,0),self.lib.ink(0,0)),(1,1))
        self.assertEqual(self.lib.peek186(0x0400),1)
        self.assertEqual(self.lib.peek186(0xd800),1)
        for dy in range(16):
            for dx in range(16):
                bit=self.rom[8+dy//2] & (128>>(dx//2))
                color=r.WHITE if bit else r.rgb(64,58,215)
                self.assertEqual(self.scene[(100+dy)*800+80+dx],color)
                self.assertEqual(self.fb[(100+dy)*self.stride+80+dx],color)
        r.Renderers.guards(self)
    def test_real_fat_machine_prg_and_basic_preservation(self):
        self.assertEqual(self.lib.mount186(1),0)
        data=(EXAMPLES/'LETTER.prg').read_bytes()
        self.assertEqual(self.lib.diskwrite186(b'C64        /LETTER  PRG',data,len(data)),0)
        self.enter('10 END'); self.enter('LOAD "LETTER",8,1')
        self.assertEqual(self.lib.count(),1)
        self.assertEqual(bytes(self.lib.peek186(0xc000+i) for i in range(len(data)-2)),data[2:])
        self.enter('SYS 49152')
        self.assertEqual((self.lib.cell(0,0),self.lib.ink(0,0)),(1,1))
    def test_invalid_load_is_atomic(self):
        self.assertEqual(self.lib.mount186(1),0)
        for name, data in ((b'BAD1    PRG',b'\xff\xcf\x01\x02'),(b'BAD2    PRG',b'\x00\xd0\x01'),(b'BAD3    PRG',b'\x00\xc0')):
            self.lib.poke186(0xcfff,0x73)
            self.assertEqual(self.lib.diskwrite186(b'C64        /'+name,data,len(data)),0)
            self.enter('LOAD "'+name[:4].decode()+'",8,1')
            self.assertIn('FILE DATA ERROR',self.text())
            self.assertEqual(self.lib.peek186(0xcfff),0x73)
    def test_loop_jsr_stack_and_basic_resume(self):
        _,code=assemble('''*= $C000
            LDX #3
        LOOP: JSR DRAW
            DEX
            BNE LOOP
            RTS
        DRAW: TXA
            PHA
            LDA #1
            STA $D800,X
            PLA
            STA $0400,X
            RTS''')
        self.install(code)
        self.enter('SYS 49152:POKE 1030,26')
        self.assertEqual([self.lib.cell(i,0) for i in (1,2,3,6)],[1,2,3,26])
        self.assertEqual([self.lib.ink(i,0) for i in (1,2,3)],[1,1,1])
    def test_fault_and_limit(self):
        self.install(b'\x02'); self.enter('SYS 49152')
        self.assertIn('UNSUPPORTED CPU OPCODE',self.text())
        self.install(b'\x4c\x00\xc0'); self.enter('SYS 49152')
        self.assertIn('CPU INSTRUCTION LIMIT',self.text())
        self.install(b'\x60'); self.enter('SYS 49152:POKE 1024,1')
        self.assertEqual(self.lib.cell(0,0),1)
    def test_assembler_outputs_and_errors(self):
        addr,code=assemble((EXAMPLES/'LETTER.asm').read_text())
        self.assertEqual(addr,0xc000)
        self.assertEqual(code,bytes.fromhex('a9 01 8d 00 04 8d 00 d8 60'))
        self.assertEqual(code,(EXAMPLES/'LETTER.bin').read_bytes())
        self.assertEqual(addr.to_bytes(2,'little')+code,(EXAMPLES/'LETTER.prg').read_bytes())
        for s in ('LDA #1','*= $C000\nSTA #1','*= $C000\nLDA #256','*= $C000\nBNE $C100','*= $C000\nJMP MISSING'):
            with self.assertRaises(ValueError): assemble(s)
        self.assertEqual(len({op for modes in MODES.values() for op in modes.values()}),69)

if __name__=='__main__': unittest.main()
