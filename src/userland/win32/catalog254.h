/* Singular GNU gettext messages. All offsets are checked before use.
 * The MO mapping lives in this Ring-3 process; no files or URLs are followed
 * when resolving an HTML link or an image. */
typedef struct
{
    byte247 *bytes;
    unsigned size, count, ids, values;
    int swapped, compressed;
} Catalog254;
static Catalog254 book;
static char source254[112];
static const char *notice254;
static unsigned word254(const Catalog254 *m, unsigned i)
{
    const byte247 *p = m->bytes + i;
    if (m->swapped)
        return (unsigned)p[0] << 24 | (unsigned)p[1] << 16 | (unsigned)p[2] << 8 | p[3];
    return le32pic(p);
}
static const char *entry254(const Catalog254 *m, unsigned i, int value)
{
    unsigned slot = (value ? m->values : m->ids) + 8 * i;
    unsigned n = word254(m, slot), off = word254(m, slot + 4);
    if (off >= m->size || n >= m->size - off || m->bytes[off + n])
        return 0;
    return (const char *)m->bytes + off;
}
static int cmp254(const char *a, const char *b)
{
    while (*a && *a == *b)
    {
        a++;
        b++;
    }
    return (unsigned char)*a - (unsigned char)*b;
}
static int prefix257(const char *value, const char *prefix)
{
    while (*prefix)
        if (*value++ != *prefix++)
            return 0;
    return 1;
}
static int parse254(Catalog254 *m, byte247 *p, unsigned n)
{
    if (n < 28 || n > FILE_MAX247)
        return 0;
    *m = (Catalog254){p, n, 0, 0, 0, le32pic(p) == 0xde120495u, 0};
    if (word254(m, 0) != 0x950412deu || word254(m, 4) >> 16 > 1)
        return 0;
    m->count = word254(m, 8);
    m->ids = word254(m, 12);
    m->values = word254(m, 16);
    if (!m->count || m->count > 16384 || m->count > n / 8 || m->ids > n - 8 * m->count ||
        m->values > n - 8 * m->count)
        return 0;
    unsigned remaining = FILE_MAX247;
    const char *prev = 0;
    for (unsigned i = 0; i < m->count; i++)
    {
        const char *id = entry254(m, i, 0);
        if (!id || !entry254(m, i, 1) || word254(m, m->ids + 8 * i) > 4096 ||
            (prev && cmp254(prev, id) >= 0))
            return 0;
        unsigned size = word254(m, m->ids + 8 * i) + word254(m, m->values + 8 * i);
        if (size > remaining)
            return 0;
        remaining -= size;
        for (int field = 0; field < 2; ++field)
        {
            unsigned len = word254(m, (field ? m->values : m->ids) + 8 * i);
            const char *s = entry254(m, i, field);
            for (unsigned j = 0; j < len; ++j)
                if (!s[j])
                    return 0;
        }
        if (!*id)
            m->compressed = prefix257(entry254(m, i, 1), "X-ReactOS-DE-Help: Z1\n");
        prev = id;
    }
    return 1;
}
static int find254(const Catalog254 *m, const char *id)
{
    int l = 0, r = (int)m->count;
    while (l < r)
    {
        int i = (l + r) / 2;
        int d = cmp254(id, entry254(m, i, 0));
        if (!d)
            return i;
        if (d > 0)
            l = i + 1;
        else
            r = i;
    }
    return -1;
}
/* A catalog stores "<internal>{title}". Only the internal name belongs
 * in links. The sorted MO table also supports an O(log n) prefix search. */
