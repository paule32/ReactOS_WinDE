/* File chooser folder clipboard: independent of the text clipboard. All
 * entries are a bounded, self-contained snapshot, not references to media. */
#define F193_MAX (8u * 1024u * 1024u)
#define F193_MAGIC 0x33464352u
#define F193_NEW  400u
#define F193_CUT  401u
#define F193_COPY 402u
#define F193_PASTE 403u
#define F193_ALL 404u
#define F193_DELETE 405u
#define F193_SELECT 300u
#define F193_NAMEFOCUS 406u
#include "../user32/messagebox.h"
#ifndef _WIN32
/* Native unit tests use the same editor logic and replace the platform UI. */
#define RedeFolderClipboardSize RedeClipboardSize
#define RedeFolderClipboardSet RedeClipboardSet
#define RedeFolderClipboardGet RedeClipboardGet
static int (*folder_confirm193)(void);
static void (*folder_error195_host)(u32, const char *, const char *, u32);
#endif

typedef struct __attribute__((packed)) { u32 size, attr, date; char path[128]; } folder_record193;
typedef struct { u8 *p; u32 n, cap; } folder_blob193;
static int folder_grow193(folder_blob193 *b, u32 n)
{
    if (n > F193_MAX - b->n) return 0;
    if (b->n + n <= b->cap) return 1;
    u32 cap = b->cap ? b->cap : 4096;
    while (cap < b->n + n) cap *= 2;
    u8 *p = HeapReAlloc(GetProcessHeap(), 0, b->p, cap);
    if (!p) return 0;
    b->p = p; b->cap = cap;
    return 1;
}
static int folder_put193(folder_blob193 *b, const void *p, u32 n)
{
    if (!folder_grow193(b, n)) return 0;
    for (u32 i = 0; i < n; ++i) b->p[b->n+i] = ((const u8 *)p)[i];
    b->n += n;
    return 1;
}
static int folder_call193(fat32 *fs, u32 op, const char *path, u32 flags, rede_request54 *r)
{
    clear(r, sizeof *r); r->version = REDE54_ABI; r->op = op; r->flags = flags;
    u32 d = (u32)(uintptr_t)fs->ctx;
    if (d) { r->path[0] = (char)d; r->path[1] = ':'; r->flags |= fs->fat << REDE69_GENERATION_SHIFT; }
    strcopy(r->path + (d ? 2 : 0), path, sizeof r->path - (d ? 2 : 0));
    return !RedeFsCall(r);
}
static int folder_attr193(fat32 *fs, const char *path, u32 flags, u32 *attr)
{
    rede_request54 r;
    if (!folder_call193(fs, R54_ATTR, path, flags, &r)) return 0;
    *attr = r.attr; return 1;
}
static int folder_date193(fat32 *fs, const char *path, int set, u32 *date)
{
    rede_request54 r={0}; r.version=REDE54_ABI; r.op=R54_DATE193;
    r.length=(u32)set; r.offset=set?*date:0;
    u32 d=(u32)(uintptr_t)fs->ctx;
    if(d) { r.path[0]=(char)d; r.path[1]=':'; r.flags=fs->fat<<REDE69_GENERATION_SHIFT; }
    strcopy(r.path+(d?2:0),path,sizeof r.path-(d?2:0));
    if(RedeFsCall(&r)) return 0;
    *date=r.result; return 1;
}
static int folder_mutate193(fat32 *fs, u32 op, const char *path)
{
    rede_request54 r;
    return fs->write && folder_call193(fs, op, path, 0, &r);
}
static int folder_next193(fat32 *fs, const char *path, u32 *at, rede_dirent54 *ent)
{
    rede_request54 r = {0};
    r.version = REDE54_ABI; r.op = R54_LIST; r.offset = *at; r.length = 1;
    r.buffer = (u32)(uintptr_t)ent;
    u32 d = (u32)(uintptr_t)fs->ctx;
    if (d) { r.path[0] = (char)d; r.path[1] = ':'; r.flags = fs->fat << REDE69_GENERATION_SHIFT; }
    strcopy(r.path + (d ? 2 : 0), path, sizeof r.path - (d ? 2 : 0));
    if (RedeFsCall(&r) || r.result > 1 || (*at == 0xffffffffu && r.result)) return -1;
    if (r.result) ++*at;
    return (int)r.result;
}
/* FAT paths are deliberately checked using the same 8.3 rules as the editor. */
static int folder_capture193(folder_blob193 *b, fat32 *fs, u32 drive, const char *base,
                             const char *rel, u32 attr, u32 date, int content, int removing, u32 depth)
{
    char path[128], raw[128];
    if (depth > 10 || !join(path, base, rel) || !shortpath(rel, raw)) return 0;
    if (drive != 'D' && !shortpath(path, raw)) return 0;
    if (removing && ((attr & 1) || (drive=='C' && same(raw,"WIN32      ")))) return 0;
    if (drive!='D' && !depth && content && !folder_date193(fs,raw,0,&date)) return 0;
    folder_record193 rec = {0}; rec.attr = attr; rec.date = date;
    strcopy(rec.path, rel, sizeof rec.path);
    fatfile file;
    rede_cd56 cd;
    if (!(attr & 16) && content)
    {
        if (drive == 'D') {
            char absolute[128];
            if (!absolute166(absolute, drive, path) || !cdstat166(absolute, &cd)) return 0;
            rec.size = cd.size;
        } else {
            if (fat_open(fs, raw, &file)) return 0;
            rec.size = file.size;
        }
    }
    if (!folder_put193(b, &rec, sizeof rec) || !folder_grow193(b, rec.size)) return 0;
    if (!(attr & 16)) {
        u32 done = 0;
        while (done < rec.size) {
            u32 n = rec.size - done, got = 0;
            if (n > REDE54_IO) n = REDE54_IO;
            if (drive == 'D') {
                cd.op = R56_READ; cd.offset = done; cd.length = n;
                cd.buffer = (u32)(uintptr_t)(b->p + b->n + done);
                if (RedeCdRead(&cd)) return 0;
                got = cd.result;
            } else if (fat_read(&file, b->p + b->n + done, n, &got)) return 0;
            if (got != n) return 0;
            done += got;
        }
        b->n += rec.size; return 1;
    }
    if (drive == 'D') {
        char absolute[128];
        if (!absolute166(absolute, drive, path)) return 0;
        clear(&cd, sizeof cd); cd.version = REDE54_ABI; cd.op = R56_NEXT;
        strcopy(cd.path, absolute, sizeof cd.path);
        for (;;) {
            u32 old = cd.offset;
            if (RedeCdNext(&cd)) return 0;
            if (!cd.result) break;
            cd.name[255] = 0;
            if (cd.offset <= old) return 0;
            if (same(cd.name,".") || same(cd.name,"..")) continue;
            char child[128];
            if (!join(child, rel, cd.name) || !folder_capture193(b,fs,drive,base,child,cd.attr,0,content,removing,depth+1)) return 0;
        }
    } else {
        u32 at = 0; rede_dirent54 ent; int rc;
        while ((rc = folder_next193(fs, raw, &at, &ent)) > 0) {
            char name[16], child[128];
            if (ent.name[0] == '.' || (ent.attr & 8)) continue;
            pretty(name, ent.name);
            if (!join(child, rel, name) || !folder_capture193(b,fs,drive,base,child,ent.attr,ent.date,content,removing,depth+1)) return 0;
        }
        if (rc < 0) return 0;
    }
    return 1;
}
/* Record offsets permit child-first deletion and rollback without recursion.
 * Validate the complete untrusted clipboard before touching a destination. */
