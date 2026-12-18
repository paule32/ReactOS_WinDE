#ifndef REDE_TRANSFER_CLIENT300_H
#define REDE_TRANSFER_CLIENT300_H
#include "abi.h"
#include "transfer300.h"
static inline int tc_call300(rede_transfer300 *w){
    rede_request54 r={.version=REDE54_ABI,.op=R54_TRANSFER300,.length=sizeof *w,.buffer=(uint32_t)(uintptr_t)w};
    w->version=TM300_ABI;return !RedeFsCall(&r);
}
static inline void tc_cp300(char *d,const char *s,unsigned cap){unsigned i=0;if(!cap)return;while(i+1<cap&&s[i]){d[i]=s[i];i++;}d[i]=0;}
static inline unsigned tc_submit300(unsigned operation,unsigned sd,unsigned sg,unsigned dd,unsigned dg,const char *from,const char *to,unsigned size,unsigned dir){
    rede_transfer300 w={.command=TM300_SUBMIT,.operation=operation,.source_drive=sd,.source_generation=sg,.target_drive=dd,.target_generation=dg,.size=size,.directory=dir};
    tc_cp300(w.from,from,256);tc_cp300(w.to,to,256);return tc_call300(&w)?w.id:0;
}
static inline int tc_get300(rede_transfer300 *w,unsigned id,unsigned command){*w=(rede_transfer300){.command=command,.id=id};return tc_call300(w);}
static inline int tc_list300(rede_transfer300 *w,unsigned index){*w=(rede_transfer300){.command=TM300_LIST,.index=index};return tc_call300(w);}
static inline int tc_live300(unsigned state){return state>=TM300_QUEUED&&state<=TM300_CLEANING;}
static inline const char *tc_state300(unsigned state){
    switch(state){case TM300_QUEUED:return "Queued";case TM300_RUNNING:return "Running";case TM300_PAUSED:return "Paused";case TM300_CLEANING:return "Cleaning";case TM300_DONE:return "Done";case TM300_ERROR:return "Error";case TM300_CANCELLED:return "Cancelled";default:return "Empty";}
}
static inline const char *tc_op300(unsigned op){return op==TM300_COPY?"Copy":op==TM300_MOVE?"Move":op==TM300_DELETE?"Delete":"Amiga";}
static inline void tc_add300(char *d,unsigned cap,const char *s){unsigned i=0;while(i<cap&&d[i])i++;if(i<cap)tc_cp300(d+i,s,cap-i);}
static inline void tc_num300(char *d,unsigned cap,unsigned n){char a[11],b[11];unsigned k=0,i=0;do{a[k++]=(char)('0'+n%10);n/=10;}while(n);while(k)b[i++]=a[--k];b[i]=0;tc_add300(d,cap,b);}
static inline unsigned tc_kib300(const rede_transfer300 *w){return w->bytes_hi>=1024u?0xffffffffu:(w->bytes_hi<<22)|(w->bytes_lo>>10);}
static inline void tc_summary300(char *d,unsigned cap,const rede_transfer300 *w){
    tc_cp300(d,"#",cap);tc_num300(d,cap,w->id);tc_add300(d,cap," ");tc_add300(d,cap,tc_op300(w->operation));tc_add300(d,cap," ");tc_add300(d,cap,tc_state300(w->state));
    tc_add300(d,cap," | ");tc_num300(d,cap,tc_kib300(w));tc_add300(d,cap," KiB | ");tc_num300(d,cap,w->rate);tc_add300(d,cap," KiB/s");
    if(w->state==TM300_ERROR){tc_add300(d,cap," | result ");tc_num300(d,cap,w->result);}
}
static inline void tc_queued300(char *d,unsigned cap,unsigned id){tc_cp300(d,id?"Queued transfer #":"Queue rejected (full, path, media)",cap);if(id){tc_num300(d,cap,id);tc_add300(d,cap," | F9 Queue");}}
#endif
