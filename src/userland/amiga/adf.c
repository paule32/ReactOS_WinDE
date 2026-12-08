#include "adf.h"
static unsigned get(const unsigned char*b,unsigned i){b+=i*4;return ((unsigned)b[0]<<24)|((unsigned)b[1]<<16)|((unsigned)b[2]<<8)|b[3];}
static void put(unsigned char*b,unsigned i,unsigned v){b+=i*4;b[0]=v>>24;b[1]=v>>16;b[2]=v>>8;b[3]=v;}
static void zero(unsigned char*b){for(unsigned i=0;i<512;i++)b[i]=0;}
static unsigned sum(const unsigned char*b){unsigned s=0;for(unsigned i=0;i<128;i++)s+=get(b,i);return s;}
static void fix(unsigned char*b,unsigned i){put(b,i,0);put(b,i,0u-sum(b));}
static int block(unsigned n){return n>=2&&n<ADF_BLOCKS;}
static unsigned length(const char*s){unsigned n=0;while(s[n])n++;return n;}
static int up(int c){return c>='a'&&c<='z'?c-32:c;}
static int name_ok(const char*s){unsigned n=length(s);if(!n||n>30)return 0;for(unsigned i=0;i<n;i++)if((unsigned char)s[i]<32||s[i]==':'||s[i]=='/'||(unsigned char)s[i]>=127)return 0;return 1;}
static void name_put(unsigned char*b,const char*s){unsigned n=length(s);b[432]=n;for(unsigned i=0;i<n;i++)b[433+i]=s[i];}
static int same(const unsigned char*b,const char*s){unsigned n=length(s);if(n!=b[432]||n>30)return 0;for(unsigned i=0;i<n;i++)if(up(b[433+i])!=up((unsigned char)s[i]))return 0;return 1;}
static unsigned hash(const char*s){unsigned h=length(s);while(*s)h=(h*13+up((unsigned char)*s++))&2047;return h%72;}
static void bit(unsigned char*b,unsigned n,int free){n-=2;unsigned i=1+n/32,v=get(b,i),mask=1u<<(n%32);put(b,i,free?v|mask:v&~mask);}
static int freebit(const unsigned char*b,unsigned n){n-=2;return (get(b,1+n/32)>>(n%32))&1;}
static int header(adf174*d,unsigned n,unsigned char*b){return block(n)&&d->read(d->ctx,n,b)&&get(b,0)==2&&!sum(b)&&b[432]<=30;}
static int root(adf174*d,unsigned char*b){unsigned char boot[512];return d->read(d->ctx,0,boot)&&boot[0]=='D'&&boot[1]=='O'&&boot[2]=='S'&&boot[3]==0&&header(d,ADF_ROOT,b)&&get(b,127)==1&&get(b,3)==72&&get(b,78)==0xffffffffu&&block(get(b,79))&&get(b,79)!=ADF_ROOT;}
int adf_format(adf174*d,const char*label){if(!name_ok(label))return 0;unsigned char b[512];zero(b);for(unsigned n=0;n<ADF_BLOCKS;n++)if(!d->write(d->ctx,n,b))return 0;
 b[0]='D';b[1]='O';b[2]='S';put(b,2,ADF_ROOT);put(b,1,~(get(b,0)+ADF_ROOT));if(!d->write(d->ctx,0,b))return 0;
 zero(b);for(unsigned n=2;n<ADF_BLOCKS;n++)bit(b,n,n!=ADF_ROOT&&n!=ADF_ROOT+1);fix(b,0);if(!d->write(d->ctx,ADF_ROOT+1,b))return 0;
 zero(b);put(b,0,2);put(b,3,72);put(b,78,0xffffffffu);put(b,79,ADF_ROOT+1);put(b,127,1);name_put(b,label);fix(b,5);return d->write(d->ctx,ADF_ROOT,b);
}
/* Return 0=absent, -1=invalid chain, otherwise block number. */
static int lookup(adf174*d,unsigned parent,const unsigned char*b,const char*s){unsigned n=get(b,6+hash(s));unsigned char h[512];for(unsigned k=0;n&&k<ADF_BLOCKS;k++){if(!header(d,n,h)||get(h,1)!=n||get(h,125)!=parent)return -1;if(same(h,s))return (int)n;n=get(h,124);}return n?-1:0;}
static int resolve(adf174*d,const char*p,unsigned *id,unsigned char*b){*id=ADF_ROOT;if(!root(d,b))return 0;while(*p){char s[31];unsigned n=0;while(*p&&*p!='/'){if(n==30)return 0;s[n++]=*p++;}s[n]=0;if(*p)p++;if(!name_ok(s))return 0;int q=lookup(d,*id,b,s);if(q<=0||!header(d,(unsigned)q,b)||get(b,127)!=2)return 0;*id=(unsigned)q;}return 1;}
int adf_dir(adf174*d,const char*p,int(*visit)(void*,const char*,int,unsigned),void*ctx){unsigned char b[512],h[512],seen[220]={0};unsigned parent;if(!resolve(d,p,&parent,b))return 0;for(unsigned i=0;i<72;i++){unsigned n=get(b,i+6);while(n){if(!block(n)||seen[n/8]&(1u<<(n%8))||!header(d,n,h)||get(h,1)!=n||get(h,125)!=parent)return 0;seen[n/8]|=1u<<(n%8);unsigned t=get(h,127);if(t!=2&&t!=0xfffffffdu)return 0;char s[31];for(unsigned j=0;j<h[432];j++)s[j]=h[433+j];s[h[432]]=0;if(!visit(ctx,s,t==2,get(h,81)))return 2;n=get(h,124);}}return 1;}
int adf_mkdir(adf174*d,const char*p){char parentpath[128];unsigned len=length(p),split=0;if(!len||len>=sizeof parentpath)return 0;for(unsigned i=0;i<len;i++)if(p[i]=='/')split=i+1;for(unsigned i=0;i<split;i++)parentpath[i]=p[i];parentpath[split]=0;const char*s=p+split;if(!name_ok(s))return 0;
 unsigned char r[512],b[512],map[512],h[512];unsigned parent;if(!root(d,r)||!resolve(d,parentpath,&parent,b)||lookup(d,parent,b,s)!=0)return 0;unsigned bm=get(r,79);if(!d->read(d->ctx,bm,map)||sum(map)||freebit(map,ADF_ROOT)||freebit(map,bm)||freebit(map,parent))return 0;unsigned n;for(n=2;n<ADF_BLOCKS;n++)if(freebit(map,n))break;if(n==ADF_BLOCKS)return 0;
 /* Mark bitmap invalid before writes. An interrupted update is detectable. */
 put(r,78,0);fix(r,5);if(!d->write(d->ctx,ADF_ROOT,r))return 0;
 zero(h);put(h,0,2);put(h,1,n);put(h,124,get(b,6+hash(s)));put(h,125,parent);put(h,127,2);name_put(h,s);fix(h,5);if(!d->write(d->ctx,n,h))return 0;
 bit(map,n,0);fix(map,0);if(!d->write(d->ctx,bm,map))return 0;
 put(b,6+hash(s),n);if(parent==ADF_ROOT){put(b,78,0xffffffffu);fix(b,5);return d->write(d->ctx,parent,b);}fix(b,5);if(!d->write(d->ctx,parent,b))return 0;put(r,78,0xffffffffu);fix(r,5);return d->write(d->ctx,ADF_ROOT,r);
}
