#include "../../userland/shell32/heap.h"
#include "shell_service.h"
#include "atapi.h"
#include "../../common/cabinet.h"
/* Only this supervisor component uses native FAT32 and format operations. */
#if defined(REDE_TEXTUI_MODULE) || defined(REDE_DOS_HOST)
#include "../../native/textui/format.h"
#ifdef REDE_KMOD91
#include "../kmod/dispatch.h"
/* Only stateless FAT operations cross the module boundary. Mutation and DOS
 * date handling remain in the existing driver until the full ABI is migrated. */
#define FAT_CALL91(name,member,args,params) static int name##91 args {const fat_service91*s=fat_dispatch91_acquire();if(!s)return member params;int rc=s->name params;fat_dispatch91_release();return rc;}
FAT_CALL91(mount_detail115, fat_mount115,
           (fat32 * f, void *c, sector_io r, sector_io w, u32 n, u32 *lba), (f, c, r, w, n, lba))
FAT_CALL91(open, fat_open, (fat32 * f, const char *p, fatfile *out), (f, p, out))
static int read91(fatfile *f, void *b, u32 n, u32 *d)
{
    /* The local ATA path can submit several adjacent sectors at once. */
    if (f->fs->read == ata_pio_read)
        return fat_read(f, b, n, d);
    const fat_service91 *s = fat_dispatch91_acquire();
    if (!s)
        return fat_read(f, b, n, d);
    int rc = s->read(f, b, n, d);
    fat_dispatch91_release();
    return rc;
}
FAT_CALL91(seek, fat_seek, (fatfile * f, u32 n), (f, n))
#undef FAT_CALL91
#define fat_mount115 mount_detail11591
#define fat_open open91
#define fat_read read91
#define fat_seek seek91
#endif
extern int fat_dos_attr(fat32 *, const char *, u8, u8, u8 *);
extern int fat_date193(fat32 *, const char *, int, u16, u16 *);
#ifdef REDE_FREESTANDING
extern void fat_dos_time296(u16);
#endif
static void stamp296(ul_shell54 *s)
{
    fat_dos_date(s->date ? s->date(s->ui) : 0);
#ifdef REDE_FREESTANDING
    fat_dos_time296(s->time296 ? s->time296(s->ui) : 0);
#endif
}
_Static_assert(sizeof(rede_request54) == 304, "ABI size");
_Static_assert(sizeof(rede_dirent54) == 20, "ABI dirent size");
_Static_assert(sizeof(rede_cd56) == 544, "CD ABI size");
#include "../../common/docx_path369.h"

static int open_file369(fat32 *fs,const char *path,fatfile *out)
{
    return docx_path369(path)?fat_open_docx369(fs,path,out,0):fat_open(fs,path,out);
}

typedef struct {
    rede_dirent369 *entries;
    unsigned skip,count,limit;
} listing369;

static int visit369(void *ctx,const char *name,unsigned attr)
{
    listing369 *list=ctx;
    if (list->skip) { --list->skip; return 0; }
    rede_dirent369 *item=&list->entries[list->count++];
    *item=(rede_dirent369){.attr=attr};
    for (unsigned i=0;i<sizeof item->name-1 && name[i];++i) item->name[i]=name[i];
    return list->count==list->limit;
}

