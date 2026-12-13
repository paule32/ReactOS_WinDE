#ifndef REDE_QUEUE207_H
#define REDE_QUEUE207_H
#include "../netapps/files.h"
static inline int queue_job207(const char *n){
    if(n[0]!='P')return 0;
    for(unsigned i=1;i<8;i++)if(n[i]<'0'||n[i]>'9')return 0;
    return (n[8]=='T'&&n[9]=='X'&&n[10]=='T')||(n[8]=='P'&&n[9]=='R'&&n[10]=='N')||(n[8]=='R'&&n[9]=='P'&&n[10]=='T');
}
static inline int queue_list207(unsigned offset,rede_dirent54 *entries,unsigned cap,unsigned *count){
    rede_request54 q;int rc=fs72(R54_LIST,"SPOOL      ",offset,entries,cap,&q);*count=rc?0:q.result;return rc;
}
static inline int queue_delete207(const char *name){
    if(!queue_job207(name))return 0;
    char path[24]="SPOOL      /";for(unsigned i=0;i<11;i++)path[12+i]=name[i];path[23]=0;
    rede_request54 q;return !fs72(R54_DELETE,path,0,0,0,&q);
}
#endif
