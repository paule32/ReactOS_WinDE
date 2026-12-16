/* Single-field ascending indexes. One production MDX, one same-stem NDX.
 * Page numbers are in 512-byte units even for 1024-byte MDX nodes.
 * Build balanced levels bottom up, with the highest key of each left
 * subtree as separator and an extra child pointer after the last key. */
enum { MDX271 = 1, NDX271 = 2, TAGS271 = 47, IX_LIMIT271 = 16 * 1024 * 1024 };
static Dbt270 nextFiles271[2];
static unsigned char nextIndex271[MAX_FIELDS];

static void clear_pending271(void)
{
    release_dbt270(&pending270);
    for (int i = 0; i < 2; i++)
        release_dbt270(&nextFiles271[i]);
}
static void release_files271(DbFile242 *d)
{
    release_dbt270(&d->memo);
    for (int i = 0; i < 2; i++)
        release_dbt270(&d->ix[i]);
}
static void sibling271(char *dst, const char *path, const char *ext)
{
    copy(dst, PATH241, path);
    copy(dst + length(dst) - 3, 4, ext);
}
static unsigned word271(const unsigned char *p)
{
    return p[0] + 256u * p[1];
}
static void put16_271(unsigned char *p, unsigned n)
{
    p[0] = n;
    p[1] = n >> 8;
}
static int compare271(const unsigned char *a, const unsigned char *b, int n)
{
    for (int i = 0; i < n; i++)
        if (a[i] != b[i])
            return (int)a[i] - b[i];
    return 0;
}
static int same_image271(Dbt270 a, Dbt270 b)
{
    return a.size == b.size && !compare271(a.data, b.data, a.size);
}
typedef struct
{
    const unsigned char *dbf;
    int rows, stride, hdr, live, count;
    const unsigned char *flags;
} Layout271;
static Layout271 layout271(const unsigned char *b, const unsigned char *flags)
{
    int hdr = word271(b + 8);
    Layout271 l = {b, (int)le242(b + 4), (int)word271(b + 10), hdr, 0, (hdr - 33) / 32, flags};
    for (int i = 0; i < l.rows; i++)
        l.live += b[hdr + l.stride * i] == ' ';
    return l;
}
typedef struct
{
    int mdx, numeric, type, offset, width, len, item, cap, bytes;
    char field[11], expr[64];
} Key271;
static void key_spec271(Key271 *k, const Layout271 *l, int field, int mdx)
{
    const unsigned char *f = l->dbf + 32 + 32 * field;
    k->mdx = mdx;
    k->bytes = mdx ? 1024 : 512;
    k->type = f[11];
    k->numeric = f[11] == 'N' || f[11] == 'F';
    k->width = f[16];
    k->offset = 1;
    for (int i = 0; i < field; i++)
        k->offset += l->dbf[48 + 32 * i];
    copy(k->field, sizeof k->field, (const char *)f);
    k->len = k->numeric ? (mdx ? 12 : 8) : k->width;
    const char *prefix = k->type == 'D' ? "DTOS(" : k->type == 'L' ? "IIF(" : "";
    copy(k->expr, sizeof k->expr, prefix);
    append(k->expr, sizeof k->expr, k->field);
    if (*prefix)
        append(k->expr, sizeof k->expr, k->type == 'D' ? ")" : ",'T','F')");
    k->item = ((k->len + 3) & ~3) + (mdx ? 4 : 8);
    k->cap = (k->bytes - (mdx ? 12 : 8)) / k->item;
}
/* Convert up to 20 decimal digits to IEEE binary64 without depending
 * on floating-point CRT helpers in the freestanding i386 PE. */
