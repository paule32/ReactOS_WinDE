/* Dedicated persistent printing sub-hive, shared by the GUI and text boot.
 * Two preallocated sectors with independent checksums, newest valid wins.
 * Keep the same value names in the live CM registry under HKCU/SOFTWARE.
 * Separate sub-hive is required because the text boot owns FAT exclusively. */
#include "../../userland/printing/settings209.h"
#define PRH209 "WIN32      /PRINT   R32"
typedef struct {ul32 magic,sequence,checksum;print_settings209 cfg;ul8 reserved[380];} print_hive209;
_Static_assert(sizeof(print_hive209)==512,"one sector");
static ul32 prcrc209(const print_hive209 *h){ul32 c=~0u;const ul8 *p=(const ul8*)h;for(unsigned i=0;i<sizeof *h;i++){ul8 b=(i>=8&&i<12)?0:p[i];c^=b;for(unsigned j=0;j<8;j++)c=(c>>1)^(0xedb88320u&(0u-(c&1u)));}return ~c;}
static int prvalid209(const print_hive209 *h){return h->magic==0x39325052u&&h->sequence&&h->checksum==prcrc209(h)&&psvalid209(&h->cfg);}
static int prread209(fatfile *f,unsigned off,print_hive209 *h){ul32 n=0;return fat_seek(f,off)||fat_read(f,h,sizeof *h,&n)||n!=sizeof *h;}
static int prsame209(const char *a,const char *b){while(*a&&*b&&*a==*b){a++;b++;}return *a==*b;}
/* CM keys are 40 bytes and values 108 bytes. Find existing HKCU SOFTWARE;
 * no arbitrary registry write API is exposed to Ring 3. */
typedef struct {ul32 parent;char name[32];ul32 reserved;} prkey209;
typedef struct {ul32 key,type,length;char name[32];ul8 data[64];} prvalue209;
static inline int prmirror209(prkey209 *keys,prvalue209 *vals,const print_settings209 *cfg,int apply){
    unsigned user=0,key=0,slot[4];const char *names[]={"PrintServer","PrintPort","PrintQueue","PrintToken"};
    const char *data[]={cfg->server,cfg->port,cfg->queue,cfg->token};
    for(unsigned i=0;i<32;i++)if(keys[i].parent==1&&prsame209(keys[i].name,"HKEY_CURRENT_USER"))user=i+1;
    if(!user)return 0;
    for(unsigned i=0;i<32;i++)if(keys[i].parent==user&&prsame209(keys[i].name,"SOFTWARE"))key=i+1;
    if(!key)return 0;
    for(unsigned j=0;j<4;j++){slot[j]=32;for(unsigned i=0;i<32;i++)if(vals[i].key==key&&prsame209(vals[i].name,names[j])){slot[j]=i;break;}
        if(slot[j]==32)for(unsigned i=0;i<32;i++){int used=0;for(unsigned k=0;k<j;k++)if(slot[k]==i)used=1;if(!vals[i].key&&!used){slot[j]=i;break;}}
        if(slot[j]==32)return 0;}
    if(apply)for(unsigned j=0;j<4;j++){prvalue209 *v=vals+slot[j];*v=(prvalue209){0};v->key=key;v->type=j==3?3:1;v->length=pslen209(data[j],64)+(j!=3);pscopy209(v->name,names[j],32);for(unsigned i=0;i<v->length;i++)v->data[i]=(ul8)data[j][i];}
    return 1;
}
static int print_registry209(ul_shell54 *s,rede_request54 *r){
    print_settings209 cfg;fatfile f;print_hive209 a,b,*latest=0;int write=r->op==R54_PRINT_SET209;
    if(write){for(unsigned i=0;i<sizeof cfg;i++)((char*)&cfg)[i]=r->path[i];if(!psvalid209(&cfg))return -1;
        print_settings209 clean;pscopy209(clean.server,cfg.server,16);pscopy209(clean.port,cfg.port,6);pscopy209(clean.queue,cfg.queue,33);pscopy209(clean.token,cfg.token,65);cfg=clean;}
    if(s->format_pending)return -1;
    if(!s->mounted){rede_request54 q={0};if(mount(s,&q))return -1;}
    if(fat_open(&s->fs,PRH209,&f)){
        if(!write||!s->fs.write)return -1;
        (void)fat_mkdir(&s->fs,"WIN32      ");
        if(fat_create(&s->fs,PRH209,&f)||fat_grow(&f,1024))return -1;
    }
    if(f.size!=1024||prread209(&f,0,&a)||prread209(&f,512,&b))return -1;
    if(prvalid209(&a))latest=&a;
    if(prvalid209(&b)&&(!latest||b.sequence>latest->sequence))latest=&b;
    if(!write){if(!latest)return -1;cfg=latest->cfg;}
#if defined(REDE_FREESTANDING) && defined(__i386__)
    prkey209 *keys=(prkey209*)(uintptr_t)0x30000u;prvalue209 *vals=(prvalue209*)(uintptr_t)(0x30000u+32u*40u);
    if(!prmirror209(keys,vals,&cfg,0))return -1;
#endif
    if(write){
        if(!s->fs.write||(latest&&latest->sequence==0xffffffffu))return -1;
        print_hive209 record={0};record.magic=0x39325052u;record.sequence=latest?latest->sequence+1:1;record.cfg=cfg;record.checksum=prcrc209(&record);
        ul32 n=0;unsigned offset=latest==&a?512:0;
        if(fat_seek(&f,offset)||fat_write(&f,&record,sizeof record,&n)||n!=sizeof record)return -1;
        /* Read back the committed record before reporting success. */
        if(prread209(&f,offset,&a)||!prvalid209(&a)||a.sequence!=record.sequence)return -1;
    }
#if defined(REDE_FREESTANDING) && defined(__i386__)
    (void)prmirror209(keys,vals,&cfg,1);
#endif
    if(!write)for(unsigned i=0;i<sizeof cfg;i++)r->path[i]=((const char*)&cfg)[i];
    return 0;
}
