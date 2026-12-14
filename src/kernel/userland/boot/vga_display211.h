#include "../../../userland/shell32/display213.h"
#include "vga_bold248.h"
/* Standard VGA 80x25/80x50 on the existing 400-scanline colour text mode.
 * No BIOS calls in protected mode. Preserve both selected VGA font banks. */
typedef struct {
    bold248 bold;
    ul8 font[2][256][16];
    ul32 base[2];
    ul8 maxscan,underline;
    unsigned banks,active;
    ul8 timing212[7],misc212;
    unsigned lines480_212;
    unsigned mode213,wide213,crop213;
    ul8 horiz213[7], protect213, cropreg213[3], clock214;
} vga_display211;
/* Real BIOS 8x8 glyph bytes captured by the real-mode loader. */
#ifdef REDE_FONT59_HOST
static int font214_available(void){return 1;}
static ul8 font214_byte(unsigned c,unsigned j){return (ul8)(c*13u+j*17u+0x5au);}
#else
static int font214_available(void){return *(const volatile ul32*)0x47fcu==0x38384652u;}
static ul8 font214_byte(unsigned c,unsigned j){return ((const volatile ul8*)0x4800u)[c*8u+j];}
#endif
static int vga_set211(vga_display211 *s,int high)
{
    if (!!s->active==!!high) return 1;
    ul32 irq=font59_irq_save();
    ul8 ci=in8(0x3d4),si=in8(0x3c4),gi=in8(0x3ce);
    if(high){
        ul8 overflow=font59_get(0x3d4,7), scan=font59_get(0x3d4,9), map=font59_get(0x3c4,3);
        unsigned lines=font59_get(0x3d4,0x12)|((overflow&2u)<<7)|((overflow&0x40u)<<3);
        if(!font214_available() || lines!=399 || (scan&0x9fu)!=15 || font59_get(0x3d4,1)!=79 ||
            (map&0xc0u) || (font59_get(0x3ce,6)&13u)!=12u){
            out8(0x3d4,ci);out8(0x3c4,si);out8(0x3ce,gi);font59_irq_restore(irq);return 0;
        }
        s->maxscan=scan;s->underline=font59_get(0x3d4,0x14);
        s->base[0]=font59_base(((map>>2)&3u)|((map>>3)&4u));
        s->base[1]=font59_base((map&3u)|((map>>2)&4u));
        s->banks=s->base[0]==s->base[1]?1u:2u;
    }
    font59_regs r;font59_enter(&r);
    if(high){
        /* Preserve original font banks; install the separate native ROM glyphs. */
        for(unsigned b=0;b<s->banks;b++)for(unsigned c=0;c<256;c++)for(unsigned j=0;j<16;j++)
            s->font[b][c][j]=font59_read(s->base[b]+c*32u+j);
        for(unsigned b=0;b<s->banks;b++)for(unsigned c=0;c<256;c++)for(unsigned j=0;j<8;j++)
            font59_write(s->base[b]+c*32u+j,font214_byte(c,j));
        int ok=1;
        for(unsigned b=0;b<s->banks;b++)for(unsigned c=0;c<256;c++)for(unsigned j=0;j<8;j++)
            if(font59_read(s->base[b]+c*32u+j)!=font214_byte(c,j))ok=0;
        if(!ok){
            for(unsigned b=0;b<s->banks;b++)for(unsigned c=0;c<256;c++)for(unsigned j=0;j<16;j++)
                font59_write(s->base[b]+c*32u+j,s->font[b][c][j]);
            font59_leave(&r);out8(0x3d4,ci);out8(0x3c4,si);out8(0x3ce,gi);font59_irq_restore(irq);return 0;
        }
    }else{
        for(unsigned b=0;b<s->banks;b++)for(unsigned c=0;c<256;c++)for(unsigned j=0;j<16;j++)
            font59_write(s->base[b]+c*32u+j,s->font[b][c][j]);
    }
    font59_leave(&r);
    font59_put(0x3d4,9,high?(ul8)((s->maxscan&0xe0u)|7u):s->maxscan);
    font59_put(0x3d4,0x14,high?(ul8)((s->underline&0xe0u)|7u):s->underline);
    out8(0x3d4,ci);out8(0x3c4,si);out8(0x3ce,gi);
    s->active=!!high;font59_irq_restore(irq);return 1;
}