static int validpath(const char *p, int root)
{
    unsigned n = 0;
    if (!*p)
        return root;
    for (; n < 256 && p[n]; n++)
    {
        unsigned c = (ul8)p[n];
        if (n % 12 == 11)
        {
            if (c != '/')
                return 0;
        }
        else if (!(c == ' ' || c == '_' || c == '-' || (c >= '0' && c <= '9') ||
                   (c >= 'A' && c <= 'Z')))
            return 0;
        if (n % 12 == 0 && c == ' ')
            return 0;
    }
    return n < 256 && n % 12 == 11;
}
static int probe(ul_shell54 *s)
{
    ul32 n = 0;
    if (!s->probe || !s->read || s->probe(s->disk, &n) || !n)
    {
        s->capacity = 0;
        s->mounted = 0;
        s->fs = (fat32){0};
        return -1;
    }
    s->capacity = n;
    return 0;
}
/* Use one validated candidate, never publish a partially mounted volume. */
static unsigned inspect115(ul_shell54 *s, fat32 *f, sector_io write, ul32 *where)
{
    ul8 b[512];
    *where = 0;
    s->capacity = 0;
    if (probe(s))
        return D115_PROBE;
    if (s->read(s->disk, 0, b))
        return D115_READ;
    if (!fmt_equal(b + 3, "REDE2026", 8) || fmtget(b + 67) != 0x52454445u)
    {
        unsigned any = 0;
        for (unsigned i = 0; i < 512; i++)
            any |= b[i];
        return any ? D115_SIGNATURE : D115_BLANK;
    }
    if (fmtget(b + 28))
    {
        *where = fmtget(b + 28);
        return D115_OFFSET;
    }
    if (fmtget(b + 32) != s->capacity)
    {
        *where = fmtget(b + 32);
        return D115_CAPACITY;
    }
    int rc = fat_mount115(f, s->disk, s->read, write, s->capacity, where);
    return rc == 0                                             ? D115_OK
           : rc == FAT_MOUNT_MIRROR                            ? D115_MIRROR
           : (rc == FAT_MOUNT_IO || rc == FAT_MOUNT_MIRROR_IO) ? D115_FATIO
           : rc == FAT_MOUNT_ROOT                              ? D115_ROOT
                                                               : D115_GEOMETRY;
}
static void ata_report115(ul_shell54 *s, rede_request54 *r)
{
    if (!s->ata_diag115 ||
        !(r->result == D115_PROBE || r->result == D115_READ || r->result == D115_FATIO))
        return;
    const ata_diagnostic *d = s->ata_diag115();
    if (!d || !d->reason)
        return;
    r->flags = (ul32)d->command | ((ul32)d->status << 8) | ((ul32)d->error << 16) |
               ((ul32)d->reason << 24);
    r->attr = d->phase;
    r->buffer = d->lba;
}
static int mount(ul_shell54 *s, rede_request54 *r)
{
    fat32 candidate = {0};
    if (s->format_pending)
    {
        r->result = D115_PENDING;
        return -1;
    }
    if (r->flags == REDE290_MOUNT_REUSE && s->mounted && s->capacity &&
        s->fs.read == s->read && s->fs.ctx == s->disk)
    {
        /* C: is the fixed IDE disk. Keep the existing write lock and DOS
           handle epoch. Explicit mount and CHKDSK still validate both FATs. */
        r->flags = r->buffer = r->attr = 0;
        r->result = D115_OK;
        return 0;
    }
    if (s->swap_active144)
    {
        r->result = s->mounted ? D115_OK : D115_READ;
        return s->mounted ? 0 : -1;
    }
    s->dos_epoch288++;
    s->mounted = 0;
    s->fs = (fat32){0};
    r->flags = r->buffer = r->attr = 0;
    r->result = inspect115(s, &candidate, s->locked ? 0 : s->write, &r->buffer);
    const ata_diagnostic *d = s->ata_diag115 ? s->ata_diag115() : 0;
    if (d && (d->reason == 3 || d->reason == 4) &&
        (r->result == D115_PROBE || r->result == D115_READ || r->result == D115_FATIO))
    {
        /* Retry at most once using ordinary PIO. Never reset a busy controller,
   * never retry an uncertain write, never bypass mirror validation. */
        candidate = (fat32){0};
        r->result = inspect115(s, &candidate, s->locked ? 0 : s->write, &r->buffer);
    }
    if (r->result)
    {
        ata_report115(s, r);
        return -1;
    }
    s->fs = candidate;
    s->mounted = 1;
    return 0;
}
static int diagnose115(ul_shell54 *s, rede_request54 *r)
{
    fat32 candidate = {0};
    r->offset = r->length = r->flags = r->buffer = r->attr = 0;
    if (s->format_pending)
    {
        r->result = D115_PENDING;
        return -1;
    }
    if (s->swap_active144)
    {
        r->offset = s->capacity;
        r->length = s->fs.spc;
        r->attr = s->fs.nf;
        r->result = s->mounted ? D115_OK : D115_READ;
        if (!r->result && r->op == R54_CHECK115)
        {
#ifdef REDE_DISKCACHE291
            if(s->fs.read==ata_pio_read)ata_forget291(s->fs.ctx);
#endif
            int rc = fat_check115(&s->fs, &r->size, &r->buffer);
            if (rc)
                r->result = rc == FAT_MOUNT_IO     ? D115_FATIO
                            : rc == FAT_MOUNT_ROOT ? D115_ROOT_CHAIN
                                                   : D115_SCAN;
        }
        return r->result ? -1 : 0;
    }
    ul32 saved = s->capacity;
    r->result = inspect115(s, &candidate, 0, &r->buffer);
    r->offset = s->capacity;
    if (!r->result && r->op == R54_CHECK115)
    {
        int rc = fat_check115(&candidate, &r->size, &r->buffer);
        if (rc)
            r->result = rc == FAT_MOUNT_IO     ? D115_FATIO
                        : rc == FAT_MOUNT_ROOT ? D115_ROOT_CHAIN
                                               : D115_SCAN;
    }
    r->length = candidate.spc;
    /* Probe may invalidate the shared ATA context; never leave stale geometry
  * mounted after a failed check or after a capacity change. */
    if (r->result || (s->mounted && (saved != s->capacity || candidate.fat != s->fs.fat ||
                                     candidate.data != s->fs.data || candidate.root != s->fs.root ||
                                     candidate.spc != s->fs.spc || candidate.nf != s->fs.nf ||
                                     candidate.spf != s->fs.spf)))
    {
        s->mounted = 0;
        s->fs = (fat32){0};
    }
    if (!r->result)
        r->attr = candidate.nf;
    ata_report115(s, r);
    return r->result ? -1 : 0;
}
static int format(ul_shell54 *s, ul32 op)
{
    ul8 b[512];
    ul32 spc, spf;
    if (op == R54_FORMAT_CANCEL)
    {
        s->format_pending = 0;
        return 0;
    }
    if (op == R54_FORMAT_PREPARE)
    {
        s->format_pending = 0;
        if (!s->write || probe(s) || format_geometry(s->capacity, &spc, &spf) ||
            s->read(s->disk, 0, b) || !format_allowed(b))
            return -1;
        for (unsigned i = 0; i < 512; i++)
            s->format_sector[i] = b[i];
        s->format_capacity = s->capacity;
        s->format_pending = 1;
        return 0;
    }
    if (!s->format_pending)
        return -1;
    s->format_pending = 0;
    s->dos_epoch288++;
    if (!s->write || probe(s) || s->capacity != s->format_capacity || s->read(s->disk, 0, b) ||
        !fmt_same(b, s->format_sector))
    {
        s->mounted = 0;
        s->fs = (fat32){0};
        return -1;
    }
    s->mounted = 0;
    int rc = format_volume(s->disk, s->read, s->write, s->capacity);
    s->locked = rc != 0;
    return rc;
}
typedef struct
{
    rede_dirent54 *data;
    ul32 skip, seen, count, cap;
} listing54;
static void visit(void *c, const char *n, u8 a, u16 date, u32 size)
{
    listing54 *l = c;
    if (l->seen++ < l->skip || l->count >= l->cap)
        return;
    rede_dirent54 *d = &l->data[l->count++];
    for (unsigned i = 0; i < 11; i++)
        d->name[i] = n[i];
    d->name[11] = 0;
    d->attr = a;
    d->reserved = 0;
    d->date = date;
    d->size = size;
}
typedef struct
{
    rede_dirent130 *data;
    ul32 skip, seen, count, cap;
} listing130;
static void visit130(void *c, const char *n, u8 a, u16 created, u16 date, u32 size)
{
    listing130 *l = c;
    if (l->seen++ < l->skip || l->count >= l->cap)
        return;
    rede_dirent130 *d = &l->data[l->count++];
    *d = (rede_dirent130){0};
    for (unsigned i = 0; i < 11; i++)
        d->base.name[i] = n[i];
    d->base.attr = a;
    d->base.date = date;
    d->base.size = size;
    d->created = created;
}
static int regpath160(const char *p)
{
    return fmt_equal((const u8 *)p, "WIN32      /HIVESA  R32", 24) ||
           fmt_equal((const u8 *)p, "WIN32      /HIVESB  R32", 24) ||
           fmt_equal((const u8 *)p, "WIN32      /HIVES   R32", 24) ||
           fmt_equal((const u8 *)p, "WIN32      /PRINT   R32", 24) ||
           fmt_equal((const u8 *)p, "WIN32      /DISPLAY R32", 24);
}
/* DOS handles use exactly the same mounted C: and protected-file policy. */
fat32 *ul_shell_dos_volume288(ul_shell54 *s,const char *path,int write,ul32 *epoch)
{
    if(!s||!epoch||!validpath(path,0)||s->format_pending||ul_swap_path144(path)||
       (write&&(regpath160(path)||ul_transfer_protect300(s,'C',path,0))))return 0;
#if defined(REDE_FREESTANDING) && defined(REDE_KMOD91) && defined(__i386__)
    ul_ftp_disk_sync370();
#endif
    if(!s->mounted){rede_request54 r={0};if(mount(s,&r))return 0;}
    if(write&&!s->fs.write)return 0;
    if(write)stamp296(s);
    *epoch=s->dos_epoch288;return &s->fs;
}
static int regdir160(const char *p)
{
    return fmt_equal((const u8 *)p, "WIN32      ", 12);
}
static int writable(ul_shell54 *s, const char *p)
{
    u8 a;
    return s->fs.write && !fat_dos_attr(&s->fs, p, 0, 0, &a) && !(a & 1);
}

#include "registry214.inc"
#include "registry336.inc"
#include "network231.inc"
#include "store250.inc"
/* local is never derived from a syscall: only the supervisor transfer worker
 * supplies a native pointer. User calls always use the validated VM copy. */
static int range300(ul_platform43 *p,ul32 space,ul32 addr,ul32 n,int wr,void *local)
{return local!=0 || ul_user_range(p,space,addr,n,wr);}
static int copy300(ul_platform43 *p,ul32 space,ul32 addr,void *buf,ul32 n,int wr,void *local)
{
    if(!local)return ul_copy46(p,space,addr,buf,n,wr);
    ul8 *d=wr?local:buf;const ul8 *a=wr?buf:local;
    if(d!=a)for(ul32 i=0;i<n;i++)d[i]=a[i];
    return 1;
}
static int writes300(const rede_request54 *r){
    return r->op==R54_CREATE||r->op==R54_WRITE||r->op==R54_EXTEND||r->op==R54_TRUNCATE||
        r->op==R54_MKDIR||r->op==R54_RMDIR||r->op==R54_DELETE||r->op==R54_RENAME117||r->op==R54_REPLACE117||
        r->op==R54_RENAME_DIR130||r->op==R54_REMOVE_DIR130||r->op==R54_STORE250||
        (r->op==R54_ATTR&&r->flags)||(r->op==R54_DATE193&&r->length);
}
static unsigned video_save_confirmed394(ul_shell54 *s,const video351_control *control)
{
    const video351_mode *mode=&control->target;
    rede_registry336 r={
        .version=REDE_REGISTRY_ABI336,.operation=REG336_SET,.key=REDE_HKCU336,
        .type=REG336_BINARY,.size=VIDEO_MODE_BYTES394,
        .path="SOFTWARE",.name=VIDEO_MODE_VALUE394
    };
    reg214_put(r.data,VIDEO_MODE_VERSION394);
    reg214_put(r.data+4,control->backend);
    reg214_put(r.data+8,control->adapter);
    reg214_put(r.data+12,control->scanout);
    reg214_put(r.data+16,mode->width);
    reg214_put(r.data+20,mode->height);
    reg214_put(r.data+24,mode->bpp);
    return ul_registry_api336(s,&r,1);
}

