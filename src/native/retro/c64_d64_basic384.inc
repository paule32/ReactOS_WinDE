/* The emulator exposes the DOS command channel with BASIC V2 syntax and
 * can attach a D64 by its FAT path. */
static c64_d64_access image_io384;
static char image_path384[24];
static int command_open384;
static c64_dos_status disk_status;
static c64_d64_listing disk_directory385;
static int directory_loaded385, directory_paging385;
static unsigned directory_next385;
void retro_c64_bind_d64(c64_d64_access access) { image_io384=access; }

static unsigned disk_error_code(int error)
{
    switch (error) {
    case 0: return C64_DOS_OK;
    case 10: return C64_DOS_NOT_FOUND;
    case 11: return C64_DOS_NOT_READY;
    case 12: return C64_DOS_EXISTS;
    case 13: case C64_D64_FAT_DIR: case C64_D64_FAT_MIRROR: return C64_DOS_DIRECTORY;
    case 17: case C64_D64_FAT_FULL: return C64_DOS_FULL;
    case 18: return C64_DOS_PROTECT;
    case C64_D64_READ_IMAGE: case C64_D64_FAT_READ: return C64_DOS_READ;
    default: return C64_DOS_WRITE;
    }
}

static const char *disk_status_message(unsigned code)
{
    switch (code) {
    case C64_DOS_OK: return "OK";
    case C64_DOS_SCRATCHED: return "FILES SCRATCHED";
    case C64_DOS_READ: return "READ ERROR";
    case C64_DOS_PROTECT: return "WRITE PROTECT ON";
    case C64_DOS_SYNTAX: case C64_DOS_COMMAND: return "SYNTAX ERROR";
    case C64_DOS_NOT_FOUND: return "FILE NOT FOUND";
    case C64_DOS_EXISTS: return "FILE EXISTS";
    case C64_DOS_TYPE: return "FILE TYPE MISMATCH";
    case C64_DOS_BLOCK: return "ILLEGAL TRACK OR SECTOR";
    case C64_DOS_DIRECTORY: return "DIRECTORY ERROR";
    case C64_DOS_FULL: return "DISK FULL";
    case C64_DOS_NOT_READY: return "DRIVE NOT READY";
    default: return "WRITE ERROR";
    }
}

static int disk_call(int operation,const char *path,const u8 *name,u8 *bytes,u32 capacity,u32 *size)
{
    disk_status=(c64_dos_status){0};
    int result=image_io384?image_io384(operation,path,name,bytes,capacity,size,&disk_status):11;
    if (!disk_status.code) disk_status.code=(u8)disk_error_code(result);
    /* DOS uses the track field to return the count for a successful scratch. */
    if (!result && operation==C64_D64_SCRATCH)
        disk_status=(c64_dos_status){C64_DOS_SCRATCHED,1,0};
    return result;
}

static int disk_no_image(void)
{
    disk_status=(c64_dos_status){C64_DOS_NOT_READY,0,0};
    return image_io384?10:11;
}

static unsigned disk_upper384(unsigned c)
{
    return c>='a' && c<='z'?c-'a'+'A':c;
}

static int disk_letter384(unsigned c)
{
    return (c>='A'&&c<='Z') || (c>='0'&&c<='9');
}

static int disk_separator384(unsigned c) { return c=='/' || c=='\\'; }

static int disk_suffix384(const u8 *name,unsigned len)
{
    return len>4 && name[len-4]=='.' && disk_upper384(name[len-3])=='D' &&
           name[len-2]=='6' && name[len-1]=='4';
}

static int disk_path384(const u8 *name,unsigned len,char *path)
{
    const char pattern[]="C64        /        D64";
    if (!disk_suffix384(name,len)) return 0;
    if (len>=8 && disk_upper384(name[0])=='C' && name[1]==':' && disk_separator384(name[2]) &&
        disk_upper384(name[3])=='C' && name[4]=='6' && name[5]=='4' && disk_separator384(name[6])) {
        name+=7; len-=7;
    }
    unsigned stem=len-4;
    if (!stem || stem>8) return 0;
    for (unsigned i=0;i<sizeof pattern;++i) path[i]=pattern[i];
    for (unsigned i=0;i<stem;++i) {
        unsigned c=disk_upper384(name[i]);
        if (!disk_letter384(c) && c!='_' && c!='-') return 0;
        path[12+i]=(char)c;
    }
    return 1;
}

static void disk_attach384(const char *path)
{
    directory_loaded385=0;
    for (unsigned i=0;i<sizeof image_path384;++i) image_path384[i]=path[i];
    c64_text("D64 MOUNTED ON DEVICE 8"); c64_newline();
}

