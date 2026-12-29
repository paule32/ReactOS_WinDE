/* Exercise the real supervisor's ownership and FAT32 format on private RAM. */
#define main prior_storage115_main
#include "storage115_host.c"
#undef main
#define TEST_SECTORS197 131072u
static unsigned char *disk197;
static unsigned writes197;
static int deny_write228;
static int probe197(void *c, ul32 *n)
{
    (void)c;
    *n = TEST_SECTORS197;
    return 0;
}
static int read197(void *c, u32 l, void *b)
{
    (void)c;
    if (l >= TEST_SECTORS197) return -1;
    memcpy(b, disk197 + (size_t)l*512u, 512);
    return 0;
}
static int write197(void *c, u32 l, void *b)
{
    (void)c;
    if (l >= TEST_SECTORS197 || deny_write228) return -1;
    memcpy(disk197 + (size_t)l*512u, b, 512);
    writes197++;
    return 0;
}
static int issue197(unsigned op197)
{
    rede_request54 r;
    op(&r, op197);
    return call(&r) == 0;
}
#include "../native/registry_blob214.h"
#include "../native/registry_edit375.h"
#include "../native/registry_import378.h"
static int memory_read214(void *c,u32 off,void *b,u32 n){memcpy(b,(u8*)c+off,n);return 0;}
static void check_regedit375(const u8 *prior)
{
    u8 live[REG160_BYTES], reloaded[REG214_SIZE];
    memcpy(live,prior+4,sizeof live);
    reg375_edit string={.key=12,.type=REG375_SZ,.length=6,.data="hello"};
    reg375_edit binary={.key=11,.type=REG375_BINARY,.before=17,.length=4,
                       .name="OtherBinary",.data={0x00,0x11,0xfe,0xff}};
    u8 boot[REG214_SIZE];
    memcpy(boot,prior,sizeof boot);
    u8 old_binary[16]={1,2};
    assert(!reg214_set(boot,"OtherBinary",3,old_binary,sizeof old_binary));
    memcpy(live,boot+4,sizeof live);
    memcpy(binary.old_data,old_binary,sizeof old_binary);
    u8 *mode=reg214_value(boot,"DisplayMode",0);
    assert(mode && reg214_get(mode+4)==4 && reg214_get(mode+8)==4);
    reg375_edit number={.key=11,.type=REG375_DWORD,.before=5,.length=4,
                        .name="DisplayMode",.data={0xff,0xff,0xff,0xff}};
    memcpy(number.old_data,mode+44,4);
    assert(ul_registry_edit375(&service,live,&string)==REG375_SAVED);
    assert(ul_registry_edit375(&service,live,&string)==REG375_CHANGED);
    deny_write228=1;
    assert(ul_registry_edit375(&service,live,&binary)==REG375_STORAGE);
    deny_write228=0;
    assert(ul_registry_edit375(&service,live,&binary)==REG375_SAVED);
    assert(ul_registry_edit375(&service,live,&number)==REG375_SAVED);

    fat32 reopened;
    assert(!fat_mount(&reopened,0,read197,write197,TEST_SECTORS197));
    u32 seq; int which;
    assert(!reg214_load(&reopened,reloaded,&seq,&which));
    assert(!strcmp((char *)reg214_value(reloaded,"OtherSetting",0)+44,"preserved"));
    u8 *found=reg214_value(reloaded,"OtherBinary",0);
    assert(found && reg214_get(found+8)==4 && !memcmp(found+44,binary.data,4));
    found=reg214_value(reloaded,"DisplayMode",0);
    assert(found && reg214_get(found+44)==UINT32_MAX);
    string.before=7;
    memcpy(string.old_data,string.data,6);
    string.length=1;
    string.data[0]=0;
    assert(ul_registry_edit375(&service,live,&string)==REG375_SAVED);
    assert(!reg214_load(&reopened,reloaded,&seq,&which));
    unsigned slot;
    string.before=2; string.old_data[0]=0;
    assert(reg375_slot(reloaded+4,&string,&slot)==REG375_SAVED);
    binary.before=5;
    memcpy(binary.old_data,binary.data,4);
    binary.length=0;
    assert(ul_registry_edit375(&service,live,&binary)==REG375_SAVED);
    assert(!reg214_load(&reopened,reloaded,&seq,&which));
    assert(!reg214_get(reg214_value(reloaded,"OtherBinary",0)+8));
    puts("Registry editor: durable string, unnamed default, bytes, DWORD, failed write and stale draft OK");
}

