#include "native.h"
/* Explicit primary/secondary, master/slave selection. Ring 0 only, serialized by caller. */
static void out8(u16 p,u8 v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static u8 in8(u16 p){u8 v;__asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
static void out16(u16 p,u16 v){__asm__ volatile("outw %0,%1"::"a"(v),"Nd"(p));}
static u16 in16(u16 p){u16 v;__asm__ volatile("inw %1,%0":"=a"(v):"Nd"(p));return v;}
static void delay(ata_disk*d){for(int i=0;i<4;i++)(void)in8(d->ctrl);}
static int wait(ata_disk*d,int data){for(u32 i=0;i<1000000;i++){u8 s=in8(d->io+7);if(!s||s==255)return -1;if(s&128)continue;if(s&33)return -1;if(data?(s&8):(!(s&8)&&(s&64)))return 0;}return -1;}
static int select_disk(ata_disk*d,u32 l){out8(d->io+6,(u8)(0xe0|(d->slave?16:0)|(l>>24)));delay(d);return wait(d,0);}
int ata_pio_identify(ata_disk*d){u16 w[256];d->sectors=0;out8(d->ctrl,2);if(select_disk(d,0))return -1;for(int i=2;i<=5;i++)out8(d->io+i,0);out8(d->io+7,0xec);delay(d);if(wait(d,1))return -1;for(int i=0;i<256;i++)w[i]=in16(d->io);if(wait(d,0)||!(w[49]&512))return -1;d->sectors=(u32)w[60]|(u32)w[61]<<16;if(d->sectors>0x10000000)d->sectors=0x10000000;return d->sectors?0:-1;}
int ata_pio_flush(ata_disk*d){if(!d->sectors||select_disk(d,0))return -1;out8(d->io+7,0xe7);delay(d);return wait(d,0);}
static int io_sector(ata_disk*d,u32 l,void*buf,int wr){u8*p=buf;if(l>=d->sectors||(wr&&!d->writable)||select_disk(d,l))return -1;out8(d->io+2,1);out8(d->io+3,(u8)l);out8(d->io+4,(u8)(l>>8));out8(d->io+5,(u8)(l>>16));out8(d->io+7,wr?0x30:0x20);delay(d);if(wait(d,1))return -1;for(u32 i=0;i<512;i+=2){if(wr)out16(d->io,(u16)(p[i]|(u16)p[i+1]<<8));else{u16 w=in16(d->io);p[i]=(u8)w;p[i+1]=(u8)(w>>8);}}delay(d);if(wait(d,0))return -1;return wr?ata_pio_flush(d):0;}
int ata_pio_read(void*d,u32 l,void*b){return io_sector(d,l,b,0);}
int ata_pio_write(void*d,u32 l,void*b){return io_sector(d,l,b,1);}
