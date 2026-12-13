#ifndef REDE_REGISTRY_BLOB214_H
#define REDE_REGISTRY_BLOB214_H
#include "registry214.h"
/* Large registry value for the FTP account/configuration record. Separate
 * commit region in the same two hives: no third settings file. */
#define REG214_BLOB_AT 8192u
#define REG214_BLOB_CAP 32768u
#define REG214_BLOB_DATA (REG214_BLOB_AT+512u)
#define REG214_BLOB_MAGIC 0x31425446u /* FTB1 */
typedef struct {u32 seq,len,crc;} reg214_blob;
typedef int (*reg214_reader)(void *,u32,void *,u32);
static inline int reg214_blob_source(void *c,u32 off,void *b,u32 n){return reg214_read((fatfile*)c,REG214_BLOB_DATA+off,b,n);}
static inline int reg214_blob_crc(reg214_reader read,void *ctx,u32 len,u32 *crc){
    u8 b[512];u32 c=~0u;
    for(u32 off=0;off<len;off+=512){u32 n=len-off;if(n>512)n=512;if(read(ctx,off,b,n))return -1;c=reg214_crc_update(c,b,n);}
    *crc=~c;return 0;
}
static inline int reg214_blob_check(fat32 *fs,const char *path,fatfile *f,reg214_blob *r){
    u8 h[512];u32 crc;
    if(fat_open(fs,path,f)||f->size<REG214_BLOB_DATA)return -1;
    if(reg214_read(f,REG214_BLOB_AT,h,512))return -2;
    r->seq=reg214_get(h+4);r->len=reg214_get(h+8);r->crc=reg214_get(h+12);
    if(!reg214_get(h))return -1; /* empty/uncommitted record */
    if(reg214_get(h)!=REG214_BLOB_MAGIC||!r->seq||!r->len||r->len>=REG214_BLOB_CAP||r->len>f->size-REG214_BLOB_DATA||reg214_get(h+16)!=reg214_crc(h,16,0))return -3;
    if(reg214_blob_crc(reg214_blob_source,f,r->len,&crc))return -2;
    return crc==r->crc?0:-3;
}
static inline int reg214_blob_load(fat32 *fs,fatfile *f,reg214_blob *r,int *which){
    fatfile a,b;reg214_blob x={0},y={0};int ra=reg214_blob_check(fs,REG214_A,&a,&x),rb=reg214_blob_check(fs,REG214_B,&b,&y);
    *which=0;*r=(reg214_blob){0};
    if(ra&&rb)return ra==-2||rb==-2?-2:ra==-3||rb==-3?-3:1;
    if(!ra&&(rb||x.seq>=y.seq)){*f=a;*r=x;*which=1;if(rb||x.seq!=y.seq)*which|=4;}
    else {*f=b;*r=y;*which=2;if(ra||x.seq!=y.seq)*which|=4;}
    if(ra==-2||rb==-2)*which|=8;
    return 0;
}
static inline int reg214_blob_commit_one(fat32 *fs,const char *path,const reg214_blob *record,reg214_reader read,void *ctx){
    fatfile f;u8 h[512]={0},b[512];reg214_blob verify;
    if(fat_open(fs,path,&f)||(!record->len||record->len>=REG214_BLOB_CAP))return -1;
    if(f.size<REG214_BLOB_DATA+REG214_BLOB_CAP&&fat_grow(&f,REG214_BLOB_DATA+REG214_BLOB_CAP))return -1;
    if(reg214_write(&f,REG214_BLOB_AT,h,512))return -1;
    for(u32 off=0;off<record->len;off+=512){u32 n=record->len-off;if(n>512)n=512;if(read(ctx,off,b,n)||reg214_write(&f,REG214_BLOB_DATA+off,b,n))return -1;}
    reg214_put(h,REG214_BLOB_MAGIC);reg214_put(h+4,record->seq);reg214_put(h+8,record->len);reg214_put(h+12,record->crc);reg214_put(h+16,reg214_crc(h,16,0));
    if(reg214_write(&f,REG214_BLOB_AT,h,512)||reg214_blob_check(fs,path,&f,&verify))return -1;
    return verify.seq==record->seq&&verify.len==record->len&&verify.crc==record->crc?0:-1;
}
static inline int reg214_blob_save(fat32 *fs,u32 len,reg214_reader read,void *ctx){
    fatfile f;reg214_blob r;int which=0,rc=reg214_blob_load(fs,&f,&r,&which);
    if(rc<0||!fs->write||(which&8)||r.seq==0xffffffffu||!len||len>=REG214_BLOB_CAP)return -1;
    r.seq++;r.len=len;if(reg214_blob_crc(read,ctx,len,&r.crc))return -1;
    const char *first=(which&3)==2?REG214_A:REG214_B,*second=(which&3)==2?REG214_B:REG214_A;
    if(reg214_blob_commit_one(fs,first,&r,read,ctx))return -1;
    return reg214_blob_commit_one(fs,second,&r,read,ctx)?1:0;
}
#endif
