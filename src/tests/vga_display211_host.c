#define main font59_existing_main
#include "vga_font59_host.c"
#undef main
#include "../kernel/userland/boot/vga_display211.h"
int main(void){
    assert(font59_existing_main()==0);bad_off=0xffffffffu;
    for(unsigned map=0;map<64;map++){
        vga_display211 s={0};reset(map,16);crt[1]=79;crt[7]=2;crt[0x12]=143;crt[0x14]=31;
        assert(vga_set211(&s,1)&&s.active&&crt[9]==7&&crt[0x14]==7);
        assert(!irq_off&&ci==5&&si==9&&gi==7&&seq[2]==3&&gc[6]==14);
        for(unsigned b=0;b<s.banks;b++)for(unsigned c=0;c<256;c++)for(unsigned j=0;j<8;j++){
            unsigned off=s.base[b]+c*32u;
            assert(plane[off+j]==font214_byte(c,j));
        }
        assert(vga_set211(&s,1));assert(vga_set211(&s,0)&&!s.active&&crt[9]==15&&crt[0x14]==31);
        assert(!memcmp(plane,original,sizeof plane));unchanged_regs(map,16);
    }
    vga_display211 s={0};reset(0,16);assert(!vga_set211(&s,1));assert(!memcmp(plane,original,sizeof plane));
    reset(0,16);crt[1]=79;crt[7]=2;crt[0x12]=143;bad_off=0;assert(!vga_set211(&s,1));assert(!memcmp(plane,original,sizeof plane));
    for(unsigned map=0;map<64;map++){
        vga_display211 t={0};reset(map,16);bad_off=0xffffffffu;
        crt[1]=79;crt[6]=0xbf;crt[7]=0x1f;crt[0x10]=0x9c;crt[0x11]=0x8e;crt[0x12]=0x8f;crt[0x14]=31;crt[0x15]=0x96;crt[0x16]=0xb9;
        ul8 saved[256];memcpy(saved,crt,sizeof saved);ul8 oldmisc=misc;
        assert(vga_rows212(&t,60)&&t.active&&t.lines480_212&&crt[9]==7&&crt[0x12]==0xdf&&crt[7]==0x3e&&misc==0xe7);
        assert(vga_rows212(&t,60));assert(vga_rows212(&t,50)&&!t.lines480_212&&crt[0x12]==0x8f&&misc==oldmisc);
        assert(vga_rows212(&t,60));assert(vga_rows212(&t,25)&&!t.active&&!t.lines480_212);
        assert(!memcmp(crt,saved,sizeof saved)&&!memcmp(plane,original,sizeof plane)&&misc==oldmisc);
        unchanged_regs(map,16);
    }
    vga_display211 t={0};reset(0,16);bad_off=0xffffffffu;
    crt[1]=79;crt[7]=2;crt[0x12]=143;misc=0x66; /* not a colour CRTC */
    assert(!vga_rows212(&t,60)&&!t.active&&!t.lines480_212&&crt[9]==15);
    assert(!memcmp(plane,original,sizeof plane));
    puts("Stage212 VGA: 64 bank maps, 25/50/60 transitions and exact timing restore OK");
    puts("Stage211 VGA: 64 bank maps, 8/16 scanline switch, readback failure, original glyph restoration OK");return 0;
}
