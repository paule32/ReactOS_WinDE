/* Sequential, bounded I/O. No user address is dereferenced by FAT or ATA.
   A single service call owns the temporary file through publication. */
typedef struct
{
    fat32 *fs;
    ul_platform43 *platform;
    ul32 space, src, left;
    ul8 *buf;
    ul_shell54 *reader263;
    unsigned read_blocks263;
    unsigned buffer_bytes295;
} input250;
static int extent250(void *opaque, u32 lba, u32 sectors)
{
    input250 *a = opaque;
    while (sectors)
    {
        unsigned cap = a->buffer_bytes295 / 512;
        unsigned batch = sectors > cap ? cap : sectors;
        unsigned n = batch * 512;
        if (n > a->left)
            n = a->left;
        if (n && !ul_copy46(a->platform, a->space, a->src, a->buf, n, 0))
            return -1;
        a->src += n;
        a->left -= n;
        for (unsigned j = n; j < batch * 512; j++)
            a->buf[j] = 0;
#if defined(REDE_KMOD91) && defined(REDE_FREESTANDING)
        if (a->fs->write == ata_pio_write)
        {
            /* The final block flushes all unlinked data before FAT allocation. */
            if (ata_batch253(a->fs->ctx, lba, a->buf, batch,
                             batch == sectors ? ATA_COMMIT253 : ATA_STAGE253))
                return -1;
        }
        else
#endif
            for (unsigned i = 0; i < batch; i++)
                if (a->fs->write(a->fs->ctx, lba + i, a->buf + i * 512))
                    return -1;
        lba += batch;
        sectors -= batch;
    }
    return 0;
}
typedef struct
{
    input250 *io;
    ul32 data, left;
    int compare;
} output253;
static int read_extent253(void *opaque, u32 lba, u32 sectors)
{
    output253 *out = opaque;
    input250 *a = out->io;
    while (sectors)
    {
        unsigned cap = a->buffer_bytes295 / 512;
        unsigned batch = sectors > cap ? cap : sectors;
        unsigned n = batch * 512;
        /* Poll between completed reads, never during a write or commit. */
        if (a->reader263 && a->read_blocks263 >= 128 &&
            a->reader263->poll_read263())
        {
            a->reader263->read_break263 = 1;
            return -1;
        }
        if (a->read_blocks263 >= 128) a->read_blocks263=0;
        a->read_blocks263 += batch;
        if (n > out->left)
            n = out->left;
#if defined(REDE_KMOD91) && defined(REDE_FREESTANDING)
        if (a->fs->read == ata_pio_read)
        {
#ifdef REDE_DISKCACHE291
            /* Verified STORE must read the device, not a RAM copy. */
            if ((out->compare ? ata_batch_uncached291 : ata_batch253)(a->fs->ctx, lba, a->buf, batch, ATA_READ253))
#else
            if (ata_batch253(a->fs->ctx, lba, a->buf, batch, ATA_READ253))
#endif
                return -1;
        }
        else
#endif
            for (unsigned i = 0; i < batch; i++)
                if (a->fs->read(a->fs->ctx, lba + i, a->buf + i * 512))
                    return -1;
        if (out->compare)
        {
            ul8 expected[512];
            for (unsigned off = 0; off < n; off += sizeof expected)
            {
                unsigned len = n - off;
                if (len > sizeof expected)
                    len = sizeof expected;
                if (!ul_copy46(a->platform, a->space, out->data + off, expected, len, 0))
                    return -1;
                for (unsigned i = 0; i < len; i++)
                    if (a->buf[off + i] != expected[i])
                        return -1;
            }
        }
        else if (!ul_copy46(a->platform, a->space, out->data, a->buf, n, 1))
            return -1;
        out->data += n;
        out->left -= n;
        lba += batch;
        sectors -= batch;
    }
    return 0;
}
static int read250(input250 *a, const char *path, ul32 data, ul32 size, int compare)
{
    fatfile f;
    output253 out = {a, data, size, compare};
    if (open_file369(a->fs,path,&f) || f.size != size ||
        fat_visit253(&f, read_extent253, &out) || out.left)
        return -1;
    return 0;
}
static int stream_inner295(ul_shell54 *s, ul_platform43 *p, ul32 space, rede_request54 *r, ul8 *buf, unsigned bytes)
{
    /* Transfers run in REDE54_IO blocks. Validate against process VM,
       not the old Paint-specific 2 MiB buffer size. */
    const unsigned max = UL_VM_HIGH - UL_VM_LOW;
    input250 a = {&s->fs, p, space, 0, 0, buf, 0, 0, bytes};
    fatfile f;
    if (r->length > max)
        return -1;
    if (r->op == R54_FETCH250)
    {
        if (s->poll_read263) a.reader263 = s;
        if (open_file369(a.fs,r->path,&f) || f.size > r->length ||
            (f.size && !ul_user_range(p, space, r->buffer, f.size, 1)) ||
            read250(&a, r->path, r->buffer, f.size, 0))
            return -1;
        r->result = f.size;
        return 0;
    }
    rede_store250 d;
    if (!a.fs->write || !ul_user_range(p, space, r->buffer, sizeof d, 0) ||
        !ul_copy46(p, space, r->buffer, &d, sizeof d, 0) ||
        (r->length && !ul_user_range(p, space, d.data, r->length, 0)) || d.expectedPlusOne > max + 1)
        return -1;
    const char *long_leaf=docx_path369(r->path);
    int replace = d.expectedPlusOne != 0;
    r->result = STORE250_CHANGED;
    if (replace)
    {
        unsigned old = d.expectedPlusOne - 1;
        u8 attr=0;
        int target=long_leaf ? (!fat_open_docx369(a.fs,r->path,&f,&attr) && !(attr&23)) :
                               writable(s,r->path);
        if (!target || (old && !ul_user_range(p,space,d.expected,old,0)) ||
            read250(&a,r->path,d.expected,old,1))
            return -1;
    }
    else if (!open_file369(a.fs,r->path,&f))
        return -1;
    /* Stay in the target directory. Never delete or reuse somebody else's temp. */
    char tmp[256];
    unsigned n = 0;
    while (r->path[n])
    {
        tmp[n] = r->path[n];
        n++;
    }
    unsigned prefix=long_leaf?(unsigned)(long_leaf-r->path):n>=11?n-11:sizeof tmp;
    if (prefix>sizeof tmp-12) return -1;
    char *leaf=tmp+prefix;
    for (unsigned i = 0; i < 12; i++)
        leaf[i] = "PNT00000TMP"[i];
    r->result = STORE250_CREATE;
    fat_dos_date(s->date ? s->date(s->ui) : 0);
#ifdef REDE_FREESTANDING
    fat_dos_time296(s->time296 ? s->time296(s->ui) : 0);
#endif
    for (unsigned k = 0;; k++)
    {
        if (k >= 100)
            return -1;
        leaf[6] = '0' + k / 10;
        leaf[7] = '0' + k % 10;
        if (!long_leaf && fmt_equal((const u8 *)leaf,r->path+prefix,11))
            continue;
        if (!fat_open(a.fs, tmp, &f))
            continue;
        if (!fat_create(a.fs, tmp, &f))
            break;
        /* A subdirectory can also occupy a candidate name. */
        if (!a.fs->write || fat_dos_directory(a.fs, tmp))
            return -1;
    }
    a.src = d.data;
    a.left = r->length;
    r->result = STORE250_WRITE;
    if ((r->length && fat_seed250(&f, r->length, extent250, &a)) || a.left)
        goto fail;
    r->result = STORE250_VERIFY;
    if (read250(&a, tmp, d.data, r->length, 1))
        goto fail;
    r->result = STORE250_RENAME;
    if (long_leaf ? fat_publish_docx369(a.fs,tmp,r->path,replace) :
                    fat_rename117(a.fs,tmp,r->path,replace))
        goto fail;
    r->result = r->length;
    return 0;
fail:
    if (a.fs->write)
        fat_delete(a.fs, tmp);
    return -1;
}

/* Allocate a larger supervisor buffer only for fixed ATA, not on the kernel
 * stack. The original 4-KiB path remains available on allocation failure. */
static int stream250(ul_shell54 *s, ul_platform43 *p, ul32 space, rede_request54 *r, ul8 *buf)
{
#if defined(REDE_KMOD91) && defined(REDE_FREESTANDING)
    if(p && p->alloc && p->release && s->fs.read==ata_pio_read && r->length>REDE54_IO){
        ul8 *large=p->alloc(p->ctx,ATA_BATCH295*512u);
        if(large){
            int rc=stream_inner295(s,p,space,r,large,ATA_BATCH295*512u);
            p->release(p->ctx,large);
            return rc;
        }
    }
#endif
    return stream_inner295(s,p,space,r,buf,REDE54_IO);
}
