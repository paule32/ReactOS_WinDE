#include "share.h"
static share122_config config122;
static char ini122[SHARE122_CAP];
/* Stage 122: cooperative multi-client FTP. All state is per session except
 * credentials, listener set and exported root. The private network ABI tags
 * TCP handles with their owning adapter; selection never changes mid-stream. */
#define FTP117_CLIENTS FTP129_SLOTS
#define FTP117_ADAPTERS 2u
#define FTP117_IDLE 30000u
/* The kernel timer_ticks clock runs at 100 Hz. */
#define FTP117_DATA_IDLE ((config122.data_timeout?config122.data_timeout:FTP129_TIMEOUT_DEFAULT)*100u)
#define FTP117_TAG(i) (((uint32_t)(i)+1u)<<16)
#define FTP_UPLOAD_READS 16u
#define FTP_UPLOAD_BLOCK REDE298_IO
enum
{
    FTP117_LIST = 1,
    FTP117_RETR,
    FTP117_STOR
};
enum
{
    BIND117_SELECTED = 0,
    BIND117_ALL,
    BIND117_IP
};
enum
{
    MLS128_TYPE = 1,
    MLS128_SIZE = 2,
    MLS128_PERM = 4,
    MLS128_ALL = 7
};
typedef struct
{
    int ctrl, passive, data, auth, username, binary, epsv_only, transfer, closing, quit;
    int detailed, upload_created, overwrite, list_writable, upload_eof;
    unsigned upload_job, upload_create_tries;
    unsigned mls_facts;
    uint32_t peer, local_ip, adapter, passport, deadline, offset, total;
    unsigned queued, used, rxn, rxi, pending, failures, upload_pending;
    char home[256], cwd[256], path[256], temp[256], rename_from[256], line[256];
    uint8_t tx[512], rx[512], payload[512];
    uint8_t upload[FTP_UPLOAD_BLOCK];
} ftp117_session;
typedef struct
{
    int handle;
    uint32_t ip;
} ftp117_listener;
static ftp117_session clients[FTP117_CLIENTS], rejects[FTP117_ADAPTERS];
static ftp117_listener listeners[FTP117_ADAPTERS];
static char root[256], public122[256];
static uint32_t port, bind_ip, selected, tick, serial, pasv_ip128;
static int phase, background, bind_mode;
static uint32_t accepted127[FTP117_ADAPTERS], full127, login_ok127, login_bad127, accept_errors127;
static void copy117(char *d, const char *s)
{
    while ((*d++ = *s++))
        ;
}
static int equal117(const char *a, const char *b)
{
    while (*a && *a == *b)
    {
        a++;
        b++;
    }
    return !*a && !*b;
}
static int prefix117(const char *base, const char *p)
{
    while (*base && *base == *p)
    {
        base++;
        p++;
    }
    return !*base && (!*p || *p == '/');
}
static int option117(const char *s, const char *p)
{
    while (*p && up70(*s) == up70(*p))
    {
        s++;
        p++;
    }
    return !*p;
}
static void release117(int *h)
{
    if (*h > 0)
        (void)RedeSocketRelease(*h);
    *h = 0;
}
static void data_reset117(ftp117_session *s)
{
    rede_request54 f;
    if (s->upload_job)
    {
        if (!fs72(R54_FTP_CANCEL370, s->temp, 0, 0, 0, &f) && f.result == FTP_IO_READY370)
            s->upload_created = s->upload_job == R54_FTP_CREATE370 ||
                                s->upload_job == R54_FTP_APPEND370;
    }
    if (s->upload_created)
        (void)fs72(R54_DELETE, s->temp, 0, 0, 0, &f);
    s->upload_created = s->overwrite = 0;
    release117(&s->data);
    release117(&s->passive);
    s->transfer = s->closing = 0;
    s->pending = 0;
    s->upload_pending = s->upload_job = s->upload_create_tries = 0;
    s->upload_eof = 0;
    s->path[0] = s->temp[0] = 0;
}
static void client_reset117(ftp117_session *s)
{
    data_reset117(s);
    release117(&s->ctrl);
    wipe70(s, sizeof *s);
}
static void stop117(void)
{
    for (unsigned i = 0; i < FTP117_CLIENTS; i++)
        client_reset117(&clients[i]);
    for (unsigned i = 0; i < FTP117_ADAPTERS; i++)
    {
        client_reset117(&rejects[i]);
        release117(&listeners[i].handle);
        listeners[i].ip = 0;
    }
    wipe70(&config122, sizeof config122);
    wipe70(ini122, sizeof ini122);
    phase = 0;
    background = 0;
    pasv_ip128 = 0;
    wipe70(accepted127, sizeof accepted127);
    full127 = login_ok127 = login_bad127 = accept_errors127 = 0;
}
static void append117(ftp117_session *s, const char *p)
{
    while (*p && s->queued < sizeof s->tx)
        s->tx[s->queued++] = (uint8_t)*p++;
}
static void answer117(ftp117_session *s, const char *p)
{
    s->queued = 0;
    append117(s, p);
}
static void number117(ftp117_session *s, uint32_t n)
{
    char b[11];
    unsigned i = 0;
    do
    {
        b[i++] = (char)('0' + n % 10);
        n /= 10;
    } while (n);
    while (i && s->queued < sizeof s->tx)
        s->tx[s->queued++] = (uint8_t)b[--i];
}
/* Stage 131: /public is the canonical virtual directory. /000001 is a legacy alias.
 * The physical share parent is never an FTP-visible path. */
