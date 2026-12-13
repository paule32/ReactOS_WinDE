/* Exercise the exact supervisor VGA handoff against a register mock. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint8_t ul8;
typedef uint16_t ul16;
static ul8 seq[5],crt[25],gc[9],attr[21],misc,si,ci,gi,ai,flip;
static ul16 dispi[10],fb[800*600];
static int reject;
static unsigned writes;
static ul8 in8(ul16 port){
    switch(port){
    case 0x3cc:return misc;
    case 0x3c4:return si;
    case 0x3d4:return ci;
    case 0x3ce:return gi;
    case 0x3da:flip=0;return 0;
    case 0x3c1:return attr[ai];
    default:assert(0);return 0;
    }
}
static void out8(ul16 port,ul8 v){
    switch(port){
    case 0x3c2:misc=v;break;
    case 0x3c4:si=v;break;
    case 0x3d4:ci=v;break;
    case 0x3ce:gi=v;break;
    case 0x3c0:if(!flip)ai=v&31;else attr[ai]=v;flip^=1;break;
    default:assert(0);
    }
}
static ul8 font59_get(ul16 p,ul8 i){out8(p,i);return p==0x3c4?seq[i]:p==0x3d4?crt[i]:gc[i];}
static void font59_put(ul16 p,ul8 i,ul8 v){out8(p,i);if(p==0x3c4)seq[i]=v;else if(p==0x3ce)gc[i]=v;else if(i>7||!(crt[0x11]&128))crt[i]=v;}
static ul16 dispi_get219(ul16 i){return dispi[i];}
static void dispi_put219(ul16 i,ul16 v){
    writes++;dispi[i]=v;
    if(i==4&&(v&1)){
        memset(seq,0x55,sizeof seq);memset(crt,0x55,sizeof crt);memset(gc,0x55,sizeof gc);memset(attr,0x55,sizeof attr);
        dispi[7]=reject?0:600;
    }
}
#include "../kernel/userland/boot/vga_graph219.h"
static void init(unsigned cols,unsigned rows){
    memset(dispi,0,sizeof dispi);dispi[0]=0xb0c5;
    for(unsigned i=0;i<5;i++)seq[i]=(ul8)(i+1);
    for(unsigned i=0;i<25;i++)crt[i]=(ul8)(i+9);
    for(unsigned i=0;i<9;i++)gc[i]=(ul8)(i+17);
    for(unsigned i=0;i<21;i++)attr[i]=(ul8)(i+2);
    crt[1]=(ul8)(cols-1);crt[9]=(ul8)(rows==25?15:7);crt[0x11]|=128;crt[0x13]=(ul8)(cols/2);
    misc=0x67;si=1;ci=9;gi=6;ai=0;flip=0;writes=0;
    for(unsigned i=0;i<800*600;i++)fb[i]=0x4321;
}
int main(void){
    const unsigned cols[]={80,80,80,132,132,132,132},rows[]={25,50,60,25,43,50,60};
    for(unsigned k=0;k<7;k++){
        init(cols[k],rows[k]);reject=1;
        ul8 s[5],c[25],g[9],a[21];memcpy(s,seq,5);memcpy(c,crt,25);memcpy(g,gc,9);memcpy(a,attr,21);
        assert(!vga_graph_start219(fb));assert(!(dispi[4]&1));
        assert(!memcmp(s,seq,5)&&!memcmp(c,crt,25)&&!memcmp(g,gc,9)&&!memcmp(a,attr,21));
        assert(si==1&&ci==9&&gi==6&&misc==0x67);
        for(unsigned i=0;i<800*600;i++)assert(fb[i]==0x4321);
        init(cols[k],rows[k]);reject=0;
        assert(vga_graph_start219(fb));assert(dispi[1]==800&&dispi[2]==600&&dispi[3]==16&&dispi[4]==0xc1&&dispi[6]==800);
        assert(gc[6]&1);assert(!(seq[1]&32));assert(attr[16]&1);
        for(unsigned i=0;i<800*600;i++)assert(fb[i]==0);
        assert(!vga_graph_start219(fb));
    }
    init(80,25);dispi[0]=0;assert(!vga_graph_start219(fb)&&writes==0);
    puts("Stage219: seven native text modes, RGB565 activation, full framebuffer clear, unsupported adapter and register rollback OK");
    return 0;
}