static char probe258[4097];
static int named258(const Catalog254 *m, const char *name, const char *title)
{
    unsigned n = length(name);
    if (!n || n > 4096)
        return -1;
    if (n <= 4094)
    {
        probe258[0] = '<';
        memcpy(probe258 + 1, name, n);
        probe258[n + 1] = '>';
        if (title && n + 4 + length(title) <= 4096)
        {
            probe258[n + 2] = '{';
            copy(probe258 + n + 3, 4097 - n - 3, title);
            append(probe258, sizeof probe258, "}");
            int exact = find254(m, probe258);
            if (exact >= 0)
                return exact;
        }
        probe258[n + 2] = 0;
        int lo = 0, hi = m->count;
        while (lo < hi)
        {
            int mid = (lo + hi) / 2;
            if (cmp254(entry254(m, mid, 0), probe258) < 0)
                lo = mid + 1;
            else
                hi = mid;
        }
        if (lo < (int)m->count)
        {
            const char *key = entry254(m, lo, 0);
            if (prefix257(key, probe258) && (!key[n + 2] || key[n + 2] == '{'))
                return lo;
        }
    }
    return find254(m, name);
}
static int home258(const Catalog254 *m)
{
    int id = named258(m, "index", 0);
    if (id < 0)
        id = named258(m, "index.html", 0);
    return id < 0 ? named258(m, "/index.html", 0) : id;
}
static int target258(const char *name, const char *title)
{
    int id = named258(&book, name, title);
    return id < 0 && !cmp254(name, "index") ? home258(&book) : id;
}
static const char *internal258(const char *key)
{
    if (*key != '<')
        return key;
    unsigned n = 0;
    while (key[n + 1] && key[n + 1] != '>')
        n++;
    if (key[n + 1] != '>')
        return key;
    memcpy(probe258, key + 1, n);
    probe258[n] = 0;
    return probe258;
}
static const char *title258(const char *key)
{
    if (*key == '<')
    {
        const char *p = key + 1;
        while (*p && *p != '>')
            p++;
        if (p[0] == '>' && p[1] == '{')
        {
            unsigned n = length(p + 2);
            if (n > 1 && p[n + 1] == '}')
            {
                memcpy(probe258, p + 2, n - 1);
                probe258[n - 1] = 0;
                return probe258;
            }
        }
    }
    return internal258(key);
}

static const char *topic254(int i)
{
    return entry254(&book, (unsigned)i, 1);
}
static const char *id254(int i)
{
    return entry254(&book, (unsigned)i, 0);
}
static int upper254(int c)
{
    return c >= 'a' && c <= 'z' ? c - 32 : c;
}
static int readBook254(const char *name, byte247 *dst)
{
    if (!*name || name[1] != ':' || (name[2] != '/' && name[2] != '\\'))
        return -1;
    if (upper254(*name) == 'D')
    {
        rede_cd56 r = {0};
        r.version = REDE54_ABI;
        r.op = R56_READ;
        copy(r.path, sizeof r.path, name);
        r.path[0] = 'D';
        unsigned size = 0;
        do
        {
            r.buffer = (uint32_t)(uintptr_t)(dst + r.offset);
            r.length = REDE54_IO;
            if (RedeCdRead(&r) || r.size > FILE_MAX247 || !r.result || r.result > REDE54_IO ||
                (size && r.size != size) || r.result > r.size - r.offset)
                return -1;
            size = r.size;
            r.offset += r.result;
        } while (r.offset < size);
        return (int)size;
    }
    if (upper254(*name) != 'C')
        return -1;
    rede_request54 r = {0};
    unsigned j = 0;
    for (const char *p = name + 3; *p;)
    {
        if (j + 12 >= sizeof r.path)
            return -1;
        memset(r.path + j, ' ', 11);
        int n = 0, ext = 0;
        while (*p && *p != '/' && *p != '\\')
        {
            int c = upper254(*p++);
            if (c == '.' && !ext && n)
            {
                n = 8;
                ext = 1;
                continue;
            }
            if (!legal241(c) || n >= (ext ? 11 : 8))
                return -1;
            r.path[j + n++] = c;
        }
        if (!n || (ext && n == 8))
            return -1;
        j += 11;
        if (*p)
        {
            r.path[j++] = '/';
            p++;
        }
    }
    if (!j)
        return -1;
    if (fat_call(R54_DIR, "", 0, 0, 0) < 0)
        fat_call(R54_MOUNT, "", 0, 0, 0);
    r.version = REDE54_ABI;
    r.op = R54_FETCH250;
    r.length = FILE_MAX247;
    r.buffer = (uint32_t)(uintptr_t)dst;
    if (RedeFsCall(&r) || r.result > FILE_MAX247)
        return -1;
    return (int)r.result;
}
static int openBook254(const char *path)
{
    Catalog254 m;
    byte247 *bytes = ALLOC247(FILE_MAX247);
    if (!bytes)
    {
        notice254 = "Out of memory";
        return -1;
    }
    int n = readBook254(path, bytes);
    int index = -1;
    if (n < 0)
        notice254 = "Cannot read catalog. Use C:/NAME.MO or D:/WIN32/HELP/HELP.MO";
    else if (!parse254(&m, bytes, n))
        notice254 = "Invalid or unsupported MO catalog";
    else if ((index = home258(&m)) < 0)
        notice254 = "Missing msgid: index";
    if (index < 0)
    {
        FREE247(bytes);
        return -1;
    }
    if (book.bytes)
        FREE247(book.bytes);
    book = m;
    if (path != source254)
        copy(source254, sizeof source254, path);
    notice254 = 0;
    return index;
}
static int space254(int c)
{
    return c == ' ' || c == '\n' || c == '\r' || c == '\t';
}
/* One decoder for both binary images and the Z1 text envelope.
 * Whitespace between quartets is allowed. Check padding and spare bits.
 * No strlen on the result: the decoded bytes can contain any value. */
