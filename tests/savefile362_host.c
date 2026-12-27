#include "../src/userland/win32/savefile362.c"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fail_check,fail_write,checks,writes,mkdirs,done,allocations;
static rede_file_dialog363 payload={.options.save={.caption="Save Pattern",.filename="PATTERN.BMP",
    .extension="BMP"},.size=4};
static REDE_OPENFILE_RESULTA picked;
static int selections, submissions;
static rede_dialog_answer379 submitted;
static const char iso_file[]="A long optical disc file name that still fits in the ISO path field 01.png";
static unsigned prepare_count, reset_count;
static int existing_target365,created366,deny_mkdir366;
static const char *prepare_error;
static const uint8_t document[]={0x42,0x4d,0xc0,0x00};

void *VirtualAlloc(void *a,uint32_t n,uint32_t t,uint32_t protect)
{
    assert(!a && t==0x3000 && protect==4);
    void *p=calloc(1,n);
    if (p) ++allocations;
    return p;
}
int VirtualFree(void *p,uint32_t n,uint32_t t)
{
    assert(p && !n && t==0x8000 && allocations>0);
    free(p);
    --allocations;
    return 1;
}
int MessageBoxA(uint32_t owner,const char *text,const char *caption,uint32_t type)
{
    assert(owner && strstr(text,"Replace") && !strcmp(caption,"Save File") && (type&MB_YESNO));
    return IDNO;
}
uint32_t RedeCdNext(rede_cd56 *r)
{
    assert(payload.open && r->op==R56_NEXT);
    unsigned offset=r->offset++;
    r->result=offset==0;
    if (!r->result) return 0;
    if (!strcmp(r->path,"D:/")) {
        strcpy(r->name,"Pictures"); r->attr=17;
    } else {
        assert(!strcmp(r->path,"D:/Pictures"));
        strcpy(r->name,iso_file); r->attr=1;
    }
    return 0;
}
uint32_t RedeCdStat(rede_cd56 *r)
{
    assert(payload.open && r->op==R56_STAT);
    if (!strcmp(r->path,"D:/") || !strcmp(r->path,"D:/Pictures")) {
        r->attr=17;
        return 0;
    }
    if (!strncmp(r->path,"D:/Pictures/",12) && !strcmp(r->path+12,iso_file)) {
        r->attr=1;
        return 0;
    }
    return REDE54_ERR;
}