static void check_manage377(void)
{
    u8 live[REG160_BYTES], reloaded[REG214_SIZE], backup[REG160_BYTES];
    u32 seq; int which;
    assert(!reg214_load(&service.fs,reloaded,&seq,&which));
    memcpy(live,reloaded+4,sizeof live);
    u32 next=reg214_get(reloaded);
    unsigned key=next, child=key+1;
    reg375_edit change={.action=REG377_KEY_CREATE,.key=11,.new_name="Example"};
    assert(ul_registry_manage377(&service,live,&next,&change)==(key<<8));
    assert(next==child);
    strcpy(change.new_name,"example");
    assert(ul_registry_manage377(&service,live,&next,&change)==REG377_DUPLICATE);
    change.key=key;
    strcpy(change.new_name,"Child");
    assert(ul_registry_manage377(&service,live,&next,&change)==(child<<8));
    assert(next==child+1);

    change=(reg375_edit){.action=REG377_KEY_RENAME,.key=key,.parent=11,
                         .name="Example",.new_name="Renamed"};
    memcpy(backup,live,sizeof live);
    deny_write228=1;
    assert(ul_registry_manage377(&service,live,&next,&change)==REG375_STORAGE);
    assert(!memcmp(backup,live,sizeof live));
    deny_write228=0;
    assert(ul_registry_manage377(&service,live,&next,&change)==(key<<8));
    assert(!strcmp((char *)reg377_key_at(live,key)+4,"Renamed"));
    assert(reg214_get(reg377_key_at(live,child))==key);
    assert(ul_registry_manage377(&service,live,&next,&change)==REG375_CHANGED);

    const unsigned types[]={REG375_SZ,REG375_BINARY,REG375_DWORD};
    const unsigned lengths[]={1,0,4};
    const char *names[]={"String","Bytes","Number"};
    unsigned slots[3];
    for (unsigned i=0; i<3; ++i)
    {
        change=(reg375_edit){.action=REG377_VALUE_CREATE,.key=child,.type=types[i]};
        strcpy(change.new_name,names[i]);
        unsigned result=ul_registry_manage377(&service,live,&next,&change);
        assert(!(result&255) && (result>>8)>0);
        slots[i]=(result>>8)-1;
        const u8 *v=reg377_value_at(live,slots[i]);
        assert(reg214_get(v)==child && reg214_get(v+4)==types[i] &&
               reg214_get(v+8)==lengths[i] && !reg214_get(v+44));
    }
    change=(reg375_edit){.action=REG377_VALUE_RENAME,.key=child,.name="Bytes",
                         .type=REG375_BINARY,.before=1,.new_name="number"};
    assert(ul_registry_manage377(&service,live,&next,&change)==REG377_DUPLICATE);
    strcpy(change.new_name,"Octets");
    assert(ul_registry_manage377(&service,live,&next,&change)==((slots[1]+1)<<8));
    change.action=REG377_VALUE_DELETE;
    strcpy(change.name,"Octets");
    assert(ul_registry_manage377(&service,live,&next,&change)==REG375_SAVED);
    assert(!reg214_get(reg377_value_at(live,slots[1])));

    fat32 reopened;
    assert(!fat_mount(&reopened,0,read197,write197,TEST_SECTORS197));
    assert(!reg214_load(&reopened,reloaded,&seq,&which));
    assert(reg214_get(reloaded)==next);
    assert(!strcmp((char *)reg377_key_at(reloaded+4,key)+4,"Renamed"));
    change=(reg375_edit){.key=child,.name="Number"};
    unsigned empty, found=reg375_find(reloaded+4,&change,&empty);
    assert(found<REG160_VALUES && reg214_get(reg377_value_at(reloaded+4,found)+4)==REG375_DWORD);
    strcpy(change.name,"Octets");
    assert(reg375_find(reloaded+4,&change,&empty)==REG160_VALUES);

    change=(reg375_edit){.action=REG377_KEY_DELETE,.key=key,.parent=11,.name="Renamed"};
    const uint32_t mask=reg377_tree(live,key);
    change.stamp=reg377_stamp(live,mask);
    u8 *value=reg377_value_at(live,slots[2]);
    value[44]=1;
    assert(ul_registry_manage377(&service,live,&next,&change)==REG375_CHANGED);
    value[44]=0;
    assert(ul_registry_manage377(&service,live,&next,&change)==(11u<<8));
    assert(!reg214_get(reg377_key_at(live,key)) && !reg214_get(reg377_key_at(live,child)));
    assert(!reg214_load(&reopened,reloaded,&seq,&which));
    assert(!reg214_get(reg377_key_at(reloaded+4,key)) &&
           !reg214_get(reg377_key_at(reloaded+4,child)));
    for (unsigned i=0; i<REG160_VALUES; ++i)
        assert(!reg377_contains(mask,reg214_get(reg377_value_at(reloaded+4,i))));
    assert(!strcmp((char *)reg214_value(reloaded,"OtherSetting",0)+44,"preserved"));
    change=(reg375_edit){.action=REG377_KEY_CREATE,.key=11,.new_name="After deletion"};
    assert(ul_registry_manage377(&service,live,&next,&change)==((child+1)<<8));
    change=(reg375_edit){.action=REG377_KEY_DELETE,.key=2,.parent=1,.name="HKEY_LOCAL_MACHINE"};
    assert(ul_registry_manage377(&service,live,&next,&change)==REG377_PROTECTED);
    puts("Registry context actions: FAT reload, duplicate names, stale subtree, rollback and monotonic keys OK");
}