static unsigned video_restore_default(ul_shell54 *s,ul32 owner,uint32_t now)
{
    video351_control *c=&s->video351;
    (void)v351_poll(c,now);
    if (c->state==V351_FAULT) return V351_RECOVERY_FAILED;
    if (c->state==V351_TRIAL) return V351_BUSY;
    if (v351_refresh(c)) return V351_UNAVAILABLE;

    const video351_catalog *catalog=&c->catalog;
    unsigned index=V351_MAX;
    for (unsigned i=0;i<catalog->count;++i) {
        const video351_mode *mode=&catalog->modes[i];
        if (mode->width!=800 || mode->height!=600) continue;
        if (index==V351_MAX || i==catalog->active) index=i;
        if (mode->bpp==16) { index=i; break; }
    }
    if (index==V351_MAX) return V351_DEFAULT_UNAVAILABLE;

    unsigned rc=v351_begin(c,owner,now,c->generation,index);
    if (rc==V351_OK) rc=v351_finish(c,owner,c->token,now,1);
    if (rc!=V351_SAME && rc!=V351_CONFIRMED) return rc;
    c->last=video_clear_saved(s)?V351_DEFAULT_UNSAVED:V351_DEFAULT_RESTORED;
    return c->last;
}

/* Mode transaction has no filesystem or direct hardware pointer in its ABI.
 * The view buffer is checked before performing any mutation. */
static int video_service351(ul_shell54 *s,ul_platform43 *p,ul32 space,rede_request54 *r){
    video351_control *c=&s->video351;video351_view view;
    unsigned op=r->op,rc=V351_OK;
    if(*r->path||r->length!=sizeof view||!s->video_ticks351||
       !ul_user_range(p,space,r->buffer,r->length,1))return -1;
    uint32_t now=*s->video_ticks351;
    if(op==R54_VIDEO_QUERY351){
        if(r->offset||r->flags)return -1;
    }else{
        if(!space||space!=s->video_ui_space351)return -1;
        if(op==R54_VIDEO_BEGIN351){
            rc=v351_begin(c,space,now,r->offset,r->flags);
            if(rc==V351_OK) c->started=now=*s->video_ticks351;
        }else if(op==R54_VIDEO_DEFAULT){
            if(r->offset||r->flags)return -1;
            rc=video_restore_default(s,space,now);
        }else {
            if(r->flags)return -1;
            rc=v351_finish(c,space,r->offset,now,op==R54_VIDEO_CONFIRM351);
            if(rc==V351_CONFIRMED && video_save_confirmed394(s,c)!=REG336_OK)
                c->last=rc=V351_CONFIRMED_UNSAVED;
        }
    }
    v351_view(c,space,now,&view);
    r->result=rc;
    if(!ul_copy46(p,space,r->buffer,&view,sizeof view,1)){
        if(op!=R54_VIDEO_QUERY351)v351_drop(c,space);
        return -1;
    }
    return 0;
}

