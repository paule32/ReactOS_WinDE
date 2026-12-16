/* Level 5 DBF (8Bh), dBASE IV DBT. Block zero matches the text designer.
 * Keep schema and viewer snapshots independent, including during Save As.
 * References in viewer.data always address the committed snapshot. */
static Dbt270 pending270;
static char *draft270[MAX_FIELDS];
static int kept270;

static void release_dbt270(Dbt270 *m)
{
    if (m->data)
        do_free248(m->data);
    *m = (Dbt270){0};
}
static void discard_memos270(void)
{
    for (int i = 0; i < MAX_FIELDS; i++)
        if (draft270[i])
        {
            do_free248(draft270[i]);
            draft270[i] = 0;
        }
}
static void dbt_path270(char *dst, const char *path)
{
    copy(dst, PATH241, path);
    dst[length(dst) - 1] = 'T'; /* validated, packed 8.3 DBF path */
}
static void put32_270(unsigned char *dst, unsigned value)
{
    for (int i = 0; i < 4; i++)
        dst[i] = value >> (8 * i);
}
static int dbt_header270(const unsigned char *p, int size)
{
    return size >= DBT_BLOCK270 && size <= DBT_MAX270 && !(size % DBT_BLOCK270) &&
           p[20] == 0 && p[21] == 2 && le242(p) == (unsigned)size / DBT_BLOCK270;
}
static int dbt_name270(const unsigned char *p, const char *path)
{
    const char *base = leaf241(path);
    for (int i = 0; i < 8; i++)
    {
        char ch = p[8 + i] ? pp_upper218((char)p[8 + i]) : ' ';
        if (ch != base[i])
            return 0;
    }
    return 1;
}
/* Only a confirmed disk deletion can erase a companion. A DBT with the
 * same stem as a plain DBF, or an unrecognizable header, is left alone. */
static int companion270(const char *path, char *dbt)
{
    static unsigned char head[32];
    int size = fat_call(R54_OPEN, path, 0, 0, 0);
    if (size < 65 || fat_call(R54_READ, path, 0, head, sizeof head) || head[0] != 0x8b)
        return 0;
    int hdr = head[8] + head[9] * 256, memo = 0;
    if (hdr < 65 || hdr > DBF_BYTES - 1 || hdr > size || (hdr - 33) % 32)
        return -1;
    for (int pos = 32; pos < hdr - 1; pos += 32)
    {
        if (fat_call(R54_READ, path, pos, head, sizeof head))
            return -1;
        if (head[11] == 'M' && head[16] == 10 && !head[17])
            memo = 1;
    }
    dbt_path270(dbt, path);
    size = fat_call(R54_OPEN, dbt, 0, 0, 0);
    return memo && size >= DBT_BLOCK270 && !fat_call(R54_READ, dbt, 0, head, sizeof head) &&
           dbt_header270(head, size) && dbt_name270(head, path) ? 1 : -1;
}
/* Empty references may be spaces or zero. Check before multiplying, even
 * with ten decimal digits supplied by an external file. */
static int dbt_value270(const Dbt270 *m, const unsigned char *ref, const unsigned char **text)
{
    int k = 0, block = 0;
    *text = (const unsigned char *)"";
    while (k < 10 && ref[k] == ' ')
        k++;
    for (; k < 10; k++)
    {
        if (ref[k] < '0' || ref[k] > '9')
            return -1;
        block = block * 10 + ref[k] - '0';
        if (block >= m->size / DBT_BLOCK270)
            return -1;
    }
    if (!block)
        return 0;
    int off = block * DBT_BLOCK270;
    const unsigned char *p = m->data + off;
    unsigned n = le242(p + 4);
    if (le242(p) != 0x0008ffffu || n < 8 || n > (unsigned)(m->size - off))
        return -1;
    *text = p + 8;
    return (int)n - 8;
}
static int load_dbt270(DbFile242 *d, const char *path)
{
    char full[128], packed[PATH241];
    dbt_path270(packed, path);
    if (d->local)
        path_text241(full, sizeof full, packed);
    else
        copy(full, sizeof full, "D:/WIN32/PROJECT/TABLE1.DBT");
    unsigned size;
    Dbt270 *m = &d->memo;
    if (!pp_read_path266('C', 0, full, DBT_MAX270, &m->data, &size))
    {
        status("Cannot open matching DBT. Check folder, memory and file size (max 16 MiB).");
        return 0;
    }
    m->size = (int)size;
    if (!dbt_header270(m->data, m->size))
    {
        release_dbt270(m);
        status("Invalid or unsupported DBT. Expected a complete 512-byte block file.");
        return 0;
    }
    if (m->data[8] && m->data[8] != ' ' && !dbt_name270(m->data, path))
    {
        release_dbt270(m);
        status("DBT header belongs to a different table. Check the file pair.");
        return 0;
    }
    for (int i = 0; i < d->count; i++)
        if (d->fields[i].type == 'M')
            for (int r = 0; r < d->total; r++)
            {
                const unsigned char *text, *row = d->bytes + d->hdr + r * d->stride;
                if (dbt_value270(m, row + d->offset[i], &text) < 0)
                {
                    release_dbt270(m);
                    status("Invalid DBF memo reference or damaged DBT block. Files unchanged.");
                    return 0;
                }
            }
    return 1;
}
static int memo_text270(int i, const unsigned char **text)
{
    if (!draft270[i])
        return dbt_value270(&db242.memo, viewer.data + db242.offset[i], text);
    *text = (const unsigned char *)draft270[i];
    return length(draft270[i]);
}
static int edit_memo270(int i, const char *value)
{
    int n = length(value);
    char *s = do_alloc248(n + 1);
    if (!s)
    {
        status("Not enough memory to accept memo. Cancel or retry.");
        return 0;
    }
    copy(s, n + 1, value);
    if (draft270[i])
        do_free248(draft270[i]);
    draft270[i] = s;
    viewer.dirty = 1;
    return 1;
}
static int memo_bytes270(int n)
{
    return n ? (n + 8 + DBT_BLOCK270 - 1) / DBT_BLOCK270 * DBT_BLOCK270 : 0;
}
/* Two passes over the staged DBF: count only reachable blocks first, then
 * emit the compact file and remap references. Shared chains stay shared.
 * Neither pass changes the live record buffer or the original disk image. */