static unsigned lookup_value378(const u8 *cm, unsigned key, const char *name)
{
    reg375_edit find={.key=key};
    strcpy(find.name,name);
    unsigned empty, found=reg375_find(cm,&find,&empty);
    assert(found<REG160_VALUES);
    return found;
}

static void check_import_export378(void)
{
    static registry160_wire view;
    static u8 exported[REG378_LIMIT], copy[REG378_LIMIT];
    static const char legacy[]=
        "REGEDIT4\r\n"
        "; import a selected branch\r\n"
        "[HKEY_CURRENT_USER\\Environment\\ImportTest]\r\n"
        "@=\"Default\"\r\n"
        "\"Quoted\"=\"A \\\\ B \\\"C\\\"\"\r\n"
        "\"Bytes\"=hex:00,11,\\\r\n"
        "  ff\r\n"
        "\"EmptyBinary\"=hex:\r\n"
        "\"Number\"=dword:fedcba98\r\n"
        "\"List\"=hex(7):41,00,42,00,00\r\n"
        "\"RawString\"=hex(1):41,00,42,00\r\n"
        "[HKEY_CURRENT_USER\\Environment\\ImportTest\\EmptyChild]\r\n";
    u8 live[REG160_BYTES], before[REG160_BYTES], reloaded[REG214_SIZE];
    u32 seq; int which;
    assert(!reg214_load(&service.fs,reloaded,&seq,&which));
    memcpy(live,reloaded+4,sizeof live);
    u32 next=reg214_get(reloaded);
    unsigned key=next, child=next+1;
    assert(ul_registry_import378(&service,live,&next,(const u8 *)legacy,sizeof legacy-1)==REG378_OK);
    assert(next==child+1 && reg214_get(reg377_key_at(live,child))==key);
    assert(ul_registry_import378(&service,live,&next,(const u8 *)legacy,sizeof legacy-1)==REG378_EMPTY);

    fat32 reopened;
    assert(!fat_mount(&reopened,0,read197,write197,TEST_SECTORS197));
    assert(!reg214_load(&reopened,reloaded,&seq,&which));
    memcpy(view.keys,reloaded+4,sizeof view.keys);
    memcpy(view.values,reloaded+4+sizeof view.keys,sizeof view.values);
    unsigned omitted, size=reg378_export(&view,key,exported,sizeof exported,&omitted);
    assert(size>2 && !omitted && exported[0]==0xff && exported[1]==0xfe);
    char ascii[4096];
    assert(size/2<=sizeof ascii);
    for (unsigned i=1; i<size/2; ++i) ascii[i-1]=(char)exported[i*2];
    ascii[size/2-1]=0;
    assert(strstr(ascii,"[HKEY_CURRENT_USER\\Environment\\ImportTest\\EmptyChild]"));
    assert(!strstr(ascii,"[HKEY_LOCAL_MACHINE]"));
    assert(strstr(ascii,"@=\"Default\"") && strstr(ascii,"dword:FEDCBA98"));
    assert(strstr(ascii,"hex:00,11,FF") && strstr(ascii,"hex(7):41,00,00,00,42,00,00,00,00,00"));

    fatfile file;
    assert(!fat_create(&service.fs,"BRANCH  REG",&file) && !fat_grow(&file,size));
    assert(!reg214_write(&file,0,exported,size));
    assert(!fat_open(&reopened,"BRANCH  REG",&file) && !reg214_read(&file,0,copy,size));
    assert(!memcmp(exported,copy,size));

    static const char invalid[]="REGEDIT4\n[HKEY_CURRENT_USER\\Environment\\ImportTest]\n"
                                "\"Number\"=dword:12345678\n\"Bad\"=hex:0Q\n";
    memcpy(before,live,sizeof live);
    u32 old_seq=seq;
    unsigned rc=ul_registry_import378(&service,live,&next,(const u8 *)invalid,sizeof invalid-1);
    assert((rc&255)==REG378_SYNTAX && (rc>>8)==4);
    assert(!memcmp(live,before,sizeof live) && !reg214_load(&reopened,reloaded,&seq,&which) && seq==old_seq);
    static const char token[]="REGEDIT4\n[HKEY_CURRENT_USER\\SOFTWARE]\n\"PrintToken\"=-\n";
    rc=ul_registry_import378(&service,live,&next,(const u8 *)token,sizeof token-1);
    assert((rc&255)==REG378_PROTECTED && !memcmp(live,before,sizeof live));

    static const char erase[]="REGEDIT4\n[HKEY_CURRENT_USER\\Environment\\ImportTest]\n"
                              "\"Bytes\"=-\n[-HKEY_CURRENT_USER\\Environment\\ImportTest\\EmptyChild]\n";
    deny_write228=1;
    assert(ul_registry_import378(&service,live,&next,(const u8 *)erase,sizeof erase-1)==REG378_IO);
    assert(!memcmp(live,before,sizeof live));
    deny_write228=0;
    assert(ul_registry_import378(&service,live,&next,(const u8 *)erase,sizeof erase-1)==REG378_OK);
    assert(!reg214_get(reg377_key_at(live,child)));
    assert(!reg214_load(&reopened,reloaded,&seq,&which));
    assert(!reg214_get(reg377_key_at(reloaded+4,child)));
    assert(ul_registry_import378(&service,live,&next,copy,size)==REG378_OK);
    assert(next==child+2 && reg214_get(reg377_key_at(live,child+1))==key);
    assert(!reg214_load(&reopened,reloaded,&seq,&which));
    const u8 *raw=reg377_value_at(reloaded+4,lookup_value378(reloaded+4,key,"RawString"));
    assert(reg214_get(raw+8)==4 && !memcmp(raw+44,"A\0B",4));
    const u8 *bytes=reg377_value_at(reloaded+4,lookup_value378(reloaded+4,key,"Bytes"));
    assert(reg214_get(bytes+8)==3 && !memcmp(bytes+44,"\0\x11\xff",3));
    assert(!strcmp((char *)reg214_value(reloaded,"OtherSetting",0)+44,"preserved"));

    memcpy(view.keys,reloaded+4,sizeof view.keys);
    memcpy(view.values,reloaded+4+sizeof view.keys,sizeof view.values);
    assert(reg378_export(&view,1,copy,sizeof copy,&omitted)>size && omitted==1);
    assert(!reg378_export(&view,1,copy,8,&omitted));
    puts(".reg: selected branch, full export, encoding, FAT remount, typed values and transactional errors OK");
}
#include "../userland/advapi32/advapi32.h"
#include "../common/wallpaper361.h"