/* 480-line VGA timing for 80x60 (VBE 108h geometry, not a BIOS call).
 * Keep horizontal timing, character width, memory mapping and font banks.
 * Restore the exact previous vertical timing when leaving this geometry. */
static void vga_write_timing212(const ul8 *values, ul8 misc)
{
    static const ul8 indices[]={6,7,0x10,0x12,0x15,0x16,0x11};
    ul8 clock=font59_get(0x3c4,1);
    font59_put(0x3c4,1,(ul8)(clock|0x20u));
    font59_put(0x3d4,0x11,(ul8)(values[6]&0x7fu));
    for(unsigned i=0;i<6;i++)font59_put(0x3d4,indices[i],values[i]);
    font59_put(0x3d4,0x11,values[6]);
    out8(0x3c2,misc);
    font59_put(0x3c4,1,clock);
}
static int vga_timing212(vga_display211 *s,int high)
{
    static const ul8 indices[]={6,7,0x10,0x12,0x15,0x16,0x11};
    if(!!s->lines480_212==!!high)return 1;
    ul32 irq=font59_irq_save();
    ul8 ci=in8(0x3d4),si=in8(0x3c4);
    int ok=1;
    if(high){
        /* Only convert a verified 400-line, 80-column colour VGA mode. */
        ul8 ov=font59_get(0x3d4,7), scan=font59_get(0x3d4,9), misc=in8(0x3cc);
        unsigned end=font59_get(0x3d4,0x12)|((ov&2u)<<7)|((ov&0x40u)<<3);
        if(end!=399 || font59_get(0x3d4,1)!=79 || (scan&0xbfu)!=7 || !(misc&1u))ok=0;
        if(ok){
            for(unsigned i=0;i<7;i++)s->timing212[i]=font59_get(0x3d4,indices[i]);
            s->misc212=misc;
            /* 525 total scanlines, 480 visible; standard VGA vertical sync. */
            ul8 target[]={0x0b,0x3e,0xea,0xdf,0xe7,0x04,0x8c};
            target[1]=(ul8)((target[1]&~0x10u)|(ov&0x10u));
            target[6]=(ul8)((target[6]&0x0fu)|(s->timing212[6]&0xf0u));
            ul8 newmisc=(ul8)((misc&0x0du)|0xe2u);
            vga_write_timing212(target,newmisc);
            for(unsigned i=0;i<7;i++)if(font59_get(0x3d4,indices[i])!=target[i])ok=0;
            if(in8(0x3cc)!=newmisc)ok=0;
            if(!ok)vga_write_timing212(s->timing212,s->misc212);
        }
    }else{
        vga_write_timing212(s->timing212,s->misc212);
    }
    if(ok)s->lines480_212=!!high;
    out8(0x3d4,ci);out8(0x3c4,si);font59_irq_restore(irq);
    return ok;
}
static int vga_rows212(vga_display211 *s,unsigned rows)
{
    if(rows!=25&&rows!=50&&rows!=60)return 0;
    if(rows==60){
        if(!vga_set211(s,1))return 0;
        if(vga_timing212(s,1))return 1;
        /* Safe fallback; shell will redraw the original 25-line desktop. */
        (void)vga_set211(s,0);return 0;
    }
    if(!vga_timing212(s,0))return 0;
    return vga_set211(s,rows==50);
}

/* QEMU VGA geometry, not a BIOS VBE mode-set. No monitor timing guarantee
 * for physical hardware. Save and restore all changed geometry registers. */