uint32_t RedeFsCall(rede_request54 *r)
{
    switch (r->op) {
    case R54_SAVE_DIALOG362:
        if (r->offset==SAVE362_CONFIG) {
            assert(r->length==sizeof payload);
            *(rede_file_dialog363 *)(uintptr_t)r->buffer=payload;
        } else if (r->offset==SAVE362_READ) {
            assert(r->length==sizeof document);
            memcpy((void *)(uintptr_t)r->buffer,document,sizeof document);
        } else if (r->offset==SAVE364_PICK) {
            assert(payload.deferred && r->length==sizeof picked);
            picked=*(const REDE_OPENFILE_RESULTA *)(uintptr_t)r->buffer;
            ++prepare_count;
        } else if (r->offset==SAVE364_STATUS) {
            assert(payload.deferred && r->length==sizeof(rede_save_payload364));
            rede_save_payload364 *prepared=(void *)(uintptr_t)r->buffer;
            *prepared=(rede_save_payload364){.size=prepare_error ||
                (payload.flags&REDE_FILE_OWNER_WRITES365)?0:sizeof document};
            if (prepare_error) strcpy(prepared->error,prepare_error);
        } else if (r->offset==SAVE364_RESET) {
            assert(payload.deferred && !r->length);
            ++reset_count;
        } else if (r->offset==APP379_SUBMIT) {
            assert(payload.app.buttons && r->length==sizeof submitted);
            submitted=*(const rede_dialog_answer379 *)(uintptr_t)r->buffer;
            ++submissions;
        } else if (r->offset==OPEN363_SELECT) {
            assert(payload.open && r->length==sizeof picked);
            picked=*(const REDE_OPENFILE_RESULTA *)(uintptr_t)r->buffer;
            ++selections;
        } else {
            assert(!payload.open && r->offset==SAVE362_COMPLETE && r->length==REDE_SAVE_WRITTEN);
            ++done;
        }
        return 0;
    case R54_MOUNT:
        if (payload.open && !strcmp(r->path,"E:")) {
            r->flags=42;
            return 0; /* read-only USB */
        }
        if (r->path[0]) return REDE54_ERR;
        r->writable=1;
        return 0;
    case R54_LIST: {
        rede_dirent54 *rows=(void *)(uintptr_t)r->buffer;
        assert(!r->offset);
        if (!strcmp(r->path,"FOLDER00   /CREATED    ")) {
            assert(created366);
            r->result=0;
        } else if (!strcmp(r->path,"E:")) {
            assert(payload.open && r->flags==42);
            rows[0]=(rede_dirent54){.name="TILE    BMP"};
            r->result=1;
        } else if (!r->path[0]) {
            for (unsigned i=0;i<41;++i) {
                rows[i]=(rede_dirent54){.name="FOLDER00   ",.attr=16};
                rows[i].name[6]=(char)('0'+i/10);
                rows[i].name[7]=(char)('0'+i%10);
            }
            rows[41]=(rede_dirent54){.name="PICTURE BMP"};
            rows[42]=(rede_dirent54){.name="OTHER   TXT"};
            rows[43]=(rede_dirent54){.name="WALL    PNG"};
            r->result=44;
        } else {
            assert(!strcmp(r->path,"FOLDER00   "));
            rows[0]=(rede_dirent54){.name="CHILD      ",.attr=16};
            if (mkdirs) rows[1]=(rede_dirent54){.name="NEW        ",.attr=16};
            r->result=mkdirs?2:1;
            if (created366) rows[r->result++]=(rede_dirent54){.name="CREATED    ",.attr=16};
        }
        return 0;
    }
    case R54_LIST_DOCX369: {
        rede_dirent369 *rows=(void *)(uintptr_t)r->buffer;
        assert(!r->path[0] && !r->offset);
        rows[0]=(rede_dirent369){.name="EXISTS  DOC"};
        r->result=1;
        return 0;
    }
    case R54_DIR:
        if (!r->path[0] || !strcmp(r->path,"FOLDER00   ") ||
            !strcmp(r->path,"FOLDER00   /CHILD      ")) return 0;
        if (!strcmp(r->path,"FOLDER00   /NEW        ")) return mkdirs?0:REDE54_ERR;
        if (!strcmp(r->path,"FOLDER00   /CREATED    ")) return created366?0:REDE54_ERR;
        return REDE54_ERR;
    case R54_MKDIR:
        assert(checks && !fail_check);
        if (!strcmp(r->path,"FOLDER00   /CREATED    ")) {
            if (deny_mkdir366) return REDE54_ERR;
            assert(!created366);
            created366=1;
        } else {
            assert(!strcmp(r->path,"FOLDER00   /NEW        "));
            ++mkdirs;
        }
        return 0;
    case R54_CHECK115:
        assert(!r->path[0]);
        ++checks;
        r->result=fail_check?D115_SCAN:D115_OK;
        r->writable=1;
        return fail_check?REDE54_ERR:0;
    case R54_OPEN:
        if (existing_target365 && (!strcmp(r->path,"TABLE   DBF") ||
                                   !strcmp(r->path,"EXISTS  DOC"))) return 0;
        if (!strcmp(r->path,"FOLDER00   /FILE    PRJ")) return 0;
        return payload.open && (!strcmp(r->path,"E:TILE    BMP") ||
                                !strcmp(r->path,"WALL    PNG"))?0:REDE54_ERR;
    case R54_STORE250: {
        assert(checks && !fail_check && !strcmp(r->path,"FOLDER00   /NEWPIC  BMP"));
        assert(r->length==sizeof document);
        const rede_store250 *store=(const void *)(uintptr_t)r->buffer;
        assert(!store->expectedPlusOne);
        assert(!memcmp((const void *)(uintptr_t)store->data,document,sizeof document));
        ++writes;
        if (fail_write) { r->result=STORE250_WRITE; return REDE54_ERR; }
        r->result=sizeof document;
        return 0;
    }
    }
    abort();
}