static int compact271(DbFile242 *d, int record, unsigned char *outBytes, unsigned short *map)
{
    int used = DBT_BLOCK270;
    int rows = le242(staged242 + 4);
    int edit = record ? (viewer.adding ? d->total : viewer.row) : -1;
    for (int r = 0; r < rows; r++)
    {
        unsigned char *row = staged242 + d->hdr + r * d->stride;
        for (int i = 0; i < d->count; i++)
        {
            if (d->fields[i].type != 'M')
                continue;
            unsigned char *ref = row + d->offset[i];
            const unsigned char *text = 0;
            int n = 0, old = 0, block = 0;
            if (*row == ' ')
            {
                if (r == edit && draft270[i])
                {
                    text = (const unsigned char *)draft270[i];
                    n = length(draft270[i]);
                }
                else
                {
                    n = dbt_value270(&d->memo, ref, &text);
                    if (n < 0)
                        return -1;
                    if (n)
                    {
                        old = (text - d->memo.data - 8) / DBT_BLOCK270;
                        block = map[old];
                    }
                }
            }
            if (n && !block)
            {
                int bytes = memo_bytes270(n);
                if (bytes > DBT_MAX270 - used)
                    return -1;
                block = used / DBT_BLOCK270;
                if (old)
                    map[old] = (unsigned short)block;
                if (outBytes)
                {
                    unsigned char *p = outBytes + used;
                    put32_270(p, 0x0008ffffu);
                    put32_270(p + 4, n + 8);
                    bytes242(p + 8, text, n);
                }
                used += bytes;
            }
            if (outBytes)
                for (int k = 9; k >= 0; k--, block /= 10)
                    ref[k] = block ? '0' + block % 10 : ' ';
        }
    }
    return used;
}
static int prepare_dbt270(DbFile242 *d, const char *path, int record)
{
    kept270 = 0;
    release_dbt270(&pending270);
    if (staged242[0] != 0x8b)
        return 1;
    int count = 1 + d->memo.size / DBT_BLOCK270;
    unsigned short *map = do_alloc248(count * sizeof *map);
    if (!map)
        goto memory;
    int size = compact271(d, record, 0, map);
    if (size < 0)
    {
        do_free248(map);
        status("Invalid memo reference or compact DBT exceeds 16 MiB.");
        return 0;
    }
    unsigned char *p = do_alloc248(size);
    if (!p)
    {
        do_free248(map);
        goto memory;
    }
    for (int i = 0; i < count; i++)
        map[i] = 0;
    int written = compact271(d, record, p, map);
    do_free248(map);
    if (written != size)
    {
        do_free248(p);
        status("DBT compaction failed. No files replaced.");
        return 0;
    }
    if (d->memo.data)
        bytes242(p, d->memo.data, DBT_BLOCK270);
    put32_270(p, size / DBT_BLOCK270);
    p[21] = 2;
    bytes242(p + 8, (const unsigned char *)leaf241(path), 8);
    pending270 = (Dbt270){p, size};
    return 1;
memory:
    status("Not enough memory to compact DBT. No files replaced.");
    return 0;
}
