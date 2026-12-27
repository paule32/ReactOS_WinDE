#ifndef REDE_REGISTRY214_H
#define REDE_REGISTRY214_H
#include "native.h"
#include "../userland/printing/settings209.h"
#define REG214_A "WIN32      /HIVESA  R32"
#define REG214_B "WIN32      /HIVESB  R32"
#define REG214_CM (32u*40u+32u*108u)
#define REG214_SIZE (4u+REG214_CM)
#define REG214_FILE 8192u
static inline u32 reg214_get(const u8 *p){return (u32)p[0]|(u32)p[1]<<8|(u32)p[2]<<16|(u32)p[3]<<24;}
static inline void reg214_put(u8 *p,u32 v){for(unsigned i=0;i<4;i++)p[i]=(u8)(v>>(i*8));}
static inline void reg214_copy(void *d,const void *s,unsigned n){u8 *a=d;const u8 *b=s;while(n--)*a++=*b++;}
static inline void reg214_zero(void *d,unsigned n){u8 *a=d;while(n--)*a++=0;}
static inline u32 reg214_crc_update(u32 c,const void *p,unsigned n){const u8 *b=p;for(unsigned i=0;i<n;i++){c^=b[i];for(unsigned j=0;j<8;j++)c=(c>>1)^(0xedb88320u&(0u-(c&1u)));}return c;}
static inline u32 reg214_crc(const void *p,unsigned n,int skip){const u8 *b=p;u32 c=~0u;for(unsigned i=0;i<n;i++){u8 byte=(skip&&i>=8&&i<12)?0:b[i];c=reg214_crc_update(c,&byte,1);}return ~c;}
static inline int reg214_eq(const char *a,const char *b){while(*a&&*b){char x=*a++,y=*b++;if(x>='a'&&x<='z')x-=32;if(y>='a'&&y<='z')y-=32;if(x!=y)return 0;}return *a==*b;}
static inline int reg214_name(const u8 *p)
{
    for (u32 i = 0; i < 32; i++)
    {
        u8 c = p[i];
        if (!c)
            return i != 0;
        if (c < 32 || c > 126 || c == '/' || c == '\\')
            return 0;
    }
    return 0;
}
/* The old CM format is private ASCII, bounded to 32 keys and 32 values. */
static inline int reg214_valid(const u8 *p)
{
    u32 n = reg214_get(p);
    const u8 *k = p + 4, *v = k + 32 * 40;
    if (n < 2 || n > 33 || reg214_get(k) != 0xffffffffu)
        return 0;
    for (u32 i = 1; i < 32; i++)
    {
        u32 parent = reg214_get(k + i * 40);
        if (!parent)
            continue;
        if (i + 1 >= n || parent > i || !reg214_get(k + (parent - 1) * 40) || !reg214_name(k + i * 40 + 4))
            return 0;
    }
    for (u32 i = 0; i < 32; i++, v += 108)
    {
        u32 id = reg214_get(v), type = reg214_get(v + 4), len = reg214_get(v + 8);
        if (!id)
            continue;
        if (id >= n || !reg214_get(k + (id - 1) * 40) ||
            (v[12] && !reg214_name(v + 12)) || len > 64 || (!len && type != 3))
            return 0;
        if (type == 4 && len != 4)
            return 0;
        if (type == 1 && v[44 + len - 1])
            return 0;
        if (type == 7 && (len < 2 || v[44 + len - 1] || v[44 + len - 2]))
            return 0;
        if (type != 1 && type != 3 && type != 4 && type != 7)
            return 0;
    }
    return 1;
}