static byte247 *base64Decode257(const char *s, unsigned *size)
{
    *size = 0;
    unsigned len = length(s);
    if (!len || len > FILE_MAX247)
        return 0;
    byte247 *bytes = ALLOC247(len / 4 * 3 + 3);
    if (!bytes)
        return 0;
    unsigned acc = 0, bits = 0, n = 0, pad = 0, digits = 0;
    for (; *s; ++s)
    {
        int c = *s;
        if (space254(c))
            continue;
        if (c == '=')
        {
            if (++pad > 2)
                goto bad;
            continue;
        }
        int v = c >= 'A' && c <= 'Z'   ? c - 'A'
                : c >= 'a' && c <= 'z' ? c - 'a' + 26
                : c >= '0' && c <= '9' ? c - '0' + 52
                : c == '+'             ? 62
                : c == '/'             ? 63
                                       : -1;
        if (v < 0 || pad)
            goto bad;
        ++digits;
        acc = (acc << 6) | (unsigned)v;
        bits += 6;
        if (bits >= 8)
        {
            bits -= 8;
            bytes[n++] = (byte247)(acc >> bits);
        }
    }
    if (!n || ((digits + pad) & 3) || bits != pad * 2 || (acc & ((1u << bits) - 1)))
        goto bad;
    *size = n;
    return bytes;
bad:
    FREE247(bytes);
    return 0;
}

static unsigned bigEndian257(const byte247 *p)
{
    return ((unsigned)p[0] << 24) | ((unsigned)p[1] << 16) | ((unsigned)p[2] << 8) | p[3];
}

/* Z1: Base64(uint32_be(UTF-8 length) + zlib stream). Only expand the
 * current page. The PNG inflater does not check the Adler-32 trailer. */
static char *inflateText257(const char *encoded)
{
    unsigned n;
    byte247 *raw = base64Decode257(encoded, &n);
    if (!raw)
        return 0;
    char *text = 0;
    if (n >= 12)
    {
        unsigned len = bigEndian257(raw);
        if (len <= 131072)
        {
            text = ALLOC247(len + 1);
            if (text)
            {
                int got = stbi_zlib_decode_buffer(text, (int)len, (const char *)raw + 4, (int)n - 4);
                unsigned a = 1, b = 0;
                for (int i = 0; i < got; ++i)
                {
                    if (!text[i])
                    {
                        got = -1;
                        break;
                    }
                    a += (byte247)text[i];
                    if (a >= 65521)
                        a -= 65521;
                    b += a;
                    if (b >= 65521)
                        b -= 65521;
                }
                if (got != (int)len || ((b << 16) | a) != bigEndian257(raw + n - 4))
                {
                    FREE247(text);
                    text = 0;
                }
                else
                    text[len] = 0;
            }
        }
    }
    FREE247(raw);
    return text;
}

static unsigned *picture254(int id, int *w, int *h)
{
    if (id < 0)
        return 0;
    unsigned n;
    byte247 *bytes = base64Decode257(topic254(id), &n);
    if (!bytes)
        return 0;
    unsigned *img = decode247(bytes, n, w, h);
    FREE247(bytes);
    return img;
}
