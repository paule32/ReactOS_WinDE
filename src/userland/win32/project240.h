/* The bundled project is read-only. Same-name FAT files override its fixtures. */
#include "../shell32/abi.h"
static const char *const files[] = {"form1.wfm",   "program1.prg", "table1.dbf", "query1.qry",
                                    "report1.rep", "graphic1.bmp", "readme.txt"};
static const char *const fatnames[] = {"FORM1   WFM", "PROGRAM1PRG", "TABLE1  DBF", "QUERY1  QRY",
                                       "REPORT1 REP", "GRAPHIC1BMP", "README  TXT"};
static void copy(char *d, unsigned size, const char *s)
{
    while (size > 1 && *s)
    {
        *d++ = *s++;
        --size;
    }
    *d = 0;
}
static unsigned length(const char *s)
{
    unsigned i = 0;
    while (s[i])
        ++i;
    return i;
}
static void append(char *d, unsigned size, const char *s)
{
    unsigned n = length(d);
    if (n < size)
        copy(d + n, size - n, s);
}
static void digits(char *s, unsigned n)
{
    if (n >= 10)
    {
        digits(s, n / 10);
        s += length(s);
    }
    s[0] = '0' + n % 10;
    s[1] = 0;
}
static int equal(const char *a, const char *b)
{
    while (*a && *a == *b)
    {
        a++;
        b++;
    }
    return *a == *b;
}
static int limit(int x, int a, int b)
{
    return x < a ? a : x > b ? b : x;
}
static int fat_call(unsigned op, const char *path, unsigned off, void *buf, unsigned n)
{
    rede_request54 r = {0};
    r.version = REDE54_ABI;
    r.op = op;
    if(op==R54_MOUNT)r.flags=REDE290_MOUNT_REUSE;
    r.offset = off;
    r.length = n;
    r.buffer = (uint32_t)(uintptr_t)buf;
    copy(r.path, sizeof r.path, path);
    if (RedeFsCall(&r))
        return -1;
    if (op == R54_OPEN)
        return r.size > 0x7fffffffu ? 0x7fffffff : (int)r.size;
    if (op == R54_MOUNT)
        return (int)r.writable;
    if ((op == R54_READ || op == R54_EXTEND) && r.result != n)
        return -1;
    return 0;
}
enum
{
    PATH241 = 96
};
static const char *const extension241[] = {"WFM", "PRG", "DBF", "QRY", "REP", "BMP", "TXT", "PRJ"};
static int legal241(unsigned c)
{
    return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
}
static const char *leaf241(const char *p)
{
    const char *name = p;
    while (*p)
        if (*p++ == '/')
            name = p;
    return name;
}
static void short241(char *name, const char *path)
{
    const char *p = leaf241(path);
    unsigned i = 0;
    for (; i < 8 && p[i] && p[i] != ' '; i++)
        name[i] = p[i];
    if (p[0] && p[8] && p[8] != ' ')
    {
        name[i++] = '.';
        for (unsigned j = 8; j < 11 && p[j] && p[j] != ' '; j++)
            name[i++] = p[j];
    }
    name[i] = 0;
}
static void path_text241(char *s, unsigned size, const char *path)
{
    copy(s, size, "C:/");
    while (*path)
    {
        char part[12], name[13];
        copy(part, sizeof part, path);
        short241(name, part);
        append(s, size, name);
        path += 11;
        if (!*path)
            break;
        append(s, size, "/");
        path++;
    }
}
static int valid241(unsigned cat, const char *path)
{
    unsigned n = length(path);
    if (cat >= 8 || n >= PATH241 || n % 12 != 11)
        return 0;
    for (unsigned i = 0; i < n; i += 12)
    {
        if (!legal241(path[i]))
            return 0;
        for (unsigned j = 0; j < 11; j++)
        {
            char c = path[i + j];
            if (c != ' ' && (!legal241(c) || (j && j != 8 && path[i + j - 1] == ' ')))
                return 0;
        }
        if (i + 11 < n && path[i + 11] != '/')
            return 0;
    }
    const char *ext = path + n - 3;
    if (cat == 5 &&
        (equal(ext, "ICO") || equal(ext, "JPG") || equal(ext, "GIF") || equal(ext, "PNG")))
        return 1;
    return equal(ext, extension241[cat]);
}
static int read_data241(unsigned id, const char *path, unsigned char *data, unsigned cap,
                        int *local, int prefix)
{
    if (!valid241(id, path))
        return -1;
    int size = fat_call(R54_MOUNT, "", 0, 0, 0) < 0 ? -1 : fat_call(R54_OPEN, path, 0, 0, 0);
    *local = size >= 0;
    rede_cd56 r = {0};
    r.version = REDE54_ABI;
    if (!*local)
    {
        if (!equal(path, fatnames[id]))
            return -1;
        copy(r.path, sizeof r.path, "D:/WIN32/PROJECT/");
        append(r.path, sizeof r.path, files[id]);
        for (unsigned i = 0; r.path[i]; i++)
            if (r.path[i] >= 'a' && r.path[i] <= 'z')
                r.path[i] -= 32;
        r.op = R56_STAT;
        if (RedeCdStat(&r) || r.size > cap)
            return -1;
        size = (int)r.size;
    }
    if (prefix && size > (int)cap)
        size = (int)cap;
    if (size < 0 || (unsigned)size > cap)
        return -1;
    if (!data)
        return size;
    if (*local && !prefix && size)
    {
        rede_request54 q = {.version = REDE54_ABI, .op = R54_FETCH250, .length = size,
                            .buffer = (uint32_t)(uintptr_t)data};
        copy(q.path, sizeof q.path, path);
        if (RedeFsCall(&q) || q.result != (unsigned)size)
            return -1;
        return size;
    }
    for (unsigned off = 0; off < (unsigned)size;)
    {
#ifdef REDE_DBASEW262
        extern int db_break263(void);
        if (!(off & 65535u) && db_break263()) return -1;
#endif
        unsigned n = size - off;
        if (n > REDE54_IO)
            n = REDE54_IO;
        if (*local)
        {
            if (fat_call(R54_READ, path, off, data + off, n))
                return -1;
        }
        else
        {
            r.op = R56_READ;
            r.offset = off;
            r.length = n;
            r.buffer = (uint32_t)(uintptr_t)(data + off);
            if (RedeCdRead(&r) || r.result != n)
                return -1;
        }
        off += n;
    }
    return size;
}
static int read_named241(unsigned id, const char *path, unsigned char *data, unsigned cap,
                         int *local)
{
    return read_data241(id, path, data, cap, local, 0);
}
