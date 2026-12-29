"""Stage 155: execute the actual desktop instructions in an x86 host harness.
GNU as checks the instruction subset; the x86-64 bridge preserves 32-bit
registers and four-byte explicit stack slots. BIOS, IRQs, VESA and the
full NASM kernel are not emulated. Pixel output is the real RGB565 painter.
"""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform
import re
import shutil
import subprocess
import tempfile
import unittest
from test_compositor import constants
from tools.build_start_icons155 import NAMES, generate, pixels

ROOT = Path(__file__).resolve().parents[1]
WM = ROOT/'src/kernel/wm'


def between(s, a, b):
    return s[s.index(a):s.index(b)]


def stage30(source, shell=False):
    out, stack, active = [], [], True
    for raw in source.splitlines():
        line=raw.strip()
        m=re.fullmatch(r'%(if|elif) STAGE >= (\d+)',line)
        if m:
            yes=30>=int(m[2])
            if m[1]=='if':
                stack.append((active,yes));active=active and yes
            else:
                parent,taken=stack[-1];active=parent and not taken and yes
                stack[-1]=(parent,taken or yes)
        elif line=='%ifdef RDP_TRAY280':
            # This host bridge does not load the supervisor or the RDP tray.
            # Both real tray profiles are exercised in QEMU by test_stage279.
            stack.append((active,False));active=False
        elif line=='%ifdef SHELL54':
            stack.append((active,shell));active=active and shell
        elif line=='%ifndef SHELL54':
            stack.append((active,not shell));active=active and not shell
        elif line=='%else':
            parent,taken=stack[-1];active=parent and not taken;stack[-1]=(parent,True)
        elif line=='%endif':active=stack.pop()[0]
        elif active:out.append(raw)
    assert not stack
    return '\n'.join(out)


def clean(line):
    # NASM semicolons inside quoted strings are not comments.
    return re.match(r'''(?:[^;"']|"[^"]*"|'[^']*')*''', line)[0].strip()


def gas155(code):
    """Translate only the selected real instructions and simple directives."""
    lines = []
    for raw in code.splitlines():
        line=clean(raw)
        m=re.fullmatch(r'([.\w]+):\s+(.+)',line)
        if m:lines.extend([m[1]+':',m[2]])
        else:lines.append(line)
    syms = set()
    for line in lines:
        m = re.match(r'^(\w+)(?::|\s+(?:db|dw|dd|times)\b)', line)
        if m:
            syms.add(m[1])
    # External symbols in this particular host boundary/harness.
    syms.update('COMP_MENU_TEXT COMP_UI_ATLAS COMP_ARIAL221 COMP_MOVE_BG COMP_ICON16_157 COMP_ICON32_157 COMP_BRAND157 COMP_DESK COMP_WIN1 COMP_BIG_WIN2 COMP_WIN3 COMP_EXTRA155 wm_windows wm_restore_rects sh_vertical'.split())
    result, scope = [], ''
    for line in lines:
        if not line:
            continue
        m = re.fullmatch(r'(\w+) equ (.*)', line)
        if m:
            result.append(f'.equ {m[1]}, {m[2]}')
            continue
        if line.startswith('align '):
            result.append('.balign '+line.split()[1]); continue
        m = re.fullmatch(r'(?:(\w+) )?times (.+) (db|dw|dd) 0', line)
        if m:
            if m[1]: result.append(m[1]+':')
            result.append(f'.zero ({m[2]})*'+{'db':'1','dw':'2','dd':'4'}[m[3]])
            continue
        m = re.fullmatch(r'(?:(\w+) )?(db|dw|dd) (.*)', line)
        if m:
            if m[1]: result.append(m[1]+':')
            for token in re.findall(r'''"[^"]*"|'[^']*'|[^,]+''',m[3]):
                token=token.strip()
                if token.startswith(('"',"'")):
                    result.append('.ascii '+repr(token[1:-1]).replace("'",'"'))
                else:
                    result.append({'db':'.byte ','dw':'.word ','dd':'.long '}[m[2]]+token)
            continue
        if line.startswith('%'):
            raise ValueError('Unresolved directive '+line)
        label = re.match(r'^([A-Za-z_]\w*):',line)
        if label:
            scope=label[1]
        # Do not touch quoted characters or strings (only local labels in code).
        line=re.sub(r'(?<!\w)\.(\w+)',lambda m: scope+'__'+m[1],line)
        line=re.sub(r'\b(dword|word|byte)\s+(?=\[)',lambda m:m[1].upper()+' PTR ',line)
        line=re.sub(r'(?<=,)\s*([A-Za-z_]\w*(?:[+\-]\d+|[-+]WM_SIZE|\+UI_STYLE|\+2\*UI_STYLE)?)$',
                    lambda m:'OFFSET FLAT:'+m[1] if re.match(r'\w+',m[1])[0] in syms else m[0],line)
        # Preserve pushad's original 4-byte layout (including saved ESP).
        if line=='pushad':
            result.extend(['lea rsp,[rsp-32]']+[f'mov DWORD PTR [rsp+{i*4}],{r}' for i,r in enumerate(('edi','esi','ebp','esp','ebx','edx','ecx','eax'))]);continue
        if line=='popad':
            result.extend([f'mov {r},DWORD PTR [rsp+{i*4}]' for i,r in enumerate(('edi','esi','ebp','esp','ebx','edx','ecx','eax')) if r!='esp']+['lea rsp,[rsp+32]']);continue
        m=re.fullmatch(r'(push|pop) (e(?:ax|bx|cx|dx|si|di|bp)|DWORD PTR \[.*\])',line)
        if m:
            op,v=m.groups();v=v.replace('esp','rsp')
            if op=='push': result.extend([f'mov r8d,{v}','lea rsp,[rsp-4]','mov DWORD PTR [rsp],r8d'])
            else: result.extend(['mov r8d,DWORD PTR [rsp]','lea rsp,[rsp+4]',f'mov {v},r8d'])
            continue
        line=re.sub(r'\besp\b','rsp',line)
        if line.startswith('loop '):
            target=line[5:];done=f'loop_done_{len(result)}'
            result.extend(['lea ecx,[ecx-1]',f'jecxz {done}',f'jmp {target}',done+':'])
        else:result.append(line)
    return '\n'.join([v for v in result if v.startswith('.equ ')]+[v for v in result if not v.startswith('.equ ')])


