/* One supervisor-owned upload transaction. Only its kernel stack can be
 * suspended. No user address, gate frame or caller stack is retained. */
#if (defined(REDE_FREESTANDING) && defined(REDE_KMOD91) && defined(__i386__)) || \
    defined(REDE_FTP_DISK_HOST)
enum { FTP_DISK_EMPTY, FTP_DISK_QUEUED, FTP_DISK_RUNNING, FTP_DISK_DONE };
#define FTP_DISK_STACK 32768u
#ifndef FTP_DISK_SAVED_REGS
#define FTP_DISK_SAVED_REGS 4
#endif
typedef struct
{
    ul_shell54 *shell;
    ul32 owner, epoch;
    unsigned state;
    int success;
    rede_request54 request;
    ul8 bytes[REDE298_IO];
    _Alignas(16) ul8 stack[FTP_DISK_STACK];
    uintptr_t worker, caller;
} ftp_disk370;

static ftp_disk370 *ftp_disk;
static unsigned slice_left;
static int on_worker, yield_enabled;

extern void ul_ftp_switch370(uintptr_t *save, uintptr_t target);
static void ftp_disk_pause(void)
{
    ul_ftp_switch370(&ftp_disk->worker, ftp_disk->caller);
}
static void ftp_disk_checkpoint(int waiting)
{
    if (yield_enabled && (waiting || !--slice_left))
        ftp_disk_pause();
}
static void ftp_disk_run(void)
{
    ftp_disk370 *job = ftp_disk;
    ul_shell54 *s = job->shell;
    rede_request54 *r = &job->request;
    int ok = s->mounted && s->dos_epoch288 == job->epoch;
    if (ok && r->op == R54_EXTEND)
    {
        fatfile file;
        ok = !fat_open(&s->fs, r->path, &file) && file.size == r->offset;
    }
    if (ok)
        ok = !fileop(s, 0, job->owner, r, job->bytes);
    if (r->op == R54_EXTEND)
        ok = ok && r->result == r->length;
    job->success = ok;
    job->state = FTP_DISK_DONE;
    ftp_disk_pause();
    __builtin_unreachable();
}
static void ftp_disk_resume(int cooperative)
{
    on_worker = 1;
    yield_enabled = cooperative;
    slice_left = 16;
    ata_set_checkpoint370(ftp_disk_checkpoint);
    ul_ftp_switch370(&ftp_disk->caller, ftp_disk->worker);
    ata_set_checkpoint370(0);
    on_worker = 0;
}
void ul_ftp_disk_sync370(void)
{
    if (!ftp_disk || ftp_disk->state != FTP_DISK_RUNNING || on_worker)
        return;
    /* Legacy native calls can arrive with IRQs enabled. The worker always
     * resumes in the kernel address space, with the on-disk transaction
     * finished before the caller starts using ATA or its cached sectors. */
#ifndef REDE_FTP_DISK_HOST
    unsigned flags;
    __asm__ volatile("pushfl; popl %0; cli" : "=r"(flags) :: "memory", "cc");
#endif
    ftp_disk_resume(0);
#ifndef REDE_FTP_DISK_HOST
    __asm__ volatile("pushl %0; popfl" :: "r"(flags) : "memory", "cc");
#endif
}
int ul_ftp_disk_tick370(int cooperative)
{
    ftp_disk370 *job = ftp_disk;
    if (!job || job->state == FTP_DISK_EMPTY || job->state == FTP_DISK_DONE)
        return 0;
    if (job->state == FTP_DISK_QUEUED)
    {
        /* Four callee-saved registers, entry address and unused return slot.
         * The entry stack obeys the i386 C 16-byte call alignment. */
        uintptr_t *frame = (uintptr_t *)(job->stack + sizeof job->stack) -
                           FTP_DISK_SAVED_REGS - 2;
        for (unsigned i = 0; i < FTP_DISK_SAVED_REGS; i++)
            frame[i] = 0;
        frame[FTP_DISK_SAVED_REGS] = (uintptr_t)ftp_disk_run;
        frame[FTP_DISK_SAVED_REGS + 1] = 0;
        job->worker = (uintptr_t)frame;
        job->state = FTP_DISK_RUNNING;
    }
    ftp_disk_resume(cooperative);
    return job->state == FTP_DISK_RUNNING;
}
void ul_ftp_disk_drop370(ul_shell54 *s, ul_platform43 *p)
{
    if (!ftp_disk || ftp_disk->shell != s)
        return;
    ul_ftp_disk_sync370();
    if (ftp_disk->state != FTP_DISK_EMPTY && s->dos_epoch288 == ftp_disk->epoch)
    {
        unsigned op = ftp_disk->request.op;
        int done = ftp_disk->state == FTP_DISK_DONE && ftp_disk->success;
        if (op == R54_EXTEND || (op == R54_CREATE ? done : !done))
        {
            /* A process fault can bypass the FTP session's usual cleanup. */
            ftp_disk->request.op = R54_DELETE;
            (void)fileop(s, p, ftp_disk->owner, &ftp_disk->request, ftp_disk->bytes);
        }
    }
    p->release(p->ctx, ftp_disk);
    ftp_disk = 0;
    ata_set_fence370(0);
    atapi_set_fence370(0);
}
static int ftp_disk_request(ul_shell54 *s, ul_platform43 *p, ul32 space, rede_request54 *r)
{
    if (!space || space != s->ftp_space117 || !validpath(r->path, 0) || r->flags)
        return -1;

    ftp_disk370 *job = ftp_disk;
    if (r->op == R54_FTP_POLL370 || r->op == R54_FTP_CANCEL370)
    {
        if (r->length || r->buffer || r->offset || !job ||
            job->shell != s || job->owner != space || job->state == FTP_DISK_EMPTY)
            return -1;
        for (unsigned i = 0;; i++)
        {
            if (r->path[i] != job->request.path[i])
                return -1;
            if (!r->path[i])
                break;
        }
        if (r->op == R54_FTP_CANCEL370)
        {
            ul_ftp_disk_sync370(); /* Never discard an in-flight PIO command. */
            if (job->state == FTP_DISK_DONE && job->success)
                r->result = FTP_IO_READY370;
            job->state = FTP_DISK_EMPTY;
        }
        else if (job->state == FTP_DISK_DONE)
        {
            r->result = job->success ? FTP_IO_READY370 : FTP_IO_FAILED370;
            job->state = FTP_DISK_EMPTY;
        }
        return 0;
    }

    int append = r->op == R54_FTP_APPEND370;
    int create = r->op == R54_FTP_CREATE370;
    if (!s->mounted || !s->fs.write || s->format_pending)
        return -1;
    if (create ? r->length || r->buffer || r->offset :
        !r->length || (append ? r->length > REDE298_IO || r->offset > 0xffffffffu - r->length :
                                 r->length > sizeof r->path || r->offset))
        return -1;
    if (job && (job->state != FTP_DISK_EMPTY || job->shell != s))
        return 0; /* Backpressure. The FTP session retains its block. */
    if (!job)
    {
        if (!p->alloc || !p->release || !(job = p->alloc(p->ctx, sizeof *job)))
            return -1;
        job->shell = s;
        job->state = FTP_DISK_EMPTY;
        ftp_disk = job;
        ata_set_fence370(ul_ftp_disk_sync370);
        atapi_set_fence370(ul_ftp_disk_sync370);
    }
    if (!create && (!ul_user_range(p, space, r->buffer, r->length, 0) ||
                    !ul_copy46(p, space, r->buffer, job->bytes, r->length, 0)))
        return -1;
    job->owner = space;
    job->epoch = s->dos_epoch288;
    job->request = *r;
    job->request.op = create ? R54_CREATE : append ? R54_EXTEND :
        r->op == R54_FTP_REPLACE370 ? R54_REPLACE117 : R54_RENAME117;
    job->request.buffer = 0;
    job->state = FTP_DISK_QUEUED;
    r->result = FTP_IO_READY370;
    return 0;
}
#endif