static void binary_key271(unsigned char *outKey, unsigned char *digits, int n, int point, int neg)
{
    /* Common integer keys, including ID columns with decimal zeroes. */
    if (point >= n && point <= 9)
    {
        unsigned value = 0;
        for (int i = 0; i < point; i++)
            value = value * 10 + (i < n ? digits[i] : 0);
        unsigned exponent = 1023 + 31;
        while (!(value & 0x80000000u))
        {
            value <<= 1;
            exponent--;
        }
        put32_270(outKey, value << 21);
        put32_270(outKey + 4, ((unsigned)neg << 31) | (exponent << 20) |
                                ((value >> 11) & 0xfffffu));
        return;
    }
    unsigned char a[96] = {0};
    for (int i = 0; i < n; i++)
        a[25 - point + i] = digits[i];
    int exp = 0;
    for (;;)
    {
        int big = a[24] >= 2;
        for (int i = 0; i < 24; i++)
            big |= a[i];
        if (!big)
            break;
        int carry = 0;
        for (int i = 0; i < 96; i++)
        {
            int v = a[i] + carry * 10;
            a[i] = v / 2;
            carry = v & 1;
        }
        exp++;
    }
    unsigned hi = 0, lo = 0;
    for (int bit = -1; bit <= 52;)
    {
        if (bit < 0 && a[24])
        {
            a[24] = 0;
            bit = 0;
        }
        if (bit < 0)
            exp--;
        int carry = 0;
        for (int j = 95; j >= 24; j--)
        {
            int v = 2 * a[j] + carry;
            a[j] = v % 10;
            carry = v / 10;
        }
        if (bit < 0)
            continue;
        if (bit == 52)
        {
            int sticky = lo & 1;
            for (int j = 25; j < 96; j++)
                sticky |= a[j];
            if (a[24] && sticky && !++lo)
                hi++;
            break;
        }
        hi = (hi << 1) | (lo >> 31);
        lo = (lo << 1) | a[24];
        a[24] = 0;
        bit++;
    }
    put32_270(outKey, lo);
    put32_270(outKey + 4, ((unsigned)neg << 31) | (((unsigned)(exp + 1023) << 20) + hi));
}
static int numeric_key271(const Key271 *k, const unsigned char *s, unsigned char *q)
{
    unsigned char digits[20];
    int n = 0, dot = -1, neg = 0, i = 0;
    while (i < k->width && s[i] == ' ')
        i++;
    int empty = i == k->width;
    if (i < k->width && (s[i] == '+' || s[i] == '-'))
        neg = s[i++] == '-';
    for (; i < k->width; i++)
    {
        if (s[i] == '.' && dot < 0)
            dot = n;
        else if (s[i] >= '0' && s[i] <= '9')
            digits[n++] = s[i] - '0';
        else
            return 0;
    }
    if (!n && !empty)
        return 0;
    if (dot < 0)
        dot = n;
    int start = 0;
    while (start < n && !digits[start])
        start++;
    while (n > start && !digits[n - 1])
        n--;
    if (k->mdx)
    {
        q[0] = n == start ? 52 : 52 + dot - start;
        q[1] = 1 | ((n - start) << 2) | (neg && n != start ? 128 : 0);
        for (int j = 0; j < n - start; j++)
            q[2 + j / 2] |= digits[j + start] << (j & 1 ? 0 : 4);
    }
    else if (n != start)
        binary_key271(q, digits + start, n - start, dot - start, neg);
    return 1;
}
static int key_cmp271(const Key271 *k, const unsigned char *a, const unsigned char *b)
{
    if (!k->numeric)
        return compare271(a, b, k->len);
    int negA = a[k->mdx ? 1 : 7] >> 7, negB = b[k->mdx ? 1 : 7] >> 7;
    if (negA != negB)
        return negB - negA;
    int diff = 0;
    if (k->mdx)
    {
        int zeroA = a[1] == 1, zeroB = b[1] == 1;
        diff = zeroB - zeroA;
        if (!diff)
            diff = (int)a[0] - b[0];
        if (!diff)
            diff = compare271(a + 2, b + 2, 10);
    }
    else
        for (int i = 7; i >= 0 && !diff; i--)
            diff = (int)a[i] - b[i];
    return negA ? -diff : diff;
}
static int sorted_keys271(const Layout271 *l, const Key271 *k, unsigned char *keys,
                          int *orderRows, int *scratch)
{
    int countRows = 0;
    for (int i = 0; i < l->rows; i++)
    {
        const unsigned char *r = l->dbf + l->hdr + i * l->stride;
        if (*r != ' ')
            continue;
        const unsigned char *s = r + k->offset;
        unsigned char *q = keys + i * k->len;
        if (k->numeric)
        {
            if (!numeric_key271(k, s, q))
                return 0;
        }
        else if (k->type == 'L')
            q[0] = pp_upper218(s[0]) == 'T' || pp_upper218(s[0]) == 'Y' ? 'T' : 'F';
        else
            bytes242(q, s, k->len);
        orderRows[countRows++] = i;
    }
    /* A stable merge keeps equal keys in physical record order. */
    for (int width = 1; width < countRows; width *= 2)
    {
        for (int a = 0; a < countRows; a += 2 * width)
        {
            int mid = limit(a + width, 0, countRows), end = limit(mid + width, 0, countRows);
            int i = a, j = mid;
            for (int v = a; v < end; v++)
            {
                int left = j == end || (i < mid && key_cmp271(k, keys + orderRows[i] * k->len,
                                                             keys + orderRows[j] * k->len) <= 0);
                scratch[v] = left ? orderRows[i++] : orderRows[j++];
            }
        }
        for (int i = 0; i < countRows; i++)
            orderRows[i] = scratch[i];
    }
    return 1;
}
static int nodes271(int n, int cap)
{
    int countNodes = n ? (n + cap - 1) / cap : 1, total = countNodes;
    while (countNodes > 1)
    {
        countNodes = (countNodes + cap) / (cap + 1);
        total += countNodes;
    }
    return total;
}
/* scratch stores the final record in each subtree. The previous level is
 * consumed from left to right, so the array can be reduced in place. */
