#ifndef SID190_H
#define SID190_H
#include <stdint.h>
#define SID190_FIXED 1
#include "../../native/retro/sid_engine190.inc"
/* Bounded PSID subroutine player: documented 6502 opcodes, flat 64K RAM,
 * no ROM, banking, VIC/CIA interrupts or undocumented instructions. */
static uint8_t ram190[65536],a190,x190,y190,p190,sp190;
static uint16_t pc190,play190;
static unsigned sid_hz190,sid_delay190,sid_pos190,sid_frac190,sid_tick190;
#define C190 1u
#define Z190 2u
#define D190 8u
#define V190 64u
#define N190 128u
static unsigned sb190(const uint8_t *p){return ((unsigned)p[0]<<8)|p[1];}
static uint8_t rd190(unsigned a){return ram190[(uint16_t)a];}
static void wr190(unsigned a,uint8_t v){a&=65535;ram190[a]=v;if(a>=0xd400&&a<0xd420){unsigned r=a-0xd400;if(r==4||r==11||r==18){unsigned i=r/7;if((v&1)&&!(sid[r]&1))sid_state[i]=1;else if(!(v&1)&&(sid[r]&1))sid_state[i]=0;}sid[r]=v;}}
static uint8_t fetch190(void){return rd190(pc190++);}
static uint16_t word190(void){unsigned a=fetch190();return (uint16_t)(a|((unsigned)fetch190()<<8));}
static unsigned zpword190(unsigned a){return rd190(a&255)|((unsigned)rd190((a+1)&255)<<8);}
static void push190(unsigned v){wr190(0x100u+sp190--,(uint8_t)v);}
static unsigned pop190(void){return rd190(0x100u+(++sp190));}
static uint8_t nz190(unsigned v){v&=255;p190=(uint8_t)((p190&~(Z190|N190))|(!v?Z190:0)|(v&N190));return (uint8_t)v;}
static void flag190(unsigned bit,int v){if(v)p190|=bit;else p190&=(uint8_t)~bit;}
static void cmp190(unsigned a,unsigned v){flag190(C190,a>=v);(void)nz190(a-v);}
static int adc190(unsigned v,int sub){if(p190&D190)return 0;unsigned b=sub?(v^255):v,t=a190+b+(p190&C190);flag190(V190,((~(a190^b)&(a190^t))&128)!=0);flag190(C190,t>255);a190=nz190(t);return 1;}
static int cpu190_call(unsigned entry,unsigned limit){pc190=(uint16_t)entry;sp190=255;push190(255);push190(255);
    while(limit--){if(!pc190)return sp190==255;unsigned op=fetch190(),mode=(op>>2)&7,group=op>>5,addr=0,v=0,t;
        if((op&3)==1){switch(mode){case 0:addr=zpword190(fetch190()+x190);break;case 1:addr=fetch190();break;case 2:if(group==4)return 0;addr=pc190++;break;case 3:addr=word190();break;case 4:addr=zpword190(fetch190())+y190;break;case 5:addr=(fetch190()+x190)&255;break;case 6:addr=word190()+y190;break;case 7:addr=word190()+x190;break;}v=rd190(addr);
            switch(group){case 0:a190=nz190(a190|v);break;case 1:a190=nz190(a190&v);break;case 2:a190=nz190(a190^v);break;case 3:if(!adc190(v,0))return 0;break;case 4:wr190(addr,a190);break;case 5:a190=nz190(v);break;case 6:cmp190(a190,v);break;case 7:if(!adc190(v,1))return 0;break;}continue;}
        switch(op){case 0x08:push190(p190|0x30);continue;case 0x28:p190=(uint8_t)(pop190()|32);continue;case 0x48:push190(a190);continue;case 0x68:a190=nz190(pop190());continue;case 0x20:addr=word190();t=(uint16_t)(pc190-1);push190(t>>8);push190(t);pc190=(uint16_t)addr;continue;case 0x60:t=pop190();pc190=(uint16_t)((t|(pop190()<<8))+1);continue;case 0x4c:pc190=word190();continue;case 0x6c:addr=word190();pc190=(uint16_t)(rd190(addr)|((unsigned)rd190((addr&0xff00)|((addr+1)&255))<<8));continue;
        case 0x18:p190&=~C190;continue;case 0x38:p190|=C190;continue;case 0x58:p190&=~4u;continue;case 0x78:p190|=4;continue;case 0xb8:p190&=~V190;continue;case 0xd8:p190&=~D190;continue;case 0xf8:p190|=D190;continue;
        case 0x88:y190=nz190(y190-1);continue;case 0xc8:y190=nz190(y190+1);continue;case 0xca:x190=nz190(x190-1);continue;case 0xe8:x190=nz190(x190+1);continue;case 0x8a:a190=nz190(x190);continue;case 0x98:a190=nz190(y190);continue;case 0xaa:x190=nz190(a190);continue;case 0xa8:y190=nz190(a190);continue;case 0xba:x190=nz190(sp190);continue;case 0x9a:sp190=x190;continue;case 0xea:continue;
        case 0x24:case 0x2c:addr=op==0x24?fetch190():word190();v=rd190(addr);flag190(Z190,!(a190&v));p190=(uint8_t)((p190&~(N190|V190))|(v&(N190|V190)));continue;
        case 0x84:case 0x94:case 0x8c:addr=op==0x8c?word190():op==0x94?(fetch190()+x190)&255:fetch190();wr190(addr,y190);continue;
        case 0xa0:case 0xa4:case 0xac:case 0xb4:case 0xbc:addr=op==0xa0?pc190++:op==0xa4?fetch190():op==0xac?word190():op==0xb4?(fetch190()+x190)&255:word190()+x190;y190=nz190(rd190(addr));continue;
        case 0xc0:case 0xc4:case 0xcc:case 0xe0:case 0xe4:case 0xec:addr=mode==0?pc190++:mode==1?fetch190():word190();cmp190(op&32?x190:y190,rd190(addr));continue;default:break;}
        if((op&31)==16){int8_t d=(int8_t)fetch190();unsigned bit=group<2?N190:group<4?V190:group<6?C190:Z190;if(!!(p190&bit)==(int)(group&1))pc190=(uint16_t)(pc190+d);continue;}
        if((op&3)==2){if(mode==0&&group==5)addr=pc190++;else if(mode==1)addr=fetch190();else if(mode==2&&group<4)v=a190;else if(mode==3)addr=word190();else if(mode==5)addr=(fetch190()+((group==4||group==5)?y190:x190))&255;else if(mode==7&&group!=4)addr=word190()+(group==5?y190:x190);else return 0;
            if(mode!=2)v=rd190(addr);
            if(group==4){wr190(addr,x190);continue;}if(group==5){x190=nz190(v);continue;}t=p190&C190;
            switch(group){case 0:flag190(C190,v&128);v<<=1;break;case 1:flag190(C190,v&128);v=(v<<1)|t;break;case 2:flag190(C190,v&1);v>>=1;break;case 3:flag190(C190,v&1);v=(v>>1)|(t<<7);break;case 6:v--;break;case 7:v++;break;default:return 0;}v=nz190(v);if(mode==2)a190=(uint8_t)v;else wr190(addr,(uint8_t)v);continue;}
        return 0;
    }return 0;
}
static int sid_open190(const uint8_t *p,unsigned n,unsigned song){
    if(n<118||p[0]!='P'||p[1]!='S'||p[2]!='I'||p[3]!='D')return 0;
    unsigned ver=sb190(p+4),off=sb190(p+6),load=sb190(p+8),init=sb190(p+10),songs=sb190(p+14);play190=(uint16_t)sb190(p+12);
    if(ver<1||ver>4||off<(ver==1?118u:124u)||off>n||!songs||songs>256||!play190)return 0;
    if(ver>1&&(p[122]||p[123]||(sb190(p+118)&2u)))return 0; /* multi-SID / PlaySID-specific */
    if(!song)song=sb190(p+16);
    if(!song||song>songs)return 0;
    unsigned speed=((unsigned)p[18]<<24)|((unsigned)p[19]<<16)|((unsigned)p[20]<<8)|p[21];sid_hz190=(speed&(1u<<(song>32?31:song-1)))?60:50;
    if(!load){if(n-off<2)return 0;load=p[off]|((unsigned)p[off+1]<<8);off+=2;}if(!load||n-off>65536-load||n==off)return 0;if(!init)init=load;
    for(unsigned i=0;i<65536;i++)ram190[i]=0;
    for(unsigned i=0;i<n-off;i++)ram190[load+i]=p[off+i];
    for(unsigned i=0;i<32;i++)sid[i]=0;
    for(unsigned i=0;i<3;i++){sid_phase[i]=sid_env[i]=sid_state[i]=0;sid_noise[i]=0x7ffff8;}
    sid_model189=ver>1&&((sb190(p+118)>>4)&3)==1?6581:8580;sid_filter_reset187();sid_sample_phase=sid_clock_phase=sid_pcm_count=sid_ticks188=sid_peak188=0;
    a190=(uint8_t)(song-1);x190=y190=0;p190=32;sid_delay190=sid_pos190=sid_frac190=sid_tick190=0;return cpu190_call(init,100000);
}
static int sid_render190(int16_t *out,unsigned frames){for(unsigned f=0;f<frames;f++){
    if(!sid_delay190){if(!cpu190_call(play190,30000))return 0;sid_delay190=48000/sid_hz190;}
    if(!sid_tick190){sid_render();sid_pos190=0;sid_tick190=480;}
    unsigned idx=sid_pos190<sid_pcm_count?sid_pos190:sid_pcm_count-1;out[2*f]=out[2*f+1]=sid_pcm[idx];sid_frac190+=22050;if(sid_frac190>=48000){sid_frac190-=48000;sid_pos190++;}sid_delay190--;sid_tick190--;
    }return 1;}
#endif