static int fileop(ul_shell54 *s, ul_platform43 *p, ul32 space, rede_request54 *r,void *local)
{
    fatfile f;
    ul8 b[REDE54_IO], a = 0;
    ul32 got = 0;
    int rc = -1;
#if defined(REDE_FREESTANDING) && defined(REDE_KMOD91) && defined(__i386__)
    if (r->op != R54_CLOCK298 && (r->op != R54_MOUNT || r->flags != REDE290_MOUNT_REUSE))
        ul_ftp_disk_sync370();
#endif
    if(r->op==R54_FTP_GET214||r->op==R54_FTP_SET214)return ftp_registry214(s,p,space,r);
    if(r->op==R54_GRAPHICS_GET350||r->op==R54_GRAPHICS_SET350)return graphics_registry350(s,p,space,r);
    if(r->op==R54_DISPLAY_GET213||r->op==R54_DISPLAY_SET213)
        return s->shell_space70 && space==s->shell_space70 ? display_registry213(s,r) : -1;
    if (r->op == R54_PRINT_GET209 || r->op == R54_PRINT_SET209)
        return print_registry209(s,r);
    if(r->op==R54_CLOCK298){
        if(*r->path)return -1;
        unsigned t=s->time296?s->time296(s->ui):0;
        r->result=s->time296?((t>>11)*3600u+((t>>5)&63u)*60u+(t&31u)*2u+1u):0;
        return 0;
    }
    if (r->op == R54_MOUNT)
        return *r->path || (ul_transfer_busy300(s)&&r->flags!=REDE290_MOUNT_REUSE) ? -1 : mount(s, r);
    if (r->op == R54_DISKINFO115 || r->op == R54_CHECK115)
        return *r->path || ul_transfer_busy300(s) ? -1 : diagnose115(s, r);
    if (r->op == R54_DMAINFO115)
    {
        if (*r->path)
            return -1;
        r->offset = 0;
        r->flags = s->dma_audit115 ? s->dma_audit115(s->dma_ctx115, &r->offset) : DMA115_RECORD;
        r->result = r->flags ? D115_DMA : D115_OK;
        return r->flags ? -1 : 0;
    }
    if (r->op >= R54_FORMAT_PREPARE && r->op <= R54_FORMAT_CANCEL)
        return *r->path || (r->op != R54_FORMAT_CANCEL && (s->ftp_active117 || s->gui_documents ||
                                                           s->foreground141 > (unsigned)(s->format_space197 && space == s->format_space197) || s->swap_active144))
                   ? -1
                   : format(s, r->op);
    if (!s->mounted || s->format_pending)
        return -1;
    int docx=(r->op==R54_OPEN || r->op==R54_READ || r->op==R54_FETCH250 ||
              r->op==R54_STORE250) && docx_path369(r->path);
    if (!docx && !validpath(r->path,r->op==R54_LIST130 || r->op==R54_LIST ||
                           r->op==R54_LIST_DOCX369 || r->op==R54_DIR || r->op==R54_FREE ||
                           (r->op==R54_DATE193 && !r->length && r->offset==REDE54_METADATA354)))
        return -1;
    if (docx && r->op==R54_STORE250 && ul_transfer_busy300(s)) return -1;
    if(space&&writes300(r)&&ul_transfer_protect300(s,'C',r->path,space))return -1;
    if (ul_swap_path144(r->path) && (r->op != R54_ATTR || r->flags))
        return -1;
    if (regpath160(r->path) && r->op != R54_OPEN && r->op != R54_READ &&
        (r->op != R54_ATTR || r->flags))
        return -1;
    if (regdir160(r->path) &&
        (r->op == R54_RMDIR || r->op == R54_REMOVE_DIR130 || r->op == R54_RENAME_DIR130))
        return -1;
    switch (r->op)
    {
    case R54_FETCH250:
    case R54_STORE250:
        rc = stream250(s, p, space, r, b);
        break;
    case R54_OPEN:
        if (!open_file369(&s->fs,r->path,&f))
        {
            r->size = f.size;
            rc = 0;
        }
        break;
    case R54_CREATE:
        if (s->fs.write)
        {
            stamp296(s);
            if (!fat_create(&s->fs, r->path, &f))
            {
                r->size = f.size;
                rc = 0;
            }
        }
        break;
    case R54_READ:
    case R54_WRITE:
    case R54_EXTEND:
    {
        if (!r->length || r->length > REDE298_IO ||
            !range300(p, space, r->buffer, r->length, r->op == R54_READ,local) ||
            (docx?open_file369(&s->fs,r->path,&f):fat_open(&s->fs,r->path,&f)) ||
            fat_seek(&f,r->offset))
            break;
        ul8 *io=local?local:b;
        if(!local&&r->length>sizeof b){if(!p->alloc||!p->release||!(io=p->alloc(p->ctx,r->length)))break;}
        if (r->op == R54_READ)
        {
            rc = fat_read(&f, io, r->length, &got);
            if (!rc && !copy300(p, space, r->buffer, io, got, 1,local))rc = -1;
        }
        else if (writable(s, r->path) && copy300(p, space, r->buffer, io, r->length, 0,local))
        {
#ifdef REDE_FREESTANDING
            stamp296(s);
            if(fat_touch296(&f))goto release298;
#endif
            if (r->op == R54_WRITE)
            {
                if (r->length <= f.size - f.pos)rc = fat_write(&f, io, r->length, &got);
            }
            else rc = fat_write_extend(&f, io, r->length, &got);
        }
#ifdef REDE_FREESTANDING
release298:
#endif
        if(!local&&io!=b)p->release(p->ctx,io);
        r->result = got;
        r->size = f.size;
        break;
    }
    case R54_TRUNCATE:
        if (writable(s, r->path) && !fat_open(&s->fs, r->path, &f))
        {
#ifdef REDE_FREESTANDING
            stamp296(s);
            if(fat_touch296(&f))break;
#endif
            rc = fat_truncate(&f, r->length);
            r->size = f.size;
        }
        break;
    case R54_LIST:
    {
        rede_dirent54 entries[REDE54_LIST];
        listing54 l = {entries, r->offset, 0, 0, r->length};
        if (!r->length || r->length > REDE54_LIST ||
            !range300(p, space, r->buffer, r->length * sizeof(*entries), 1,local))
            break;
        rc = fat_dos_list(&s->fs, r->path, visit, &l);
        if (!rc && !copy300(p, space, r->buffer, entries, l.count * sizeof(*entries), 1,local))
            rc = -1;
        r->result = l.count;
        break;
    }
    case R54_LIST_DOCX369:
    {
        rede_dirent369 entries[REDE54_LIST];
        listing369 list={entries,r->offset,0,r->length};
        if (!r->length || r->length>REDE54_LIST ||
            !range300(p,space,r->buffer,r->length*sizeof *entries,1,local)) break;
        rc=fat_list_docx369(&s->fs,r->path,visit369,&list);
        if (!rc && !copy300(p,space,r->buffer,entries,list.count*sizeof *entries,1,local)) rc=-1;
        r->result=list.count;
        break;
    }
    case R54_LIST130:
    {
        rede_dirent130 entries[REDE54_LIST];
        listing130 l = {entries, r->offset, 0, 0, r->length};
        if (!r->length || r->length > REDE54_LIST ||
            !range300(p, space, r->buffer, r->length * sizeof(*entries), 1,local))
            break;
        rc = fat_list130(&s->fs, r->path, visit130, &l);
        if (!rc && !copy300(p, space, r->buffer, entries, l.count * sizeof(*entries), 1,local))
            rc = -1;
        r->result = l.count;
        break;
    }
    case R54_REMOVE_DIR130:
        if (!s->ftp_active117 && writable(s, r->path))
            rc = fat_remove_dir130(&s->fs, r->path);
        break;
    case R54_RENAME_DIR130:
        if (!s->ftp_active117 && r->length && r->length <= 256 &&
            range300(p, space, r->buffer, r->length, 0,local) &&
            copy300(p, space, r->buffer, b, r->length, 0,local) && !b[r->length - 1] &&
            validpath((const char *)b, 0) && (!space||!ul_transfer_protect300(s,'C',(const char *)b,space)) && !ul_swap_path144((const char *)b) &&
            !regdir160((const char *)b) && !regpath160((const char *)b))
            rc = fat_rename_dir130(&s->fs, r->path, (const char *)b);
        break;
    case R54_FREE:
        rc = fat_free_clusters(&s->fs, &r->result);
        break;
    case R54_DIR:
        rc = fat_dos_directory(&s->fs, r->path);
        break;
    case R54_MKDIR:
        if (s->fs.write)
        {
            stamp296(s);
            rc = fat_mkdir(&s->fs, r->path);
        }
        break;
    case R54_RMDIR:
        if (writable(s, r->path))
            rc = fat_rmdir(&s->fs, r->path);
        break;
    case R54_DELETE:
        if (writable(s, r->path))
            rc = fat_delete(&s->fs, r->path);
        break;
    case R54_RENAME117:
    case R54_REPLACE117:
        if (r->length && r->length <= 256 && range300(p, space, r->buffer, r->length, 0,local) &&
            copy300(p, space, r->buffer, b, r->length, 0,local) && !b[r->length - 1] &&
            validpath((const char *)b, 0) && (!space||!ul_transfer_protect300(s,'C',(const char *)b,space)) && !ul_swap_path144((const char *)b) &&
            !regpath160((const char *)b))
            rc = fat_rename117(&s->fs, r->path, (const char *)b, r->op == R54_REPLACE117);
        break;
    case R54_DATE193:
    {
        u16 date=0;
        if (r->length<=1 && r->offset<=65535u && !r->flags && (!r->length || !regdir160(r->path))) {
            if (!r->length && r->offset == REDE54_METADATA354)
            {
                rc = fat_metadata354(&s->fs, r->path, &r->result, &r->size, &a);
                r->attr = a;
            }
            else if(!r->length && r->offset==1){
#ifdef REDE_FREESTANDING
                rc=fat_stat296(&s->fs,r->path,&r->result,&r->size);
#else
                u16 time=0;
                rc=fat_date193(&s->fs,r->path,0,0,&date);
                if(!rc)rc=fat_date193(&s->fs,r->path,2,0,&time);
                if(!rc&&!fat_open(&s->fs,r->path,&f)){r->result=((u32)date<<16)|time;r->size=f.size;}
                else rc=-1;
#endif
            }else{rc=fat_date193(&s->fs,r->path,(int)r->length,(u16)r->offset,&date);r->result=date;}
        }
        break;
    }
    case R54_ATTR:
        if (!(r->flags & ~0x2727u))
        {
            rc = fat_dos_attr(&s->fs, r->path, (u8)r->flags, (u8)(r->flags >> 8), &a);
            r->attr = a;
        }
        break;
    default:
        break;
    }
    if (!s->fs.write && s->write)
        s->locked = 1;
    return rc;
}
/* Read-only D: namespace, UTF-8 names independent of FAT short names. */
static int cd_path56(char *p)
{
    if ((p[0] != 'D' && p[0] != 'd') || p[1] != ':' || (p[2] != '/' && p[2] != '\\'))
        return 0;
    for (unsigned i = 2; i < 256; i++)
    {
        if (!p[i])
            return 1;
        if (p[i] == '\\')
            p[i] = '/';
    }
    return 0;
}
#include "ftp_disk370.inc"

