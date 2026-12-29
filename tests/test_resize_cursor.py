"""Stage30 Fix4 cursor masks and actual x86 hover/publication instructions.

The host harness translates the small NASM instruction subset to GNU as.
It is not a full NASM build or a QEMU/PS2 test.
"""
import _repo  # Set up project imports for direct test execution.
import errno
import platform
import re
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
WM = ROOT / 'src/kernel/wm'
CUR = ROOT / 'src/drivers/video/cursor.asm'
SOURCE = (WM / 'cursor30.asm').read_text()


def stage30(text):
    """Resolve only the simple STAGE conditionals in selected routines."""
    result, active, stack = [], True, []
    for line in text.splitlines():
        if line.startswith('%if STAGE >= '):
            value = 30 >= int(line.split()[-1])
            stack.append((active, value))
            active = active and value
        elif line.startswith('%else'):
            parent, value = stack[-1]
            active = parent and not value
        elif line.startswith('%endif'):
            active, _ = stack.pop()
        elif active:
            result.append(line)
    assert not stack
    return '\n'.join(result)


def gas(text):
    """Translate only the instructions/directives used by this test."""
    result, scope = [], ''
    for line in text.splitlines():
        line = line.split(';', 1)[0].strip()
        if not line:
            continue
        eq = re.fullmatch(r'(\w+) equ (.*)', line)
        if eq:
            result.append(f'.equ {eq[1]}, {eq[2]}')
            continue
        data = re.fullmatch(r'(\w+) (db|dw|dd) (.*)', line)
        if data:
            directive = {'db':'byte','dw':'word','dd':'long'}[data[2]]
            result.append(f'{data[1]}: .{directive} {data[3]}')
            continue
        if line.startswith('align '):
            result.append('.balign '+line.split()[1])
            continue
        label = re.match(r'^([A-Za-z_]\w*):',line)
        if label:
            scope = label[1]
        line = re.sub(r'(?<!\w)\.(\w+)',lambda m: scope+'__'+m[1],line)
        line = re.sub(r'\b(dword|word|byte)\s+(?=\[)',lambda m: m[1].upper()+' PTR ',line)
        # NASM bare labels are addresses, GAS needs OFFSET on these.
        line = re.sub(r'(?<=,)\s*(wm_windows-WM_SIZE|COMP_DESK|COMP_SHADOW|COMP_CURSOR_ROW|COMP_MOVE_BG|COMP_WIN1|COMP_BIG_WIN2|COMP_WIN3|COMP_EXTRA155|COMP_BAR)$',r'OFFSET FLAT:\1',line)
        result.append(line)
    return '\n'.join(result)


def instructions():
    from test_desktop155 import stage30
    frame = (WM/'frame30.asm').read_text()
    window = (WM/'window.asm').read_text()
    shell = (WM/'shell28.asm').read_text()
    comp = (WM/'compositor.asm').read_text()
    cursor = CUR.read_text()
    move = (WM/'move30.asm').read_text()
    desktop = (WM/'desktop.asm').read_text()
    client = (WM/'consolepaint152.asm').read_text()
    gfx = (ROOT/'src/drivers/video/gfx.asm').read_text()
    start = (WM/'start155.asm').read_text()
    return gas(stage30('\n'.join([
        frame.split('wm_frame_press:')[0],
        frame[frame.index('wm_caption_hit:'):frame.index('wm_toggle_max:')],
        stage30(window.split('wm_create:')[0]),
        stage30(window[window.index('wm_move:'):window.index('; EAX handle. No reuse')]),
        desktop[desktop.index('wm_move_pointer152:'):desktop.index('wm_drag_moved152 db')],
        client.split('console_fast_frames152 dd')[0],
        stage30(window[window.index('wm_hit:'):window.index('\n%if STAGE >= 30\nwm_windows times')]),
        shell[shell.index('sh_visible:'):shell.index('sh_activate:')],
        stage30(comp[comp.index('comp_present_cursor:'):comp.index('; Raised classic')]),
        stage30(comp[comp.index('comp_target:'):comp.index('comp_present_cursor:')]),
        (ROOT/'src/drivers/video/video_pixels260.asm').read_text(),
        gfx[gfx.index('gfx_address:'):gfx.index('; EAX=x EBX=y -> EAX=RGB565')],
        gfx[gfx.index('gfx_fillrect:'):gfx.index('gfx_rectangle:')],
        gfx[gfx.index('gfx_bitblt:'):gfx.index('gfx_textout:')],
        comp[comp.index('comp_element_begin:'):comp.index('; EAX/EBX dest')],
        start[start.index('sh_paint155:'):start.index('sh_tasks_paint239:')],
        move.split('comp_move_id dd')[0],
        # Put writable cursor state in data; instructions stay in text.
        SOURCE.split('wm_cursor_shapes db')[0],
    ]))) + '\n.data\n' + gas('\n'.join([
        '\n'.join(line for line in cursor.splitlines() if re.match(r'^gfx_cursor_(outline|mask) dw ',line)),
        'wm_cursor_shapes db'+SOURCE.split('wm_cursor_shapes db',1)[1],
        'wm_drag_moved152 db 0',
        'console_fast_frames152 dd 0',
        'comp_move_id dd'+move.split('comp_move_id dd',1)[1].replace('comp_move_rect times 4 dd 0','comp_move_rect dd 0,0,0,0'),
    ]))


