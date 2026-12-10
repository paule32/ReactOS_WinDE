#ifndef MOD190_H
#define MOD190_H
#include <stdint.h>
#include "../../drivers/audio/paula189.h"
typedef struct {const int8_t *data;unsigned size,start,loop,vol;} mod190_sample;
typedef struct {unsigned sample,period,target,vol,pos,phase,effect,arg,active;} mod190_voice;
typedef struct {const uint8_t *data;mod190_sample samples[32];mod190_voice v[4];unsigned orders,order,row,tick,speed,bpm,clock,ended,jump,breakrow;} mod190;
static unsigned mod_be190(const uint8_t *p){return ((unsigned)p[0]<<8)|p[1];}
static int mod_open190(mod190 *m,const uint8_t *p,unsigned n){
    *m=(mod190){0};if(n<1084||!p[950]||p[950]>128)return 0;
    if(!((p[1080]=='M'&&p[1081]=='.'&&p[1082]=='K'&&p[1083]=='.')||(p[1080]=='M'&&p[1081]=='!'&&p[1082]=='K'&&p[1083]=='!')||(p[1080]=='4'&&p[1081]=='C'&&p[1082]=='H'&&p[1083]=='N')))return 0;
    m->data=p;m->orders=p[950];m->speed=6;m->bpm=125;m->jump=m->breakrow=UINT32_MAX;
    unsigned max=0;for(unsigned i=0;i<m->orders;i++){if(p[952+i]>127)return 0;if(p[952+i]>max)max=p[952+i];}
    unsigned off=1084+(max+1)*1024;if(off>n)return 0;
    for(unsigned i=1;i<=31;i++){const uint8_t *h=p+20+(i-1)*30;mod190_sample *s=&m->samples[i];s->size=mod_be190(h+22)*2;s->vol=h[25]>64?64:h[25];s->start=mod_be190(h+26)*2;s->loop=mod_be190(h+28)*2;if(s->size>n-off)return 0;s->data=(const int8_t *)(p+off);off+=s->size;if(s->loop<=2||s->start>=s->size||s->loop>s->size-s->start)s->loop=0;}
    return 1;
}
static unsigned mod_period190(unsigned x){return x<113?113:x>1712?1712:x;}
static void mod_row190(mod190 *m){
    const uint8_t *p=m->data+1084+m->data[952+m->order]*1024+m->row*16;
    for(unsigned i=0;i<4;i++,p+=4){mod190_voice *v=&m->v[i];unsigned s=(p[0]&240)|(p[2]>>4),per=((p[0]&15)<<8)|p[1];v->effect=p[2]&15;v->arg=p[3];
        if(s&&s<=31){v->sample=s;v->vol=m->samples[s].vol;}
        if(per){v->target=mod_period190(per);if(v->effect!=3||!v->period){v->period=v->target;v->pos=v->phase=0;v->active=m->samples[v->sample].size!=0;}}
        switch(v->effect){case 9:v->pos=v->arg*256u;break;case 11:m->jump=v->arg;break;case 12:v->vol=v->arg>64?64:v->arg;break;case 13:m->breakrow=(v->arg>>4)*10+(v->arg&15);if(m->breakrow>63)m->breakrow=0;break;case 15:if(v->arg&&v->arg<32)m->speed=v->arg;else if(v->arg>=32)m->bpm=v->arg;break;default:break;}
    }
}
static void mod_tick190(mod190 *m){
    if(!m->tick){mod_row190(m);return;}
    for(unsigned i=0;i<4;i++){mod190_voice *v=&m->v[i];if(!v->period)continue;unsigned a=v->arg;
        if(v->effect==1)v->period=mod_period190(v->period>a?v->period-a:0);
        if(v->effect==2)v->period=mod_period190(v->period+a);
        if(v->effect==3){if(v->period<v->target)v->period+=v->target-v->period<a?v->target-v->period:a;else if(v->period>v->target)v->period-=v->period-v->target<a?v->period-v->target:a;}
        if(v->effect==10){int vol=(int)v->vol+(a>>4? (int)(a>>4):-(int)(a&15));v->vol=vol<0?0:vol>64?64:(unsigned)vol;}
    }
}
static unsigned mod_render190(mod190 *m,int16_t *out,unsigned frames){
    static const unsigned ratio[16]={4096,3866,3649,3444,3251,3069,2896,2734,2580,2435,2298,2169,2048,1933,1825,1722};
    unsigned f=0;for(;f<frames&&!m->ended;f++){
        int lr[2]={0,0};for(unsigned i=0;i<4;i++){mod190_voice *v=&m->v[i];mod190_sample *s=&m->samples[v->sample];if(!v->active||!v->period||v->pos>=s->size){v->active=0;continue;}lr[i==1||i==2]+=(int)s->data[v->pos]*(int)v->vol*2;
            unsigned per=v->period;if(!v->effect&&v->arg&&m->tick%3)per=mod_period190(per*ratio[m->tick%3==1?v->arg>>4:v->arg&15]/4096);
            v->phase+=PAULA189_CLOCK;unsigned threshold=per*PCM187_RATE;while(v->phase>=threshold){v->phase-=threshold;v->pos++;if(s->loop&&v->pos>=s->start+s->loop)v->pos=s->start;else if(v->pos>=s->size){v->active=0;break;}}
        }out[f*2]=mix189_clip(lr[0]);out[f*2+1]=mix189_clip(lr[1]);
        m->clock+=2*m->bpm;if(m->clock>=240000){m->clock-=240000;if(++m->tick>=m->speed){m->tick=0;if(m->jump!=UINT32_MAX||m->breakrow!=UINT32_MAX){m->order=m->jump!=UINT32_MAX?m->jump:m->order+1;m->row=m->breakrow!=UINT32_MAX?m->breakrow:0;m->jump=m->breakrow=UINT32_MAX;}else if(++m->row==64){m->row=0;m->order++;}if(m->order>=m->orders){m->ended=1;f++;break;}}mod_tick190(m);}
    }return f;
}
#endif
