#ifndef REDE_EDITOR_PRINT207_H
#define REDE_EDITOR_PRINT207_H
#include "spool207.h"
/* A complete snapshot is published before starting the host transport. */
static inline unsigned editor_print214(const unsigned char *data,unsigned len,int rich)
{
    void *h=0; uint32_t written=0;
    REDE_DOC_INFO_1A doc={"dBASE Text Editor",0,rich?"RICH":"TEXT"};
    if(!data||!len||len>PRINT207_MAX||!OpenPrinterA("SPOOL",&h,0))return 0;
    unsigned id=StartDocPrinterA(h,1,(unsigned char*)&doc);
    if(!id||!StartPagePrinter(h)||!WritePrinter(h,(void*)data,len,&written)||written!=len||
       !EndPagePrinter(h)||!EndDocPrinter(h)){
        if(id)(void)AbortPrinter(h);
        (void)ClosePrinter(h);return 0;
    }
    (void)ClosePrinter(h);return id;
}
static inline unsigned editor_print207(const unsigned char *data,unsigned len){return editor_print214(data,len,0);}
/* Only generated spool filenames are accepted as console startup parameters. */
static inline int editor_print_path207(unsigned id,char path[22])
{
    int rich=(id&0x10000u)!=0;id&=0xffffu;
    if(!id||id>2048)return 0;
    const char prefix[]="C:\\SPOOL\\P0000000.TXT";
    for(unsigned i=0;i<sizeof prefix;i++)path[i]=prefix[i];
    if(rich){path[18]='R';path[19]='P';path[20]='T';}
    for(int i=16;i>=10;i--){path[i]=(char)('0'+id%10);id/=10;}
    return 1;
}
static inline int editor_print_command207(const char *path,char command[64])
{
    const char prefix[]="C:\\SPOOL\\P";
    unsigned i=0,id=0;
    for(;prefix[i];i++)if(path[i]!=prefix[i])return 0;
    for(;i<17;i++){if(path[i]<'0'||path[i]>'9')return 0;id=id*10+(unsigned)(path[i]-'0');}
    if(!id||id>2048||path[17]!='.'||!((path[18]=='T'&&path[19]=='X'&&path[20]=='T')||(path[18]=='R'&&path[19]=='P'&&path[20]=='T'))||path[21])return 0;
    const char arg[]="AUTO ";
    unsigned j=0;for(;arg[j];j++)command[j]=arg[j];
    for(i=0;path[i];i++)command[j++]=path[i];command[j]=0;return 1;
}
#endif
