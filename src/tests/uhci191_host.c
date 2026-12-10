/* Register/DMA model: keyboard at root 1, USB hub at root 2, seven HID children.
 * Actual driver enumerates the devices and services the eight QHs. */
#include "../drivers/usb/hid_keyboard.h"
#include "../include/bootinfo.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define BASE 0x190000u
#define END 0x194000u
#define IO 0x1000u
#define ACTIVE (1u<<23)
#define HUB 8
static _Alignas(4096) u8 ram[END];
static u32 pci,frame_base;
static u16 cmd,frame,ports[2],pcicmd;
static struct dev {int address,enabled,configured,protocol,mouse,slow,toggle,available; u8 report[8];} dev[9];
static u8 setup[8]; static unsigned pos; static int control_dev=-1;
static const u8 device[]={18,1,0x10,1,0,0,0,8,0x34,0x12,0x78,0x56,0,1,0,0,0,1};
/* Verified relative wheel descriptor, only mouse 7 supports report protocol. */
static const u8 wheeldesc[]={0x05,1,0x09,2,0xa1,1,0x09,1,0xa1,0,0x05,9,0x19,1,0x29,3,0x15,0,0x25,1,0x95,3,0x75,1,0x81,2,0x95,1,0x75,5,0x81,3,0x05,1,0x09,0x30,0x09,0x31,0x09,0x38,0x15,0x81,0x25,0x7f,0x75,8,0x95,3,0x81,6,0xc0,0xc0};
static const u8 hubdesc[]={9,0x29,8,0,0,1,0,0,0xff};
void *usb_mock_phys(u32 a){assert(a<END);return ram+a;}
static int find(unsigned addr){for(int i=0;i<9;i++)if(dev[i].enabled && dev[i].address==(int)addr)return i;return -1;}
static void config_desc(int i,u8 *b){const u8 c[]={9,2,34,0,1,1,0,0x80,50,9,4,0,0,1,3,1,1,0,9,0x21,0x11,1,0,1,0x22,63,0,7,5,0x81,3,8,0,10};memcpy(b,c,sizeof c);if(i==HUB){b[14]=9;b[15]=0;b[16]=0;}else if(dev[i].mouse){b[16]=2;b[31]=4;if(i==7)b[25]=sizeof wheeldesc;}}
static void transfer(u32 *q){
    if(q[1]&1) return;
    u32 a=q[1]&~15u; assert(a>=BASE+0x1100 && a+16<=END);
    u32 *t=(u32 *)(ram+a);if(!(t[1]&ACTIVE))return;
    u32 token=t[2],pid=token&255,ep=(token>>15)&15,dt=(token>>19)&1,n=((token>>21)+1)&0x7ff;
    int i=find((token>>8)&127); if(i<0){t[1]=(t[1]&~ACTIVE)|(1u<<18);return;}
    struct dev *s=dev+i; assert(!!(t[1]&(1u<<26))==s->slow);assert(n<=8);
    assert(!n || (t[3]>=BASE && t[3]+n<=END));u8 *b=ram+t[3];
    if(ep){assert(ep==1 && s->configured && s->protocol && pid==0x69 && dt==(u32)s->toggle);if(!s->available){t[1]|=1u<<19;return;}n=s->mouse?(s->protocol==2?4:3):8;memcpy(b,s->report,n);s->available=0;s->toggle^=1;}
    else if(pid==0x2d){assert(n==8 && dt==0);memcpy(setup,b,8);pos=0;control_dev=i; if(setup[1]==6 && setup[3]==0x22 && i!=7){t[1]=(t[1]&~ACTIVE)|(1u<<22);return;}}
    else if(n){assert(i==control_dev && (setup[0]&128) && pid==0x69);u8 data[64]={0};unsigned len=0;
        if(setup[1]==6){if(setup[3]==1){memcpy(data,device,sizeof device);if(i==HUB)data[4]=9;len=sizeof device;}else if(setup[3]==2){config_desc(i,data);len=34;}else if(setup[3]==0x22){assert(i==7);memcpy(data,wheeldesc,sizeof wheeldesc);len=sizeof wheeldesc;}else if(setup[3]==0x29){assert(i==HUB);memcpy(data,hubdesc,sizeof hubdesc);len=sizeof hubdesc;}}
        else if(setup[0]==0xa3 && setup[1]==0){assert(i==HUB && setup[4]>=1 && setup[4]<=8);unsigned p=setup[4];if(p<=7){data[0]=1|(dev[p].enabled?2:0);data[1]=dev[p].slow?2:0;}len=4;}
        assert(pos+n<=len);memcpy(b,data+pos,n);pos+=n;
    }else{assert(i==control_dev);if(setup[1]==5)s->address=setup[2];else if(setup[0]==0 && setup[1]==9)s->configured=1;else if(setup[0]==0x21 && setup[1]==11)s->protocol=1+setup[2];else if(setup[0]==0x23 && setup[1]==3 && setup[2]==4){unsigned p=setup[4];assert(p<=7 && p>=1);dev[p].enabled=1;dev[p].address=0;}}
    t[1]=(t[1]&~(ACTIVE|(1u<<19)|0x7ffu))|(n?n-1:0x7ffu);q[1]=t[0];
}
static void tick(void){if(!(cmd&1))return;assert(frame_base==BASE);u32 link=((u32 *)(ram+BASE))[frame&1023];for(int j=0;!(link&1);j++){assert(j<10 && (link&2));u32 *q=(u32 *)(ram+(link&~15u));transfer(q);link=q[0];}}
u16 usb_mock_in16(u16 p){switch(p){case IO:return cmd;case IO+2:tick();return cmd&1?0:0x20;case IO+6:frame=(frame+1)&2047;tick();return frame;case IO+0x10:return ports[0]|1;case IO+0x12:return ports[1]|1;default:return 0;}}
u32 usb_mock_in32(u16 p){if(p==0xcf8)return pci;if(p!=0xcfc)return 0;u32 a=pci&0x7fffffffu;if((a&~255u)!=0x800)return 0xffffffffu;switch(a&255){case 0:return 0x70208086;case 4:return pcicmd;case 8:return 0x0c030001;case 0x20:return IO|1;default:return 0;}}
void usb_mock_out8(u16 p,u8 v){(void)p;(void)v;}
void usb_mock_out16(u16 p,u16 v){switch(p){case 0xcfc:if((pci&255)==4)pcicmd=v;break;case IO:cmd=v&2?0:v;break;case IO+6:frame=v;break;case IO+0x10:case IO+0x12:{unsigned j=(p-IO-0x10)/2;int i=j?HUB:0;ports[j]=(v&4)|(dev[i].slow?0x100:0);dev[i].enabled=!!(v&4);if(v&0x200){dev[i].address=dev[i].configured=dev[i].protocol=0;}break;}default:break;}}
void usb_mock_out32(u16 p,u32 v){if(p==0xcf8)pci=v;else if(p==IO+8)frame_base=v;}
static void run_target(unsigned target){
    memset(ram,0,sizeof ram); memset(dev,0,sizeof dev); memset(ports,0,sizeof ports);
    pci=frame_base=0; cmd=frame=pcicmd=0; control_dev=-1;
    u32 *b=(u32 *)(ram+0x4000);b[0]=REDE_BI_MAGIC;b[1]=REDE_BI_TARGET_SIZE;b[2]=1;b[3]=0x5000;b[10]=target;
    u32 *m=(u32 *)(ram+0x5000);m[0]=0x100000;m[2]=0x100000;m[4]=1;m[5]=1;
    for(int i=0;i<8;i++){dev[i].mouse=i&1;dev[i].slow=i&1;}assert(native_usb_start(0)==0);
    unsigned mask=0;for(int i=0;i<9;i++){assert(dev[i].address>0 && dev[i].configured);assert(!(mask&(1u<<dev[i].address)));mask|=1u<<dev[i].address;if(i!=HUB)assert(dev[i].protocol);}
    hid_event e;assert(native_usb_poll(0,&e)==0);for(int i=0;i<8;i++){dev[i].available=1;if(dev[i].mouse)dev[i].report[1]=(u8)(i+10);else dev[i].report[2]=(u8)(4+i);}
    unsigned mice=0,keys=0;for(unsigned t=1;t<=4;t++)for(int j=0;j<8;j++){int r=native_usb_poll(t,&e);assert(r>=0);if(r==1){if(e.type==2){assert(e.scan>=11 && e.scan<=17);mice|=1u<<(e.scan-10);}else{assert(e.type==1 && e.ascii>='a' && e.ascii<='g');keys|=1u<<(e.ascii-'a');}}}
    assert(mice==0xaa && keys==0x55);
    assert(dev[7].protocol==2 && dev[1].protocol==1);
    /* Wheel-only report on the validated layout. */
    dev[7].report[1]=0;dev[7].report[3]=0xfe;dev[7].available=1;
    int wheel=0;for(unsigned t=5;t<9;t++)if(native_usb_poll(t,&e)==1 && e.type==2 && e.flags==0xfe00)wheel=1;
    assert(wheel);dev[7].report[3]=0;
    /* A NAK on seven endpoints must not starve the eighth. */
    dev[7].available=1;dev[7].report[1]=0xfb;int found=0;for(unsigned t=9;t<13;t++)if(native_usb_poll(t,&e)==1 && e.type==2 && (int32_t)e.scan==-5)found=1;assert(found);
    /* Detaching the direct keyboard leaves all hub children operational. */
    ports[0]=0;dev[0].enabled=0;dev[1].available=1;dev[1].report[1]=0xf9;found=0;
    for(unsigned t=13;t<18;t++)if(native_usb_poll(t,&e)==1 && e.type==2 && (int32_t)e.scan==-7)found=1;
    assert(found && (cmd&1));
    /* Two held buttons on different devices must not release each other. */
    dev[1].report[1]=0;dev[7].report[1]=0;
    dev[1].report[0]=1;dev[1].available=1;
    found=0;for(unsigned t=18;t<22;t++)if(native_usb_poll(t,&e)==1 && e.type==2 && (e.flags&7)==1)found=1;
    assert(found);
    dev[7].report[0]=2;dev[7].available=1;
    found=0;for(unsigned t=22;t<26;t++)if(native_usb_poll(t,&e)==1 && e.type==2 && (e.flags&7)==3)found=1;
    assert(found);
    dev[1].report[0]=0;dev[1].available=1;
    found=0;for(unsigned t=26;t<30;t++)if(native_usb_poll(t,&e)==1 && e.type==2 && (e.flags&7)==2)found=1;
    assert(found);
    dev[7].report[0]=0;dev[7].available=1;
    found=0;for(unsigned t=30;t<34;t++)if(native_usb_poll(t,&e)==1 && e.type==2 && (e.flags&7)==0)found=1;
    assert(found);
    /* Hold a real USB cursor key for >3 seconds, then release it. The
     * controller must never emit a further repeat without a new make. */
    dev[2].report[2]=79;dev[2].available=1;
    int down=0,repeat=0,up=0;
    for(unsigned t=34;t<435;t++)for(int j=0;j<8;j++) {
        if(native_usb_poll(t,&e)==1 && e.type==1 && e.scan==0x4d) {
            assert(!(e.flags&1));if(e.flags&16)repeat++;else down++;
        }
    }
    assert(down==1 && repeat>50);
    dev[2].report[2]=0;dev[2].available=1;
    for(unsigned t=435;t<900;t++)for(int j=0;j<8;j++) {
        if(native_usb_poll(t,&e)==1 && e.type==1 && e.scan==0x4d) {
            assert(!up);if(e.flags&1){assert(!e.ascii);up++;}
        }
    }
    assert(up==1);
    printf("UHCI 192: boot target %u, eight HID endpoints, wheel, buttons and NAK fairness OK\n",target);
}
int main(void){
    for(unsigned target=1;target<=4;target++) run_target(target);
    /* The collector accepts eight boot interfaces in one composite device. */
    u8 cfg[9+8*16]={9,2,sizeof cfg,0,8,1,0,0x80,50};
    for(unsigned j=0;j<8;j++){u8 d[]={9,4,(u8)j,0,1,3,1,(u8)(1+(j&1)),0,7,5,(u8)(0x81+j),3,8,0,10};memcpy(cfg+9+j*16,d,sizeof d);}
    hid_interface desc[8];u8 kind[8];assert(hid_collect_boot191(cfg,sizeof cfg,desc,kind,8)==8);
    for(unsigned j=0;j<8;j++){assert(desc[j].endpoint==j+1 && desc[j].iface==j && kind[j]==1+(j&1));}
    assert(hid_collect_boot191(cfg,sizeof cfg-1,desc,kind,8)==0);
    puts("UHCI 192: eight distinct HID endpoints via two root ports and hub, parallel QHs, keyboard/mouse events and NAK fairness OK");return 0;
}