unsigned registry_test_call336(rede_registry336 *r)
{
    assert(ul_copy46(&p,space,req,r,sizeof *r,1));
    unsigned status=ul_shell_service54(&service,&p,space,REDE_REGISTRY336,req,0);
    if (!status) assert(ul_copy46(&p,space,req,r,sizeof *r,0));
    return status;
}

static void check_registry_api336(void)
{
    u8 saved[REG214_SIZE], cm[REG160_BYTES];
    u32 seq,next;
    int which;
    assert(!reg214_load(&service.fs,saved,&seq,&which));
    memcpy(cm,saved+4,sizeof cm);
    next=reg214_get(saved);
    service.registry_next336=&next;
    service.registry_live336=cm;
    REDE_HKEY key, read_key, software, blocked;
    uint32_t disposition,size,type;
    assert(RegOpenKeyExA(HKEY_LOCAL_MACHINE,"",0,KEY_SET_VALUE,&blocked)==REG336_ACCESS_DENIED);
    assert(RegOpenKeyExA(HKEY_CURRENT_USER,"Software",0,KEY_READ,&software)==REG336_OK);
    size=0;
    assert(RegQueryValueExA(software,"PrintToken",0,0,0,&size)==REG336_ACCESS_DENIED);
    assert(RegCloseKey(software)==REG336_OK);
    assert(RegOpenKeyExA(HKEY_CURRENT_USER,"Stage 336",0,KEY_READ,&blocked)==REG336_NOT_FOUND);
    assert(RegCreateKeyExA(HKEY_CURRENT_USER,"Stage 336\\Nested",0,0,REG_OPTION_NON_VOLATILE,
                          KEY_ALL_ACCESS,0,&key,&disposition)==REG336_OK);
    assert(disposition==REG_CREATED_NEW_KEY);
    assert(RegCreateKeyExA(HKEY_CURRENT_USER,"stage 336\\NESTED",0,0,0,KEY_READ,0,
                          &read_key,&disposition)==REG336_OK);
    assert(disposition==REG_OPENED_EXISTING_KEY);
    const u8 text[]="persistent";
    u8 number[]={0x78,0x56,0x34,0x12};
    assert(RegSetValueExA(read_key,0,0,REG_SZ,text,sizeof text)==REG336_ACCESS_DENIED);
    assert(RegSetValueExA(key,0,0,REG_SZ,text,sizeof text)==REG336_OK);
    assert(RegSetValueExA(key,"Number",0,REG_DWORD,number,sizeof number)==REG336_OK);
    assert(RegSetValueExA(key,"Empty",0,REG_BINARY,0,0)==REG336_OK);
    assert(RegSetValueExA(key,"Number",0,REG_DWORD,text,2)==REG336_INVALID_DATA);
    size=0;
    assert(RegQueryValueExA(read_key,0,0,&type,0,&size)==REG336_OK);
    assert(size==sizeof text && type==REG_SZ);
    u8 value[64]={0};
    size=1;
    assert(RegQueryValueExA(read_key,0,0,&type,value,&size)==REG336_MORE_DATA);
    assert(size==sizeof text && !value[0]);
    deny_write228=1;
    number[0]=0;
    assert(RegSetValueExA(key,"Number",0,REG_DWORD,number,sizeof number)==REG336_WRITE_FAULT);
    deny_write228=0;
    size=sizeof value;
    assert(RegQueryValueExA(read_key,"number",0,&type,value,&size)==REG336_OK &&
           size==4 && type==REG_DWORD && value[0]==0x78);
    assert(RegCloseKey(key)==REG336_OK && RegCloseKey(key)==REG336_INVALID_HANDLE);
    assert(RegCloseKey(read_key)==REG336_OK);

    rede_registry336 tile={.version=REDE_REGISTRY_ABI336,.operation=REG336_SET,.key=REDE_HKCU336,
        .path=WALL336_KEY,.name=WALL336_VALUE,.type=REG_BINARY,.size=sizeof(wallpaper336_pattern),
        .data={WALL336_PATTERN_VERSION,WALL336_READY|WALL336_ACTIVE,0x81}};
    unsigned before=next;
    deny_write228=1;
    assert(ul_registry_api336(&service,&tile,1)==REG336_WRITE_FAULT && before==next);
    assert(RegOpenKeyExA(HKEY_CURRENT_USER,WALL336_KEY,0,KEY_READ,&key)==REG336_NOT_FOUND);
    deny_write228=0;
    assert(ul_registry_api336(&service,&tile,1)==REG336_OK);
    memset(cm,0,sizeof cm);
    fat32 reopened;
    assert(!fat_mount(&reopened,0,read197,write197,TEST_SECTORS197));
    assert(!reg214_load(&reopened,saved,&seq,&which));
    assert(reg214_get(saved)==next);
    ul_registry_restore336(&service);
    assert(!memcmp(cm,saved+4,sizeof cm));
    assert(RegOpenKeyExA(HKEY_CURRENT_USER,WALL336_KEY,0,KEY_READ,&key)==REG336_OK);
    size=sizeof value;
    assert(RegQueryValueExA(key,WALL336_VALUE,0,&type,value,&size)==REG336_OK &&
           type==REG_BINARY && size==sizeof(wallpaper336_pattern) && !memcmp(value,tile.data,size));
    assert(RegCloseKey(key)==REG336_OK);
    assert(RegOpenKeyExA(HKEY_CURRENT_USER,"Stage 336\\Nested",0,KEY_READ,&key)==REG336_OK);
    size=sizeof value;
    assert(RegQueryValueExA(key,0,0,&type,value,&size)==REG336_OK &&
           type==REG_SZ && size==sizeof text && !memcmp(value,text,size));
    assert(RegCloseKey(key)==REG336_OK);
    assert(!strcmp((char *)reg214_value(saved,"OtherSetting",0)+44,"preserved"));
    service.registry_next336=0;
    service.registry_live336=0;
    puts("ADVAPI32: API handles, typed values, failed-write isolation and pattern persistence OK");
}
int main(void){
    disk197=calloc(TEST_SECTORS197,512);assert(disk197);
    ul_backend backend;assert(ul_platform_backend(&p,&backend)&&backend.create(backend.ctx,&space));assert(backend.map(backend.ctx,space,req,0,4096,0xc0000000u));
    service.probe=probe197;service.read=read197;service.write=write197;
    assert(issue197(R54_FORMAT_PREPARE));assert(issue197(R54_FORMAT_COMMIT));assert(issue197(R54_MOUNT));service.shell_space70=space;
    fat32 *fs=&service.fs;u8 snap[REG214_SIZE],saved[REG214_SIZE],old[512]={0};u32 seq;int which;fatfile f;
    reg214_defaults(snap);assert(!reg214_set(snap,"OtherSetting",1,"preserved",10));
    assert(!reg214_commit_one(fs,"WIN32      /HIVES   R32",snap,3));
    print_settings209 cfg={0};strcpy(cfg.server,"10.0.2.2");strcpy(cfg.port,"9200");strcpy(cfg.queue,"office");strcpy(cfg.token,"abcdefghijklmnop");
    reg214_put(old,0x39325052);reg214_put(old+4,2);memcpy(old+12,&cfg,sizeof cfg);reg214_put(old+8,reg214_crc(old,512,1));
    assert(!fat_create(fs,"WIN32      /PRINT   R32",&f));assert(!fat_grow(&f,1024));assert(!reg214_write(&f,0,old,512));
    memset(old,0,512);reg214_put(old,0x33324452);reg214_put(old+4,2);reg214_put(old+12,6);reg214_put(old+8,reg214_crc(old,512,1));
    assert(!fat_create(fs,"WIN32      /DISPLAY R32",&f));assert(!fat_grow(&f,1024));assert(!reg214_write(&f,0,old,512));
    assert(!reg214_open(fs,snap,&seq,&which)&&seq==1&&which==1);
    assert(!strcmp((char*)reg214_value(snap,"OtherSetting",0)+44,"preserved"));assert(reg214_get(reg214_value(snap,"DisplayMode",0)+44)==6);
    print_settings209 check;assert(!reg214_print_get(snap,&check)&&!memcmp(&cfg,&check,sizeof cfg));
    assert(fat_open(fs,"WIN32      /HIVES   R32",&f));assert(fat_open(fs,"WIN32      /PRINT   R32",&f));assert(fat_open(fs,"WIN32      /DISPLAY R32",&f));
    memcpy(saved,snap,sizeof snap);
    assert(!fat_open(fs,REG214_B,&f)&&!reg214_slot(&f,0,snap,&seq)&&!memcmp(saved,snap,sizeof snap));
    /* Simulate power loss between committing the first and second copies. */
    u8 mode[4];reg214_put(mode,5);assert(!reg214_set(snap,"DisplayMode",4,mode,4));assert(!reg214_commit_one(fs,REG214_B,snap,2));
    assert(!reg214_open(fs,saved,&seq,&which)&&seq==2&&which==1&&!memcmp(saved,snap,sizeof snap));
    assert(!fat_open(fs,REG214_A,&f));memset(old,0,512);assert(!reg214_write(&f,0,old,512));
    assert(!reg214_open(fs,saved,&seq,&which)&&seq==2&&which==1&&!memcmp(saved,snap,sizeof snap));
    u8 *payload=malloc(32767),*got=malloc(32767);assert(payload&&got);for(unsigned i=0;i<32767;i++)payload[i]=(u8)(i*13u);
    assert(!reg214_blob_save(fs,32767,memory_read214,payload));reg214_blob blob;assert(!reg214_blob_load(fs,&f,&blob,&which)&&blob.len==32767);
    assert(!reg214_blob_source(&f,0,got,blob.len)&&!memcmp(payload,got,blob.len));
    assert(!reg214_set(snap,"DisplayMode",4,mode,4));assert(!reg214_commit(fs,snap,seq,1));
    assert(!reg214_blob_load(fs,&f,&blob,&which));assert(!reg214_blob_source(&f,0,got,blob.len)&&!memcmp(payload,got,blob.len));
    assert(!fat_open(fs,REG214_A,&f)&&!reg214_write(&f,REG214_BLOB_DATA,old,512));
    assert(!reg214_blob_load(fs,&f,&blob,&which)&&(which&3)==2);assert(!reg214_blob_commit_one(fs,REG214_A,&blob,reg214_blob_source,&f));
    assert(!reg214_blob_load(fs,&f,&blob,&which)&&which==1);
    const u32 userbuf=0x63100000u;assert(backend.map(backend.ctx,space,userbuf,0,32768,0xc0000000u));
    rede_request54 r;assert(ul_copy46(&p,space,userbuf,payload,32767,1));
    op(&r,R54_FTP_SET214);r.buffer=userbuf;r.length=32767;assert(!call(&r)&&r.result==32767);
    memset(got,0,32767);assert(ul_copy46(&p,space,userbuf,got,32767,1));
    op(&r,R54_FTP_GET214);r.buffer=userbuf;r.length=32768;assert(!call(&r)&&r.result==32767);
    assert(ul_copy46(&p,space,userbuf,got,32767,0)&&!memcmp(got,payload,32767));
    /* Power-off must refuse any failed write or invalid pair, and repair a
       single valid registry/FTP copy without changing unrelated values. */
    assert(!fat_open(fs,REG214_B,&f)&&!reg214_write(&f,0,old,512));
    assert(!reg214_write(&f,REG214_BLOB_DATA,old,512));
    assert(ul_registry_flush228(&service));
    u32 aseq,bseq;assert(!fat_open(fs,REG214_A,&f)&&!reg214_slot(&f,0,snap,&aseq));
    assert(!fat_open(fs,REG214_B,&f)&&!reg214_slot(&f,0,saved,&bseq));
    assert(aseq==bseq&&!memcmp(snap,saved,sizeof snap));
    assert(!strcmp((char*)reg214_value(snap,"OtherSetting",0)+44,"preserved"));
    assert(!reg214_blob_load(fs,&f,&blob,&which)&&which==1);
    assert(!reg214_blob_source(&f,0,got,blob.len)&&!memcmp(payload,got,blob.len));
    deny_write228=1;assert(!ul_registry_flush228(&service));deny_write228=0;
    assert(ul_registry_flush228(&service));
    service.locked=1;assert(!ul_registry_flush228(&service));service.locked=0;
    check_regedit375(snap);
    check_manage377();
    check_import_export378();
    check_registry_api336();
    assert(!fat_open(fs,REG214_A,&f)&&!reg214_write(&f,0,old,512));
    assert(!fat_open(fs,REG214_B,&f)&&!reg214_write(&f,0,old,512));
    unsigned before=writes197;assert(!ul_registry_flush228(&service)&&writes197==before);
    puts("Stage228: full hive/FTP sync, redundant repair, write error and invalid-pair refusal OK");
    free(payload);free(got);free(disk197);puts("Stage214: legacy merge, unrelated value preservation, interrupted commit, CRC recovery, 32767-byte FTP value and CM isolation OK");return 0;
}