static void vga_horizontal_write213(const ul8 *v,ul8 protect,ul8 newclock){
    ul8 clock=font59_get(0x3c4,1);
    font59_put(0x3c4,1,(ul8)(clock|0x20u));
    font59_put(0x3d4,0x11,(ul8)(protect&0x7fu));
    for(unsigned i=0;i<6;i++)font59_put(0x3d4,(ul8)i,v[i]);
    font59_put(0x3d4,0x13,v[6]);
    font59_put(0x3d4,0x11,protect);
    font59_put(0x3c4,1,newclock);
}
static int vga_wide213(vga_display211 *s,int on){
    if(!!s->wide213==!!on)return 1;
    ul32 irq=font59_irq_save();ul8 ci=in8(0x3d4),si=in8(0x3c4);int ok=1;
    if(on){
        if(font59_get(0x3d4,1)!=79||font59_get(0x3d4,0x13)!=40||!(in8(0x3cc)&1u))ok=0;
        if(ok){
            for(unsigned i=0;i<6;i++)s->horiz213[i]=font59_get(0x3d4,(ul8)i);
            s->horiz213[6]=font59_get(0x3d4,0x13);s->protect213=font59_get(0x3d4,0x11);s->clock214=font59_get(0x3c4,1);
            const ul8 target[]={155,131,132,0x9f,140,0x17,66};
            vga_horizontal_write213(target,s->protect213,(ul8)(s->clock214|1u));
            for(unsigned i=0;i<6;i++)if(font59_get(0x3d4,(ul8)i)!=target[i])ok=0;
            if(font59_get(0x3d4,0x13)!=66||!(font59_get(0x3c4,1)&1u))ok=0;
            if(!ok)vga_horizontal_write213(s->horiz213,s->protect213,s->clock214);
        }
    }else vga_horizontal_write213(s->horiz213,s->protect213,s->clock214);
    if(ok)s->wide213=!!on;
    out8(0x3d4,ci);out8(0x3c4,si);font59_irq_restore(irq);return ok;
}
static int vga_crop213(vga_display211 *s,int on){
    if(!!s->crop213==!!on)return 1;
    ul32 irq=font59_irq_save();ul8 ci=in8(0x3d4),protect=font59_get(0x3d4,0x11);int ok=1;
    font59_put(0x3d4,0x11,(ul8)(protect&0x7fu));
    if(on){
        s->cropreg213[0]=font59_get(0x3d4,7);s->cropreg213[1]=font59_get(0x3d4,0x12);s->cropreg213[2]=font59_get(0x3d4,0x15);
        ul8 ov=(ul8)((s->cropreg213[0]&~0x42u)|2u);
        font59_put(0x3d4,7,ov);font59_put(0x3d4,0x12,87);font59_put(0x3d4,0x15,88);
        if(font59_get(0x3d4,7)!=ov||font59_get(0x3d4,0x12)!=87||font59_get(0x3d4,0x15)!=88)ok=0;
    }
    if(!on||!ok){font59_put(0x3d4,7,s->cropreg213[0]);font59_put(0x3d4,0x12,s->cropreg213[1]);font59_put(0x3d4,0x15,s->cropreg213[2]);}
    font59_put(0x3d4,0x11,protect);if(ok)s->crop213=!!on;
    out8(0x3d4,ci);font59_irq_restore(irq);return ok;
}
static inline int vga_mode213(vga_display211 *s,unsigned mode){
    if(mode>=DISPLAY213_COUNT)return 0;
    if(s->mode213==mode)return 1;
    restore248(&s->bold);
    if(!vga_wide213(s,0)||!vga_crop213(s,0)||!vga_rows212(s,25))return 0;
    s->mode213=0;
    unsigned rows=display213_rows(mode);
    if(!vga_rows212(s,rows==43?50:rows))return 0;
    if((rows==43&&!vga_crop213(s,1))||(mode>=3&&!vga_wide213(s,1))){
        (void)vga_wide213(s,0);(void)vga_crop213(s,0);(void)vga_rows212(s,25);return 0;
    }
    s->mode213=mode;return 1;
}
