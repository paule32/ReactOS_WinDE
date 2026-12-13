#define _GNU_SOURCE
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include "../userland/shell32/app.h"
#include "../userland/shell32/abi.h"
#include "../userland/ws2_32/ws2_32.h"
#include "../userland/printing/spool207.h"
#include "../userland/printing/settings209.h"
#include "../userland/dbasec/parser.h"
static unsigned have_settings209=1;
static struct entry {char name[256];unsigned size;unsigned char data[4096];} files[16];
static struct entry *find(const char *name){for(unsigned i=0;i<16;i++)if(files[i].name[0]&&!strcmp(name,files[i].name))return files+i;return 0;}
static struct entry *create(const char *name){if(find(name))return 0;for(unsigned i=0;i<16;i++)if(!files[i].name[0]){strcpy(files[i].name,name);files[i].size=0;return files+i;}return 0;}
uint32_t RedeFsCall(rede_request54 *q){struct entry *e=find(q->path);void *p=(void*)(uintptr_t)q->buffer;q->result=0;
    switch(q->op){case R54_PRINT_GET209:{if(!have_settings209)return 1;print_settings209 cfg;psdefaults209(&cfg);pscopy209(cfg.token,"token_1234567890123",65);memcpy(q->path,&cfg,sizeof cfg);return 0;}case R54_MOUNT:q->writable=1;return 0;case R54_MKDIR:return 0;case R54_CREATE:return create(q->path)?0:1;
    case R54_OPEN:if(!e)return 1;q->size=e->size;return 0;
    case R54_READ:if(!e||q->offset+q->length>e->size)return 1;memcpy(p,e->data+q->offset,q->length);q->result=q->length;return 0;
    case R54_EXTEND:if(!e||q->offset!=e->size||q->offset+q->length>sizeof e->data)return 1;memcpy(e->data+q->offset,p,q->length);e->size+=q->length;q->result=q->length;return 0;
    case R54_RENAME117:if(!e||find(p))return 1;strcpy(e->name,p);return 0;
    case R54_DELETE:if(!e)return 1;e->name[0]=0;return 0;
    default:return 1;}}
uint32_t RedeCdStat(rede_cd56 *q){(void)q;return 1;}uint32_t RedeCdRead(rede_cd56 *q){(void)q;return 1;}
static unsigned tick,wire_n,recv_n,selected_port,selected_local,closed,release_count,bad_ack;
static unsigned char wire[8192];
int RedeNetInfo(rede_net70 *q){q->now=++tick;return 0;}
int RedeSocketConnect(uint32_t ip,uint16_t port,uint16_t local){assert(ip==0x0a000202);selected_port=port;selected_local=local;closed=wire_n=recv_n=0;return 1;}
int RedeSocketStatus(int h){assert(h==1);return closed?WS_FIN_WAIT2:WS_ESTABLISHED;}
int RedeSocketSend(int h,const void *p,uint32_t n){assert(h==1);if(n>3)n=3;assert(wire_n+n<sizeof wire);memcpy(wire+wire_n,p,n);wire_n+=n;return (int)n;}
int RedeSocketRecv(int h,void *p,uint32_t n){assert(h==1&&n==1);if(selected_port==515){*(unsigned char*)p=bad_ack?1:0;recv_n++;return 1;}const char *r="OK 42\n";if(recv_n>=strlen(r))return 0;*(char*)p=r[recv_n++];return 1;}
int RedeSocketShutdown(int h){assert(h==1);closed=1;return 0;}
int RedeSocketRelease(int h){assert(h==1);release_count++;return 0;}
int app_entry(rede_app70 *);
static void runprint_as(const char *program,const char *cmd,unsigned port,int expect){rede_app70 r={0};r.op=APP70_START;strcpy(r.program,program);strcpy(r.input,cmd);assert(!app_entry(&r));
    assert(r.status!=APP70_SECRET&&r.status!=APP70_PROMPT);
    for(unsigned i=0;i<5000&&r.status==APP70_RUNNING;i++){r.op=APP70_STEP;assert(!app_entry(&r));}
    assert(r.status==(unsigned)expect);assert(selected_port==port);}
