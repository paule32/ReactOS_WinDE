#ifndef REDE_PRINT_SETTINGS209_H
#define REDE_PRINT_SETTINGS209_H
#include "../shell32/abi.h"
/* Fixed private registry wire. Values are shared by both desktops. */
typedef struct {char server[16],port[6],queue[33],token[65];} print_settings209;
_Static_assert(sizeof(print_settings209)==120,"print settings ABI");
static inline unsigned pslen209(const char *s,unsigned cap){unsigned n=0;while(n<cap&&s[n])n++;return n;}
static inline void pscopy209(char *d,const char *s,unsigned cap){unsigned i=0;while(i+1<cap&&s[i]){d[i]=s[i];i++;}while(i<cap)d[i++]=0;}
static inline unsigned psport209(const char *s){unsigned v=0,n=0;while(*s){if(*s<'0'||*s>'9'||++n>5)return 0;v=v*10+(unsigned)(*s++-'0');}return v<=65535?v:0;}
static inline int psword209(const char *s,unsigned cap,unsigned min){unsigned n=pslen209(s,cap);if(n<min||n==cap)return 0;for(unsigned i=0;i<n;i++){char c=s[i];if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'))return 0;}return 1;}
static inline int psip209(const char *s){unsigned n=pslen209(s,16);if(!n||n==16)return 0;for(unsigned part=0;part<4;part++){unsigned v=0,k=0;while(*s>='0'&&*s<='9'){if(++k>3)return 0;v=v*10+(unsigned)(*s++-'0');}if(!k||v>255)return 0;if(part<3){if(*s++!='.')return 0;}else if(*s)return 0;}return 1;}
static inline int psvalid209(const print_settings209 *s){return psip209(s->server)&&pslen209(s->port,6)<6&&psport209(s->port)&&psword209(s->queue,33,1)&&psword209(s->token,65,16);}
static inline void psdefaults209(print_settings209 *s){pscopy209(s->server,"10.0.2.2",16);pscopy209(s->port,"9200",6);pscopy209(s->queue,"office",33);pscopy209(s->token,"",65);}
static inline int psregistry209(print_settings209 *s,int write){rede_request54 r={0};r.version=REDE54_ABI;r.op=write?R54_PRINT_SET209:R54_PRINT_GET209;for(unsigned i=0;write&&i<sizeof *s;i++)r.path[i]=((const char*)s)[i];int rc=(int)RedeFsCall(&r);if(!rc&&!write)for(unsigned i=0;i<sizeof *s;i++)((char*)s)[i]=r.path[i];return !rc;}
/* Four editable fields; keep the secret masked even while editing. */
static inline char *psfield209(print_settings209 *s,unsigned n,unsigned *cap){switch(n){case 0:*cap=16;return s->server;case 1:*cap=6;return s->port;case 2:*cap=33;return s->queue;default:*cap=65;return s->token;}}
static inline int psedit209(print_settings209 *s,unsigned field,unsigned *pos,unsigned ch,unsigned scan){unsigned cap;char *v=psfield209(s,field,&cap);unsigned n=pslen209(v,cap);if(*pos>n)*pos=n;if(scan==0x4b){if(*pos)(*pos)--;return 1;}if(scan==0x4d){if(*pos<n)(*pos)++;return 1;}if(scan==0x47){*pos=0;return 1;}if(scan==0x4f){*pos=n;return 1;}if(ch==8||scan==0x53){unsigned at=*pos;if(ch==8){if(!at)return 1;at=--*pos;}if(at<n)for(unsigned j=at;j<n;j++)v[j]=v[j+1];return 1;}if(ch>=32&&ch<=126&&n+1<cap){for(unsigned j=n+1;j>*pos;j--)v[j]=v[j-1];v[(*pos)++]=(char)ch;return 1;}return 0;}
#endif
