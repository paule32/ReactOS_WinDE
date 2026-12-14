#define main font59_existing_main
#include "vga_font59_host.c"
#undef main
#include "../kernel/userland/boot/vga_display211.h"
int main(void){
    assert(font59_existing_main()==0);
    for(unsigned map=0;map<64;map++){
        vga_display211 s={0};reset(map,16);bad_off=0xffffffffu;
        crt[0]=95;crt[1]=79;crt[2]=80;crt[3]=0x82;crt[4]=85;crt[5]=0x81;crt[6]=0xbf;crt[7]=0x1f;crt[0x10]=0x9c;crt[0x11]=0x8e;crt[0x12]=0x8f;crt[0x13]=40;crt[0x14]=31;crt[0x15]=0x96;crt[0x16]=0xb9;
        ul8 saved[256];memcpy(saved,crt,sizeof saved);ul8 oldmisc=misc;
        for(unsigned from=0;from<7;from++)for(unsigned to=0;to<7;to++){
            assert(vga_mode213(&s,from));assert(vga_mode213(&s,to));
            ul16 frame[]={1, 'D', 'o', 'W', 'i', 'T', 'h', 0x1e44,0x1757};
            assert(display_cell248(&s.bold, frame[1]) == 0x1f44); /* unmodified font */
            prepare248(&s.bold,frame,9);
            assert(s.bold.banks && s.bold.slot[0]!=1);
            for(unsigned k=1;k<=6;k++){
                ul16 word=display_cell248(&s.bold,frame[k]);
                assert((word>>8)==0x1f);
                for(unsigned j=0;j<s.bold.height;j++){
                    ul8 bits=plane[s.bold.base[0]+frame[k]*32u+j];
                    assert(plane[s.bold.base[0]+(word&255)*32u+j]==(ul8)(bits|(bits>>1)));
                }
            }
            assert(display_cell248(&s.bold,frame[7])==0x1e44);
            assert(display_cell248(&s.bold,frame[8])==0x1757);
            prepare248(&s.bold,frame+7,2);
            assert(!s.bold.banks);
            unsigned cols=crt[1]+1u,rows=(1u+crt[0x12]+((crt[7]&2u)<<7)+((crt[7]&0x40u)<<3))/((crt[9]&31u)+1u);
            assert(cols==display213_cols(to)&&rows==display213_rows(to));assert(crt[0x13]*2u==cols);assert((seq[1]&1u)==(to>=3));
        }
        assert(vga_mode213(&s,0));assert(!memcmp(crt,saved,sizeof saved)&&!memcmp(plane,original,sizeof plane)&&misc==oldmisc);
        assert(!vga_mode213(&s,7));
        crt[0x13]=41;assert(!vga_mode213(&s,6));assert(!s.active&&!s.wide213&&!s.crop213&&crt[1]==79&&crt[9]==15);
    }
    puts("Stage213: 3136 VGA mode transitions; pitch, geometry, font restore and fallback OK");return 0;
}