static ul32 cd_service56(ul_shell54 *s, ul_platform43 *p, ul32 space, ul32 a)
{
    rede_cd56 r;
    iso_node55 n;
    ul8 b[REDE54_IO];
    if (!s->cd || !ul_user_range(p, space, a, sizeof r, 1) ||
        !ul_copy46(p, space, a, &r, sizeof r, 0) || r.version != REDE54_ABI || !cd_path56(r.path) ||
        !iso_lookup55(s->cd, r.path + 2, &n))
        return REDE54_ERR;
    r.result = 0;
    r.size = n.size;
    r.attr = 1u | ((n.flags & 2) ? 16u : 0u);
    r.name[0] = 0;
    if (r.op == R56_READ)
    {
        if ((n.flags & 2) || r.offset > n.size || r.length > REDE298_IO)
            return REDE54_ERR;
        ul32 len = n.size - r.offset;
        if (len > r.length)
            len = r.length;
        ul8 *io=b;
        if(len>sizeof b){if(!p->alloc||!p->release||!(io=p->alloc(p->ctx,len)))return REDE54_ERR;}
        int ok=!len||(ul_user_range(p,space,r.buffer,len,1)&&iso_read55(s->cd,&n,r.offset,io,len)&&ul_copy46(p,space,r.buffer,io,len,1));
        if(io!=b)p->release(p->ctx,io);
        if(!ok)return REDE54_ERR;
        r.result = len;
    }
    else if (r.op == R56_NEXT)
    {
        iso_node55 entry;
        int rc = iso_next55(s->cd, &n, &r.offset, &entry, r.name);
        if (rc < 0)
            return REDE54_ERR;
        r.result = (ul32)rc;
        if (rc)
        {
            r.size = entry.size;
            r.attr = 1u | ((entry.flags & 2) ? 16u : 0u);
        }
    }
    else if (r.op == R56_STAT)
    {
        r.result = n.stamp;
        if (n.flags & 1)
            r.attr |= 2u;
    }
    else
        return REDE54_ERR;
    return ul_copy46(p, space, a, &r, sizeof r, 1) ? 0 : REDE54_ERR;
}
/* Dispatch removable requests independently of the internal ATA volume. */
static int usb_request69(ul_shell54 *s, ul_platform43 *p, ul32 space, rede_request54 *r,void *local)
{
    char drive = r->path[0];
    if (drive >= 'e' && drive <= 'z')
        drive -= 32;
    r->capacity = r->spc = r->writable = 0;
    if (drive < 'E' || drive > 'Z' || !s->usb_fs || !r->op ||
        (r->op > R54_USB_EJECT69 && r->op != R54_LIST130 && r->op != R54_RENAME_DIR130 &&
         r->op != R54_REMOVE_DIR130 && r->op != R54_RENAME117 && r->op != R54_REPLACE117 && r->op != R54_DATE193 &&
         r->op != R54_FETCH250 && r->op != R54_STORE250 && r->op != R54_CHECK115 &&
         r->op != R54_LIST_DOCX369) ||
        (r->op >= R54_FORMAT_PREPARE && r->op <= R54_FORMAT_CANCEL))
        return -1;
    rede_request54 inner = *r;
    unsigned i;
    for (i = 0; i < 254; i++)
    {
        inner.path[i] = r->path[i + 2];
        if (!inner.path[i])
            break;
    }
    if (i == 254 || ((r->op == R54_MOUNT || r->op == R54_USB_EJECT69) && inner.path[0]))
        return -1;
    inner.flags &= 0xffffu;
    if (r->op != R54_ATTR && inner.flags)
        return -1;
    ul32 generation = 0;
    fat32 *f = s->usb_fs(s->usb_ctx, drive, r->op == R54_MOUNT, &generation);
    if (!f || !generation || generation > 65535u)
        return -1;
    if (r->op != R54_MOUNT && (r->flags >> REDE69_GENERATION_SHIFT) != generation)
        return -1;
    if (r->op == R54_USB_EJECT69)
        return s->usb_eject ? s->usb_eject(s->usb_ctx, drive, generation) : -1;
    if (r->op == R54_CHECK115) {
        if (inner.path[0]) return -1;
        int checked=fat_check115(f,&r->size,&r->buffer);
        r->result=checked==0?D115_OK:checked==FAT_MOUNT_IO?D115_FATIO:
                  checked==FAT_MOUNT_ROOT?D115_ROOT_CHAIN:D115_SCAN;
        r->flags=generation<<REDE69_GENERATION_SHIFT;
        r->capacity=f->total;
        r->spc=f->spc;
        r->writable=f->write!=0;
        return checked? -1 : 0;
    }
    if(inner.op==R54_STORE250 && docx_path369(inner.path) && ul_transfer_busy300(s)) return -1;
    if(space&&writes300(&inner)){
        if(ul_transfer_protect300(s,(unsigned)drive,inner.path,space))return -1;
        if(inner.op==R54_RENAME117||inner.op==R54_REPLACE117||inner.op==R54_RENAME_DIR130){
            char dest[256];if(!inner.length||inner.length>sizeof dest||!ul_copy46(p,space,inner.buffer,dest,inner.length,0)||dest[inner.length-1]||ul_transfer_protect300(s,(unsigned)drive,dest,space))return -1;
        }
    }
    /* Do not place the large supervisor state on the 32 KiB idle stack. */
    if(!p->alloc||!p->release)return -1;
    ul_shell54 *v=p->alloc(p->ctx,sizeof *v);if(!v)return -1;
    ul8 *vb=(ul8 *)v;for(unsigned k=0;k<sizeof *v;k++)vb[k]=0;
    v->fs = *f;
    v->mounted = 1;
    v->capacity = f->total;
    v->date = s->date;
    v->time296 = s->time296;
    v->ui = s->ui;
    int rc = r->op == R54_MOUNT ? 0 : fileop(v, p, space, &inner,local);
    f->write = v->fs.write;
    r->result = inner.result;
    r->size = inner.size;
    r->attr = inner.attr;
    r->flags = (generation << REDE69_GENERATION_SHIFT) | inner.flags;
    r->capacity = v->capacity;
    p->release(p->ctx,v);
    r->spc = f->spc;
    r->writable = f->write != 0;
    return rc;
}
#include "transfer300.inc"
/* The FTP service can remain resident while another trusted PE runs.
 * Record TCP resources by address space. A foreground cleanup must not
 * abort sockets owned by the resident service. Legacy host callers may
 * leave tracking disabled; the real boot supervisor always enables it. */
#include "remote_files278.inc"
static int deny_net117(rede_net70 *r)
{
    r->result = N70_ERROR;
    r->reserved[0] = N92_ACK0;
    r->reserved[1] = N92_ACK1;
    return 0;
}
static int net_request117(ul_shell54 *s, ul32 space, rede_net70 *r)
{
    if (!s->net_call70)
        return -1;
    if (!s->net_tracking117)
        return s->net_call70(r);
    /* Adapter selection resets its stack. Reconfiguration and module switches
  * are deliberately blocked until the resident FTP instance is stopped. */
    if ((s->ftp_active117 || s->foreground141 > 1 || s->ping_owner141 || s->dns_owner141) &&
        ((r->op == N121_NIC_CONFIG && r->handle == 1) || (r->op == N159_NIC_CONFIG && r->handle)))
    {
        deny_net117(r);
        r->result = N121_CONFIG_BUSY;
        return 0;
    }
    if ((s->ftp_active117 || s->foreground141 > 1 || s->ping_owner141 || s->dns_owner141) &&
        ((r->op == N105_ADAPTERS && r->handle) || r->op == N105_CONFIG ||
         (r->op == N113_DNS_CONTROL && r->handle == 3) || (r->op == N105_ROUTE && r->handle)))
        return deny_net117(r);
    /* The native ICMP and DNS engines have singleton state. Allow concurrent
  * TCP applications, but serialize each diagnostic engine by address space. */
    ul32 *owner = 0;
    unsigned start = 0, poll = 0, cancel = 0;
    if (r->op >= N70_PING_START && r->op <= N70_PING_CANCEL)
    {
        owner = &s->ping_owner141;
        start = N70_PING_START;
        poll = N70_PING_POLL;
        cancel = N70_PING_CANCEL;
    }
    else if (r->op >= N70_DNS_START && r->op <= N70_DNS_CANCEL)
    {
        owner = &s->dns_owner141;
        start = N70_DNS_START;
        poll = N70_DNS_POLL;
        cancel = N70_DNS_CANCEL;
    }
    if (owner)
    {
        if (r->op == start)
        {
            if (*owner)
                return deny_net117(r);
        }
        else if (*owner != space)
            return deny_net117(r);
        int rc = s->net_call70(r);
        if (rc || r->reserved[0] != N92_ACK0 || r->reserved[1] != N92_ACK1)
            return rc;
        if (r->op == start && !r->result)
            *owner = space;
        if (r->op == cancel || (r->op == poll && r->result != N70_AGAIN))
            *owner = 0;
        return rc;
    }
    int udp = r->op >= N231_UDP_OPEN && r->op <= N231_UDP_CLOSE;
    if (!udp && (r->op < N70_TCP_CONNECT || r->op > N70_TCP_ABORT))
        return net_config_call231(s, r);
    if (udp && (r->op == N231_UDP_OPEN ? r->handle != 0 : !(r->handle & N231_UDP_TAG)))
        return deny_net117(r);
    int fresh = r->op == N70_TCP_CONNECT || r->op == N70_TCP_LISTEN || r->op == N231_UDP_OPEN,
        create = fresh || r->op == N70_TCP_ACCEPT;
    int own = -1, free_slot = -1;
    for (unsigned i = 0; i < NET117_OWNERS; i++)
    {
        net_owner117 *e = &s->net_owners117[i];
        if (!e->space)
        {
            if (free_slot < 0)
                free_slot = (int)i;
        }
        else if (e->space == space && e->handle == r->handle)
            own = (int)i;
    }
    if ((!fresh && own < 0) || (create && free_slot < 0) ||
        (fresh && (r->handle >> 16) && space != s->ftp_space117))
        return deny_net117(r);
    int rc = s->net_call70(r);
    if (rc || r->reserved[0] != N92_ACK0 || r->reserved[1] != N92_ACK1 || r->result)
        return rc;
    if (create)
    {
        if (!r->handle)
            return deny_net117(r);
        s->net_owners117[free_slot] = (net_owner117){space, r->handle};
    }
    else if (r->op == N70_TCP_ABORT || r->op == N231_UDP_CLOSE)
        s->net_owners117[own] = (net_owner117){0};
    return 0;
}
void ul_net_release117(ul_shell54 *s, ul32 space)
{
    if (!space)
        return;
    if (s->ping_owner141 == space)
    {
        if (s->net_call70)
        {
            rede_net70 q = {0};
            q.version = REDE_NET70_ABI;
            q.op = N70_PING_CANCEL;
            (void)s->net_call70(&q);
        }
        s->ping_owner141 = 0;
    }
    if (s->dns_owner141 == space)
    {
        if (s->net_call70)
        {
            rede_net70 q = {0};
            q.version = REDE_NET70_ABI;
            q.op = N70_DNS_CANCEL;
            (void)s->net_call70(&q);
        }
        s->dns_owner141 = 0;
    }
    for (unsigned i = 0; i < NET117_OWNERS; i++)
        if (s->net_owners117[i].space == space)
        {
            if (s->net_call70)
            {
                rede_net70 r = {0};
                r.version = REDE_NET70_ABI;
                r.handle = s->net_owners117[i].handle;
                r.op = (r.handle & N231_UDP_TAG) ? N231_UDP_CLOSE : N70_TCP_ABORT;
                (void)s->net_call70(&r);
            }
            s->net_owners117[i] = (net_owner117){0};
        }
}
void ul_net_reset117(ul_shell54 *s)
{
    s->ping_owner141 = s->dns_owner141 = 0;
    if (s->net_call70)
    {
        rede_net70 r = {0};
        r.version = REDE_NET70_ABI;
        r.op = N70_RESET;
        (void)s->net_call70(&r);
    }
    for (unsigned i = 0; i < NET117_OWNERS; i++)
        s->net_owners117[i] = (net_owner117){0};
}
/* Clipboard storage uses private pages of the trusted shell process. No
 * child pointer is retained. A failed copy leaves the old clipboard intact. */