static void runprint(const char *cmd,unsigned port,int expect){runprint_as("PRINT.EXE",cmd,port,expect);}
static db_program p;
static void script(const char *src){assert(db_parse(&p,(const unsigned char*)src,(unsigned)strlen(src)));int rc=db_execute(&p);if(rc!=DB_DONE)fprintf(stderr,"dbase error: %s (%s)\n",p.runtime_error,p.runtime_message);assert(rc==DB_DONE);}
static void *test(void *unused){(void)unused;
    struct entry *src=create("TEST    TXT");memcpy(src->data,"Hello\n",6);src->size=6;
    runprint("BRIDGE 10.0.2.2 office TEST.TXT",9200,APP70_DONE);
    const char *want="RP1 token_1234567890123 office TEXT 6\nHello\n";assert(wire_n==strlen(want)&&!memcmp(wire,want,wire_n));
    runprint("RAW 10.0.2.2 TEST.TXT",9100,APP70_DONE);assert(closed&&wire_n==6&&!memcmp(wire,"Hello\n",6));
    runprint("LPR 10.0.2.2 office TEST.TXT",515,APP70_DONE);assert(selected_local==721&&recv_n==5&&wire[0]==2&&memmem(wire,wire_n,"Hello\n\0",7));
    bad_ack=1;runprint("LPR 10.0.2.2 office TEST.TXT",515,APP70_FAILED);bad_ack=0;assert(release_count==4);
    void *h;unsigned wrote;REDE_DOC_INFO_1A d={"test",0,"RAW"};assert(OpenPrinterA("SPOOL",&h,0));assert(StartDocPrinterA(h,1,(unsigned char*)&d)==1);
    assert(StartPagePrinter(h));assert(WritePrinter(h,"abc\0",4,&wrote)&&wrote==4);assert(!EndDocPrinter(h));assert(EndPagePrinter(h));assert(EndDocPrinter(h));assert(ClosePrinter(h));
    struct entry *e=find("SPOOL      /P0000001PRN");assert(e&&e->size==4&&!memcmp(e->data,"abc\0",4));assert(!find("SPOOL      /P0000001TMP"));
    assert(OpenPrinterA(0,&h,0));assert(StartDocPrinterA(h,1,(unsigned char*)&d)==2);assert(AbortPrinter(h));assert(!find("SPOOL      /P0000002TMP"));assert(ClosePrinter(h));
    script("LOCAL x\nx = NEW PRINTER()\nx.BeginDoc()\nx.WriteLn(\"Hello\")\nx.Write(\"World\")\nx.EndDoc()\n? x.JobId()\nx.Free()\n");
    e=find("SPOOL      /P0000002TXT");assert(e&&e->size==12&&!memcmp(e->data,"Hello\r\nWorld",12));assert(!strcmp(p.output[0],"2"));
    script("SET PRINTER TO \"SPOOL\"\nSET PRINTER ON\n? \"abc\"\n?? \"def\"\n? 42\nSET PRINTER OFF\n? \"screen\"\n");
    e=find("SPOOL      /P0000003TXT");assert(e&&e->size==10&&!memcmp(e->data,"abcdef\r\n42",10));assert(!strcmp(p.output[0],"screen"));
    runprint_as("SPOOLSV.EXE","AUTO C:\\SPOOL\\P0000002.TXT",9200,APP70_DONE);
    const char *job="RP1 token_1234567890123 office TEXT 12\nHello\r\nWorld";
    assert(wire_n==strlen(job)&&!memcmp(wire,job,wire_n));
    assert(find("SPOOL      /P0000002TXT"));
    const char *markup="<print><b>Bold</b></print>";unsigned ml=(unsigned)strlen(markup);
    d.pDatatype="RICH";assert(OpenPrinterA("SPOOL",&h,0));assert(StartDocPrinterA(h,1,(unsigned char*)&d)==4);
    assert(StartPagePrinter(h)&&WritePrinter(h,(void*)markup,ml,&wrote)&&wrote==ml&&EndPagePrinter(h)&&EndDocPrinter(h)&&ClosePrinter(h));
    e=find("SPOOL      /P0000004RPT");assert(e&&e->size==ml&&!memcmp(e->data,markup,ml));
    runprint_as("SPOOLSV.EXE","AUTO C:\\SPOOL\\P0000004.RPT",9200,APP70_DONE);
    char expected[128];snprintf(expected,sizeof expected,"RP1 token_1234567890123 office RICH %u\n%s",ml,markup);assert(wire_n==strlen(expected)&&!memcmp(wire,expected,wire_n));
    {rede_app70 r={0};r.op=APP70_START;strcpy(r.program,"PRINT.EXE");strcpy(r.input,"AUTO TEST.TXT");have_settings209=0;unsigned before=release_count;assert(app_entry(&r)==0);assert(r.status==APP70_FAILED&&release_count==before);have_settings209=1;}
    puts("Stage209: partial TCP sends, bridge/RAW/LPR ACK, durable spool publish/abort, PRINTER and SET PRINTER OK");return 0;}
int main(void){/* Mock the 32-bit wire ABI with low-address stack and static storage. */
    size_t n=4*1024*1024;void *mem=mmap(0,n,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_32BIT,-1,0);assert(mem!=MAP_FAILED);
    pthread_attr_t a;pthread_t t;assert(!pthread_attr_init(&a));assert(!pthread_attr_setstack(&a,mem,n));assert(!pthread_create(&t,&a,test,0));assert(!pthread_join(t,0));pthread_attr_destroy(&a);munmap(mem,n);return 0;}