static mdi240 packet;
static void event(unsigned op,unsigned a,unsigned b)
{
    panel159_wire *p=&packet.panel;
    p->version=PANEL159_ABI; p->op=op; p->kind=SAVE362_KIND; p->slot=5; p->a=a; p->b=b;
    if (panel_entry159(p)) {
        fprintf(stderr,"Dialog rejected op %u (%u, %u)\n",op,a,b);
        abort();
    }
}
static uint32_t point(int x,int y) { return (unsigned)(x+4) | (unsigned)(y+24)<<16; }
static void click(int x,int y,unsigned tick)
{
    event(MDI_DOWN,point(x,y),tick);
    event(MDI_UP,point(x,y),tick+1);
}
static int status_contains(const char *text)
{
    char buffer[64];
    SendMessageA(status,REDE_WM_GETTEXT,sizeof buffer,(REDE_LPARAM)(uintptr_t)buffer);
    return strstr(buffer,text)!=0;
}

static void select_volume(unsigned index)
{
    SendMessageA(drive_list,REDE_CB_SETCURSEL,index,0);
    SendMessageA(dialog,REDE_WM_COMMAND,DRIVE,drive_list);
}

static void check_open_dialog(void)
{
    payload=(rede_file_dialog363){.open=1,.options.open={
        .caption="Browse Wallpaper",.extensions={"BMP","PNG"}}};
    event(0,0,0);
    assert(packet.count==1 && volume_count==3 && folders.count==41 && files.count==2);
    click(25,20,180); /* The create-folder button belongs to Save File only. */
    assert(checks==5 && writes==2 && mkdirs==1);
    set_name("MISSING.PNG");
    click(350,350,185);
    assert(IsWindow(dialog) && !selections && status_contains("Cannot open"));
    select_volume(1);
    assert(directory.drive=='D' && folders.count==1 && !files.count);
    char label[64]="";
    folder_text(0,0,label);
    assert(!strcmp(label,"[Pictures]"));
    click(45,114,200);
    assert(!strcmp(directory.path,"D:/"));
    click(45,114,210);
    assert(!strcmp(directory.path,"D:/Pictures") && files.count==1);
    label[0]=0;
    folder_text(0,0,label);
    assert(!strcmp(label,"[.. D:]"));
    click(45,114,220);
    assert(!strcmp(directory.path,"D:/"));
    click(45,114,230);
    click(45,114,245);
    click(250,114,260);
    click(350,350,270);
    assert(selections==1 && packet.panel.mode==1 && !allocations);
    assert(picked.drive=='D' && !strncmp(picked.path,"D:/Pictures/",12) &&
           !strcmp(picked.path+12,iso_file));

    payload.options.open=(REDE_OPENFILEA){.caption="Load Pattern",.extensions={"BMP"}};
    event(0,0,0);
    assert(files.count==1);
    set_name("WALL.PNG");
    click(350,350,280);
    assert(IsWindow(dialog) && selections==1 && status_contains("required extension"));
    select_volume(2);
    assert(directory.drive=='E' && directory.generation==42 && files.count==1);
    set_name("tile.bmp");
    event(MDI_KEY,13,0x1c);
    assert(selections==2 && picked.drive=='E' && picked.generation==42 &&
           !strcmp(picked.path,"TILE    BMP") && packet.panel.mode==1 && !allocations);
    event(0,0,0);
    event(MDI_KEY,27,1);
    assert(selections==2 && packet.panel.mode==1 && !allocations);
}