static inline void reg214_defaults(u8 *p){
    static const char *names[]={"HKEY_LOCAL_MACHINE","HKEY_CURRENT_USER","SYSTEM","SOFTWARE","HARDWARE","CurrentControlSet","Services","Control","Enum","SOFTWARE","Environment"};
    static const u8 parents[]={1,1,2,2,2,4,7,7,7,3,3};
    reg214_zero(p,REG214_SIZE);reg214_put(p,13);reg214_put(p+4,~0u);
    for(unsigned i=0;i<11;i++){u8 *k=p+4+(i+1)*40;reg214_put(k,parents[i]);pscopy209((char*)k+4,names[i],32);}
}
static inline u8 *reg214_value(u8 *p,const char *name,int create){
    u8 *k=p+4,*v=k+32*40,*empty=0;unsigned user=0,key=0;
    for(unsigned i=0;i<32;i++)if(reg214_get(k+i*40)==1&&reg214_eq((char*)k+i*40+4,"HKEY_CURRENT_USER"))user=i+1;
    if(!user)return 0;
    for(unsigned i=0;i<32;i++)if(reg214_get(k+i*40)==user&&reg214_eq((char*)k+i*40+4,"SOFTWARE"))key=i+1;
    if(!key)return 0;
    for(unsigned i=0;i<32;i++,v+=108){if(reg214_get(v)==key&&reg214_eq((char*)v+12,name))return v;if(!reg214_get(v)&&!empty)empty=v;}
    if(!create||!empty)return 0;
    reg214_zero(empty,108);reg214_put(empty,key);pscopy209((char*)empty+12,name,32);return empty;
}
static inline int reg214_set(u8 *p,const char *name,u32 type,const void *data,unsigned len){u8 *v=reg214_value(p,name,1);if(!v||!len||len>64)return -1;reg214_put(v+4,type);reg214_put(v+8,len);reg214_zero(v+44,64);reg214_copy(v+44,data,len);return 0;}
static inline int reg214_print_set(u8 *p,const print_settings209 *cfg){u8 port[4];reg214_put(port,psport209(cfg->port));return reg214_set(p,"PrintServer",1,cfg->server,pslen209(cfg->server,16)+1)||reg214_set(p,"PrintPort",4,port,4)||reg214_set(p,"PrintQueue",1,cfg->queue,pslen209(cfg->queue,33)+1)||reg214_set(p,"PrintToken",3,cfg->token,pslen209(cfg->token,65));}
static inline int reg214_print_get(u8 *p,print_settings209 *cfg){
    const char *names[]={"PrintServer","PrintPort","PrintQueue","PrintToken"};char *dst[]={cfg->server,cfg->port,cfg->queue,cfg->token};unsigned cap[]={16,6,33,65};
    reg214_zero(cfg,sizeof *cfg);for(unsigned i=0;i<4;i++){u8 *v=reg214_value(p,names[i],0);if(!v)return -1;unsigned type=reg214_get(v+4),len=reg214_get(v+8);
        if(i==1&&type==4&&len==4){unsigned port=reg214_get(v+44),n=0;char digits[5];if(!port||port>65535)return -1;while(port){digits[n++]=(char)('0'+port%10);port/=10;}for(unsigned j=0;j<n;j++)dst[i][j]=digits[n-1-j];continue;}
        if(type!=(i==3?3u:1u))return -1;
        if(!len||len>cap[i]-(i==3))return -1;
        reg214_copy(dst[i],v+44,len);
    }
    return psvalid209(cfg)?0:-1;
}
static inline int reg214_read(fatfile *f,u32 at,void *b,u32 n){u32 done=0;return fat_seek(f,at)||fat_read(f,b,n,&done)||done!=n;}
static inline int reg214_write(fatfile *f,u32 at,const void *b,u32 n){u32 done=0;return fat_seek(f,at)||fat_write(f,b,n,&done)||done!=n;}
/* RVH1 format, identical to the original full CM snapshot. */
static inline int reg214_slot(fatfile *f,u32 off,u8 *p,u32 *seq){u8 h[512];if(f->size<off+512+REG214_SIZE)return -1;if(reg214_read(f,off,h,512))return -2;u32 magic=reg214_get(h);if((magic!=0x31485652u&&magic!=0x32485652u)||reg214_get(h+8)!=REG214_SIZE||!reg214_get(h+4))return -1;if(magic==0x32485652u&&reg214_get(h+16)!=reg214_crc(h,16,0))return -1;if(reg214_read(f,off+512,p,REG214_SIZE))return -2;if(reg214_get(h+12)!=reg214_crc(p,REG214_SIZE,0)||!reg214_valid(p))return -1;*seq=reg214_get(h+4);return 0;}
static inline int reg214_load(fat32 *fs,u8 *p,u32 *seq,int *which){
    fatfile a,b;u32 x=0,y=0;int ra=-1,rb=-1;
    if(!fat_open(fs,REG214_A,&a))ra=reg214_slot(&a,0,p,&x);
    if(!fat_open(fs,REG214_B,&b))rb=reg214_slot(&b,0,p,&y);
    *which=0;*seq=0;if(ra&&rb)return ra==-2||rb==-2?-2:-1;
    if(!ra&&(rb||x>=y)){if(reg214_slot(&a,0,p,&x))return -2;*which=1;*seq=x;if(rb||x!=y)*which|=4;}
    else {*which=2;*seq=y;if(ra||x!=y)*which|=4;}if(ra==-2||rb==-2)*which|=8;return 0;
}
static inline int reg214_commit_one(fat32 *fs,const char *name,const u8 *p,u32 seq){
    fatfile f;u8 h[512]={0};(void)fat_mkdir(fs,"WIN32      ");
    if(fat_open(fs,name,&f)&&fat_create(fs,name,&f))return -1;
    if(f.size<REG214_FILE&&fat_grow(&f,REG214_FILE))return -1;
    if(reg214_write(&f,0,h,512))return HIVE_SAVE_HEADER;
    if(reg214_write(&f,512,p,REG214_SIZE))return HIVE_SAVE_PAYLOAD;
    reg214_put(h,0x32485652u);reg214_put(h+4,seq);reg214_put(h+8,REG214_SIZE);reg214_put(h+12,reg214_crc(p,REG214_SIZE,0));reg214_put(h+16,reg214_crc(h,16,0));
    if(reg214_write(&f,0,h,512))return HIVE_SAVE_COMMIT;
    /* Verify every byte, without allocating a second snapshot on the stack. */
    u8 b[512];if(reg214_read(&f,0,b,512))return -1;for(unsigned i=0;i<512;i++)if(b[i]!=h[i])return -1;
    for(unsigned off=0;off<REG214_SIZE;off+=512){unsigned n=REG214_SIZE-off;if(n>512)n=512;if(reg214_read(&f,512+off,b,n))return -1;for(unsigned i=0;i<n;i++)if(b[i]!=p[off+i])return -1;}return 0;
}
static inline int reg214_commit(fat32 *fs,const u8 *p,u32 seq,int which){
    if(!fs->write||seq==0xffffffffu||!reg214_valid(p)||(which&8))return -1;
    /* Never overwrite the sole newest valid copy first. A is the primary
       when both contain the same generation. */
    const char *first=(which&3)==2?REG214_A:REG214_B,*second=(which&3)==2?REG214_B:REG214_A;
    int rc=reg214_commit_one(fs,first,p,seq+1);if(rc)return rc;
    if(reg214_commit_one(fs,second,p,seq+1))return 1;
    return 0;
}
/* Import old full CM and the dedicated sub-hives only before first commit. */
static inline int reg214_legacy_record(fat32 *fs,const char *name,u32 magic,u8 *out){
    fatfile f;u8 b[512];u32 seq=0;if(fat_open(fs,name,&f))return 0;
    for(unsigned off=0;off<1024;off+=512){if(reg214_read(&f,off,b,512))return -1;u32 n=reg214_get(b+4);if(reg214_get(b)==magic&&n>seq&&reg214_get(b+8)==reg214_crc(b,512,1)){if(magic==0x39325052u){print_settings209 cfg;reg214_copy(&cfg,b+12,sizeof cfg);if(!psvalid209(&cfg))continue;}else if(reg214_get(b+12)>=7)continue;reg214_copy(out,b,512);seq=n;}}
    return seq?1:0;
}
static inline int reg214_migrate(fat32 *fs,u8 *p,u32 *seq,int *which){
    fatfile f;u8 b[512];u32 x=0,y=0;int have=0,a=-1,z=-1;
    if(!fat_open(fs,"WIN32      /HIVES   R32",&f)){
        a=reg214_slot(&f,0,p,&x);z=reg214_slot(&f,8192,p,&y);if(a==-2||z==-2)return -2;
        if(!a&&(z||x>=y)){if(reg214_slot(&f,0,p,&x))return -2;have=1;}else if(!z)have=1;
    }
    if(!have){
        fatfile fa,fb;x=y=0;a=z=-1;if(!fat_open(fs,"HIVEA   DAT",&fa))a=reg214_slot(&fa,0,p,&x);if(!fat_open(fs,"HIVEB   DAT",&fb))z=reg214_slot(&fb,0,p,&y);if(a==-2||z==-2)return -2;
        if(!a&&(z||x>=y)){if(reg214_slot(&fa,0,p,&x))return -2;have=1;}else if(!z)have=1;
    }
    if(!have)reg214_defaults(p);
    int pr=reg214_legacy_record(fs,"WIN32      /PRINT   R32",0x39325052u,b);if(pr<0)return -2;
    if(pr){print_settings209 cfg;reg214_copy(&cfg,b+12,sizeof cfg);if(psvalid209(&cfg)){if(reg214_print_set(p,&cfg))return -2;have=1;}}
    int dr=reg214_legacy_record(fs,"WIN32      /DISPLAY R32",0x33324452u,b);if(dr<0)return -2;
    if(dr&&reg214_get(b+12)<7){if(reg214_set(p,"DisplayMode",4,b+12,4))return -2;have=1;}
    *seq=0;*which=0;if(!have)return 1;
    if(!fs->write)return 0;
    int result=reg214_commit(fs,p,0,0);if(result<0)return -2;
    if(result>0){*seq=1;*which=6;return 0;}
    *seq=1;*which=1;
    /* Only after both copies are verified remove obsolete backing files. */
    (void)fat_delete(fs,"WIN32      /HIVES   R32");(void)fat_delete(fs,"WIN32      /PRINT   R32");(void)fat_delete(fs,"WIN32      /DISPLAY R32");(void)fat_delete(fs,"HIVEA   DAT");(void)fat_delete(fs,"HIVEB   DAT");return 0;
}
static inline int reg214_open(fat32 *fs,u8 *p,u32 *seq,int *which){
    int r=reg214_load(fs,p,seq,which);if(r==-1)return reg214_migrate(fs,p,seq,which);
    if(!r&&(*which&4)&&!(*which&8)&&fs->write){const char *other=(*which&3)==1?REG214_B:REG214_A;if(!reg214_commit_one(fs,other,p,*seq))*which=1;}
    return r;
}
#endif
