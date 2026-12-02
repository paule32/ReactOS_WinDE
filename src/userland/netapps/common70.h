#ifndef REDE_NETAPP_COMMON70_H
#define REDE_NETAPP_COMMON70_H
#include "../shell32/app70.h"
#include "../ws2_32/ws2_32.h"
static inline unsigned len70(const char*s){unsigned n=0;while(s[n])n++;return n;}
static inline int up70(int c){return c>='a'&&c<='z'?c-32:c;}
static inline int eq70(const char*a,const char*b){while(*a&&up70(*a)==up70(*b)){a++;b++;}return !*a&&!*b;}
static inline void out70(rede_app70*r,const char*s){while(*s&&r->length<APP70_OUT)r->output[r->length++]=(uint8_t)*s++;}
static inline void bytes70(rede_app70*r,const void*p,unsigned n){const uint8_t*b=p;while(n--&&r->length<APP70_OUT)r->output[r->length++]=*b++;}
static inline void num70(rede_app70*r,uint32_t n){char b[11];unsigned i=0;do{b[i++]=(char)('0'+n%10);n/=10;}while(n);while(i&&r->length<APP70_OUT)r->output[r->length++]=(uint8_t)b[--i];}
static inline void ip70(rede_app70*r,uint32_t ip){for(unsigned i=0;i<4;i++){num70(r,(ip>>(24-i*8))&255);if(i!=3)out70(r,".");}}
static inline int parse_ip70(const char*s,uint32_t*out){uint32_t ip=0;for(unsigned i=0;i<4;i++){unsigned n=0,k=0;while(*s>='0'&&*s<='9'){if(++k>3)return 0;n=n*10+(unsigned)(*s++-'0');}if(!k||n>255)return 0;ip=(ip<<8)|n;if(i<3&&*s++!='.')return 0;}if(*s)return 0;*out=ip;return 1;}
static inline char* token70(char*s,char**tail){while(*s==' ')s++;char*p=s;while(*p&&*p!=' ')p++;if(*p)*p++=0;while(*p==' ')p++;*tail=p;return s;}
static inline int number70(const char*s,uint32_t*value,uint32_t max){uint32_t v=0;if(!*s)return 0;while(*s){if(*s<'0'||*s>'9'||v>max/10u)return 0;v=v*10u+(unsigned)(*s++-'0');if(v>max)return 0;}*value=v;return 1;}
static inline void prompt70(rede_app70*r,const char*s,int secret){unsigned i=0;while(s[i]&&i<sizeof r->prompt-1){r->prompt[i]=s[i];i++;}r->prompt[i]=0;r->status=secret?APP70_SECRET:APP70_PROMPT;}
static inline int fail70(rede_app70*r,const char*s){out70(r,s);out70(r,"\n");r->status=APP70_FAILED;return 0;}
static inline int done70(rede_app70*r){r->status=APP70_DONE;return 0;}
static inline void wipe70(void*p,unsigned n){volatile uint8_t*b=p;while(n--)*b++=0;}
static inline uint32_t now70(void){rede_net70 r;RedeNetInfo(&r);return r.now;}
static inline int due70(uint32_t now,uint32_t limit){return (int32_t)(now-limit)>=0;}
#endif
