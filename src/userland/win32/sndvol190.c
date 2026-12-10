#include "panel159.h"
#include "../shell32/pcm.h"
/* Model runs in a separate PE process. Row 0 is master; 1..10 are active
 * mixer sources. Last bytes of each row carry validated L/R/mute metadata. */
static unsigned selected,ids[11],gains[11],rows;
static int call(unsigned op,unsigned index,unsigned value,rede_pcm187 *q){*q=(rede_pcm187){0};q->version=PCM187_ABI;q->op=op;q->buffer=index;q->frames=value;return !RedePcmCall(q);}
static char *text(char *p,const char *s){while(*s)*p++=*s++;return p;}
static char *number(char *p,unsigned v){char tmp[11];unsigned n=0;do{tmp[n++]=(char)('0'+v%10);v/=10;}while(v);while(n)*p++=tmp[--n];return p;}
static void refresh(void){rede_pcm187 q;rows=1;ids[0]=0;gains[0]=PCM190_GAIN_DEFAULT;if(call(PCM190_MASTER_CTL,0,UINT32_MAX,&q))gains[0]=q.accepted;for(unsigned i=0;i<10;i++){if(!call(PCM190_SOURCE_LIST,0,i,&q))break;if(!q.buffer)continue;ids[rows]=q.buffer;gains[rows++]=q.accepted;}if(selected>=rows)selected=rows-1;}
static void change(unsigned gain){rede_pcm187 q;unsigned id=ids[selected];if(call(id?PCM190_SOURCE_CTL:PCM190_MASTER_CTL,id,gain,&q))gains[selected]=q.accepted;}
static unsigned adjust(unsigned v,int n){int a=(int)v+n;return a<0?0:a>100?100:(unsigned)a;}
int panel_entry159(panel159_wire *w){
 if(!w||w->version!=PANEL159_ABI||w->kind!=PANEL159_VOLUME_KIND)return -1;
 refresh();
 if(w->op==0)selected=0;
 if(w->op==2){unsigned row=w->a/4u,action=w->a%4u;if(row<rows){selected=row;unsigned g=gains[row],l=g&255u,r=(g>>8)&255u,m=g&PCM190_MUTE;if(action==1)l=w->b<=100?w->b:100;if(action==2)r=w->b<=100?w->b:100;if(action==3)m^=PCM190_MUTE;if(action)change(l|(r<<8)|m);}}
 if(w->op==3){unsigned k=w->a&255u,scan=w->b&255u;if(scan==0x48&&selected)selected--;else if(scan==0x50&&selected+1<rows)selected++;else{unsigned g=gains[selected],l=g&255u,r=(g>>8)&255u,m=g&PCM190_MUTE;if(k=='m'||k=='M'||k==' ')m^=PCM190_MUTE;else if(scan==0x4b||k=='-'){l=adjust(l,-5);r=adjust(r,-5);}else if(scan==0x4d||k=='+'){l=adjust(l,5);r=adjust(r,5);}else if(k=='l'||k=='L')r=adjust(r,-5);else if(k=='r'||k=='R')l=adjust(l,-5);else if(k=='c'||k=='C'){unsigned a=(l+r)/2;l=r=a;}change(l|(r<<8)|m);}}
 refresh();w->selected=selected;w->mode=0;w->adapter=w->automatic=w->focus=w->help=w->available=0;
 for(unsigned i=0;i<12;i++){for(unsigned j=0;j<48;j++)w->lines[i][j]=0;if(i>=rows)continue;char *p=w->lines[i];if(!i)p=text(p,"Master");else if(ids[i]==1)p=text(p,"SID");else if(ids[i]==2)p=text(p,"System");else if(ids[i]==3)p=text(p,"Paula");else{p=text(p,"App ");p=number(p,ids[i]);}*p=0;w->lines[i][44]=(char)(gains[i]&255u);w->lines[i][45]=(char)((gains[i]>>8)&255u);w->lines[i][46]=(char)!!(gains[i]&PCM190_MUTE);}
 *text(w->status,"L/R: click sliders. M: mute. +/-: volume. C: center.")=0;return 0;
}