static void disk_open_path385(const char *path)
{
    basic_error=disk_call(C64_D64_MOUNT,path,0,0,0,0);
    if (basic_error==10) {
        u8 label[18];
        for (unsigned i=0;i<16;++i)
            label[i]=i<8 && path[12+i]!=' '?(u8)path[12+i]:0xa0;
        label[16]='0'; label[17]='1';
        basic_error=disk_call(C64_D64_CREATE,path,label,0,0,0);
    }
    if (!basic_error) disk_attach384(path);
}

static int disk_prg_name384(u8 *out,const u8 *name,unsigned len,int save);

static void disk_validate(const BString *command)
{
    if (command->len!=3) { basic_error=13; return; }
    if (!image_path384[0]) { basic_error=disk_no_image(); return; }
    u32 rebuilt=0;
    basic_error=disk_call(C64_D64_VALIDATE,image_path384,0,0,0,&rebuilt);
    if (rebuilt || basic_error==C64_D64_RECLAIM || basic_error==C64_D64_IMAGE_ENTRY)
        directory_loaded385=0;
    if (!basic_error) {
        c64_text(rebuilt?"D64 BAM REBUILT":"D64 BAM OK");
        c64_newline();
    }
}

static int disk_mutation386(const BString *command)
{
    if (command->len<3 || command->data[1]!='0' || command->data[2]!=':') return 0;
    int operation;
    switch (disk_upper384(command->data[0])) {
    case 'S': operation=C64_D64_SCRATCH; break;
    case 'R': operation=C64_D64_RENAME; break;
    case 'C': operation=C64_D64_COPY; break;
    case 'V': disk_validate(command); return 1;
    default: return 0;
    }
    const u8 *name=command->data+3;
    unsigned length=command->len-3, split=0;
    while (split<length && name[split]!='=') ++split;
    u8 source[17], destination[17];
    if (operation==C64_D64_SCRATCH) {
        if (split!=length || !disk_prg_name384(source,name,length,1)) { basic_error=13; return 1; }
    } else {
        unsigned end=split+1;
        while (end<length && name[end]!='=') ++end;
        if (split==length || end!=length || !disk_prg_name384(destination,name,split,1) ||
            !disk_prg_name384(source,name+split+1,length-split-1,1)) { basic_error=13; return 1; }
    }
    if (!image_path384[0]) basic_error=disk_no_image();
    else basic_error=disk_call(operation,image_path384,source,
                              operation==C64_D64_SCRATCH?0:destination,0,0);
    if (!basic_error || basic_error==C64_D64_RECLAIM || basic_error==C64_D64_IMAGE_ENTRY)
        directory_loaded385=0;
    return 1;
}

static void disk_print386(void)
{
    int logical=binteger(bexpr(0),0,255);
    brequire(',');
    BString command;
    bstring(&command,0);
    bspace(); if (*bp && *bp!=':') basic_error=1;
    if (basic_error) return;
    if (!command_open384 || logical!=command_open384) { basic_error=4; return; }
    disk_status=(c64_dos_status){0};
    if (!disk_mutation386(&command)) {
        basic_error=1;
        disk_status.code=C64_DOS_COMMAND;
    }
    if (basic_error && !disk_status.code) disk_status.code=C64_DOS_SYNTAX;
    /* A drive error stays in the DOS channel. A program can handle it
       immediately with INPUT# instead of stopping on PRINT#. */
    if (basic_running) basic_error=0;
}

static void disk_open_command(const BString *name)
{
    if (disk_mutation386(name)) return;
    if (name->len==8 && name->data[0]=='X' && name->data[1]==':' &&
        token_match((const char *)name->data+2,"DETACH")==6) {
        image_path384[0]=0; directory_loaded385=0; return;
    }
    char path[24]="C64        /D64_0001D64";
    if (disk_path384(name->data,name->len,path)) { disk_open_path385(path); return; }
    unsigned start=name->len>2 && name->data[1]=='0'?3:2;
    if (name->len<=start || name->data[0]!='N' || name->data[start-1]!=':') { basic_error=1; return; }
    unsigned comma=start;
    while (comma<name->len && name->data[comma]!=',') ++comma;
    if (comma==start || comma-start>16 || comma+3>name->len) { basic_error=13; return; }
    u8 label[18];
    for (unsigned i=0;i<16;++i) {
        unsigned c=i<comma-start?disk_upper384(name->data[start+i]):0xa0;
        if (c<32 || (c>126 && c!=0xa0)) { basic_error=13; return; }
        label[i]=(u8)c;
    }
    label[16]=(u8)disk_upper384(name->data[comma+1]);
    label[17]=(u8)disk_upper384(name->data[comma+2]);
    if (!disk_letter384(label[16]) || !disk_letter384(label[17])) { basic_error=13; return; }
    if (comma+3<name->len && (name->data[comma+3]!=',' ||
            !disk_path384(name->data+comma+4,name->len-comma-4,path))) { basic_error=13; return; }
    basic_error=disk_call(C64_D64_CREATE,path,label,0,0,0);
    if (!basic_error) disk_attach384(path);
}

