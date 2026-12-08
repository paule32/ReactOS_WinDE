#include "adf.h"
#include "../netapps/common.h"
#include "../shell32/abi.h"
#ifndef AMIGA_TOOL_ROLE
#define AMIGA_TOOL_ROLE 0
#endif
static char file[12];
static int prezeroed;
static unsigned skip,seen,emitted;
static char directory[128];
static int pack(const char*s){unsigned n=0,e=0;for(unsigned i=0;i<11;i++)file[i]=' ';file[11]=0;while(*s&&*s!='.'){int c=up70(*s++);if(n==8||!((c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'))return 0;file[n++]=c;}if(!n||*s++!='.')return 0;while(*s){if(e==3)return 0;file[8+e++]=up70(*s++);}return e==3&&file[8]=='A'&&file[9]=='D'&&file[10]=='F';}
static void req(rede_request54*r,unsigned op){*r=(rede_request54){0};r->version=REDE54_ABI;r->op=op;for(unsigned i=0;i<12;i++)r->path[i]=file[i];}
static int io(unsigned op,unsigned n,void*b){rede_request54 r;req(&r,op);r.offset=n*512;r.length=512;r.buffer=(uint32_t)(uintptr_t)b;return !RedeFsCall(&r)&&r.result==512;}
static int rd(void*c,unsigned n,unsigned char*b){(void)c;return io(R54_READ,n,b);}
static int wr(void*c,unsigned n,const unsigned char*b){(void)c;if(prezeroed){unsigned i=0;while(i<512&&!b[i])i++;if(i==512)return 1;}return io(R54_WRITE,n,(void*)b);}
static int visit(void*c,const char*s,int dir,unsigned size){rede_app70*r=c;if(seen++<skip)return 1;if(r->length+len70(s)+24>=APP70_OUT)return 0;out70(r,s);out70(r,dir?" <DIR>\n":" ");if(!dir){num70(r,size);out70(r," bytes\n");}emitted++;return 1;}
static int listing(rede_app70*r){adf174 d={0,rd,wr};seen=emitted=0;int rc=adf_dir(&d,directory,visit,r);skip+=emitted;if(!rc)return fail70(r,"DIR failed (path, invalid image or I/O error)");if(rc==2){r->status=APP70_RUNNING;return 0;}if(!skip)out70(r,"Empty directory.\n");return done70(r);}
int app_entry(rede_app70*r){if(r->op==APP70_STEP)return listing(r);if(r->op!=APP70_START)return done70(r);char*p=r->input;while(*p&&*p!='|')p++;if(*p!='|')return fail70(r,"Missing image/path separator");*p++=0;if(!pack(r->input))return fail70(r,"ADF filename must use 8.3 format");rede_request54 q={0};q.version=REDE54_ABI;q.op=R54_MOUNT;if(RedeFsCall(&q))return fail70(r,"C: FAT32 unavailable");adf174 d={0,rd,wr};req(&q,R54_OPEN);int exists=!RedeFsCall(&q);prezeroed=0;
 if(AMIGA_TOOL_ROLE==1||(!AMIGA_TOOL_ROLE&&eq70(r->program,"FORMAT.EXE"))){if(exists)return fail70(r,"Image already exists; choose a new name");req(&q,R54_CREATE);if(RedeFsCall(&q))return fail70(r,"Cannot create ADF");req(&q,R54_TRUNCATE);q.length=ADF_BYTES;prezeroed=1;if(RedeFsCall(&q)||q.size!=ADF_BYTES||!adf_format(&d,"Empty")){req(&q,R54_DELETE);(void)RedeFsCall(&q);return fail70(r,"ADF format failed");}out70(r,"880 KiB OFS image created.\n");return done70(r);}
 if(!exists||q.size!=ADF_BYTES)return fail70(r,"ADF not found or invalid size");
 if(AMIGA_TOOL_ROLE==2||(!AMIGA_TOOL_ROLE&&eq70(r->program,"MKDIR.EXE"))){if(!adf_mkdir(&d,p))return fail70(r,"MKDIR failed (path, duplicate, bitmap or I/O error)");out70(r,"Directory created.\n");return done70(r);}
 if(len70(p)>=sizeof directory)return fail70(r,"Path too long");unsigned i=0;do{directory[i]=p[i];}while(p[i++]);skip=0;return listing(r);
}