static void check_application_dialogs(void)
{
    payload=(rede_file_dialog363){.app={.input=1,.buttons=2,.title="Find in Registry",
        .label="Find keys, value names and data",.initial="Old",.caption={"Find Next","Cancel"}}};
    event(0,0,0);
    assert(packet.count==1 && host.width==APP379_INPUT_WIDTH && host.height==APP379_INPUT_HEIGHT);
    assert(!strcmp(packet.panel.status,"Find in Registry"));
    char hex[192];
    for (unsigned i=0;i<sizeof hex-1;i+=3) {
        hex[i]='A'; hex[i+1]='5';
        hex[i+2]=i+3<sizeof hex?' ':0;
    }
    for (unsigned i=0;i<sizeof hex-1;++i) event(MDI_KEY,hex[i],0);
    event(MDI_KEY,13,0x1c);
    assert(packet.panel.mode==1 && submissions==1 && submitted.choice==1 &&
           !strcmp(submitted.text,hex) && !allocations);

    payload.app=(rede_app_dialog379){.buttons=1,.title="WordPad",
        .label="WordPad for ReactOS DE",.detail="Ersteller: Jens Kallup",.caption={"OK"}};
    event(0,0,0);
    assert(host.width==APP379_QUESTION_WIDTH && host.height==APP379_QUESTION_HEIGHT);
    click(120,85,600);
    assert(packet.panel.mode==1 && submissions==2 && submitted.choice==1 && !allocations);

    payload=(rede_file_dialog363){.deferred=1,.flags=REDE_FILE_DOCX369,.drives=1u<<('C'-'A'),
        .options.save_as={.choices={.caption="Save WordPad As",.filename="EXISTS.DOC",
                                   .extensions={"DOC"}},.extension="DOC"}};
    existing_target365=1;
    event(0,0,0);
    int before=prepare_count;
    click(350,350,620);
    assert(overwrite379[0] && prepare_count==(unsigned)before);
    int x=overwrite_x379, y=overwrite_y379;
    event(MDI_DOWN,point(x+12,y+10),630);
    assert(packet.panel.focus==1);
    event(MDI_MOVE,point(x+52,y+30),631);
    event(MDI_UP,point(x+52,y+30),632);
    assert(overwrite_x379==x+40 && overwrite_y379==y+20 && !packet.panel.focus);
    event(MDI_KEY,9,0x0f);
    assert(RedeGetFocus()==overwrite379[3]);
    event(MDI_KEY,27,1);
    assert(!overwrite379[0] && IsWindow(dialog) && prepare_count==(unsigned)before);
    click(350,350,640);
    click(overwrite_x379+45,overwrite_y379+75,650);
    assert(!overwrite379[0] && prepare_count==(unsigned)before+1);
    event(MDI_DOWN,UINT32_MAX,0);
    assert(packet.panel.mode==1 && !allocations);
}

static void check_search_checkboxes(void)
{
    payload=(rede_file_dialog363){.app={.input=1,.buttons=2,.title="Find in Registry",
        .label="Search text",.initial="ReactOS",.caption={"Find Next","Cancel"},
        .checks={.count=4,.selected=7,.required_any=7,
                 .label={"Schl\xfc" "ssel","Wertnamen","Daten","Ganze Zeichenfolge vergleichen"}}}};
    int before=submissions;
    event(0,0,0);
    assert(packet.count==1 && host.width==APP379_INPUT_WIDTH && host.height==APP380_OPTIONS_HEIGHT);
    assert(RedeGetFocus()==edit && SendMessageA(app_check380[1],REDE_BM_GETCHECK,0,0));
    assert(!SendMessageA(app_check380[3],REDE_BM_GETCHECK,0,0));

    event(MDI_KEY,9,0x0f);
    assert(RedeGetFocus()==app_check380[0]);
    event(MDI_KEY,' ',0x39);
    click(26,91,660);
    click(26,112,670);
    assert(!app_checked380());
    event(MDI_KEY,13,0x1c);
    assert(IsWindow(dialog) && submissions==before);
    event(MDI_KEY,9,0x0f);
    assert(RedeGetFocus()==app_check380[3]);
    event(MDI_KEY,' ',0x39);
    event(MDI_KEY,9,0x0f);
    assert(RedeGetFocus()==app_button379[1]);
    event(MDI_KEY,0,0x2a); /* Shift+Tab backs up past the disabled Find Next. */
    event(MDI_KEY,9,0x0f);
    event(MDI_KEY,0,0x12a);
    assert(RedeGetFocus()==app_check380[3] && app_checked380()==8);
    click(26,91,680);
    assert(app_checked380()==10);
    for (unsigned i=0;i<3;++i) event(MDI_KEY,9,0x0f);
    assert(RedeGetFocus()==app_button379[0]);
    event(MDI_KEY,13,0x1c);
    assert(packet.panel.mode==1 && submissions==before+1 && submitted.choice==1 &&
           submitted.checked==10 && !strcmp(submitted.text,"ReactOS") && !allocations);
}

