/* Shared owned Open File and Save File window. File operations run in Ring 3,
 * with the supervisor carrying the result back to the owner. */
#include "hosted359.h"
#include "../shell32/savefile362_wire.h"
#include "../shell32/heap.h"
#include "../user32/messagebox.h"
#include "../../common/docx_path369.h"

static void append(char *dst,unsigned capacity,const char *src)
{
    unsigned n=0;
    while (n<capacity && dst[n]) ++n;
    while (n+1<capacity && *src) dst[n++]=*src++;
    if (n<capacity) dst[n]=0;
}
#include "file_picker361.h"

static int pack_leaf362(char packed[12],const char *name)
{
    unsigned i=0,base=0,ext=0;
    int dot=0;
    for (;i<11;++i) packed[i]=' ';
    packed[11]=0;
    while (*name) {
        unsigned c=(unsigned char)*name++;
        if (c=='.' && base && !dot) { dot=1; continue; }
        if (c>='a' && c<='z') c-=32;
        if (!((c>='A'&&c<='Z') || (c>='0'&&c<='9') || c=='_' || c=='-')) return 0;
        if (dot) {
            if (ext==3) return 0;
            packed[8+ext++]=(char)c;
        } else {
            if (base==8) return 0;
            packed[base++]=(char)c;
        }
    }
    return base && (!dot || ext);
}

static int file_child361(file361 *out,const file361 *parent,const char *raw)
{
    unsigned prefix=0,n=0;
    while (parent->path[prefix]) ++prefix;
    while (raw[n]) ++n;
    unsigned slash=prefix && parent->path[prefix-1]!='/';
    unsigned max=sizeof parent->path-(parent->drive>='E'?2:0);
    if (!n || prefix+slash+n>=max) return 0;
    *out=*parent;
    if (slash) out->path[prefix++]='/';
    for (unsigned i=0;i<=n;++i) out->path[prefix+i]=raw[i];
    return 1;
}

static int has_parent361(const file361 *folder)
{
    return folder->drive=='D'?folder->path[3]!=0:folder->path[0]!=0;
}

static void picker_parent361(file361 *folder)
{
    unsigned n=0;
    while (folder->path[n]) ++n;
    if (!n || (folder->drive=='D' && n==3)) return;
    while (n && folder->path[n-1]!='/') --n;
    folder->path[n>(folder->drive=='D'?3u:0u)?n-1:n]=0;
}

enum { DRIVE=1, FOLDERS, FILES, NAME, NEW_FOLDER, ACCEPT, CANCEL, STATUS, LOCATION,
       CAPTION, DIR_LABEL, FILE_LABEL, CREATE_DIR366, NAME_LABEL366 };
typedef struct { char *items; unsigned count,capacity; } entries362;
static entries362 folders,files;
static file361 volumes[24],directory;
static unsigned volume_count,slot362,entry_width;
static rede_file_dialog363 config;
static struct {
    file361 target;
    void *old;
    unsigned old_size;
    int exists, preparing;
} pending364;
static int selected_file=-1;
static char selected_text[64];
static hosted359 host={.width=SAVE362_WIDTH,.height=SAVE362_HEIGHT};
static uint16_t frame[800*600];
static REDE_HWND dialog,drive_list,folder_list,file_list,edit,status,location;
static REDE_HWND overwrite379[5];
static int overwrite_x379,overwrite_y379,overwrite_drag379,overwrite_dx379,overwrite_dy379;
static unsigned last_folder_tick, click_tick;
static int last_folder=-1,mouse_click,ready;
static const char *check_error;
static rede_dirent54 batch[REDE54_LIST];
static rede_dirent369 extended369[REDE54_LIST];

static void note(const char *text)
{
    SendMessageA(status,REDE_WM_SETTEXT,0,(REDE_LPARAM)(uintptr_t)text);
}

static void set_name(const char *text)
{
    SendMessageA(edit,REDE_WM_SETTEXT,0,(REDE_LPARAM)(uintptr_t)text);
}

static void get_name(char name[64])
{
    SendMessageA(edit,REDE_WM_GETTEXT,64,(REDE_LPARAM)(uintptr_t)name);
}

static const char *entry_name(const entries362 *list,unsigned index)
{
    return list->items+index*entry_width;
}