static ul32 clipboard143(ul_shell54 *s, ul_platform43 *p, ul32 space, ul32 fn, ul32 a, ul32 n)
{
    ul32 *clip_base=&s->clipboard_base143, *clip_size=&s->clipboard_size143;
    if (fn >= REDE_FOLDER_CLIP_SIZE && fn <= REDE_FOLDER_CLIP_GET) {
        if (n > 8u*1024u*1024u) return REDE54_ERR;
        clip_base=&s->folder_clip_base193; clip_size=&s->folder_clip_size193;
        fn=fn-REDE_FOLDER_CLIP_SIZE+REDE_CLIP_SIZE;
    }
    if (!s->shell_space70)
        return REDE54_ERR;
    if (fn == REDE_CLIP_SIZE)
        return *clip_size;
    if (fn == REDE_CLIP_GET)
    {
        if (n != *clip_size || (n && !ul_user_range(p, space, a, n, 1)))
            return REDE54_ERR;
    }
    else if (n && !ul_user_range(p, space, a, n, 0))
        return REDE54_ERR;
    ul32 fresh = 0, base = *clip_base;
    if (fn == REDE_CLIP_SET && n)
    {
        fresh = ul_vm_alloc(p, s->shell_space70, n);
        if (!fresh)
            return REDE54_ERR;
        base = fresh;
    }
    ul8 tmp[4096];
    for (ul32 i = 0; i < n;)
    {
        ul32 k = n - i;
        if (k > sizeof tmp)
            k = sizeof tmp;
        int ok = fn == REDE_CLIP_SET ? (ul_copy46(p, space, a + i, tmp, k, 0) &&
                                        ul_copy46(p, s->shell_space70, base + i, tmp, k, 1))
                                     : (ul_copy46(p, s->shell_space70, base + i, tmp, k, 0) &&
                                        ul_copy46(p, space, a + i, tmp, k, 1));
        if (!ok)
        {
            if (fresh)
                ul_vm_free(p, s->shell_space70, fresh);
            return REDE54_ERR;
        }
        i += k;
    }
    if (fn == REDE_CLIP_SET)
    {
        if (*clip_base)
            ul_vm_free(p, s->shell_space70, *clip_base);
        *clip_base = fresh;
        *clip_size = n;
    }
    return 0;
}
ul32 ul_shell_service54(void *ctx, ul_platform43 *p, ul32 space, ul32 fn, ul32 a, ul32 b)
{
    ul_shell54 *s = ctx;
    if (!s || !p)
        return REDE54_ERR;
    if (fn == REDE_REGISTRY336) {
        rede_registry336 r;
        if (b || !ul_user_range(p,space,a,sizeof r,1) || !ul_copy46(p,space,a,&r,sizeof r,0))
            return REG336_INVALID_PARAMETER;
        unsigned status=ul_registry_api336(s,&r,0);
        if (status) return status;
        return ul_copy46(p,space,a,&r,sizeof r,1)?REG336_OK:REG336_INVALID_PARAMETER;
    }
    if (fn == REDE_PCM187)
    {
        rede_pcm187 r;
        int16_t samples[PCM187_FRAMES*2];
        if (b || !s->pcm_call187 || !ul_user_range(p, space, a, sizeof r, 1) ||
            !ul_copy46(p, space, a, &r, sizeof r, 0) || r.version != PCM187_ABI ||
            r.op > PCM189_MAX_OP) return REDE54_ERR;
        if ((r.op == PCM187_WRITE || r.op == PCM189_MIX_WRITE) && (!r.frames || r.frames > PCM187_FRAMES ||
            !ul_copy46(p, space, r.buffer, samples, r.frames * 4u, 0))) return REDE54_ERR;
        if(r.op==PCM189_PAULA_SET && (r.frames>PCM187_FRAMES || (r.frames &&
            !ul_copy46(p,space,r.buffer,samples,r.frames*4u,0)))) return REDE54_ERR;
        if ((r.op >= PCM187_WRITE && r.op <= PCM189_CLOSE)||r.op==PCM190_STREAM_CTL|| (r.op>=PCM190_CAPTURE_START&&r.op<=PCM190_CAPTURE_STOP)) r.queued=space;
        unsigned capture=r.op==PCM190_CAPTURE_READ, dst=r.buffer, limit=r.frames;
        if(capture&&(!limit||limit>PCM187_FRAMES||!ul_user_range(p,space,dst,limit*4u,1))) return REDE54_ERR;
        int rc = s->pcm_call187(&r, (r.op == PCM187_WRITE || r.op == PCM189_MIX_WRITE || r.op==PCM189_PAULA_SET||capture) ? samples : 0);
        if(capture&&!rc&&(r.accepted>limit||(r.accepted&&!ul_copy46(p,space,dst,samples,r.accepted*4u,1)))) return REDE54_ERR;
        return ul_copy46(p, space, a, &r, sizeof r, 1) && !rc ? 0 : REDE54_ERR;
    }
    if ((fn >= REDE_CLIP_SIZE && fn <= REDE_CLIP_GET) ||
        (fn >= REDE_FOLDER_CLIP_SIZE && fn <= REDE_FOLDER_CLIP_GET))
        return clipboard143(s, p, space, fn, a, b);
    if (fn == REDE_MESSAGEBOX193) {
        rede_messagebox193 r;
        if (b || !s->messagebox193 || !ul_user_range(p,space,a,sizeof r,0) || !ul_copy46(p,space,a,&r,sizeof r,0)) return 0;
        r.text[sizeof r.text-1]=0; r.caption[sizeof r.caption-1]=0;
        return (ul32)s->messagebox193(&r);
    }
    if (fn == REDE_VM_ALLOC)
        return b ? REDE54_ERR : ul_vm_alloc(p, space, a);
    if (fn == REDE_VM_FREE)
        return !b && ul_vm_free(p, space, a) ? 0 : REDE54_ERR;
    if (fn == REDE_SWAP)
    {
        rede_swap r = {0};
        if (!s->swap_call144 || !ul_user_range(p, space, a, sizeof r, 1) ||
            !ul_copy46(p, space, a, &r, sizeof r, 0) || r.version != REDE_SWAP_ABI ||
            r.op < SWAP_STATUS || r.op > SWAP_DISABLE)
            return REDE54_ERR;
        if (r.op == SWAP_ENABLE && !s->mounted)
        {
            rede_request54 m = {0};
            if (mount(s, &m))
                return REDE54_ERR;
        }
        int rc = s->swap_call144(s->swap_ctx144, &r);
        return ul_copy46(p, space, a, &r, sizeof r, 1) && !rc ? 0 : REDE54_ERR;
    }
    if (fn == REDE_MEMORY)
    {
        rede_memory r = {0};
        if (!s->memory_info || !ul_user_range(p, space, a, sizeof r, 1) ||
            !ul_copy46(p, space, a, &r.version, sizeof r.version, 0) ||
            r.version != REDE_MEMORY_ABI || s->memory_info(s->memory_ctx, &r))
            return REDE54_ERR;
        return ul_copy46(p, space, a, &r, sizeof r, 1) ? 0 : REDE54_ERR;
    }
    if (fn == REDE_GUI)
    {
        rede_gui *r = &s->gui_wire;
        if (!s->gui_call || space != s->shell_space70 ||
            !ul_user_range(p, space, a, sizeof *r, 1) || !ul_copy46(p, space, a, r, sizeof *r, 0) ||
            r->version != GUI_ABI || r->op < GUI_OPEN || r->op > GUI_DISPLAY211 || display213_mode(r->cols,r->rows)<0)
            return REDE54_ERR;
        r->path[GUI_PATH - 1] = 0;
        r->status = GUI_FAILED;
        if (r->cliplen > GUI_CLIP_CAP)
            return REDE54_ERR;
        if (s->gui_call(s->gui_ctx, r))
            return REDE54_ERR;
        return ul_copy46(p, space, a, r, sizeof *r, 1) ? 0 : REDE54_ERR;
    }
    if (fn == REDE56_CD)
        return cd_service56(s, p, space, a);
    if (fn == REDE_APP70)
    {
        rede_app70 r;
        if (!s->app_call70 ||
            (space != s->shell_space70 && space != s->gui_ftp_space &&
             space != s->gui_console_space) ||
            !ul_user_range(p, space, a, sizeof r, 1) || !ul_copy46(p, space, a, &r, sizeof r, 0) ||
            r.version != REDE_APP70_ABI || r.op < APP70_START || r.op > APP70_STATUS)
            return REDE54_ERR;
        r.program[sizeof r.program - 1] = 0;
        r.input[sizeof r.input - 1] = 0;
        r.length = 0;
        r.status = APP70_FAILED;
        r.prompt[0] = 0;
        s->app_caller141 = space;
        int app_rc = s->app_call70(s->app_ctx70, &r);
        s->app_caller141 = 0;
        if (app_rc || r.length > sizeof r.output || r.status < APP70_RUNNING ||
            r.status > APP70_BACKGROUND)
            return REDE54_ERR;
        r.prompt[sizeof r.prompt - 1] = 0;
        return ul_copy46(p, space, a, &r, sizeof r, 1) ? 0 : REDE54_ERR;
    }
    if (fn == REDE_NET70)
    {
        rede_net70 r;
        if (!ul_user_range(p, space, a, sizeof r, 1) || !ul_copy46(p, space, a, &r, sizeof r, 0) ||
            r.version != REDE_NET70_ABI || r.op == N70_RESET || r.op == N231_PROFILE || r.length > REDE_NET70_DATA)
            return REDE54_ERR;
        r.result = N70_ERROR;
        r.reserved[0] = r.reserved[1] = 0;
        if (r.op == N70_DEVICE78)
        {
            r.state = (s->mounted ? 1u : 0u) | (s->mounted && s->fs.write ? 2u : 0u) |
                      (s->cd ? 4u : 0u) | (s->usb_fs ? 8u : 0u);
            r.ip = s->capacity;
            r.peer = r.handle = r.length = 0;
            if (s->usb_fs)
            {
                ul32 generation = 0;
                fat32 *f = s->usb_fs(s->usb_ctx, 'E', 0, &generation);
                if (f)
                {
                    r.state |= 16u | (f->write ? 32u : 0u);
                    r.peer = f->total;
                    r.handle = generation;
                }
            }
            r.result = 0;
            r.reserved[0] = N92_ACK0;
            r.reserved[1] = N92_ACK1;
        }
        else if (net_request117(s, space, &r))
            return REDE54_ERR;
        return ul_copy46(p, space, a, &r, sizeof r, 1) ? 0 : REDE54_ERR;
    }
    if (fn == REDE54_FS)
    {
        rede_request54 r;
        if (!ul_user_range(p, space, a, sizeof r, 1) || !ul_copy46(p, space, a, &r, sizeof r, 0) ||
            r.version != REDE54_ABI)
            return REDE54_ERR;
        if(r.op==R54_TRANSFER300)return transfer_service300(s,p,space,&r);
        r.result = r.size = r.attr = 0;
        if((r.op>=R54_VIDEO_QUERY351&&r.op<=R54_VIDEO_CANCEL351)||r.op==R54_VIDEO_DEFAULT){
            /* The reply structure and reply buffer must not overlap. */
            if((uint64_t)r.buffer<(uint64_t)a+sizeof r&&
               (uint64_t)a<(uint64_t)r.buffer+r.length)return REDE54_ERR;
            int rc351=video_service351(s,p,space,&r);
            if(!ul_copy46(p,space,a,&r,sizeof r,1)){
                if(r.op!=R54_VIDEO_QUERY351&&space==s->video_ui_space351)v351_drop(&s->video351,space);
                return REDE54_ERR;
            }
            return rc351?REDE54_ERR:0;
        }
        int rc;
#if defined(REDE_FREESTANDING) && defined(REDE_KMOD91) && defined(__i386__)
        if (r.op >= R54_FTP_CREATE370 && r.op <= R54_FTP_CANCEL370)
        {
            rc = ftp_disk_request(s, p, space, &r);
            if (!ul_copy46(p, space, a, &r, sizeof r, 1))
            {
                if (!rc && r.result == FTP_IO_READY370 && r.op <= R54_FTP_REPLACE370)
                    ftp_disk->state = FTP_DISK_EMPTY;
                return REDE54_ERR;
            }
            return rc ? REDE54_ERR : 0;
        }
#endif
        if (r.op != R54_PRINT_GET209 && r.op != R54_PRINT_SET209 && r.path[0] && r.path[1] == ':')
            rc = usb_request69(s, p, space, &r,0);
        else
        {
            int isformat = r.op >= R54_FORMAT_PREPARE && r.op <= R54_FORMAT_CANCEL;
            if (isformat && (ul_transfer_busy300(s) || (s->format_pending && s->format_owner141 != space) ||
                             (r.op != R54_FORMAT_PREPARE && s->format_owner141 != space)))
                rc = -1;
            else
            {
                rc = fileop(s, p, space, &r,0);
                if (isformat)
                    s->format_owner141 = s->format_pending ? space : 0;
            }
            r.capacity = s->capacity;
            r.spc = s->mounted ? s->fs.spc : 0;
            r.writable = s->mounted && s->fs.write != 0;
        }
        if (!ul_copy46(p, space, a, &r, sizeof r, 1))
            return REDE54_ERR;
        return rc ? REDE54_ERR : 0;
    }
    if (fn == REDE54_PRESENT)
    {
        if ((b & 0xfff80000u)==REDE213_FRAME){
            unsigned mode=(b>>16)&7u,caret=b&0xffffu;
            unsigned cells=display213_cols(mode)*display213_rows(mode);
            if(!cells||!s->present213||!s->shell_space70||space!=s->shell_space70||
                (caret!=0xffffu&&caret>=cells)||!ul_copy46(p,space,a,s->frame213,cells*sizeof(ul16),0))return REDE54_ERR;
            return s->present213(s->ui,s->frame213,caret==0xffffu?-1:(int)caret,mode)?0:REDE54_ERR;
        }
        if ((b & 0xffff0000u) == REDE212_FRAME60) {
            ul32 caret = b & 0xffffu;
            if (!s->present60 || !s->shell_space70 || space != s->shell_space70 ||
                (caret != 0xffffu && caret >= 4800) ||
                !ul_copy46(p, space, a, s->frame213, 4800*sizeof(ul16), 0))
                return REDE54_ERR;
            return s->present60(s->ui, s->frame213, caret == 0xffffu ? -1 : (int)caret) ? 0 : REDE54_ERR;
        }
        if ((b & 0xffff0000u) == REDE211_FRAME50) {
            ul32 caret = b & 0xffffu;
            if (!s->present50 || !s->shell_space70 || space != s->shell_space70 ||
                (caret != 0xffffu && caret >= 4000) ||
                !ul_copy46(p, space, a, s->frame213, 4000*sizeof(ul16), 0))
                return REDE54_ERR;
            return s->present50(s->ui, s->frame213, caret == 0xffffu ? -1 : (int)caret) ? 0 : REDE54_ERR;
        }
        ul16 frame[2000];
        if (!s->present ||
            (s->shell_space70 && space != s->shell_space70 &&
             !(space == s->gui_console_space && s->format_pending &&
               s->format_owner141 == space)) ||
            (b != 0xffffffffu && b >= 2000) || !ul_copy46(p, space, a, frame, sizeof frame, 0))
            return REDE54_ERR;
        s->present(s->ui, frame, (int)b);
        return 0;
    }
    if (fn == REDE54_DATE)
        return s->date ? s->date(s->ui) : 0;
    if (fn == REDE54_BEEP)
    {
        /* Existing dBASE/GUI/Amiga clients can use the same PCM backend
         * without changing their imports. Do not block on a busy queue. */
        rede_pcm187 r = {0};
        r.version = PCM187_ABI;
        if (s->pcm_call187 && !s->pcm_call187(&r, 0) && r.backend)
        {
            int16_t wave[PCM187_FRAMES*2];
            unsigned phase = 0;
            r.op = PCM187_WRITE;
            r.frames = PCM187_FRAMES;
            for (unsigned block = 0; block < 4; block++)
            {
                for (unsigned i = 0; i < PCM187_FRAMES; i++)
                {
                    unsigned n = block*PCM187_FRAMES+i;
                    int amp = n < 48 ? (int)n*50 : n > 1871 ? (int)(1920-n)*50 : 2400;
                    phase = (phase+440u)%PCM187_RATE;
                    wave[2*i] = wave[2*i+1] = (int16_t)(phase < PCM187_RATE/2 ? amp : -amp);
                }
                r.queued=2; /* trusted mixer source for UI beeps */
                if (s->pcm_call187(&r,wave) || r.accepted != r.frames) break;
            }
            return 0;
        }
        if (s->beep)
            s->beep(s->ui);
        return 0;
    }
    return REDE54_ERR;
}
#endif
#define EXPANDED235 (256u * 1024u)
/* SH54 header, count=3, 4 or 9; entries are 12-byte packed name + offset,size,hash.
 * Validate exact order, exact coverage and content before any image mapping. */