int main(void)
{
    event(0,0,0);
    assert(packet.count==1 && folders.count==41 && files.count==1);
    /* Shared USER32 list glyphs: yellow folder and white document. */
    unsigned yellow=(255u>>3)<<11 | (215u>>2)<<5 | (48u>>3);
    assert(frame[(115+24)*host.width+20+4]==yellow);
    assert(frame[(112+24)*host.width+224+4]==0xffffu);
    char label[64]="";
    folder_text(0,40,label);
    assert(!strcmp(label,"[FOLDER40]"));
    click(45,114,10);
    assert(!directory.path[0]); /* a child folder requires a double-click */
    click(45,114,17);
    assert(!strcmp(directory.path,"FOLDER00   "));
    label[0]=0;
    folder_text(0,0,label);
    assert(!strcmp(label,"[.. C:]"));
    click(45,114,25); /* parent opens on a single click */
    assert(!directory.path[0]);
    click(45,114,100);
    click(45,114,115);
    set_name("NEW");
    fail_check=1;
    click(25,20,125);
    assert(checks==1 && !mkdirs && status_contains("Disk check failed"));
    fail_check=0;
    click(25,20,135);
    assert(checks==2 && mkdirs==1 && folders.count==2);
    set_name("NEWPIC");
    fail_check=1;
    click(350,350,145);
    assert(checks==3 && !writes && !done && IsWindow(dialog));
    fail_check=0; fail_write=1;
    click(350,350,155);
    assert(checks==4 && writes==1 && !done && status_contains("verification failed"));
    fail_write=0;
    click(350,350,165);
    assert(checks==5 && writes==2 && done==1 && packet.panel.mode==1 && !allocations);
    event(0,0,0);
    click(250,349,175);
    assert(packet.panel.mode==1 && done==1 && writes==2 && !allocations);
    check_open_dialog();

    payload=(rede_file_dialog363){.deferred=1,.extra_extensions={"GIF"},
        .options.save_as={.choices={.caption="Save Picture As",.filename="NEWPIC.BMP",
            .extensions={"BMP","ICO","PNG","JPG"}},.extension="BMP"}};
    event(0,0,0);
    click(45,114,300);
    click(45,114,315);
    click(350,350,330);
    assert(prepare_count==1 && !strcmp(picked.path,"FOLDER00   /NEWPIC  BMP"));
    prepare_error="Application format error.";
    event(MDI_WHEEL,0,REDE_FILE_PREPARE364);
    assert(reset_count==1 && IsWindow(dialog) && writes==2 && status_contains("format error"));
    prepare_error=0;
    click(350,350,345);
    fail_write=1;
    event(MDI_WHEEL,0,REDE_FILE_PREPARE364);
    assert(prepare_count==2 && reset_count==2 && writes==3 && IsWindow(dialog));
    fail_write=0;
    click(350,350,360);
    event(MDI_WHEEL,0,REDE_FILE_PREPARE364);
    assert(prepare_count==3 && writes==4 && done==2 && packet.panel.mode==1 && !allocations);
    payload=(rede_file_dialog363){.deferred=1,.drives=1u<<('C'-'A'),
        .flags=REDE_FILE_NEW_ONLY365|REDE_FILE_OWNER_WRITES365,
        .options.save_as={.choices={.caption="Save dBASE File As",.filename="TABLE.DBF",
                                   .extensions={"DBF"}},.extension="DBF"}};
    event(0,0,0);
    assert(volume_count==1 && directory.drive=='C');
    existing_target365=1;
    click(350,350,380);
    assert(IsWindow(dialog) && prepare_count==3 && status_contains("already exists"));
    existing_target365=0;
    fail_check=1;
    click(350,350,390);
    assert(IsWindow(dialog) && prepare_count==3 && status_contains("Disk check failed"));
    fail_check=0;
    click(350,350,400);
    assert(prepare_count==4 && packet.panel.help==2 && IsWindow(dialog));
    event(MDI_KEY,27,1);
    assert(packet.panel.help==2 && IsWindow(dialog));
    event(MDI_DOWN,UINT32_MAX,0);
    assert(packet.panel.help==2 && IsWindow(dialog));
    prepare_error="DBT verification failed.";
    event(MDI_WHEEL,0,REDE_FILE_PREPARE364);
    assert(IsWindow(dialog) && !packet.panel.help && status_contains("DBT verification failed"));
    prepare_error=0;
    click(350,350,415);
    event(MDI_WHEEL,0,REDE_FILE_PREPARE364);
    assert(prepare_count==5 && writes==4 && done==3 && packet.panel.mode==1 && !allocations);
    payload=(rede_file_dialog363){.deferred=1,.drives=1u<<('C'-'A'),
        .flags=REDE_FILE_NEW_ONLY365|REDE_FILE_OWNER_WRITES365|REDE_FILE_CREATE_DIR366,
        .initial_file={.drive='C',.path="FOLDER00   /SOURCE  PRJ"},
        .options.save_as={.choices={.caption="Save Project As",.filename="SOURCE.PRJ",
                                   .extensions={"PRJ"}},.extension="PRJ"}};
    event(0,0,0);
    assert(!strcmp(directory.path,"FOLDER00   ") && volume_count==1);
    set_name("bad/path");
    click(45,351,430);
    assert(status_contains("valid FAT folder name") && !created366);
    set_name("CHILD");
    click(45,351,445);
    assert(status_contains("folder with that name already exists") && !created366);
    set_name("file.prj");
    click(45,351,455);
    assert(status_contains("file with that name already exists") && !created366);
    set_name("created");
    deny_mkdir366=1;
    click(45,351,460);
    assert(status_contains("Cannot create folder") && !created366);
    deny_mkdir366=0;
    click(45,351,470);
    assert(created366 && status_contains("Folder created.") && folders.count==3 &&
           SendMessageA(folder_list,REDE_LB_GETCURSEL,0,0)==3 &&
           prepare_count==5 && writes==4);
    click(250,349,480);
    assert(packet.panel.mode==1 && !allocations);

    payload=(rede_file_dialog363){.open=1,.drives=1u<<('C'-'A'),.flags=REDE_FILE_FOLDER366,
        .initial_file={.drive='C',.path="FOLDER00   "},.options.open={.caption="Project Folder"}};
    event(0,0,0);
    assert(!strcmp(directory.path,"FOLDER00   ") && !file_list && !edit && !files.count);
    click(45,114,500); /* Parent row goes directly to the root. */
    assert(!directory.path[0]);
    click(350,350,510);
    assert(packet.panel.mode==1 && picked.drive=='C' && !picked.path[0]);

    event(0,0,0);
    click(45,166,520); /* Highlight the newly created child. */
    click(350,350,530);
    assert(packet.panel.mode==1 && !strcmp(picked.path,"FOLDER00   /CREATED    ") && !allocations);
    check_application_dialogs();
    check_search_checkboxes();
    puts("Stage 329: application dialog edit, buttons and draggable WordPad confirmation OK");
    puts("Project 366: Create Dir validation, selection and read-only folder navigation OK");
}