static int public_alias122(const char *p)
{
    return eq70(p, "000001") || eq70(p, "PUBLIC");
}
static int path117(const ftp117_session *s, const char *name, char out[256])
{
    unsigned floor, n;
    const char *base = s->home;
    if (*name == '/')
    {
        while (*name == '/')
            name++;
        copy117(out, base);
    }
    else
    {
        copy117(out, s->cwd);
        if (prefix117(public122, out))
            base = public122;
        else if (!prefix117(s->home, out))
            return 0;
    }
    floor = len70(base);
    n = len70(out);
    while (*name)
    {
        while (*name == '/')
            name++;
        if (!*name)
            break;
        char part[13];
        unsigned k = 0;
        while (*name && *name != '/')
        {
            if (k == 12)
                return 0;
            part[k++] = *name++;
        }
        part[k] = 0;
        if (equal117(part, "."))
            continue;
        if (equal117(part, ".."))
        {
            if (n == floor)
            {
                if (base == public122)
                {
                    base = s->home;
                    copy117(out, base);
                    floor = n = len70(base);
                }
                continue;
            }
            n -= 12;
            out[n] = 0;
            continue;
        }
        if (n == floor && base == s->home && public_alias122(part))
        {
            base = public122;
            copy117(out, base);
            floor = n = len70(base);
            continue;
        }
        if (n + 12 >= 256)
            return 0;
        out[n++] = '/';
        if (!pack72(part, out + n))
            return 0;
        n += 11;
    }
    return prefix117(s->home, out) || prefix117(public122, out);
}
static int file117(const ftp117_session *s, const char *name, char out[256])
{
    return *name && path117(s, name, out) && !equal117(s->home, out) && !equal117(public122, out);
}
static int write122(const ftp117_session *s, const char *p)
{
    return prefix117(s->home, p) && !equal117(s->home, p) && !prefix117(public122, p);
}
/* Always return a virtual path, never the physical SHARE directory. */
static void virtual128(const ftp117_session *s, const char *path, char out[256])
{
    int pub = prefix117(public122, path);
    char *p = out;
    *p++ = '/';
    if (pub)
    {
        const char *q = "public";
        while (*q)
            *p++ = *q++;
    }
    const char *q = path + len70(pub ? public122 : s->home);
    while (*q)
    {
        q++;
        if (p != out + 1)
            *p++ = '/';
        p += unpack72(q, p);
        q += 11;
    }
    *p = 0;
}
static void quoted128(ftp117_session *s, const char *path)
{
    char c[2] = {0, 0};
    append117(s, "\"");
    while (*path)
    {
        c[0] = *path++;
        append117(s, c);
        if (c[0] == '"')
            append117(s, c);
    }
    append117(s, "\"");
}
static void pwd117(ftp117_session *s)
{
    char path[256];
    virtual128(s, s->cwd, path);
    answer117(s, "257 ");
    quoted128(s, path);
    append117(s, " is the current directory.\r\n");
}
static int busy117(const ftp117_session *s, const char *p)
{
    for (unsigned i = 0; i < FTP117_CLIENTS; i++)
    {
        ftp117_session *t = &clients[i];
        if (t == s || !t->ctrl || !t->transfer)
            continue;
        if (equal117(p, t->path) || ((t->upload_created || t->upload_job == R54_FTP_CREATE370) && equal117(p, t->temp)))
            return 1;
    }
    return 0;
}
static int dir_busy117(const char *p)
{
    for (unsigned i = 0; i < FTP117_CLIENTS; i++)
    {
        ftp117_session *t = &clients[i];
        if (t->ctrl && (prefix117(p, t->cwd) || (t->transfer && prefix117(p, t->path))))
            return 1;
    }
    return 0;
}
static int rename117(unsigned op, const char *from, const char *to)
{
    rede_request54 f;
    return fs72(op, from, 0, (void *)to, len70(to) + 1, &f);
}
static int select_temp117(ftp117_session *s)
{
    unsigned n = len70(s->path);
    if (n < 12)
        return -1;
    unsigned parent = n - 11; /* includes the final slash */
    for (unsigned i = 0; i < parent; i++)
        s->temp[i] = s->path[i];
    while (s->upload_create_tries < 16)
    {
        s->upload_create_tries++;
        uint32_t v = ++serial;
        s->temp[parent] = 'F';
        s->temp[parent + 1] = 'T';
        for (unsigned j = 0; j < 6; j++)
            s->temp[parent + 2 + j] = "0123456789ABCDEF"[(v >> (20 - j * 4)) & 15];
        s->temp[parent + 8] = 'T';
        s->temp[parent + 9] = 'M';
        s->temp[parent + 10] = 'P';
        s->temp[parent + 11] = 0;
        if (equal117(s->path, s->temp) || busy117(s, s->temp))
            continue;
        return 0;
    }
    s->temp[0] = 0;
    return -1;
}
static int hidden_temp117(const char *dir, const char *name)
{
    unsigned n = len70(dir);
    for (unsigned i = 0; i < FTP117_CLIENTS; i++)
    {
        ftp117_session *s = &clients[i];
        if ((!s->upload_created && s->upload_job != R54_FTP_CREATE370) ||
            len70(s->temp) != n + 12 || !prefix117(dir, s->temp))
            continue;
        unsigned j = 0;
        while (j < 11 && s->temp[n + 1 + j] == name[j])
            j++;
        if (j == 11)
            return 1;
    }
    return 0;
}
/* RFC 3659 facts. FAT ABI only exposes a date, not a UTC timestamp.
 * Do not fabricate a Modify time or advertise MDTM. */