static void disk_open384(void)
{
    int logical=binteger(bexpr(0),0,255); brequire(',');
    int device=binteger(bexpr(0),0,255); brequire(',');
    int channel=binteger(bexpr(0),0,255);
    BString name;
    int has_name=bchar(',');
    if (has_name) bstring(&name,0);
    bspace(); if (*bp && *bp!=':') basic_error=1;
    if (basic_error) return;
    if (device!=8) { basic_error=11; return; }
    if (!logical || channel!=15 || command_open384) { basic_error=4; return; }
    if (!has_name) { command_open384=logical; return; }
    disk_status=(c64_dos_status){0};
    disk_open_command(&name);
    if (basic_error && !disk_status.code) disk_status.code=C64_DOS_SYNTAX;
    if (!basic_error || basic_running) command_open384=logical;
    if (basic_running) basic_error=0;
}

static void disk_input(void)
{
    int logical=binteger(bexpr(0),0,255);
    BTarget targets[4];
    for (unsigned i=0;i<4 && !basic_error;++i) {
        brequire(',');
        if (basic_error) return;
        targets[i]=btarget();
    }
    if (basic_error) return;
    bspace();
    if (*bp && *bp!=':') { basic_error=1; return; }
    if (!command_open384 || logical!=command_open384) { basic_error=4; return; }
    if (targets[0].kind==2 || targets[1].kind!=2 || targets[2].kind==2 || targets[3].kind==2) {
        basic_error=9;
        return;
    }
    BString message={0,{0}};
    for (const char *p=disk_status_message(disk_status.code);*p;++p) bstr_add(&message,(u8)*p);
    bassign_string(targets[1],&message);
    if (basic_error) return;
    bassign_num(targets[0],disk_status.code);
    bassign_num(targets[2],disk_status.track);
    bassign_num(targets[3],disk_status.sector);
    disk_status=(c64_dos_status){0};
}

static void disk_close384(void)
{
    int logical=binteger(bexpr(0),0,255);
    bspace(); if (*bp && *bp!=':') basic_error=1;
    if (!basic_error && logical!=command_open384) basic_error=4;
    if (!basic_error) command_open384=0;
}

static void disk_load_directory385(void)
{
    if (!image_path384[0]) { basic_error=disk_no_image(); return; }
    directory_loaded385=0;
    basic_error=disk_call(C64_D64_LIST,image_path384,0,(u8 *)&disk_directory385,
                          sizeof disk_directory385,0);
    if (!basic_error) directory_loaded385=1;
}

/* A directory can contain PETSCII control codes. Keep them out of the
 * screen editor's command path. */
static void disk_print_name385(const u8 *name,unsigned len)
{
    while (len && name[len-1]==0xa0) --len;
    for (unsigned i=0;i<len;++i) {
        unsigned ch=name[i];
        c64_putc(ch>=32 && (ch<128 || ch>=160)?ch:'?');
    }
}

static void disk_list_page385(void)
{
    static const char *const types[]={"DEL","SEQ","PRG","USR","REL"};
    const c64_d64_listing *listing=&disk_directory385;
    if (!directory_next385) {
        c64_text("0 \""); disk_print_name385(listing->label,16); c64_text("\" ");
        disk_print_name385(listing->id,2); c64_putc(' ');
        disk_print_name385(listing->dos_type,2); c64_newline();
    }
    unsigned end=directory_next385+18;
    while (directory_next385<end && directory_next385<listing->count) {
        const c64_d64_entry *item=&listing->entries[directory_next385++];
        bline_number(item->blocks); c64_text(" \"");
        disk_print_name385(item->name,16); c64_text("\" ");
        if (!(item->type&0x80)) c64_putc('*');
        unsigned kind=item->type&15;
        c64_text(kind<sizeof types/sizeof *types?types[kind]:"???");
        if (item->type&0x40) c64_putc('<');
        c64_newline();
    }
    directory_paging385=directory_next385<listing->count;
    if (directory_paging385) c64_text("SPACE: MORE   ESC: STOP");
    else { bline_number(listing->free_blocks); c64_text(" BLOCKS FREE."); }
    c64_newline();
}

static int disk_prg_name384(u8 *out,const u8 *name,unsigned len,int save)
{
    if (len>=2 && name[0]=='0' && name[1]==':') { name+=2; len-=2; }
    if (!len || len>16) return 0;
    if (!save && len==1 && name[0]=='*') { out[0]='*'; out[1]=0; return 1; }
    for (unsigned i=0;i<len;++i) {
        unsigned c=disk_upper384(name[i]);
        if (c<32 || c>126 || c==':' || c==',' || c=='*' || c=='?' || disk_separator384(c)) return 0;
        out[i]=(u8)c;
    }
    out[len]=0;
    return 1;
}