static int add_entry(entries362 *list,const char *name)
{
    if (list->count==65534) return 0;
    if (list->count==list->capacity) {
        unsigned capacity=list->capacity?list->capacity*2:64;
        if (capacity>65534) capacity=65534;
        char *items=VirtualAlloc(0,capacity*entry_width,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
        if (!items) return 0;
        for (unsigned i=0;i<list->count*entry_width;++i) items[i]=list->items[i];
        if (list->items) VirtualFree(list->items,0,MEM_RELEASE);
        list->items=items; list->capacity=capacity;
    }
    char *item=list->items+list->count*entry_width;
    item[0]=0;
    append(item,entry_width,name);
    ++list->count;
    return 1;
}

static int match_extension(const char *name)
{
    if ((config.flags&REDE_FILE_DOCX369) &&
        (directory.drive=='D'?docx_ending369(name):docx_leaf369(name))) return 1;
    const char *extension="";
    if (directory.drive=='D') {
        for (const char *p=name;*p;++p)
            if (*p=='.') extension=p+1;
    } else {
        extension=name+8;
    }
    char fat_extension[4]="";
    if (directory.drive!='D') {
        for (unsigned i=0;i<3 && extension[i]!=' ';++i) fat_extension[i]=extension[i];
        extension=fat_extension;
    }
    if (!config.open && !config.deferred)
        return !config.options.save.extension[0] || name_match361(extension,config.options.save.extension);
    const REDE_OPENFILEA *options=config.open?&config.options.open:&config.options.save_as.choices;
    int filtered=0;
    for (unsigned i=0;i<REDE_OPEN_FILTER_COUNT;++i) {
        const char *filter=options->extensions[i];
        if (!*filter) continue;
        filtered=1;
        if (name_match361(extension,filter)) return 1;
    }
    for (unsigned i=0;i<REDE_EXTRA_FILTERS365;++i) {
        const char *filter=config.extra_extensions[i];
        if (!*filter) continue;
        filtered=1;
        if (name_match361(extension,filter)) return 1;
    }
    return !filtered;
}

static int parent_available365(void)
{
    return has_parent361(&directory) &&
           !(directory.drive=='D' && config.cd_root[0] && name_match361(directory.path,config.cd_root));
}

static void parent_caption(char out[64])
{
    file361 parent=directory;
    picker_parent361(&parent);
    if (!has_parent361(&parent)) {
        out[0]=directory.drive; out[1]=':'; out[2]=0;
    } else if (parent.drive=='D') append(out,60,leaf361(parent.path));
    else fat_name361(out,parent.path);
}

static void REDE_GDI_CALL folder_text(void *ctx,unsigned row,char *out)
{
    (void)ctx;
    int parent=parent_available365();
    char name[64]="";
    if (parent && !row) {
        parent_caption(name);
        append(out,64,"[.. ");
    } else {
        unsigned index=row-parent;
        if (index>=folders.count) return;
        const char *raw=entry_name(&folders,index);
        if (directory.drive=='D') append(name,63,raw);
        else fat_name361(name,raw);
        append(out,64,"[");
    }
    append(out,63,name);
    append(out,64,"]");
}

static void REDE_GDI_CALL file_text(void *ctx,unsigned row,char *out)
{
    (void)ctx;
    if (row>=files.count) return;
    const char *raw=entry_name(&files,row);
    if (directory.drive=='D' || ((config.flags&REDE_FILE_DOCX369) && docx_leaf369(raw)))
        append(out,64,raw);
    else fat_name361(out,raw);
}

static int list_entry(const char *raw,unsigned attributes)
{
    if (raw[0]=='.' || (attributes&14u)) return 1;
    if (attributes&16u) return add_entry(&folders,raw);
    return (config.flags&REDE_FILE_FOLDER366) || !match_extension(raw) || add_entry(&files,raw);
}

static int scan_directory(void)
{
    if (directory.drive=='D') {
        rede_cd56 r={.version=REDE54_ABI,.op=R56_NEXT};
        append(r.path,sizeof r.path,directory.path);
        for (;;) {
            unsigned offset=r.offset;
            if (RedeCdNext(&r)) return 0;
            if (!r.result) return 1;
            r.name[255]=0;
            if (r.offset<=offset || !list_entry(r.name,r.attr)) return 0;
        }
    }
    int docx=(config.flags&REDE_FILE_DOCX369)!=0;
    rede_request54 r=file_request361(&directory,docx?R54_LIST_DOCX369:R54_LIST);
    r.buffer=(uint32_t)(uintptr_t)(docx?(void *)extended369:(void *)batch);
    r.length=REDE54_LIST;
    unsigned offset=0;
    for (;;) {
        r.offset=offset;
        if (RedeFsCall(&r) || r.result>REDE54_LIST) return 0;
        for (unsigned i=0;i<r.result;++i) {
            if (docx) {
                extended369[i].name[63]=0;
                if (!list_entry(extended369[i].name,extended369[i].attr)) return 0;
            } else {
                batch[i].name[11]=0;
                if (!list_entry(batch[i].name,batch[i].attr)) return 0;
            }
        }
        if (r.result<REDE54_LIST) return 1;
        offset+=r.result;
    }
}

static void free_entries(void)
{
    if (folders.items) VirtualFree(folders.items,0,MEM_RELEASE);
    if (files.items) VirtualFree(files.items,0,MEM_RELEASE);
    folders=(entries362){0}; files=(entries362){0};
}

static void refresh_lists(void)
{
    unsigned width=directory.drive=='D'?REDE_FILE_PATH_CAPACITY:
                   (config.flags&REDE_FILE_DOCX369)?DOCX_LEAF_CAP369:12u;
    if (width!=entry_width) free_entries();
    entry_width=width;
    folders.count=files.count=0;
    last_folder=selected_file=-1;
    int success=scan_directory();
    RedeSetListModelA(folder_list,folders.count+parent_available365(),folder_text,0);
    if (file_list) RedeSetListModelA(file_list,files.count,file_text,0);
    char path[64]={directory.drive,':','/',0};
    if (directory.drive=='D') append(path,sizeof path,directory.path+3);
    else for (const char *part=directory.path;*part;) {
        char packed[12]={0},name[13];
        unsigned n=0;
        while (*part && *part!='/' && n<11) packed[n++]=*part++;
        fat_name361(name,packed);
        append(path,sizeof path,name);
        if (*part!='/') break;
        ++part;
        append(path,sizeof path,"/");
    }
    SendMessageA(location,REDE_WM_SETTEXT,0,(REDE_LPARAM)(uintptr_t)path);
    if (!success) note("Cannot list the entire folder or drive.");
    else if (config.flags&REDE_FILE_FOLDER366)
        note("Double-click to browse, or select a folder and confirm.");
    else note(config.open?"Select a file or enter its name.":
                          "Enter a file name. Double-click a folder to open it.");
}

static int preflight(void)
{
    file361 volume={.drive=directory.drive,.generation=directory.generation};
    rede_request54 r=file_request361(&volume,R54_CHECK115);
    if (RedeFsCall(&r) || r.result!=D115_OK) {
        check_error="Disk check failed. Nothing was written.";
        return 0;
    }
    if (!r.writable) {
        check_error="The selected volume is read-only.";
        return 0;
    }
    return 1;
}

static int save_target(file361 *target,int is_folder)
{
    char input[64],packed[12];
    get_name(input);
    const char *extension=config.deferred?config.options.save_as.extension:config.options.save.extension;
    int docx=(config.flags&REDE_FILE_DOCX369) && !is_folder;
    if (docx && !*extension) extension="DOCX";
    if (!is_folder && extension[0]) {
        const char *p=input;
        while (*p && *p!='.') ++p;
        if (!*p) {
            unsigned n=(unsigned)(p-input),len=0;
            while (extension[len]) ++len;
            if (n+1+len>=sizeof input) return 0;
            append(input,sizeof input,"."); append(input,sizeof input,extension);
        }
    }
    if (docx && docx_leaf369(input)) return file_child361(target,&directory,input);
    return pack_leaf362(packed,input) && (is_folder || match_extension(packed)) &&
           file_child361(target,&directory,packed);
}

static void new_folder(void)
{
    file361 target;
    if (!save_target(&target,1)) { note("Enter a valid FAT folder name in the name field."); return; }
    if (!preflight()) { note(check_error); return; }
    rede_request54 r=file_request361(&target,R54_DIR);
    if (!RedeFsCall(&r)) { note("A folder with that name already exists."); return; }
    r=file_request361(&target,R54_OPEN);
    if (!RedeFsCall(&r)) { note("A file with that name already exists."); return; }
    r=file_request361(&target,R54_MKDIR);
    if (RedeFsCall(&r)) { note("Cannot create folder. Check the name, free space and drive."); return; }
    r=file_request361(&target,R54_DIR);
    if (RedeFsCall(&r)) { note("Folder creation could not be verified."); return; }
    refresh_lists();
    const char *leaf=leaf361(target.path);
    for (unsigned i=0;i<folders.count;++i) {
        if (name_match361(leaf,entry_name(&folders,i))) {
            SendMessageA(folder_list,REDE_LB_SETCURSEL,i+parent_available365(),0);
            set_name(config.deferred?config.options.save_as.choices.filename:config.options.save.filename);
            note("Folder created.");
            return;
        }
    }
    note("Folder created, but the list could not be refreshed.");
}

static int service(unsigned op,unsigned size,void *buffer)
{
    rede_request54 r={.version=REDE54_ABI,.op=R54_SAVE_DIALOG362,.offset=op,.length=size,
                      .buffer=(uint32_t)(uintptr_t)buffer};
    return RedeFsCall(&r)?-1:(int)r.result;
}

static int store_file361(const file361 *file,const void *data,unsigned bytes,
                         const void *previous,unsigned previous_size)
{
    static rede_store250 request;
    request=(rede_store250){(uint32_t)(uintptr_t)data,(uint32_t)(uintptr_t)previous,
                           previous?previous_size+1:0};
    rede_request54 r=file_request361(file,R54_STORE250);
    r.buffer=(uint32_t)(uintptr_t)&request;
    r.length=bytes;
    return !RedeFsCall(&r) && r.result==bytes;
}

static void clear_pending364(void)
{
    if (pending364.old) VirtualFree(pending364.old,0,MEM_RELEASE);
    pending364.old=0;
    pending364.preparing=0;
}

static void finish_file364(unsigned bytes,const char *error)
{
    void *data=0;
    uint8_t empty=0;
    if (!error && bytes) {
        data=VirtualAlloc(0,bytes,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
        if (!data || service(SAVE362_READ,bytes,data)<0) error="Cannot read the document snapshot.";
    }
    if (!error && !preflight()) error=check_error;
    const void *prior=pending364.old?pending364.old:(pending364.exists?&empty:0);
    if (!error && !store_file361(&pending364.target,data,bytes,prior,pending364.old_size))
        error="Write or verification failed. Check free space and the target drive.";
    if (data) VirtualFree(data,0,MEM_RELEASE);
    clear_pending364();
    if (error || service(SAVE362_COMPLETE,REDE_SAVE_WRITTEN,0)<0) {
        if (config.deferred) service(SAVE364_RESET,0,0);
        note(error?error:"File saved, but completion could not be reported.");
        return;
    }
    DestroyWindow(dialog);
}

static void prepared_file364(void)
{
    if (!pending364.preparing) return;
    static rede_save_payload364 payload;
    if (service(SAVE364_STATUS,sizeof payload,&payload)<0) {
        finish_file364(0,"Cannot prepare document.");
        return;
    }
    if (config.flags&REDE_FILE_OWNER_WRITES365) {
        clear_pending364();
        if (!payload.error[0] && service(SAVE362_COMPLETE,REDE_SAVE_WRITTEN,0)>=0) {
            DestroyWindow(dialog);
        } else {
            service(SAVE364_RESET,0,0);
            note(payload.error[0]?payload.error:"File saved, but completion could not be reported.");
        }
    } else finish_file364(payload.size,payload.error[0]?payload.error:0);
}

static void publish_pending379(void)
{
    if ((config.flags&REDE_FILE_OWNER_WRITES365) && !preflight()) {
        clear_pending364();
        note(check_error);
        return;
    }
    if (!config.deferred) {
        finish_file364(config.size,0);
    } else if (service(SAVE364_PICK,sizeof pending364.target,&pending364.target)<0) {
        clear_pending364();
        note("Could not request the document.");
    } else {
        pending364.preparing=1;
        note(config.flags&REDE_FILE_OWNER_WRITES365?"Saving and verifying ...":"Preparing document ...");
    }
}

static void close_overwrite379(int accepted)
{
    for (unsigned i=0;i<5;++i) {
        if (overwrite379[i]) DestroyWindow(overwrite379[i]);
        overwrite379[i]=0;
    }
    overwrite_drag379=0;
    SetFocus(edit);
    if (accepted) publish_pending379();
    else clear_pending364();
}

static const int overwrite_pos379[5][4]={{0,0,222,102},{8,4,206,20},{8,28,206,20},
                                         {30,64,76,24},{116,64,76,24}};
static int begin_overwrite379(void)
{
    const char *names[]={"","WordPad","Replace the existing file?","Yes","No"};
    overwrite_x379=((int)host.width-8-222)/2;
    overwrite_y379=((int)host.height-28-102)/2;
    for (unsigned i=0;i<5;++i) {
        const int *r=overwrite_pos379[i];
        overwrite379[i]=CreateWindow(i<3?"STATIC":"BUTTON",names[i],REDE_WS_CHILD|REDE_WS_VISIBLE|
            (i==0?REDE_SS_SUNKEN:0),overwrite_x379+r[0],overwrite_y379+r[1],r[2],r[3],dialog,40+i,0,0);
        if (!overwrite379[i]) { close_overwrite379(0); return 0; }
    }
    SetFocus(overwrite379[4]);
    return 1;
}

static void overwrite_pointer379(panel159_wire *p)
{
    int x=(int16_t)p->a-4, y=(int16_t)(p->a>>16)-24;
    int inside=x>=overwrite_x379 && x<overwrite_x379+222 &&
               y>=overwrite_y379 && y<overwrite_y379+102;
    if (p->op==MDI_UP && overwrite_drag379) {
        overwrite_drag379=0;
        host.captured=0;
    } else if (p->op==MDI_MOVE && overwrite_drag379) {
        x-=overwrite_dx379; y-=overwrite_dy379;
        if (x<0) x=0;
        if (y<0) y=0;
        if (x>(int)host.width-230) x=(int)host.width-230;
        if (y>(int)host.height-130) y=(int)host.height-130;
        for (unsigned i=0;i<5;++i)
            RedeMoveChild(overwrite379[i],x+overwrite_pos379[i][0],y+overwrite_pos379[i][1]);
        overwrite_x379=x; overwrite_y379=y;
    } else if (p->op==MDI_DOWN && inside && y<overwrite_y379+24) {
        overwrite_dx379=x-overwrite_x379; overwrite_dy379=y-overwrite_y379;
        overwrite_drag379=1;
        host.captured=1;
    } else if ((p->op==MDI_DOWN && inside && y>=overwrite_y379+64 && y<overwrite_y379+88 &&
                ((x>=overwrite_x379+30 && x<overwrite_x379+106) ||
                 (x>=overwrite_x379+116 && x<overwrite_x379+192))) ||
               (p->op==MDI_UP && host.captured) || (p->op==MDI_MOVE && host.captured)) {
        hosted_pointer359(&host,dialog,p);
    }
}

static void save_file(void)
{
    if (pending364.preparing || overwrite379[0]) return;
    if (!save_target(&pending364.target,0)) {
        note("Enter a valid FAT file name with the required extension.");
        return;
    }
    rede_request54 stat=file_request361(&pending364.target,R54_OPEN);
    pending364.exists=RedeFsCall(&stat)==0;
    pending364.old_size=0;
    if (pending364.exists) {
        if (config.flags&REDE_FILE_NEW_ONLY365) {
            note("The file already exists. Choose a new name.");
            return;
        }
        if (!(config.flags&REDE_FILE_DOCX369) &&
            MessageBoxA(slot362,"Replace the existing file?","Save File",
                        MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES) return;
        if (stat.size) {
            pending364.old=read_file361(&pending364.target,&pending364.old_size);
            if (!pending364.old || pending364.old_size!=stat.size) {
                clear_pending364();
                note("Cannot verify the original file. Save cancelled.");
                return;
            }
        }
        if (config.flags&REDE_FILE_DOCX369) {
            if (!begin_overwrite379()) note("Cannot open the replacement question.");
            return;
        }
    }
    publish_pending379();
}

static int cd_stat(const file361 *file,int folder)
{
    rede_cd56 r={.version=REDE54_ABI,.op=R56_STAT};
    append(r.path,sizeof r.path,file->path);
    return !RedeCdStat(&r) && !!(r.attr&16u)==folder;
}

static void open_file(void)
{
    char input[64],packed[12];
    get_name(input);
    const char *raw=input;
    if (selected_file>=0 && name_match361(input,selected_text))
        raw=entry_name(&files,(unsigned)selected_file);
    else if (directory.drive!='D' && !((config.flags&REDE_FILE_DOCX369) && docx_leaf369(input))) {
        if (!pack_leaf362(packed,input)) {
            note("Select a file or enter a valid file name.");
            return;
        }
        raw=packed;
    } else if (!input[0] || input[0]=='.') {
        note("Select a file or enter a valid file name.");
        return;
    } else {
        for (const char *p=input;*p;++p) {
            if (*p=='/' || *p=='\\' || *p==':') {
                note("Enter a file name from the current folder.");
                return;
            }
        }
    }
    static file361 target;
    if (!match_extension(raw) || !file_child361(&target,&directory,raw)) {
        note("Select a file with the required extension.");
        return;
    }
    rede_request54 stat=file_request361(&target,R54_OPEN);
    if (target.drive=='D'?!cd_stat(&target,0):RedeFsCall(&stat)!=0) {
        note("Cannot open the selected file. Check the name and drive.");
        return;
    }
    if (service(OPEN363_SELECT,sizeof target,&target)<0) {
        note("Could not return the selected file.");
        return;
    }
    DestroyWindow(dialog);
}

static void select_folder366(void)
{
    static file361 target;
    target=directory;
    int row=(int)SendMessageA(folder_list,REDE_LB_GETCURSEL,0,0);
    int parent=parent_available365();
    if (row>=0) {
        if (parent && !row) {
            picker_parent361(&target);
        } else {
            unsigned index=(unsigned)row-parent;
            if (index>=folders.count ||
                !file_child361(&target,&directory,entry_name(&folders,index))) {
                note("The directory path is too long.");
                return;
            }
        }
    }
    rede_request54 r=file_request361(&target,R54_DIR);
    if (target.drive=='D'?!cd_stat(&target,1):RedeFsCall(&r)!=0) {
        note("Cannot open the selected directory.");
        return;
    }
    if (service(OPEN363_SELECT,sizeof target,&target)<0) {
        note("Could not return the selected directory.");
        return;
    }
    DestroyWindow(dialog);
}

static void accept_file(void)
{
    if (!volume_count) return;
    if (config.flags&REDE_FILE_FOLDER366) select_folder366();
    else if (config.open) open_file();
    else save_file();
}

static void enter_folder(int row,int force)
{
    if (row<0) return;
    if (parent_available365() && row==0) {
        picker_parent361(&directory);
    } else {
        int twice=last_folder==row && click_tick-last_folder_tick<=50;
        last_folder=row; last_folder_tick=click_tick;
        if (!twice && !force) return;
        unsigned index=(unsigned)row-parent_available365();
        if (index>=folders.count) return;
        file361 child;
        if (!file_child361(&child,&directory,entry_name(&folders,index))) {
            note("The directory path is too long.");
            return;
        }
        rede_request54 r=file_request361(&child,R54_DIR);
        if (child.drive=='D'?!cd_stat(&child,1):RedeFsCall(&r)!=0) {
            note("Cannot open the selected directory.");
            return;
        }
        directory=child;
    }
    if (config.open) set_name("");
    refresh_lists();
}

static REDE_HWND child(const char *cls,const char *label,unsigned id,unsigned style,
                       int x,int y,int w,int h)
{
    REDE_HWND handle=CreateWindow(cls,label,REDE_WS_CHILD|REDE_WS_VISIBLE|style,x,y,w,h,dialog,id,0,0);
    if (!handle) ready=0;
    return handle;
}

enum { APP_CHECK_ID380=20 };
static REDE_HWND app_button379[3], app_check380[APP380_CHECK_LIMIT];

static unsigned app_checked380(void)
{
    unsigned checked=0;
    for (unsigned i=0;i<config.app.checks.count;++i)
        if (SendMessageA(app_check380[i],REDE_BM_GETCHECK,0,0))
            checked|=1u<<i;
    return checked;
}

static int app_accepts380(unsigned checked)
{
    unsigned required=config.app.checks.required_any;
    return !required || (required&checked);
}

static void app_tab380(void)
{
    REDE_HWND order[1+APP380_CHECK_LIMIT+3];
    unsigned count=0;
    order[count++]=edit;
    for (unsigned i=0;i<config.app.checks.count;++i)
        order[count++]=app_check380[i];
    for (unsigned i=app_accepts380(app_checked380())?0:1;i<config.app.buttons;++i)
        order[count++]=app_button379[i];
    REDE_HWND focus=RedeGetFocus();
    unsigned current=0;
    while (current<count && order[current]!=focus) ++current;
    int reverse=host.pressed_keys[0x2a] || host.pressed_keys[0x36];
    unsigned next=current==count?(reverse?count-1:0):
                  (current+(reverse?count-1:1))%count;
    SetFocus(order[next]);
}

static REDE_LPARAM REDE_GDI_CALL app_proc379(REDE_HWND h,uint32_t msg,REDE_WPARAM a,REDE_LPARAM b)
{
    if (msg==REDE_WM_COMMAND)
    {
        unsigned id=(unsigned)a&65535u;
        if (id>=APP_CHECK_ID380 && id<APP_CHECK_ID380+config.app.checks.count) {
            EnableWindow(app_button379[0],app_accepts380(app_checked380()));
            return 0;
        }
        if (id && id<=config.app.buttons) {
            unsigned checked=app_checked380();
            if (id==1 && !app_accepts380(checked)) return 0;
            static rede_dialog_answer379 answer;
            answer=(rede_dialog_answer379){.choice=id,.checked=checked};
            if (edit) SendMessageA(edit,REDE_WM_GETTEXT,sizeof answer.text,(REDE_LPARAM)(uintptr_t)answer.text);
            if (service(APP379_SUBMIT,sizeof answer,&answer)>=0) DestroyWindow(h);
            return 0;
        }
    }
    return DefWindowProcA(h,msg,a,b);
}

static int build_app379(void)
{
    const rede_app_dialog379 *a=&config.app;
    static const char name[]="RedeApplicationDialog";
    static int registered;
    if (!registered) {
        REDE_WNDCLASSA wc={.name=name,.procedure=app_proc379};
        if (!RegisterClassA(&wc)) return 0;
        registered=1;
    }
    host=(hosted359){.width=a->input?APP379_INPUT_WIDTH:APP379_QUESTION_WIDTH,
                    .height=a->checks.count?APP380_OPTIONS_HEIGHT:
                            a->input?APP379_INPUT_HEIGHT:APP379_QUESTION_HEIGHT};
    int width=(int)host.width-8, height=(int)host.height-28;
    dialog=CreateWindow(name,a->title,REDE_WS_VISIBLE,0,0,width,height,0,0,0,0);
    if (!dialog) return 0;
    ready=1; edit=0;
    child("STATIC",a->label,10,0,12,10,width-24,20);
    if (a->input)
    {
        edit=child("EDIT",a->initial,11,REDE_ES_TEXT192,12,36,width-24,0);
        if (edit) SendMessageA(edit,REDE_EM_SETSEL,0,-1);
    }
    for (unsigned i=0;i<a->checks.count;++i) {
        REDE_HWND check=child("BUTTON",a->checks.label[i],APP_CHECK_ID380+i,
                              REDE_BS_AUTOCHECKBOX|REDE_WS_TABSTOP,12,62+(int)i*20,width-24,20);
        app_check380[i]=check;
        SendMessageA(check,REDE_BM_SETCHECK,(a->checks.selected>>i)&1u,0);
    }
    int detail_y=a->input?62+(int)a->checks.count*20:35;
    if (a->detail[0]) child("STATIC",a->detail,12,0,12,detail_y,width-24,20);
    int group=(int)a->buttons*72-4, x=(width-group)/2;
    for (unsigned i=0;i<a->buttons;++i)
        app_button379[i]=child("BUTTON",a->caption[i],i+1,a->checks.count?REDE_WS_TABSTOP:0,
                               x+(int)i*72,height-34,68,24);
    if (a->checks.count) EnableWindow(app_button379[0],app_accepts380(a->checks.selected));
    SetFocus(edit?edit:app_button379[a->buttons-1]);
    return ready;
}

static REDE_LPARAM REDE_GDI_CALL dialog_proc(REDE_HWND h,uint32_t msg,REDE_WPARAM a,REDE_LPARAM b)
{
    if (msg==REDE_WM_DESTROY) {
        free_entries();
        clear_pending364();
    } else if (msg==REDE_WM_COMMAND) {
        if (overwrite379[0]) {
            unsigned id=(unsigned)a&65535u;
            if (id==43 || id==44) close_overwrite379(id==43);
            return 0;
        }
        switch ((unsigned)a&65535u) {
        case DRIVE: {
            last_folder=-1;
            unsigned i=(unsigned)SendMessageA(drive_list,REDE_CB_GETCURSEL,0,0);
            if (i<volume_count) {
                directory=volumes[i];
                if (config.open) set_name("");
                refresh_lists();
            }
            break;
        }
        case FOLDERS:
            if (mouse_click) enter_folder((int)SendMessageA(folder_list,REDE_LB_GETCURSEL,0,0),0);
            break;
        case FILES: {
            last_folder=-1;
            int row=(int)SendMessageA(file_list,REDE_LB_GETCURSEL,0,0);
            if (row>=0 && (unsigned)row<files.count) {
                selected_file=row;
                selected_text[0]=0;
                file_text(0,(unsigned)row,selected_text);
                set_name(selected_text);
            }
            break;
        }
        case NEW_FOLDER: case CREATE_DIR366:
            if (!config.open && volume_count) new_folder();
            break;
        case ACCEPT: accept_file(); break;
        case CANCEL: DestroyWindow(h); break;
        }
        return 0;
    }
    return DefWindowProcA(h,msg,a,b);
}

static unsigned initial_folder364(void)
{
    file361 initial=config.initial_file;
    int folder=(config.flags&REDE_FILE_FOLDER366)!=0;
    if (!folder && !has_parent361(&initial)) return 0;
    for (unsigned i=0;i<volume_count;++i) {
        if (volumes[i].drive!=initial.drive || volumes[i].generation!=initial.generation) continue;
        if (!folder) picker_parent361(&initial);
        if (initial.drive=='D' && config.cd_root[0]) {
            const char *base=config.cd_root,*part=initial.path;
            while (*base && *base==*part) { ++base; ++part; }
            if (*base || (*part && *part!='/')) break;
        }
        rede_request54 r=file_request361(&initial,R54_DIR);
        if (initial.drive=='D'?cd_stat(&initial,1):!RedeFsCall(&r)) {
            directory=initial;
            return i;
        }
        break;
    }
    return 0;
}

static int initialize(void)
{
    if (service(SAVE362_CONFIG,sizeof config,&config)<0 || config.size>REDE_SAVE_FILE_LIMIT)
        return 0;
    if (config.app.buttons) return build_app379();
    int folder=(config.flags&REDE_FILE_FOLDER366)!=0;
    const char *title=folder?"Select Folder":config.open?"Open File":"Save File";
    const REDE_OPENFILEA *options=config.open?&config.options.open:
        config.deferred?&config.options.save_as.choices:0;
    const char *caption=options?options->caption:config.options.save.caption;
    const char *filename=options?options->filename:config.options.save.filename;
    static int registered;
    if (!registered) {
        REDE_WNDCLASSA wc={.name="RedeFileDialog",.procedure=dialog_proc};
        if (!RegisterClassA(&wc)) return 0;
        registered=1;
    }
    host=(hosted359){.width=SAVE362_WIDTH,.height=SAVE362_HEIGHT};
    dialog=CreateWindow("RedeFileDialog",title,REDE_WS_VISIBLE,0,0,
                        host.width-8,host.height-28,0,0,0,0);
    if (!dialog) return 0;
    ready=1; volume_count=0; directory=(file361){.drive='C'};
    for (char drive='C';drive<='Z';++drive) {
        if (config.drives && !(config.drives&(1u<<(drive-'A')))) continue;
        file361 volume={.drive=drive};
        if (drive=='D') {
            if (!config.open) continue;
            append(volume.path,sizeof volume.path,config.cd_root[0]?config.cd_root:"D:/");
            if (!cd_stat(&volume,1)) continue;
        } else {
            rede_request54 mount=file_request361(&volume,R54_MOUNT);
            if (drive=='C') mount.flags=REDE290_MOUNT_REUSE;
            if (RedeFsCall(&mount) || (!config.open && !mount.writable)) continue;
            volume.generation=drive=='C'?0:mount.flags;
        }
        volumes[volume_count++]=volume;
    }
    REDE_HWND folder_button=0,create_dir=0;
    if (!config.open) folder_button=child("BUTTON","",NEW_FOLDER,REDE_BS_FOLDERADD,14,9,28,23);
    child("STATIC",caption[0]?caption:title,CAPTION,0,14,38,406,19);
    drive_list=child("COMBOBOX","",DRIVE,0,14,62,80,22);
    location=child("STATIC","",LOCATION,0,102,62,318,22);
    child("STATIC","Folders",DIR_LABEL,0,14,88,196,16);
    folder_list=child("LISTBOX","",FOLDERS,REDE_LBS_FOLDERICON|REDE_LBS_CLICKAGAIN,
                      14,107,folder?406:196,folder?224:193);
    file_list=edit=0;
    if (!folder) {
        child("STATIC","Files",FILE_LABEL,0,218,88,202,16);
        file_list=child("LISTBOX","",FILES,REDE_LBS_FILEICON,218,107,202,193);
        int name_x=14;
        if (config.flags&REDE_FILE_CREATE_DIR366) {
            child("STATIC","File name:",NAME_LABEL366,0,14,311,70,19);
            name_x=90;
        }
        edit=child("EDIT",filename,NAME,0,name_x,310,420-name_x,0);
    }
    if (config.flags&REDE_FILE_CREATE_DIR366)
        create_dir=child("BUTTON","Create Dir",CREATE_DIR366,0,14,342,112,23);
    int accept_width=folder?106:96;
    child("BUTTON","Cancel",CANCEL,0,314-accept_width,342,96,23);
    REDE_HWND accept=child("BUTTON",folder?"Select Folder":config.open?"Open":"Save",
                          ACCEPT,0,420-accept_width,342,accept_width,23);
    status=child("STATIC","",STATUS,REDE_SS_SUNKEN,14,373,406,19);
    if (!ready) return 0;
    if (volume_count) {
        directory=volumes[0];
        unsigned start=initial_folder364();
        for (unsigned i=0;i<volume_count;++i) {
            char name[]={volumes[i].drive,':',0};
            SendMessageA(drive_list,REDE_CB_ADDSTRING,0,(REDE_LPARAM)(uintptr_t)name);
        }
        SendMessageA(drive_list,REDE_CB_SETCURSEL,start,0);
        refresh_lists();
    } else {
        EnableWindow(accept,0);
        if (folder_button) EnableWindow(folder_button,0);
        if (create_dir) EnableWindow(create_dir,0);
        note(config.open?"No readable drive is available.":"No writable FAT drive is available.");
    }
    SetFocus(folder?folder_list:edit);
    return 1;
}

uint32_t panel_entry159(panel159_wire *p)
{
    if (!p || p->version!=PANEL159_ABI || p->kind!=SAVE362_KIND) return 1;
    slot362=p->slot;
    if (p->op==7) {
        frame565_release(&host.expanded);
        if (IsWindow(dialog)) DestroyWindow(dialog);
        return 0;
    }
    mouse_click=p->op==MDI_UP && p->a!=0x80008000u;
    click_tick=p->b;
    if (!p->op) {
        if (!initialize()) return 1;
    } else if (p->op==1) {
        if (!hosted_size359(&host,p->a,p->b)) return 1;
    } else if (p->op==MDI_WHEEL && p->b==REDE_FILE_PREPARE364) {
        prepared_file364();
    } else if (pending364.preparing && (config.flags&REDE_FILE_OWNER_WRITES365)) {
        if (p->op==MDI_UP && p->a==0x80008000u) hosted_pointer359(&host,dialog,p);
    } else if (p->op==MDI_DOWN && p->a==UINT32_MAX && !p->b) {
        DestroyWindow(dialog);
    } else if (overwrite379[0]) {
        if (p->op==MDI_KEY) {
            unsigned scan=p->b&127u;
            if (!(p->b&256u)) {
                REDE_HWND focus=RedeGetFocus();
                if (scan==0x0f) SetFocus(focus==overwrite379[3]?overwrite379[4]:overwrite379[3]);
                else if (scan==1 || scan==0x1c)
                    SendMessageA(scan==0x1c && focus==overwrite379[3]?
                                 overwrite379[3]:overwrite379[4],REDE_BM_CLICK,0,0);
            }
        } else overwrite_pointer379(p);
    } else if (p->op==MDI_KEY) {
        unsigned code=p->b&127u;
        if (config.app.buttons && !(p->b&256u)) {
            if (code==1) DestroyWindow(dialog);
            else if (code==0x0f && config.app.checks.count) app_tab380();
            else if (code==0x1c) {
                REDE_HWND button=app_button379[0], focus=RedeGetFocus();
                for (unsigned i=0;i<config.app.buttons;++i)
                    if (app_button379[i]==focus) button=focus;
                SendMessageA(button,REDE_BM_CLICK,0,0);
            }
            else hosted_key359(&host,dialog,p);
        } else
        if (!(p->b&256u) && code==1) {
            if (config.open && RedeHostPopupActive(dialog)) hosted_key359(&host,dialog,p);
            else DestroyWindow(dialog);
        } else if (!(p->b&256u) && code==0x1c && volume_count) {
            if (RedeHostPopupActive(dialog)) hosted_key359(&host,dialog,p);
            else if (!(config.flags&REDE_FILE_FOLDER366) && RedeGetFocus()==folder_list)
                enter_folder((int)SendMessageA(folder_list,REDE_LB_GETCURSEL,0,0),1);
            else accept_file();
        } else hosted_key359(&host,dialog,p);
    } else hosted_pointer359(&host,dialog,p);
    int result=hosted_present359(&host,dialog,(mdi240 *)p,frame);
    if (config.app.buttons) {
        p->status[0]=0;
        append(p->status,sizeof p->status,config.app.title);
    }
    p->help=!result && pending364.preparing && (config.flags&REDE_FILE_OWNER_WRITES365)?2u:0u;
    if (p->help) p->focus=0;
    return result;
}
