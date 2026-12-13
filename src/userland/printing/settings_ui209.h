#ifndef REDE_PRINT_SETTINGS_UI209_H
#define REDE_PRINT_SETTINGS_UI209_H
#include "settings209.h"
typedef struct {print_settings209 cfg;unsigned field,pos,active;const char *status;} print_ui209;
static inline void puopen209(print_ui209 *u){psdefaults209(&u->cfg);u->status=psregistry209(&u->cfg,0)?"Settings loaded from Registry":"Enter settings; C: must be writable";u->active=1;u->field=0;u->pos=pslen209(u->cfg.server,16);}
static inline void puselect209(print_ui209 *u,unsigned field){u->field=field;unsigned cap;char *v=psfield209(&u->cfg,field,&cap);u->pos=pslen209(v,cap);}
static inline void puclose209(print_ui209 *u){volatile char *p=(volatile char*)&u->cfg;for(unsigned i=0;i<sizeof u->cfg;i++)p[i]=0;u->active=0;}
static inline int pusave209(print_ui209 *u){if(!psvalid209(&u->cfg)){u->status="Invalid IPv4, port, alias or token (16-64 ASCII)";return 0;}if(!psregistry209(&u->cfg,1)){u->status="Registry save failed - check C: and free values";return 0;}u->status="Print settings saved";return 1;}
static inline void pukey209(print_ui209 *u,unsigned ch,unsigned scan){if(scan==0x48||scan==0x50||ch==9){puselect209(u,(u->field+(scan==0x48?3:1))%4);return;}psedit209(&u->cfg,u->field,&u->pos,ch,scan);}
static inline void puline209(print_ui209 *u,unsigned field,char *out,unsigned width){const char *names[]={"Server: ","Port:   ","Queue:  ","Token:  "};unsigned n=0,cap;char *v=psfield209(&u->cfg,field,&cap);while(names[field][n]&&n+1<width){out[n]=names[field][n];n++;}unsigned len=pslen209(v,cap),available=width-n-1,start=0;int selected=field==u->field;if(selected&&available)available--;if(selected&&u->pos>available)start=u->pos-available;for(unsigned i=start;i<=len&&n+1<width;i++){if(selected&&i==u->pos){out[n++]='|';if(n+1>=width)break;}if(i==len)break;out[n++]=field==3?'*':v[i];}out[n]=0;}
#endif