class ResizeCursor(unittest.TestCase):
    def test_masks(self):
        masks = []
        geometries = {'sizewe': (19,19,9,9), 'sizens': (15,22,7,10),
                      'sizenwse': (15,19,7,9), 'sizenesw': (15,19,7,9)}
        for name, (width,height,hx,hy) in geometries.items():
            def words(suffix):
                directive = 'dd' if width > 16 else 'dw'
                return [int(v,0) for v in re.search(r'^gfx_'+name+'_'+suffix+' '+directive+r' (.*)$',SOURCE,re.M)[1].split(',')]
            inner, outer = words('mask'),words('outline')
            self.assertEqual(len(inner),height)
            self.assertEqual(len(outer),height)
            self.assertTrue(inner[hy] & (1<<(width-1-hx)))
            self.assertEqual(inner,inner[::-1] if name in ('sizewe','sizens') else [int(f'{v:015b}'[::-1],2) for v in inner[::-1]])
            for i,word in enumerate(inner):
                self.assertEqual(word&((1<<(width-1))|1),0)
                expanded=0
                for v in inner[max(0,i-1):min(height,i+2)]:
                    expanded |= v | (v<<1) | (v>>1)
                self.assertEqual(outer[i],expanded&((1<<width)-1))
            if name == 'sizewe':
                # The four added columns belong to the shaft, not the heads.
                original = [0,0,0,0,0,0x0220,0x0630,0x0e38,0x3ffe,0x3ffe,0x3ffe,0x0e38,0x0630,0x0220,0,0,0,0,0]
                self.assertEqual(inner,[int(f'{v:015b}'[:7]+f'{v:015b}'[7]*5+f'{v:015b}'[8:],2) for v in original])
                self.assertEqual(outer[9],(1<<19)-1)
            if name == 'sizens':
                original = [0,0x01c0,0x01c0,0x03e0,0x07f0,0x0ff8,0x01c0,0x01c0,0x01c0,0x01c0,0x01c0,0x01c0,0x01c0,0x0ff8,0x07f0,0x03e0,0x01c0,0x01c0,0]
                self.assertEqual(inner,original[:9]+[original[9]]*4+original[10:])
                self.assertTrue(outer[0] and outer[-1])
            masks.append(tuple(inner))
        self.assertEqual(len(set(masks)),4)
        self.assertEqual(masks[3],tuple(int(f'{v:015b}'[::-1],2) for v in masks[2]))

    @unittest.skipUnless(platform.system()=='Linux' and platform.machine() in ('x86_64','i686','i386') and shutil.which('as') and shutil.which('ld'), 'requires Linux x86 GNU assembler/linker')
    def test_hover_and_publication_instructions(self):
        prefix = '.intel_syntax noprefix\n.code32\n.equ SH_BAR,566\n.equ WIN95_FACE,0xc618\n.equ WIN95_HIGHLIGHT,0xffff\n.equ SH_MENU,454\n.equ CUR_W,15\n.equ CUR_H,19\n.equ CUR_COLOR,0x9e66\n.equ CON_ROW_H,10\n.equ CON_TEXT_TOP,45\n.equ CON_CLIENT_TOP,43\n.equ CON_SCROLL_W,14\n.text\n'
        source = prefix+instructions()+'\n'+(ROOT/'src/tests/resize_cursor_host.S').read_text()
        with tempfile.TemporaryDirectory() as temp:
            p=Path(temp)
            def build(source,bits):
                (p/'cursor.s').write_text(source)
                subprocess.run(['as','--'+bits,str(p/'cursor.s'),'-o',str(p/'cursor.o')],check=True)
                subprocess.run(['ld','-m','elf_i386' if bits=='32' else 'elf_x86_64',str(p/'cursor.o'),'-o',str(p/'cursor')],check=True)
                return subprocess.run([str(p/'cursor')],timeout=5)
            try:
                r=build(source,'32')
            except OSError as exc:
                if exc.errno!=errno.ENOEXEC or platform.machine()!='x86_64':
                    raise
                # Same 32-bit arithmetic with 64-bit stack saves/addresses.
                source=source.replace('.code32','.code64')
                regs=('rax','rcx','rdx','rbx','rbp','rsi','rdi')
                source=re.sub(r'\bpushad\b','\n'.join('push '+r for r in regs),source)
                source=re.sub(r'\bpopad\b','\n'.join('pop '+r for r in reversed(regs)),source)
                source=re.sub(r'\b(push|pop) e(ax|bx|cx|dx|si|di|bp)\b',r'\1 r\2',source)
                source=re.sub(r'push DWORD PTR (\[[^\n]+\])',r'mov r8d,DWORD PTR \1\npush r8',source)
                source=re.sub(r'pop DWORD PTR (\[[^\n]+\])',r'pop r8\nmov DWORD PTR \1,r8d',source)
                source=source.replace('pushfd','pushfq').replace('popfd','popfq')
                source=source.replace('mov eax,1\n int 0x80','mov edi,ebx\n mov eax,60\n syscall')
                r=build(source,'64')
            self.assertEqual(r.returncode,0,f'cursor test case {r.returncode} failed')

if __name__=='__main__':
    unittest.main()