static char *text128(char *p, const char *s)
{
    while (*s)
        *p++ = *s++;
    return p;
}
static char *decimal128(char *p, uint32_t v)
{
    char b[11];
    unsigned n = 0;
    do
    {
        b[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    while (n)
        *p++ = b[--n];
    return p;
}
static const char *const mls_names128[] = {"type", "size", "perm"};
static void feat128(ftp117_session *s)
{
    answer117(s, "211-Features\r\n EPSV\r\n PASV\r\n MLST ");
    for (unsigned i = 0; i < 3; i++)
    {
        append117(s, mls_names128[i]);
        if (s->mls_facts & (1u << i))
            append117(s, "*");
        append117(s, ";");
    }
    append117(s, "\r\n SIZE\r\n UTF8\r\n211 End\r\n");
}
/* RFC3659: unknown facts are ignored. OPTS MLST with no facts selects none. */
static void opts128(ftp117_session *s, char *tail)
{
    unsigned mask = 0;
    char *rest, *which = token70(tail, &rest);
    if (!eq70(which, "MLST"))
    {
        answer117(s, "501 Unsupported OPTS\r\n");
        return;
    }
    if (s->transfer)
    {
        answer117(s, "450 Transfer in progress\r\n");
        return;
    }
    while (*rest)
    {
        char *end = rest;
        while (*end && *end != ';')
        {
            if (*end == ' ')
            {
                answer117(s, "501 Invalid MLST facts\r\n");
                return;
            }
            end++;
        }
        if (!*end || end == rest)
        {
            answer117(s, "501 Invalid MLST facts\r\n");
            return;
        }
        *end = 0;
        for (unsigned i = 0; i < 3; i++)
            if (eq70(rest, mls_names128[i]))
                mask |= 1u << i;
        rest = end + 1;
    }
    s->mls_facts = mask;
    answer117(s, "200 MLST OPTS");
    if (mask)
        append117(s, " ");
    for (unsigned i = 0; i < 3; i++)
        if (mask & (1u << i))
        {
            append117(s, mls_names128[i]);
            append117(s, ";");
        }
    append117(s, "\r\n");
}
static char *facts128(char *p, const rede_dirent54 *e, int ro, int is_root, unsigned mask)
{
    if (mask & MLS128_TYPE)
        p = text128(p, e->attr & 16 ? "type=dir;" : "type=file;");
    if ((mask & MLS128_SIZE) && !(e->attr & 16))
    {
        p = text128(p, "size=");
        p = decimal128(p, e->size);
        *p++ = ';';
    }
    /* Only advertise operations that are available, and never write on public. */
    if (mask & MLS128_PERM)
    {
        p = text128(p, "perm=");
        p = text128(p, (e->attr & 16) ? (ro        ? "el"
                                         : is_root ? "elcmp"
                                                   : "elcmpd")
                                      : (ro ? "r" : "rwdf"));
        *p++ = ';';
    }
    *p++ = ' ';
    return p;
}
static int stat128(ftp117_session *s, const char *path, rede_dirent54 *e, int *wr)
{
    rede_request54 f;
    wipe70(e, sizeof *e);
    unsigned n = len70(path);
    if (n < 12 || busy117(s, path))
        return 0;
    char parent[256];
    copy117(parent, path);
    parent[n - 12] = 0;
    if (hidden_temp117(parent, path + n - 11) || fs72(R54_ATTR, path, 0, 0, 0, &f) || (f.attr & 8))
        return 0;
    e->attr = (uint8_t)f.attr;
    if (fs72(e->attr & 16 ? R54_DIR : R54_OPEN, path, 0, 0, 0, &f))
        return 0;
    e->size = f.size;
    *wr = f.writable != 0;
    return 1;
}
static void mlst128(ftp117_session *s, const char *tail)
{
    char path[256], name[256], line[384];
    rede_dirent54 e;
    int wr;
    if (!path117(s, *tail ? tail : ".", path) || !stat128(s, path, &e, &wr))
    {
        answer117(s, "550 Path unavailable\r\n");
        return;
    }
    virtual128(s, path, name);
    char *p = facts128(line, &e, !wr || (e.attr & 1) || prefix117(public122, path),
                       equal117(path, s->home), s->mls_facts);
    p = text128(p, name);
    *p = 0;
    answer117(s, "250-Listing\r\n ");
    append117(s, line);
    append117(s, "\r\n250 End\r\n");
}
static unsigned list117(ftp117_session *s, const rede_dirent54 *e, int public_entry)
{
    char *p = (char *)s->payload;
    unsigned n = 0;
    if (e->name[0] == '.' || (e->attr & 8) || hidden_temp117(s->path, e->name))
        return 0;
    /* Do not emit inaccessible short names or raw control bytes from foreign FAT entries. */
    char name[13], packed[12];
    unpack72(e->name, name);
    if (!pack72(name, packed))
        return 0;
    for (unsigned i = 0; i < 11; i++)
        if (packed[i] != e->name[i])
            return 0;
    if (public_entry)
        copy117(name, "public");
    if (s->detailed == 2)
    {
        p = facts128(p, e, !s->list_writable || (e->attr & 1) || prefix117(public122, s->path), 0,
                     s->mls_facts);
        p = text128(p, name);
        *p++ = 13;
        *p++ = 10;
        return (unsigned)(p - (char *)s->payload);
    }
    if (s->detailed == 1)
    {
        int ro = !s->list_writable || (e->attr & 1) || prefix117(public122, s->path);
        const char *mode = (e->attr & 16)
                               ? (ro ? "dr-xr-xr-x 1 rede rede " : "drwxr-xr-x 1 rede rede ")
                               : (ro ? "-r--r--r-- 1 rede rede " : "-rw-r--r-- 1 rede rede ");
        while (*mode)
            p[n++] = *mode++;
        char b[11];
        unsigned k = 0;
        uint32_t v = e->size;
        do
        {
            b[k++] = (char)('0' + v % 10);
            v /= 10;
        } while (v);
        while (k)
            p[n++] = b[--k];
        const char *months = "JanFebMarAprMayJunJulAugSepOctNovDec";
        unsigned m = (e->date >> 5) & 15, day = e->date & 31, year = 1980 + (e->date >> 9);
        if (m < 1 || m > 12)
            m = 1;
        if (day < 1 || day > 31)
            day = 1;
        p[n++] = ' ';
        for (unsigned i = 0; i < 3; i++)
            p[n++] = months[(m - 1) * 3 + i];
        p[n++] = ' ';
        p[n++] = (char)('0' + day / 10);
        p[n++] = (char)('0' + day % 10);
        p[n++] = ' ';
        for (unsigned div = 1000; div; div /= 10)
            p[n++] = (char)('0' + (year / div) % 10);
        p[n++] = ' ';
    }
    for (unsigned i = 0; name[i]; i++)
        p[n++] = name[i];
    p[n++] = 13;
    p[n++] = 10;
    return n;
}
static int listen117(uint32_t adapter, uint32_t p)
{
    rede_net70 q = {0};
    q.handle = FTP117_TAG(adapter);
    q.port = p;
    int rc = call105(&q, N70_TCP_LISTEN);
    return rc ? rc
              : (q.handle >> 16 == adapter + 1 && q.handle & 65535u ? (int)q.handle : N70_ERROR);
}
static void command117(ftp117_session *s)
{
    char *raw = s->line;
    while (*raw == ' ')
        raw++;
    while (*raw && *raw != ' ')
        raw++;
    if (*raw)
        raw++;
    char *tail, *verb = token70(s->line, &tail);
    rede_request54 f;
    char target[256];
    if (!eq70(verb, "RNTO"))
        s->rename_from[0] = 0;
    if (eq70(verb, "QUIT"))
    {
        data_reset117(s);
        answer117(s, "221 Bye\r\n");
        s->quit = 1;
        return;
    }
    if (eq70(verb, "SYST"))
    {
        answer117(s, "215 UNIX Type: L8\r\n");
        return;
    }
    if (eq70(verb, "FEAT"))
    {
        feat128(s);
        return;
    }
    if (eq70(verb, "OPTS"))
    {
        if (eq70(tail, "UTF8 ON"))
            answer117(s, "200 UTF8 enabled (ASCII short filenames)\r\n");
        else
            opts128(s, tail);
        return;
    }
    if (eq70(verb, "USER"))
    {
        char name[33];
        data_reset117(s);
        s->auth = 0;
        s->username = credential122(tail, name, sizeof name) && username122(name)
                          ? find122(&config122, name) + 1
                          : 0;
        wipe70(name, sizeof name);
        s->home[0] = s->cwd[0] = 0;
        answer117(s, "331 Password required\r\n");
        return;
    }
    if (eq70(verb, "PASS"))
    {
        char pass[25];
        data_reset117(s);
        s->auth = 0;
        s->home[0] = s->cwd[0] = 0;
        if (s->username > 0 && (unsigned)s->username <= config122.count &&
            credential122(raw, pass, sizeof pass))
        {
            share122_user *u = &config122.users[s->username - 1];
            if (!u->blocked && checkpass122(u, pass) && dir122(&config122, u->id, s->home) &&
                !fs72(R54_DIR, s->home, 0, 0, 0, &f))
            {
                s->auth = 1;
                copy117(s->cwd, s->home);
            }
        }
        wipe70(pass, sizeof pass);
        wipe70(s->line, sizeof s->line);
        if (s->auth)
        {
            login_ok127++;
            s->failures = 0;
            answer117(s, "230 Logged in\r\n");
        }
        else
        {
            login_bad127++;
            if (++s->failures >= 3)
            {
                answer117(s, "421 Too many login failures\r\n");
                s->quit = 1;
            }
            else
                answer117(s, "530 Login incorrect\r\n");
        }
        return;
    }
    if (!s->auth)
    {
        answer117(s, "530 Login required\r\n");
        return;
    }
    if (eq70(verb, "PWD") || eq70(verb, "XPWD"))
    {
        pwd117(s);
        return;
    }
    if (eq70(verb, "MLST"))
    {
        if (s->transfer)
            answer117(s, "450 Transfer in progress\r\n");
        else
            mlst128(s, tail);
        return;
    }
    if (eq70(verb, "NOOP"))
    {
        answer117(s, "200 OK\r\n");
        return;
    }
    if (eq70(verb, "ABOR"))
    {
        data_reset117(s);
        answer117(s, "226 Abort complete\r\n");
        return;
    }
    if (s->transfer)
    {
        answer117(s, "450 Transfer in progress\r\n");
        return;
    }
    if (eq70(verb, "TYPE") &&
        (eq70(tail, "I") || eq70(tail, "A") || eq70(tail, "A N") || eq70(tail, "L 8")))
    {
        s->binary = eq70(tail, "I") || eq70(tail, "L 8");
        answer117(s, "200 Type set\r\n");
        return;
    }
    if (eq70(verb, "CWD") || eq70(verb, "CDUP"))
    {
        const char *p = eq70(verb, "CDUP") ? ".." : tail;
        if (!*p || !path117(s, p, target) || fs72(R54_DIR, target, 0, 0, 0, &f))
        {
            answer117(s, "550 Directory unavailable\r\n");
            return;
        }
        copy117(s->cwd, target);
        answer117(s, "250 Directory changed\r\n");
        return;
    }
    if (eq70(verb, "SIZE"))
    {
        if (!file117(s, tail, target) || busy117(s, target) || fs72(R54_OPEN, target, 0, 0, 0, &f))
        {
            answer117(s, "550 File unavailable\r\n");
            return;
        }
        answer117(s, "213 ");
        number117(s, f.size);
        append117(s, "\r\n");
        return;
    }
    if (eq70(verb, "RNFR"))
    {
        if (!file117(s, tail, target) || !write122(s, target) || busy117(s, target) ||
            fs72(R54_OPEN, target, 0, 0, 0, &f))
        {
            answer117(s, "550 Source file unavailable\r\n");
            return;
        }
        copy117(s->rename_from, target);
        answer117(s, "350 Send RNTO\r\n");
        return;
    }
    if (eq70(verb, "RNTO"))
    {
        if (!*s->rename_from)
        {
            answer117(s, "503 Send RNFR first\r\n");
            return;
        }
        int ok = file117(s, tail, target) && write122(s, target) && write122(s, s->rename_from) &&
                 !busy117(s, s->rename_from) && !busy117(s, target) &&
                 !rename117(R54_RENAME117, s->rename_from, target);
        s->rename_from[0] = 0;
        answer117(s, ok ? "250 File renamed\r\n"
                        : "550 Rename failed; same directory and unused name required\r\n");
        return;
    }
    if (eq70(verb, "MODE") && eq70(tail, "S"))
    {
        answer117(s, "200 Stream mode\r\n");
        return;
    }
    if (eq70(verb, "STRU") && eq70(tail, "F"))
    {
        answer117(s, "200 File structure\r\n");
        return;
    }
    if (eq70(verb, "EPSV") && eq70(tail, "2"))
    {
        answer117(s, "522 Network protocol not supported, use (1)\r\n");
        return;
    }
    if (eq70(verb, "EPSV") && eq70(tail, "ALL"))
    {
        s->epsv_only = 1;
        data_reset117(s);
        answer117(s, "200 EPSV ALL accepted\r\n");
        return;
    }
    if ((eq70(verb, "EPSV") && (!*tail || eq70(tail, "1"))) || (eq70(verb, "PASV") && !*tail))
    {
        if (eq70(verb, "PASV") && s->epsv_only)
        {
            answer117(s, "501 Use EPSV\r\n");
            return;
        }
        data_reset117(s);
        s->passive = listen117(s->adapter, s->passport);
        if (s->passive <= 0)
        {
            s->passive = 0;
            answer117(s, "425 Passive port unavailable\r\n");
            return;
        }
        if (eq70(verb, "PASV"))
        {
            uint32_t advertised = s->peer == 0x7f000001u   ? s->peer
                                  : s->peer == s->local_ip ? s->local_ip
                                  : pasv_ip128             ? pasv_ip128
                                                           : s->local_ip;
            answer117(s, "227 Entering Passive Mode (");
            for (unsigned i = 0; i < 4; i++)
            {
                number117(s, (advertised >> (24 - i * 8)) & 255);
                append117(s, ",");
            }
            number117(s, s->passport >> 8);
            append117(s, ",");
            number117(s, s->passport & 255);
            append117(s, ")\r\n");
        }
        else
        {
            answer117(s, "229 Entering Extended Passive Mode (|||");
            number117(s, s->passport);
            append117(s, "|)\r\n");
        }
        return;
    }
    if (eq70(verb, "NLST") || eq70(verb, "LIST") || eq70(verb, "MLSD") || eq70(verb, "RETR") ||
        eq70(verb, "STOR"))
    {
        if (s->passive <= 0 && s->data <= 0)
        {
            answer117(s, "425 Use EPSV or PASV first\r\n");
            return;
        }
        if (eq70(verb, "STOR"))
        {
            if (!s->binary)
            {
                answer117(s, "504 Use TYPE I for uploads\r\n");
                return;
            }
            if (!file117(s, tail, target) || !write122(s, target) || busy117(s, target) ||
                !fs72(R54_DIR, target, 0, 0, 0, &f))
            {
                answer117(s, "550 File unavailable or busy\r\n");
                return;
            }
            s->overwrite = !fs72(R54_OPEN, target, 0, 0, 0, &f);
            if (s->overwrite && (fs72(R54_ATTR, target, 0, 0, 0, &f) || (f.attr & 1)))
            {
                answer117(s, "550 Read-only file\r\n");
                return;
            }
            s->transfer = FTP117_STOR;
        }
        else if (eq70(verb, "RETR"))
        {
            if (!file117(s, tail, target) || busy117(s, target) ||
                fs72(R54_OPEN, target, 0, 0, 0, &f))
            {
                answer117(s, "550 File unavailable or busy\r\n");
                return;
            }
            s->total = f.size;
            s->transfer = FTP117_RETR;
        }
        else
        {
            if (eq70(verb, "LIST") && *tail == '-')
            {
                char *end = tail;
                while (*end && *end != ' ')
                    end++;
                char save = *end;
                *end = 0;
                int option =
                    eq70(tail, "-a") || eq70(tail, "-al") || eq70(tail, "-la") || eq70(tail, "-l");
                *end = save;
                if (option)
                {
                    tail = end;
                    while (*tail == ' ')
                        tail++;
                }
            }
            if (!path117(s, *tail ? tail : ".", target) || fs72(R54_DIR, target, 0, 0, 0, &f))
            {
                answer117(s, "550 Directory unavailable\r\n");
                return;
            }
            s->detailed = eq70(verb, "MLSD") ? 2 : eq70(verb, "LIST");
            s->list_writable = f.writable != 0;
            s->transfer = FTP117_LIST;
        }
        copy117(s->path, target);
        s->offset = s->pending = 0;
        s->closing = 0;
        answer117(s, "150 Opening data connection\r\n");
        return;
    }
    if (eq70(verb, "PORT") || eq70(verb, "EPRT"))
    {
        answer117(s, "502 Active mode disabled; use EPSV or PASV\r\n");
        return;
    }
    if (eq70(verb, "DELE") || eq70(verb, "MKD") || eq70(verb, "RMD"))
    {
        if (!file117(s, tail, target) || !write122(s, target) || busy117(s, target) ||
            (eq70(verb, "RMD") && dir_busy117(target)))
        {
            answer117(s, "550 Invalid or busy path\r\n");
            return;
        }
        unsigned op = eq70(verb, "DELE") ? R54_DELETE : eq70(verb, "MKD") ? R54_MKDIR : R54_RMDIR;
        if (fs72(op, target, 0, 0, 0, &f))
        {
            answer117(s, "550 Filesystem operation failed\r\n");
            return;
        }
        if (op == R54_MKDIR)
        {
            char name[256];
            virtual128(s, target, name);
            answer117(s, "257 ");
            quoted128(s, name);
            append117(s, " created\r\n");
        }
        else
            answer117(s, "250 Operation complete\r\n");
        return;
    }
    answer117(s, "502 Command not implemented\r\n");
}
static void transfer_error117(ftp117_session *s, const char *msg)
{
    data_reset117(s);
    answer117(s, msg);
    s->deadline = tick + FTP117_IDLE;
}
static void transfer_done117(ftp117_session *s)
{
    data_reset117(s);
    answer117(s, "226 Transfer complete\r\n");
    s->deadline = tick + FTP117_IDLE;
}
static int send_buffer117(int h, uint8_t *b, unsigned *n)
{
    int rc = RedeSocketSend(h, b, *n);
    if (rc == N70_AGAIN)
        return 0;
    if (rc <= 0 || (unsigned)rc > *n)
        return -1;
    *n -= (unsigned)rc;
    for (unsigned i = 0; i < *n; i++)
        b[i] = b[i + (unsigned)rc];
    return 1;
}
static const char *upload_error117(unsigned op)
{
    if (op == R54_FTP_CREATE370)
        return "550 Cannot create temporary upload\r\n";
    if (op == R54_FTP_APPEND370)
        return "452 Write failed; check disk\r\n";
    return "451 Upload commit failed; check disk\r\n";
}
static void submit_upload117(ftp117_session *s, unsigned op, void *b, unsigned n, unsigned off)
{
    rede_request54 f;
    if (fs72(op, s->temp, off, b, n, &f))
    {
        transfer_error117(s, upload_error117(op));
        return;
    }
    if (f.result == FTP_IO_READY370)
    {
        s->upload_job = op;
        s->deadline = tick + FTP117_DATA_IDLE;
    }
}
static void upload117(ftp117_session *s)
{
    if (s->upload_job)
    {
        rede_request54 f;
        unsigned job = s->upload_job;
        if (fs72(R54_FTP_POLL370, s->temp, 0, 0, 0, &f))
        {
            transfer_error117(s, "451 Upload status failed; check disk\r\n");
            return;
        }
        if (!f.result)
            return;
        s->upload_job = 0;
        if (job == R54_FTP_CREATE370)
        {
            s->upload_created = f.result == FTP_IO_READY370;
            if (!s->upload_created)
                s->temp[0] = 0;
        }
        else if (f.result != FTP_IO_READY370)
        {
            transfer_error117(s, upload_error117(job));
            return;
        }
        else if (job != R54_FTP_APPEND370)
        {
            s->upload_created = 0;
            transfer_done117(s);
            return;
        }
        else
        {
            s->offset += s->upload_pending;
            s->upload_pending = 0;
            s->deadline = tick + FTP117_DATA_IDLE;
        }
    }

    if (!s->upload_created)
    {
        if (!s->temp[0] && select_temp117(s))
            transfer_error117(s, upload_error117(R54_FTP_CREATE370));
        else
            submit_upload117(s, R54_FTP_CREATE370, 0, 0, 0);
        return;
    }
    if (!s->upload_eof)
    {
        /* No disk wait in the receive loop. Unconsumed data stays in TCP
         * when the staging buffer or the supervisor queue is full. */
        for (unsigned i = 0; i < FTP_UPLOAD_READS && s->upload_pending < sizeof s->upload; i++)
        {
            unsigned available = sizeof s->upload - s->upload_pending;
            unsigned want = available < REDE_NET70_DATA ? available : REDE_NET70_DATA;
            int n = RedeSocketRecv(s->data, s->upload + s->upload_pending, want);
            if (n == N70_AGAIN)
                break;
            if (n > 0 && (unsigned)n <= want)
            {
                s->upload_pending += (unsigned)n;
                s->deadline = tick + FTP117_DATA_IDLE;
                continue;
            }
            if (n || RedeSocketStatus(s->data) != WS_CLOSE_WAIT)
            {
                transfer_error117(s, "426 Upload disconnected\r\n");
                return;
            }
            s->upload_eof = 1;
            break;
        }
    }
    if (s->upload_pending && (s->upload_eof || s->upload_pending == sizeof s->upload))
    {
        submit_upload117(s, R54_FTP_APPEND370, s->upload, s->upload_pending, s->offset);
        return;
    }
    if (!s->upload_eof)
        return;

    int st = RedeSocketStatus(s->data);
    if (st == WS_CLOSE_WAIT)
    {
        int n = RedeSocketShutdown(s->data);
        if (n && n != N70_AGAIN)
            transfer_error117(s, "426 Upload close failed\r\n");
    }
    else if (st == WS_CLOSED || st == WS_TIME_WAIT)
        submit_upload117(s, s->overwrite ? R54_FTP_REPLACE370 : R54_FTP_RENAME370,
                         s->path, len70(s->path) + 1, 0);
    else if (st != WS_LAST_ACK)
        transfer_error117(s, "426 Upload connection failed\r\n");
}
static void download117(ftp117_session *s)
{
    if (!s->pending && !s->closing)
    {
        rede_request54 f;
        if (s->transfer == FTP117_LIST)
        {
            rede_dirent54 e = {0};
            int home = equal117(s->path, s->home);
            unsigned physical = s->offset;
            int public_entry = home && !s->offset;
            if (public_entry)
            {
                copy117(e.name, "PUBLIC     ");
                e.attr = 17;
                f.result = 1;
            }
            else
            {
                if (home)
                    physical--;
                if (fs72(R54_LIST, s->path, physical, &e, 1, &f))
                {
                    transfer_error117(s, "451 Directory read failed\r\n");
                    return;
                }
            }
            if (f.result)
            {
                s->offset++;
                if (home && s->offset > 1)
                {
                    char n[13];
                    unpack72(e.name, n);
                    if (public_alias122(n))
                        return;
                }
                s->pending = list117(s, &e, public_entry);
                if (!s->pending)
                    return;
            }
            else
                s->closing = 1;
        }
        else if (s->offset < s->total)
        {
            unsigned n = s->total - s->offset;
            if (n > sizeof s->payload)
                n = sizeof s->payload;
            if (fs72(R54_READ, s->path, s->offset, s->payload, n, &f) || f.result != n)
            {
                transfer_error117(s, "451 File read failed\r\n");
                return;
            }
            s->pending = n;
            s->offset += n;
        }
        else
            s->closing = 1;
    }
    if (s->pending)
    {
        int n = send_buffer117(s->data, s->payload, &s->pending);
        if (n < 0)
            transfer_error117(s, "426 Data send failed\r\n");
        else if (n > 0)
            s->deadline = tick + FTP117_DATA_IDLE;
        return;
    }
    if (s->closing)
    {
        int st = RedeSocketStatus(s->data);
        if (st == WS_ESTABLISHED || st == WS_CLOSE_WAIT)
        {
            int n = RedeSocketShutdown(s->data);
            if (n && n != N70_AGAIN)
                transfer_error117(s, "426 Data close failed\r\n");
        }
        else if (st == WS_TIME_WAIT || st == WS_CLOSED)
            transfer_done117(s);
        else if (st == WS_ERROR || st < 0)
            transfer_error117(s, "426 Data connection failed\r\n");
    }
}
static void client_step117(ftp117_session *s)
{
    if (!s->ctrl)
        return;
    if (due70(tick, s->deadline))
    {
        if (!s->quit && (s->transfer || s->passive || s->data))
        {
            transfer_error117(s,
                              s->data ? "426 Data timeout\r\n" : "425 Data connection timeout\r\n");
        }
        else
        {
            client_reset117(s);
            return;
        }
    }
    if (s->queued)
    {
        int n = send_buffer117(s->ctrl, s->tx, &s->queued);
        if (n < 0)
        {
            client_reset117(s);
            return;
        }
        if (s->queued)
            return;
        wipe70(s->tx, sizeof s->tx);
    }
    if (s->quit)
    {
        int st = RedeSocketStatus(s->ctrl);
        if (st == WS_ESTABLISHED || st == WS_CLOSE_WAIT)
        {
            int n = RedeSocketShutdown(s->ctrl);
            if (n && n != N70_AGAIN)
                client_reset117(s);
        }
        else if (st != WS_FIN_WAIT1 && st != WS_FIN_WAIT2 && st != WS_LAST_ACK && st != WS_CLOSING)
            client_reset117(s);
        return;
    }
    if (s->passive > 0 && !s->data)
    {
        uint32_t ip = 0;
        int h = RedeSocketAccept(s->passive, &ip, 0);
        if (h > 0)
        {
            if (ip != s->peer || (uint32_t)h >> 16 != s->adapter + 1)
                RedeSocketRelease(h);
            else
            {
                s->data = h;
                release117(&s->passive);
                s->deadline = tick + FTP117_DATA_IDLE;
            }
        }
        else if (h != N70_AGAIN)
        {
            transfer_error117(s, "425 Passive listener failed\r\n");
            return;
        }
    }
    if (s->transfer && s->data > 0)
    {
        if (s->transfer == FTP117_STOR)
            upload117(s);
        else
            download117(s);
        if (s->queued)
            return;
    }
    /* Even a busy transfer gets one control receive per tick (ABOR/QUIT). */
    if (s->rxi == s->rxn)
    {
        int n = RedeSocketRecv(s->ctrl, s->rx, sizeof s->rx);
        if (n == N70_AGAIN)
            return;
        if (n <= 0 || (unsigned)n > sizeof s->rx)
        {
            client_reset117(s);
            return;
        }
        s->rxn = (unsigned)n;
        s->rxi = 0;
    }
    while (s->rxi < s->rxn)
    {
        unsigned c = s->rx[s->rxi];
        s->rx[s->rxi++] = 0;
        if (c == 13)
            continue;
        if (c == 10)
        {
            s->line[s->used] = 0;
            command117(s);
            wipe70(s->line, sizeof s->line);
            s->used = 0;
            s->deadline =
                tick + ((s->transfer || s->passive || s->data) ? FTP117_DATA_IDLE : FTP117_IDLE);
            if (s->quit)
                s->deadline = tick + FTP117_DATA_IDLE;
            break;
        }
        if (c < 32 || c == 127 || s->used >= sizeof s->line - 1)
        {
            client_reset117(s);
            return;
        }
        s->line[s->used++] = (char)c;
    }
}
static void reset_adapter117(unsigned i)
{
    for (unsigned j = 0; j < FTP117_CLIENTS; j++)
        if (clients[j].ctrl && clients[j].adapter == i)
            client_reset117(&clients[j]);
    client_reset117(&rejects[i]);
    release117(&listeners[i].handle);
    listeners[i].ip = 0;
}
/* Reconcile listeners with currently assigned addresses, without changing
 * the interface selected by IPConfig. A lease change closes old sessions. */
static unsigned refresh117(int initial)
{
    rede_net70 q = {0};
    uint32_t desired[FTP117_ADAPTERS] = {0};
    unsigned live = 0;
    if (call105(&q, N105_ADAPTERS) || q.length > sizeof q.data ||
        q.length % sizeof(rede_adapter105))
        return 0;
    tick = q.now;
    if (initial)
        selected = q.state;
    for (unsigned off = 0; off < q.length; off += sizeof(rede_adapter105))
    {
        rede_adapter105 a;
        for (unsigned j = 0; j < sizeof a; j++)
            ((uint8_t *)&a)[j] = q.data[off + j];
        if (a.index >= FTP117_ADAPTERS || a.status != N92_NIC_READY || a.state != 3 || !a.ip)
            continue;
        if (bind_mode == BIND117_ALL || (bind_mode == BIND117_SELECTED && a.index == selected) ||
            (bind_mode == BIND117_IP && a.ip == bind_ip))
            desired[a.index] = a.ip;
    }
    for (unsigned i = 0; i < FTP117_ADAPTERS; i++)
    {
        if (listeners[i].ip != desired[i])
            reset_adapter117(i);
        if (desired[i] && !listeners[i].handle)
        {
            int h = listen117(i, port);
            if (h > 0)
            {
                listeners[i].handle = h;
                listeners[i].ip = desired[i];
            }
        }
        if (listeners[i].handle > 0)
            live++;
    }
    return live;
}
static unsigned passive_base122(void)
{
    return config122.passive_start ? config122.passive_start : passive_default129(port);
}
static unsigned passive_limit129(void)
{
    return config122.passive_end ? config122.passive_end : passive_base122() + FTP117_CLIENTS - 1;
}
/* Each control-session slot owns a disjoint lane in the configured range.
 * Wider ranges are used without giving two simultaneous clients the same port. */
static unsigned passive_slot129(unsigned slot)
{
    unsigned first = passive_base122() + slot,
             lanes = 1 + (passive_limit129() - first) / FTP117_CLIENTS;
    return first + (tick % lanes) * FTP117_CLIENTS;
}
static unsigned active117(void)
{
    unsigned n = 0;
    for (unsigned i = 0; i < FTP117_CLIENTS; i++)
        if (clients[i].ctrl)
            n++;
    return n;
}
static void start_client117(ftp117_session *s, unsigned adapter, unsigned slot, int h,
                            uint32_t peer, int reject)
{
    wipe70(s, sizeof *s);
    s->ctrl = h;
    s->peer = peer;
    s->adapter = adapter;
    s->local_ip = listeners[adapter].ip;
    s->passport = reject ? 0 : passive_slot129(slot);
    s->deadline = tick + (reject ? FTP117_DATA_IDLE : FTP117_IDLE);
    s->quit = reject;
    s->mls_facts = MLS128_ALL;
    accepted127[adapter]++;
    if (reject)
        full127++;
    answer117(s, reject ? "421 Server full (32 clients)\r\n"
                        : "220 ReactOS DE FTP Stage 131 (private home and read-only public)\r\n");
}
static void server_tick117(void)
{
    static unsigned first_client;
    (void)refresh117(0);
    for (unsigned a = 0; a < FTP117_ADAPTERS; a++)
    {
        if (!listeners[a].handle)
            continue;
        unsigned i = 0;
        while (i < FTP117_CLIENTS && clients[i].ctrl)
            i++;
        if (i == FTP117_CLIENTS && rejects[a].ctrl)
            continue;
        uint32_t peer = 0;
        int h = RedeSocketAccept(listeners[a].handle, &peer, 0);
        if (h > 0)
        {
            if ((uint32_t)h >> 16 != a + 1)
            {
                RedeSocketRelease(h);
                continue;
            }
            start_client117(i < FTP117_CLIENTS ? &clients[i] : &rejects[a], a, i, h, peer,
                            i == FTP117_CLIENTS);
        }
        else if (h != N70_AGAIN)
        {
            accept_errors127++;
            release117(&listeners[a].handle);
            listeners[a].ip = 0;
        }
    }
    for (unsigned i = 0; i < FTP117_CLIENTS; i++)
        client_step117(&clients[(first_client + i) % FTP117_CLIENTS]);
    first_client = (first_client + 1) % FTP117_CLIENTS;
    for (unsigned i = 0; i < FTP117_ADAPTERS; i++)
        client_step117(&rejects[i]);
}
static void status117(rede_app70 *r)
{
    out70(r, background ? "FTP Stage 321 Fix 5 (background)\n" : "FTP Stage 321 Fix 5 (foreground)\n");
    out70(r, "Clients: ");
    num70(r, active117());
    uint32_t largest_upload = 0;
    unsigned uploads = 0;
    for (unsigned i = 0; i < FTP117_CLIENTS; i++)
        if (clients[i].transfer == FTP117_STOR)
        {
            uploads++;
            uint32_t bytes = clients[i].offset;
            unsigned pending = clients[i].upload_pending;
            bytes = pending > 0xffffffffu - bytes ? 0xffffffffu : bytes + pending;
            if (bytes > largest_upload)
                largest_upload = bytes;
        }
    out70(r, "/32\nUploads active: ");
    num70(r, uploads);
    out70(r, "\nLargest upload received (bytes): ");
    num70(r, largest_upload);
    out70(r, "\nPassive ports: ");
    num70(r, passive_base122());
    out70(r, "-");
    num70(r, passive_limit129());
    out70(r, "\nData timeout (seconds): ");
    num70(r, config122.data_timeout);
    out70(r, "\nNAT mode: ");
    out70(r, config122.nat_mode ? "on\n" : "off\n");
    for (unsigned i = 0; i < FTP117_ADAPTERS; i++)
        if (listeners[i].handle)
        {
            out70(r, "Listening: ");
            ip70(r, listeners[i].ip);
            out70(r, ":");
            num70(r, port);
            out70(r, "\n");
        }
    if (pasv_ip128)
    {
        out70(r, "PASV advertised: ");
        ip70(r, pasv_ip128);
        out70(r, "\n");
    }
    out70(r, "Accepted NIC A/B: ");
    num70(r, accepted127[0]);
    out70(r, "/");
    num70(r, accepted127[1]);
    out70(r, "\nLogin OK/failed: ");
    num70(r, login_ok127);
    out70(r, "/");
    num70(r, login_bad127);
    out70(r, "\nFull/accept errors: ");
    num70(r, full127);
    out70(r, "/");
    num70(r, accept_errors127);
    out70(r, "\n");
    if (!listeners[0].handle && !listeners[1].handle)
        out70(r, "WARNING: no active listener\n");
}
/* Retain the old invocation syntax when root and port match SHARE.INI;
 * no command-line option can bypass the persistent account database. */
static int start_args122(char *input)
{
    char *tail, *arg = token70(input, &tail);
    int havebind = 0, haveport = 0, havepasv = 0;
    port = config122.port;
    bind_ip = 0;
    pasv_ip128 = config122.nat_mode ? config122.pasv_ip : 0;
    bind_mode = BIND117_ALL;
    background = 1;
    if (!eq70(arg, "/config"))
    {
        char p[256];
        if (!root72(arg, p) || !equal117(p, root))
            return 0;
        bind_mode = BIND117_SELECTED;
        background = 0;
    }
    while (*tail)
    {
        char *rest;
        arg = token70(tail, &rest);
        tail = rest;
        if (eq70(arg, "/bg"))
        {
            background = 1;
            continue;
        }
        if (eq70(arg, "/fg"))
        {
            background = 0;
            continue;
        }
        if (eq70(arg, "/all"))
        {
            if (havebind)
                return 0;
            bind_mode = BIND117_ALL;
            havebind = 1;
            continue;
        }
        if (option117(arg, "/pasv:"))
        {
            if (havepasv || !parse_ip70(arg + 6, &pasv_ip128) || !(pasv_ip128 >> 24) ||
                (pasv_ip128 >> 24) >= 224)
                return 0;
            havepasv = 1;
            continue;
        }
        if (option117(arg, "/bind:"))
        {
            if (havebind || !parse_ip70(arg + 6, &bind_ip))
                return 0;
            bind_mode = bind_ip ? BIND117_IP : BIND117_ALL;
            havebind = 1;
            continue;
        }
        uint32_t v;
        if (haveport || !number70(arg, &v, 65535) || v != port)
            return 0;
        haveport = 1;
    }
    return 1;
}
int app_entry(rede_app70 *r)
{
    r->length = 0;
    r->status = APP70_RUNNING;
    if (r->op == APP70_STOP)
    {
        stop117();
        out70(r, "FTP server stopped.\n");
        return done70(r);
    }
    if (r->op == APP70_STATUS)
    {
        if (phase != 2)
            return fail70(r, "FTP server not running");
        status117(r);
        r->status = background ? APP70_BACKGROUND : APP70_RUNNING;
        return 0;
    }
    if (r->op == APP70_START)
    {
        stop117();
        rede_request54 f;
        if (fs72(R54_MOUNT, "", 0, 0, 0, &f) || !f.writable)
            return fail70(r, "C: unavailable or read-only");
        if (load122(&config122, ini122) != 1 || !config122.count)
            return fail70(r, "Missing or invalid FTP Registry; Apply settings first");
        wipe70(ini122, sizeof ini122);
        if (!root72(config122.root, root) || !dir122(&config122, 1, public122) ||
            fs72(R54_DIR, public122, 0, 0, 0, &f))
            return fail70(r, "Public directory unavailable");
        if (!start_args122(r->input))
            return fail70(
                r,
                "Use FTPSRV /config [/all|/bind:IP] [/pasv:IP] [/bg|/fg]; set root/port in FTP Settings");
        if (!refresh117(1))
        {
            stop117();
            return fail70(r, "No matching IPv4 adapter or listen failed");
        }
        serial = tick;
        phase = 2;
        status117(r);
        r->status = background ? APP70_BACKGROUND : APP70_RUNNING;
        return 0;
    }
    if (phase == 2)
    {
        server_tick117();
        r->status = background ? APP70_BACKGROUND : APP70_RUNNING;
        return 0;
    }
    return fail70(r, "FTP server not running");
}