static int tree271(unsigned char *file, int *cursor, const Layout271 *l, const Key271 *k)
{
    int count = l->live ? l->live : 1;
    int *rows = do_alloc248(2 * count * sizeof(int));
    unsigned char *keys = do_alloc248((l->rows + 1) * k->len);
    if (!rows || !keys || !sorted_keys271(l, k, keys, rows, rows + count))
    {
        if (keys) do_free248(keys);
        if (rows) do_free248(rows);
        return 0;
    }
    int *endRow = rows + count, n = l->live, prev = 0;
    int step = k->bytes / 512, root;
    for (;;)
    {
        int fan = k->cap + !!prev;
        int pages = n ? (n + fan - 1) / fan : 1;
        root = *cursor / 512;
        int at = 0;
        for (int i = 0; i < pages; i++)
        {
            int take = n / pages + (i < n % pages), entries = take - !!prev;
            unsigned char *node = file + *cursor;
            *cursor += k->bytes;
            put32_270(node, entries);
            unsigned char *item = node + (k->mdx ? 8 : 4);
            for (int j = 0; j < entries; j++, item += k->item)
            {
                int row = prev ? endRow[at + j] : rows[at + j];
                if (prev)
                    put32_270(item, prev + (at + j) * step);
                else
                    put32_270(item + (k->mdx ? 0 : 4), row + 1);
                bytes242(item + (k->mdx ? 4 : 8), keys + row * k->len, k->len);
            }
            at += take;
            if (prev)
                put32_270(item, prev + (at - 1) * step);
            if (take)
                endRow[i] = prev ? endRow[at - 1] : rows[at - 1];
        }
        if (pages == 1)
            break;
        n = pages;
        prev = root;
    }
    do_free248(rows);
    do_free248(keys);
    return root;
}
static void thread271(unsigned char *file, int tag)
{
    if (!tag)
        return;
    unsigned char *entry = file + 544 + tag * 32;
    int parent = 0;
    for (;;)
    {
        unsigned char *p = file + 544 + parent * 32;
        int offset = compare271(entry + 4, p + 4, 11) < 0 ? 16 : 17;
        if (!p[offset])
        {
            p[offset] = tag + 1;
            entry[18] = parent + 1;
            return;
        }
        parent = p[offset] - 1;
    }
}
static int build_index271(const Layout271 *l, const char *path, int mdx, Dbt270 *dest)
{
    int mask = mdx ? MDX271 : NDX271, tags = 0, size = mdx ? 2048 : 512;
    Key271 k;
    for (int i = 0; i < l->count; i++)
    {
        if (!(l->flags[i] & mask))
            continue;
        key_spec271(&k, l, i, mdx);
        if (k.type == 'M' || k.len > 100 || ++tags > (mdx ? TAGS271 : 1))
        {
            status("Index: use C (max 100), N, F, D or L. Limit: 47 MDX tags and one NDX.");
            return 0;
        }
        size += (nodes271(l->live, k.cap) + mdx) * k.bytes;
        if (size > IX_LIMIT271)
        {
            status("Index would exceed 16 MiB.");
            return 0;
        }
    }
    if (!tags)
        return 1;
    unsigned char *file = do_alloc248(size);
    if (!file)
    {
        status("Not enough memory to build index.");
        return 0;
    }
    int cursor = mdx ? 2048 : 512, tag = 0;
    if (mdx)
    {
        file[0] = 2;
        bytes242(file + 1, l->dbf + 1, 3);
        bytes242(file + 44, l->dbf + 1, 3);
        const char *base = leaf241(path);
        for (int i = 0; i < 8 && base[i] != ' '; i++)
            file[4 + i] = base[i];
        put16_271(file + 20, 2);
        put16_271(file + 22, 1024);
        file[24] = 1;
        file[25] = 48;
        file[26] = 32;
        file[28] = tags;
        file[31] = 27;
        put32_270(file + 32, size / 512);
        file[48] = 25;
        file[52] = 1;
    }
    for (int i = 0; i < l->count; i++)
    {
        if (!(l->flags[i] & mask))
            continue;
        key_spec271(&k, l, i, mdx);
        unsigned char *h = file;
        if (mdx)
        {
            h = file + cursor;
            unsigned char *t = file + 544 + tag * 32;
            put32_270(t, cursor / 512);
            copy((char *)t + 4, 11, k.field);
            t[15] = h[8] = equal(k.expr, k.field) ? 16 : 0;
            t[19] = 2;
            t[20] = h[9] = k.numeric ? 'N' : 'C';
            thread271(file, tag++);
            cursor += 1024;
            int leaves = l->live ? (l->live + k.cap - 1) / k.cap : 1;
            h[11] = 27;
            h[20] = 2;
            h[246] = l->live != 0;
            put32_270(h + 248, cursor / 512);
            put32_270(h + 252, cursor / 512 + 2 * (leaves - 1));
            bytes242(h + 257, l->dbf + 1, 3);
        }
        else
            put16_271(h + 16, k.numeric);
        put16_271(h + 12, k.len);
        put16_271(h + 14, k.cap);
        put16_271(h + 18, k.item);
        copy((char *)h + 24, 101, k.expr);
        int start = cursor, root = tree271(file, &cursor, l, &k);
        if (!root)
        {
            do_free248(file);
            status("Cannot build index. Check numeric field values and available memory.");
            return 0;
        }
        put32_270(h, root);
        put32_270(h + 4, mdx ? (cursor - start) / 512 : size / 512);
    }
    *dest = (Dbt270){file, size};
    return 1;
}
static int prepare_indexes271(DbFile242 *d, const char *path, int schema)
{
    int fields = schema ? table.count : d->count;
    bytes242(nextIndex271, schema ? table.indexes : d->indexes, fields);
    staged242[28] = 0;
    for (int i = 0; i < fields; i++)
    {
        staged242[63 + i * 32] = nextIndex271[i] & MDX271;
        staged242[28] |= nextIndex271[i] & MDX271;
    }
    Layout271 l = layout271(staged242, nextIndex271);
    return build_index271(&l, path, 1, nextFiles271) &&
           build_index271(&l, path, 0, nextFiles271 + 1);
}
/* Only manage layouts whose complete contents can be reproduced. Never
 * overwrite foreign expressions, collations, filters, or stale trees. */
