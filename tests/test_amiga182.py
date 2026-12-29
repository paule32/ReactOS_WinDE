"""Stage 182: bounded shell scrolling, cursor-only context menu and OFS gauge."""
import _repo  # Set up project imports for direct test execution.
import ctypes as C
import unittest
import test_amiga179 as prev
from test_retro30 import W,H


class Workbench182(prev.Shell179):
    def equal_full(self):
        scene=C.string_at(self.scene,W*H*2)
        fb=C.string_at(self.fb,self.stride*H*2)
        self.lib.repaint()
        self.assertEqual(scene,C.string_at(self.scene,W*H*2))
        self.assertEqual(fb,C.string_at(self.fb,self.stride*H*2))
        self.guards()

    def test_context_cursor_only_and_submenu(self):
        self.open_shell();self.command(b'format test.adf');self.lib.result(1)
        self.click(575,80,100);self.click(575,80,110);self.lib.result(1)
        n=next(n for n in range(16) if self.lib.state(n,6)==16)
        x,y,w,h=[self.lib.state(n,i) for i in range(4)]
        cx,cy=x+30,y+h-50
        self.assertEqual(self.move(cx,cy,2,200),4);self.equal_full()
        self.assertEqual(self.move(cx,cy,0,201),0)
        original=C.string_at(self.scene,W*H*2)
        for i in range(150):
            self.assertEqual(self.move(cx+20+(i%70),cy+10+(i%50),0,202+i),0)
        self.assertEqual(original,C.string_at(self.scene,W*H*2));self.equal_full()
        self.assertEqual(self.move(cx+30,cy+128,1,400),4);self.equal_full()
        self.assertEqual(self.move(cx+30,cy+128,0,401),0)
        self.assertEqual(self.move(cx+235,cy+128,1,402),1);self.equal_full()

    def test_wheel_and_thumb_partial_pixels_and_retained_text(self):
        self.open_shell();n=self.lib.slot()
        for i in range(32):self.command(b'echo '+str(i).encode()+b' '+b'x'*190)
        self.type(b'unsent draft');count=self.lib.count()
        lines=[self.lib.line(i) for i in range(count)]
        x,y,w,h=[self.lib.state(n,i) for i in range(4)]
        self.move(x+40,y+45,0,100);old=self.lib.state(n,5)
        self.assertGreater(old,0);self.assertEqual(self.lib.wheel179(1),3)
        self.assertEqual(self.lib.state(n,5),old-48);self.equal_full()
        self.assertEqual(self.lib.wheel179(-1),3);self.equal_full()
        view=h-45;length=h-84;maximum=self.lib.rows()*16+4-view
        thumb=max(8,min(length-1,length*view//(view+maximum)))
        pos=y+42+(length-thumb)*self.lib.state(n,5)//maximum+thumb//2
        self.assertEqual(self.move(x+w-12,pos,1,200),3)
        for i in range(100):
            dest=y+42+thumb//2 if i%2==0 else y+42+length-thumb//2-1
            self.assertEqual(self.move(x+w-12,dest,1,201+i),3)
            if i%10==0:self.equal_full()
        self.move(self.mx,self.my,0,400);self.equal_full()
        self.assertEqual(self.lib.count(),count)
        self.assertEqual([self.lib.line(i) for i in range(count)],lines)
        self.assertEqual(self.lib.input(),b'unsent draft')

    def test_ps2_amiga_wheel_probe_wiring(self):
        from test_retro30 import ROOT
        source=(ROOT/'src/drivers/input/ps2.asm').read_text()
        self.assertIn('cmp dword [BI+BI_TARGET],BOOT_TARGET_AMIGA\n je .probe_wheel153',source)
        self.assertIn('call ps2_wheel_probe',source)

    def test_verified_usb_wheel_layout(self):
        # Conventional HID mouse: 3 button bits + padding, relative X/Y/Wheel.
        desc=bytes.fromhex('05 01 09 02 A1 01 09 01 A1 00 05 09 19 01 29 03 15 00 25 01 95 03 75 01 81 02 95 01 75 05 81 03 05 01 09 30 09 31 09 38 15 81 25 7F 75 08 95 03 81 06 C0 C0')
        check=self.lib.hid_mouse_wheel_layout182;check.argtypes=[C.c_void_p,C.c_uint32]
        self.assertEqual(check(desc,len(desc)),1)
        for bad in (desc[:-5],desc.replace(b'\x09\x38',b'\x09\x32'),desc.replace(b'\x81\x06',b'\x81\x02'),b'\x85\x01'+desc,desc.replace(b'\x15\x81',b'\x15\x00')):
            self.assertEqual(check(bad,len(bad)),0)
        # Descriptor may split wheel into a separate Input item.
        split=desc.replace(bytes.fromhex('09 30 09 31 09 38 15 81 25 7F 75 08 95 03 81 06'),bytes.fromhex('09 30 09 31 15 81 25 7F 75 08 95 02 81 06 09 38 95 01 81 06'))
        self.assertEqual(check(split,len(split)),1)
        config=bytes.fromhex('09 02 22 00 01 01 00 80 32 09 04 00 00 01 03 01 02 00 09 21 11 01 00 01 22')+len(desc).to_bytes(2,'little')+bytes.fromhex('07 05 81 03 04 00 0A')
        locate=self.lib.hid_mouse_descriptor_length182;locate.argtypes=[C.c_void_p,C.c_uint32,C.c_uint8]
        self.assertEqual(locate(config,len(config),0),len(desc));self.assertEqual(locate(config,len(config),1),0)


if __name__=='__main__':unittest.main()