def source155():
    wnd=(WM/'window.asm').read_text(); z=(WM/'shell30.asm').read_text()
    sh=(WM/'shell28.asm').read_text(); fr=(WM/'frame30.asm').read_text()
    comp=(WM/'compositor.asm').read_text(); gfx=(ROOT/'src/drivers/video/gfx.asm').read_text()
    desktop=(WM/'desktop.asm').read_text()
    ui=(WM/'uifont30.asm').read_text(); menu=(WM/'menubar30.asm').read_text()
    start=(WM/'start155.asm').read_text().replace('%include "starticons155.inc"',(WM/'starticons155.inc').read_text())
    geometry = '\n'.join(line for line in comp.splitlines()
                         if re.match(r'^comp_(?:width259|height259|pitch259|visible_bytes352|work_h352|max_[xy]352) dd ',line))
    geometry += '\nCOMP_BAR times 64000 db 0\ncomp_element_end: ret\n'
    parts=[stage30(wnd),stage30(between(z,'wm_raise:','wm_caption_icon:')),stage30(between(sh,'sh_visible:','sh_background:')),
           between(fr,'WM_EDGE_L equ','wm_frame_press:'),between(fr,'wm_toggle_max:','; EAX desired size'),
           stage30(between(comp,'comp_target:','; Shadow contains')),
           between(desktop,'wm_covered157:','%endif\n; EDI input event'),
           between(comp,'wm_bevel:','; EAX destination X'),
           between(gfx,'gfx_setpixel:','; EAX=x0'),between(gfx,'gfx_textout:','%if STAGE >= 28\n; Alpha mask'),
           between(gfx,'gfx_alpha_mask:','%endif\n\ngfx_base'),stage30(gfx[gfx.index('gfx_font_chars db'):]),
           'UI_STRIDE equ 257\nUI_STYLE equ 95*UI_STRIDE\n'+ui[ui.index('ui_title_text:'):],
           geometry,between(menu,'wm_menu_ink154:','app_menu_owner dd'),(WM/'taskswitch154.asm').read_text(),stage30(start)]
    prefix='.intel_syntax noprefix\n.code64\n.text\n.equ SH_BAR,566\n'
    prefix+=''.join(f'.equ {k},{v}\n' for k,v in constants().items() if k.startswith('WIN95_'))
    # Selected code has writable data embedded amongst the functions (like
    # the flat guest kernel), so mark the test section writable/executable.
    prefix=prefix.replace('.text\n','.section .host155,"awx",@progbits\n')
    return prefix+'\ned_reset158: ret\n'+gas155('\n'.join(parts))+'\n'+(ROOT/'src/tests/desktop155_host.S').read_text()


def run155(render_path=None):
    with tempfile.TemporaryDirectory() as d:
        p=Path(d); (p/'test.s').write_text(source155())
        subprocess.run(['as','--64',str(p/'test.s'),'-o',str(p/'test.o')],check=True)
        subprocess.run(['ld','-m','elf_x86_64',str(p/'test.o'),'-o',str(p/'test')],check=True)
        r=subprocess.run([str(p/'test')],timeout=10,capture_output=True)
        if render_path is not None and r.returncode==0:
            Path(render_path).write_bytes(r.stdout)
        return r


class Desktop155Assets(unittest.TestCase):
    def test_icon_assets(self):
        self.assertEqual(len(NAMES),18)
        self.assertEqual(generate(fallback_only=True),(WM/'starticons155.inc').read_text())
        for name in NAMES:
            data=list(pixels(ROOT/'assets/start155'/f'{name}.bmp'))
            self.assertEqual(len(data),256)
            self.assertIn(0xf81f,data)
            self.assertGreater(len(set(data)),3)

    def test_surface_and_integration(self):
        c=constants()
        self.assertEqual(c['COMP_EXTRA155']+0x100000,c['COMP_ARIAL221'])
        self.assertLessEqual(c['COMP_UI_ATLAS']+73245,c['COMP_EXTRA155'])
        self.assertIn('WM_MAX155 equ 12',(WM/'window.asm').read_text())
        self.assertIn('wm_restore_rects times WM_MAX155*4',(WM/'frame30.asm').read_text())
        self.assertIn('wm_switch_ids154 times WM_MAX155',(WM/'taskswitch154.asm').read_text())
        self.assertIn('cmp esi,WM_MAX155',(WM/'desktop.asm').read_text())
        self.assertIn('%include "start155.asm"',(ROOT/'src/kernel/kernel.asm').read_text())
        self.assertIn('build_start_icons155(root)',(ROOT/'build.py').read_text())


@unittest.skipUnless(platform.system()=='Linux' and platform.machine()=='x86_64' and shutil.which('as') and shutil.which('ld'),'GNU x86-64 tools required')
class Desktop155Instructions(unittest.TestCase):
    def test_real_state_and_raster(self):
        r=run155()
        self.assertEqual(r.returncode,0,f'host case {r.returncode}; stderr {r.stderr!r}')
        self.assertEqual(len(r.stdout),2*800*600*2)

if __name__=='__main__':unittest.main()
