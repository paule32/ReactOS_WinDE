"""Regression for packed shell bundle and both NASM loader configurations."""
import _repo  # Set up project imports for direct test execution.
import platform
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path
from test_resize_cursor import gas

ROOT = Path(__file__).resolve().parents[1]

class Stage226(unittest.TestCase):
    @unittest.skipUnless(shutil.which('nasm'), 'NASM not installed')
    def test_loader_assembly(self):
        for packed in (False, True):
            for usb in (False, True):
                for iso in (False, True):
                    if usb and iso: continue
                    with self.subTest(packed=packed, usb=usb, iso=iso), tempfile.TemporaryDirectory() as td:
                        out=Path(td)/'loader.bin'
                        flags=['-DSTAGE=30','-DNATIVE28=1','-DSHELL54=1']
                        if packed: flags+=['-DPACK223=1']
                        if usb: flags+=['-DUSB_BOOT68=1']
                        if iso: flags+=['-DSHELL55_ISO_ONLY=1']
                        subprocess.run(['nasm','-f','bin','-w+error=label-redef-late',*flags,'-I',str(ROOT/'src/include')+'/',str(ROOT/'src/loader.asm'),'-o',str(out)],check=True)
                        self.assertEqual(out.stat().st_size,8192)

    @unittest.skipUnless(platform.system()=='Linux' and platform.machine()=='x86_64' and shutil.which('gcc'),'translated x86 host test')
    def test_bundle_header_instructions(self):
        loader=(ROOT/'src/loader.asm').read_text()
        self.assertIn('call load_shell54\n jc menu_shell54_error',loader)
        fragment=loader.split('load_shell54:',1)[1].split(' cmp dword [es:0],',1)[1].split(' add eax,511',1)[0]
        fragment='cmp dword [es:0],'+fragment
        import re
        fragment=re.sub(r'\[es:(\d+)\]',r'[rdi+\1]',fragment)
        asm='.intel_syntax noprefix\n.equ SHELL54_MAX,131072\n.text\n.global check_header\n'+gas('check_header:\n'+fragment+'\n mov eax,1\n ret\n.bad:\n xor eax,eax\n ret')+'\n.section .note.GNU-stack,"",@progbits\n'
        c=r'''
#include <assert.h>
#include <stdint.h>
extern int check_header(uint32_t *);
int main(void){
    uint32_t h[]={0x34354853,84076,4};
    assert(check_header(h));
    h[2]=3;assert(check_header(h));
    for(unsigned n=0;n<6;n++){
        h[2]=n;h[1]=84076;assert(check_header(h)==(n==3||n==4));
    }
    for(unsigned n=3;n<=4;n++){
        h[2]=n;h[1]=12+24*n-1;assert(!check_header(h));
        h[1]++;assert(check_header(h));
        h[1]=131072;assert(check_header(h));h[1]++;assert(!check_header(h));
    }
    h[0]=0;h[1]=84076;assert(!check_header(h));return 0;
}
'''
        with tempfile.TemporaryDirectory() as td:
            p=Path(td);(p/'header.S').write_text(asm);(p/'header.c').write_text(c)
            subprocess.run(['gcc','-O2','-Wall','-Wextra','-Werror',str(p/'header.S'),str(p/'header.c'),'-o',str(p/'check')],check=True)
            subprocess.run([str(p/'check')],check=True)