static const char names54[][12] = {
    "SHELL32 EXE", "KERNEL32DLL", "TVISION DLL", "CABINET DLL", "DNSSET  EXE",
    "NICSET  EXE", "FTPSET  EXE", "PRINTSETEXE", "WINSPOOLDRV"
};
static int equal54(const char *a, const char *b, ul32 n)
{
    for (ul32 i = 0; i < n; i++)
        if (a[i] != b[i])
            return 0;
    return 1;
}
static int name_equal54(const char *a, const char *b)
{
    while (*a && *b && *a == *b)
    {
        a++;
        b++;
    }
    return *a == *b;
}
static ul32 hash54(const ul8 *p, ul32 n)
{
    ul32 h = 2166136261u;
    while (n--)
        h = (h ^ *p++) * 16777619u;
    return h;
}
int ul_shell_bundle54(const ul8 *b, ul32 cap)
{
    if (!b || cap < 84 || cap > EXPANDED235 || !equal54((const char *)b, "SH54", 4))
        return 0;
    ul32 count = ul_get32(b + 8), total = ul_get32(b + 4), end;
    if (count != 3 && count != 4 && count != sizeof names54 / sizeof names54[0])
        return 0;
    end = 12 + 24 * count;
    if (total < end || total > cap)
        return 0;
    for (ul32 i = 0; i < count; i++)
    {
        const ul8 *e = b + 12 + i * 24;
        ul32 off = ul_get32(e + 12), n = ul_get32(e + 16);
        if (!equal54((const char *)e, names54[i], 12) || off != end || !n || off > total ||
            n > total - off || hash54(b + off, n) != ul_get32(e + 20))
            return 0;
        end += n;
    }
    return end == total;
}
static int bundle_file235(const ul8 *b, ul32 cap, const char *path, const ul_backend *ops,
                          ul8 **out, ul32 *n)
{
    if (!out || !n)
        return 0;
    *out = 0;
    *n = 0;
    if (!path || !ops || !ops->alloc || !ul_shell_bundle54(b, cap))
        return 0;
    const char *prefix = "DBASE      /";
    for (unsigned i = 0; i < 12; i++)
        if (!path[i] || path[i] != prefix[i])
            return 0;
    path += 12;
    for (unsigned i = 0; i < ul_get32(b + 8); i++)
        if (name_equal54(path, names54[i]))
        {
            const ul8 *e = b + 12 + i * 24;
            ul32 off = ul_get32(e + 12), size = ul_get32(e + 16);
            ul8 *m = ops->alloc(ops->ctx, size);
            if (!m)
                return 0;
            for (ul32 j = 0; j < size; j++)
                m[j] = b[off + j];
            *out = m;
            *n = size;
            return 1;
        }
    return 0;
}

/* The BIOS only loads the compressed bytes. Release the temporary expansion
 * before the PE loader maps sections or recursively resolves imports. */
int ul_shell_image54(void *ctx, const char *path, const ul_backend *ops, ul8 **out, ul32 *n)
{
    const ul8 *b = ctx;
    if (!b || ul_get32(b) != 0x3250434bu)
        return bundle_file235(b, UL_SHELL_BUNDLE_MAX, path, ops, out, n);
    if (!out || !n)
        return 0;
    *out = 0;
    *n = 0;
    ul32 size = ul_get32(b + 4), packed = ul_get32(b + 8);
    if (size < 12 + sizeof names54 / sizeof names54[0] * 24 || size > EXPANDED235 ||
        packed < 17 || packed >= UL_SHELL_BUNDLE_MAX || !ops || !ops->alloc || !ops->release)
        return 0;
    ul8 *data = ops->alloc(ops->ctx, size);
    if (!data)
        return 0;
    int ok = cab_decode(b, packed, data, size, EXPANDED235) &&
             ul_get32(data + 4) == size && ul_get32(data + 8) == sizeof names54 / sizeof names54[0] &&
             bundle_file235(data, size, path, ops, out, n);
    ops->release(ops->ctx, data);
    return ok;
}