static u32 *folder_index193(folder_blob193 *b, u32 *count)
{
    u32 magic = 0, at = 4, n = 0;
    if (b->n < 4) return 0;
    for (u32 i=0;i<4;i++) ((u8 *)&magic)[i]=b->p[i];
    if (magic != F193_MAGIC) return 0;
    u32 *idx = HeapAlloc(GetProcessHeap(),0,(b->n/sizeof(folder_record193)+1)*sizeof(u32));
    if (!idx) return 0;
    while (at < b->n) {
        folder_record193 *r = (folder_record193 *)(void *)(b->p+at);
        if (b->n-at < sizeof *r || r->size > b->n-at-sizeof *r || r->path[127] ||
            !r->path[0] || ((r->attr & 16) && r->size) || (r->attr & ~0x37u)) goto bad;
        char raw[128];
        if (!shortpath(r->path,raw)) goto bad;
        idx[n++]=at; at += sizeof *r + r->size;
    }
    if (!n) goto bad;
    *count=n; return idx;
bad: HeapFree(GetProcessHeap(),0,idx); return 0;
}
static int folder_path193(char *raw, const char *base, const char *rel)
{
    char path[128];
    return join(path,base,rel) && shortpath(path,raw);
}
static int folder_remove193(fat32 *fs, folder_blob193 *b, u32 *idx, u32 count, const char *base, int rollback)
{
    int ok=1;
    while (count) {
        folder_record193 *r=(folder_record193 *)(void *)(b->p+idx[--count]);
        char raw[128]; u32 attr;
        if (!folder_path193(raw,base,r->path)) { ok=0; continue; }
        if (rollback) (void)folder_attr193(fs,raw,1u<<8,&attr);
        if (!folder_mutate193(fs,(r->attr&16)?R54_RMDIR:R54_DELETE,raw)) {
            ok=0; if (!rollback) break;
        }
    }
    return ok;
}
static int folder_paste193(document159 *e, fat32 *fs, folder_blob193 *b, u32 *idx, u32 count)
{
    u32 created=0, attr;
    char raw[128];
    for (u32 i=0;i<count;i++) {
        folder_record193 *r=(folder_record193 *)(void *)(b->p+idx[i]);
        if (!folder_path193(raw,e->dir,r->path) || folder_attr193(fs,raw,0,&attr)) return 0;
    }
    for (u32 i=0;i<count;i++) {
        folder_record193 *r=(folder_record193 *)(void *)(b->p+idx[i]);
        if (!folder_path193(raw,e->dir,r->path)) goto fail;
        if (r->attr&16) {
            if (!folder_mutate193(fs,R54_MKDIR,raw)) goto fail;
            ++created;
        } else {
            fatfile f; u32 got;
            if (fat_create(fs,raw,&f)) goto fail;
            ++created;
            if (r->size && (fat_write_extend(&f,(u8 *)r+sizeof *r,r->size,&got) || got!=r->size)) goto fail;
        }
    }
    for (u32 i=count;i;) {
        folder_record193 *r=(folder_record193 *)(void *)(b->p+idx[--i]);
        u32 date=r->date;
        if (!folder_path193(raw,e->dir,r->path) ||
            (date && !folder_date193(fs,raw,1,&date)) ||
            !folder_attr193(fs,raw,(r->attr&0x27u)|((~r->attr&0x27u)<<8),&attr)) goto fail;
    }
    return 1;
fail: (void)folder_remove193(fs,b,idx,created,e->dir,1); return 0;
}
static void folder_select193(document159 *e, u32 row, int toggle)
{
    u32 at=e->dp+row;
    e->name_focus193=0;
    if (at>=e->counts[0]) { if (!toggle) for(u32 i=0;i<e->counts[0];i++) e->lists[0][i].selected=0; return; }
    if (!toggle && e->lists[0][at].selected) return;
    if (!toggle) for(u32 i=0;i<e->counts[0];i++) e->lists[0][i].selected=0;
    e->lists[0][at].selected=toggle ? !e->lists[0][at].selected : 1;
}
/* Keep the chooser open and retain its filename/selection after failures. */
static void folder_error195(document159 *e, const char *text)
{
    status(e,text);
#ifdef _WIN32
    (void)MessageBoxA(e->slot193,text,"Create Folder",MB_OK|MB_ICONERROR);
#else
    if (folder_error195_host)
        folder_error195_host(e->slot193,text,"Create Folder",MB_OK|MB_ICONERROR);
#endif
}
static void folder_create195(document159 *e, fat32 *fs, u32 drive)
{
    char raw[128]; const char *n=e->longname;
    if (drive=='D') { folder_error195(e,"Cannot create folder: CD-ROM is read-only."); return; }
    if (!n[0]) { folder_error195(e,"Enter a folder name in File name."); return; }
    for (u32 i=0;n[i];i++) if(n[i]=='/' || n[i]=='\\' || n[i]==':') {
        folder_error195(e,"Enter a single folder name, without a path."); return;
    }
    if (!folder_path193(raw,e->dir,n)) { folder_error195(e,"Invalid folder name or path (FAT 8.3)."); return; }
    if (!fs || !mount166(fs,drive)) {
        folder_error195(e,fs ? mount_reason196(drive) : "Drive unavailable: no filesystem context.");
        return;
    }
    if (!fs->write) { folder_error195(e,"Cannot create folder: drive is read-only."); return; }
    u32 attr;
    if (folder_attr193(fs,raw,0,&attr)) { folder_error195(e,"A file or folder with this name already exists."); return; }
    if (!folder_mutate193(fs,R54_MKDIR,raw)) {
        folder_error195(e,"Cannot create folder: disk full, write or directory error."); return;
    }
    list(e,fs); status(e,"Folder created");
}
static void folder_action193(document159 *e, fat32 *fs, u32 action)
{
    if (action==F193_ALL) { for(u32 i=0;i<e->counts[0];i++) e->lists[0][i].selected=1; e->name_focus193=0; return; }
    u32 drive=drive166(e);
    if (action==F193_NEW) { folder_create195(e,fs,drive); return; }
    if (drive=='D' && action!=F193_COPY) { status(e,"CD-ROM is read-only"); return; }
    if (drive!='D' && (!mount166(fs,drive) || (action!=F193_COPY && !fs->write))) { status(e,"Drive unavailable or read-only"); return; }
    folder_blob193 b={0}; u32 *idx=0, count=0; int ok=0;
    if (action==F193_PASTE) {
        u32 n=RedeFolderClipboardSize();
        if (n<4 || n>F193_MAX || !folder_grow193(&b,n)) goto done;
        b.n=n;
        if (!RedeFolderClipboardGet(b.p,n) || !(idx=folder_index193(&b,&count))) goto done;
        ok=folder_paste193(e,fs,&b,idx,count);
        goto refresh;
    }
    u32 magic=F193_MAGIC, selected=0;
    for(u32 i=0;i<e->counts[0];i++) selected+=!!e->lists[0][i].selected;
    if (!selected) { status(e,"Select a folder first"); return; }
    if (!folder_put193(&b,&magic,4)) goto done;
    for(u32 i=0;i<e->counts[0];i++) if(e->lists[0][i].selected) {
        const char *name=e->lists[0][i].name; u32 attr=16; char raw[128];
        if (drive!='D' && (!folder_path193(raw,e->dir,name) || !folder_attr193(fs,raw,0,&attr) || !(attr&16))) goto done;
        if (!folder_capture193(&b,fs,drive,e->dir,name,attr,0,action!=F193_DELETE,action!=F193_COPY,0)) goto done;
    }
    idx=folder_index193(&b,&count); if(!idx) goto done;
    if (action==F193_DELETE || action==F193_CUT) {
#ifdef _WIN32
        int answer=MessageBoxA(e->slot193,action==F193_DELETE ? "Delete selected folders and all files?" : "Cut selected folders? Sources will be deleted after copying.","Confirm folder operation",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2);
#else
        int answer=folder_confirm193 ? folder_confirm193() : 7;
#endif
        if(answer!=6) { status(e,"Canceled"); goto cleanup; }
    }
    if (action!=F193_DELETE && !RedeFolderClipboardSet(b.p,b.n)) goto done;
    ok=1;
    if (action!=F193_COPY) ok=folder_remove193(fs,&b,idx,count,e->dir,0);
refresh:
    list(e,fs);
done:
    status(e,ok ? (action==F193_COPY ? "Folders copied" : action==F193_CUT ? "Folders cut" : action==F193_PASTE ? "Folders pasted" : "Folders deleted") : "Folder operation failed or incomplete");
cleanup:
    if(idx) HeapFree(GetProcessHeap(),0,idx);
    if(b.p) HeapFree(GetProcessHeap(),0,b.p);
}
