/* Redundant display registry sub-hive, newest valid sector wins. */
#define DRH213 "WIN32      /DISPLAY R32"
typedef struct {ul32 magic,sequence,checksum,mode;ul8 reserved[496];} display_hive213;
_Static_assert(sizeof(display_hive213)==512,"display hive sector");
static ul32 display_crc213(const display_hive213 *h){ul32 c=~0u;const ul8 *p=(const ul8*)h;for(unsigned i=0;i<sizeof *h;i++){c^=(i>=8&&i<12)?0:p[i];for(unsigned j=0;j<8;j++)c=(c>>1)^(0xedb88320u&(0u-(c&1u)));}return ~c;}
static int display_valid213(const display_hive213 *h){return h->magic==0x33324452u&&h->sequence&&h->mode<DISPLAY213_COUNT&&h->checksum==display_crc213(h);}
static int display_read213(fatfile *f,unsigned off,display_hive213 *h){ul32 n=0;return fat_seek(f,off)||fat_read(f,h,sizeof *h,&n)||n!=sizeof *h;}
static inline int display_mirror213(prkey209 *keys,prvalue209 *vals,unsigned mode){
    unsigned user=0,key=0,slot=32;
    for(unsigned i=0;i<32;i++)if(keys[i].parent==1&&prsame209(keys[i].name,"HKEY_CURRENT_USER"))user=i+1;
    if(!user)return 0;
    for(unsigned i=0;i<32;i++)if(keys[i].parent==user&&prsame209(keys[i].name,"SOFTWARE"))key=i+1;
    if(!key)return 0;
    for(unsigned i=0;i<32;i++)if(vals[i].key==key&&prsame209(vals[i].name,"DisplayMode")){slot=i;break;}
    if(slot==32)for(unsigned i=0;i<32;i++)if(!vals[i].key){slot=i;break;}
    if(slot==32)return 0;
    prvalue209 *v=vals+slot;*v=(prvalue209){0};v->key=key;v->type=4;v->length=4;pscopy209(v->name,"DisplayMode",32);v->data[0]=(ul8)mode;return 1;
}
static int display_registry213(ul_shell54 *s,rede_request54 *r){
    unsigned mode=r->offset;int write=r->op==R54_DISPLAY_SET213;
    fatfile f;display_hive213 a,b,*latest=0;
    if(*r->path||s->format_pending||(write&&mode>=DISPLAY213_COUNT))return -1;
    if(!s->mounted){rede_request54 q={0};if(mount(s,&q))return -1;}
    if(fat_open(&s->fs,DRH213,&f)){
        if(!write||!s->fs.write)return -1;
        (void)fat_mkdir(&s->fs,"WIN32      ");
        if(fat_create(&s->fs,DRH213,&f)||fat_grow(&f,1024))return -1;
    }
    if(f.size!=1024||display_read213(&f,0,&a)||display_read213(&f,512,&b))return -1;
    if(display_valid213(&a))latest=&a;
    if(display_valid213(&b)&&(!latest||b.sequence>latest->sequence))latest=&b;
    if(!write){if(!latest)return -1;mode=latest->mode;}
    if(write){
        if(!s->fs.write||(latest&&latest->sequence==0xffffffffu))return -1;
        display_hive213 record={0};record.magic=0x33324452u;record.sequence=latest?latest->sequence+1:1;record.mode=mode;record.checksum=display_crc213(&record);
        unsigned off=latest==&a?512:0;ul32 n=0;
        if(fat_seek(&f,off)||fat_write(&f,&record,sizeof record,&n)||n!=sizeof record)return -1;
        if(display_read213(&f,off,&a)||!display_valid213(&a)||a.sequence!=record.sequence||a.mode!=mode)return -1;
    }
#if defined(REDE_FREESTANDING) && defined(__i386__)
    (void)display_mirror213((prkey209*)(uintptr_t)0x30000u,(prvalue209*)(uintptr_t)(0x30000u+32u*40u),mode);
#endif
    r->offset=mode;return 0;
}