static int load_indexes271(DbFile242 *d, const char *path)
{
    Layout271 l = layout271(d->bytes, d->indexes);
    int tags = 0;
    for (int i = 0; i < d->count; i++)
        tags += d->indexes[i] & MDX271;
    if (!!tags != d->bytes[28] || tags > TAGS271)
    {
        status("Invalid or unsupported MDX field flags.");
        return 0;
    }
    for (int j = 0; j < 2; j++)
    {
        char file[PATH241], full[128];
        sibling271(file, path, j ? "NDX" : "MDX");
        if (!j && !tags)
            continue;
        if (j && (!d->local || fat_call(R54_OPEN, file, 0, 0, 0) < 0))
            continue;
        if (d->local)
            path_text241(full, sizeof full, file);
        else
            copy(full, sizeof full, "D:/WIN32/PROJECT/TABLE1.MDX");
        Dbt270 *ix = d->ix + j;
        unsigned n;
        if (!pp_read_path266('C', 0, full, IX_LIMIT271, &ix->data, &n) || n < 512)
            goto invalid;
        ix->size = n;
        if (j)
        {
            int found = 0;
            for (int i = 0; i < l.count; i++)
            {
                Key271 k;
                key_spec271(&k, &l, i, 0);
                if (!compare271(ix->data + 24, (const unsigned char *)k.expr, length(k.expr) + 1))
                {
                    d->indexes[i] |= NDX271;
                    found = 1;
                    break;
                }
            }
            if (!found)
                goto invalid;
        }
        Dbt270 check = {0};
        if (!build_index271(&l, path, !j, &check))
            return 0;
        int match = same_image271(*ix, check);
        release_dbt270(&check);
        if (match)
            continue;
invalid:
        status(j ? "Missing, stale or unsupported NDX. Files unchanged."
                 : "Missing, stale or unsupported MDX. Files unchanged.");
        return 0;
    }
    return 1;
}
/* Read the validated tree in key order. No sorting inside the viewer. */
static void clear_order271(void)
{
    if (viewer.sequence)
        do_free248(viewer.sequence);
    viewer.sequence = 0;
    viewer.order = 0;
}
static int walk271(const Dbt270 *ix, int mdx, int item, unsigned page, int depth, int *pos)
{
    int span = mdx ? 1024 : 512;
    if (!page || depth > 24 || page > (unsigned)(ix->size - span) / 512)
        return 0;
    const unsigned char *p = ix->data + page * 512;
    unsigned count = le242(p);
    if (!item || count > (unsigned)(span - (mdx ? 12 : 8)) / item)
        return 0;
    p += mdx ? 8 : 4;
    int branch = le242(p + (mdx ? count * item : 0)) != 0;
    for (unsigned j = 0; j < count + branch; j++)
    {
        const unsigned char *entry = p + j * item;
        if (branch)
        {
            if (!walk271(ix, mdx, item, le242(entry), depth + 1, pos))
                return 0;
        }
        else
        {
            unsigned rec = le242(entry + (mdx ? 0 : 4));
            if (!rec || rec > (unsigned)db242.total || *pos >= db242.live)
                return 0;
            viewer.sequence[(*pos)++] = (int)rec - 1;
        }
    }
    return 1;
}
static int order_count271(void)
{
    return (db242.ix[0].size ? db242.ix[0].data[28] : 0) + !!db242.ix[1].size;
}
static const unsigned char *order_header271(int order, int *mdx)
{
    const unsigned char *m = db242.ix[0].data;
    *mdx = m && order <= m[28];
    return *mdx ? m + 512 * le242(m + 544 + 32 * (order - 1)) : db242.ix[1].data;
}
static void set_order271(int order)
{
    clear_order271();
    if (order < 1 || order > order_count271())
        return;
    int mdx, pos = 0;
    const unsigned char *h = order_header271(order, &mdx);
    viewer.sequence = do_alloc248((db242.live + 1) * sizeof(int));
    if (!viewer.sequence || !walk271(&db242.ix[!mdx], mdx, word271(h + 18), le242(h), 0, &pos)
        || pos != db242.live)
    {
        clear_order271();
        status("Index unavailable. Using physical order.");
        return;
    }
    viewer.order = order;
}
