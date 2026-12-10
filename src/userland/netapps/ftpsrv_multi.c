#include "files.h"
/* Stage 117: cooperative multi-client FTP. All state is per session except
 * credentials, listener set and exported root. The private network ABI tags
 * TCP handles with their owning adapter; selection never changes mid-stream. */
#define FTP117_CLIENTS 32u
#define FTP117_ADAPTERS 2u
#define FTP117_IDLE 30000u
#define FTP117_DATA_IDLE 6000u
#define FTP117_TAG(i) (((uint32_t)(i)+1u)<<16)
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
typedef struct
{
    int ctrl, passive, data, auth, username, binary, epsv_only, transfer, closing, quit;
    int detailed, upload_created, overwrite;
    uint32_t peer, local_ip, adapter, passport, deadline, offset, total;
    unsigned queued, used, rxn, rxi, pending, failures;
    char cwd[256], path[256], temp[256], rename_from[256], line[256];
    uint8_t tx[512], rx[512], payload[512];
} ftp117_session;
typedef struct
{
    int handle;
    uint32_t ip;
} ftp117_listener;
static ftp117_session clients[FTP117_CLIENTS], rejects[FTP117_ADAPTERS];
static ftp117_listener listeners[FTP117_ADAPTERS];
static char root[256], password[64];
static uint32_t port, bind_ip, selected, tick, serial;
static int phase, background, bind_mode;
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
    if (s->upload_created)
    {
        rede_request54 f;
        (void)fs72(R54_DELETE, s->temp, 0, 0, 0, &f);
    }
    s->upload_created = s->overwrite = 0;
    release117(&s->data);
    release117(&s->passive);
    s->transfer = s->closing = 0;
    s->pending = 0;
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
    wipe70(password, sizeof password);
    phase = 0;
    background = 0;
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
static int password117(const char *a)
{
    unsigned n = len70(a), d = n ^ len70(password);
    for (unsigned i = 0; i < sizeof password; i++)
        d |= (i < n ? (uint8_t)a[i] : 0) ^ (uint8_t)password[i];
    return !d;
}
/* Resolve virtual FTP paths into packed FAT 8.3 paths. Absolute paths are
 * relative to the exported root. A parent component may never leave it. */
static int path117(const ftp117_session *s, const char *name, char out[256])
{
    unsigned floor = len70(root), n;
    copy117(out, *name == '/' ? root : s->cwd);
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
                continue;
            n -= 12;
            out[n] = 0;
            continue;
        }
        if (n + 12 >= 256)
            return 0;
        out[n++] = '/';
        if (!pack72(part, out + n))
            return 0;
        n += 11;
    }
    return prefix117(root, out);
}
static int file117(const ftp117_session *s, const char *name, char out[256])
{
    return *name && path117(s, name, out) && !equal117(root, out);
}
static void pwd117(ftp117_session *s)
{
    answer117(s, "257 \"/");
    unsigned n = len70(root);
    const char *p = s->cwd + n;
    while (*p)
    {
        char name[13];
        p++;
        unsigned k = unpack72(p, name);
        append117(s, name);
        p += 11;
        if (*p)
            append117(s, "/");
        (void)k;
    }
    append117(s, "\"\r\n");
}
static int busy117(const ftp117_session *s, const char *p)
{
    for (unsigned i = 0; i < FTP117_CLIENTS; i++)
    {
        ftp117_session *t = &clients[i];
        if (t == s || !t->ctrl || !t->transfer)
            continue;
        if (equal117(p, t->path) || (t->upload_created && equal117(p, t->temp)))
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
static int create_temp117(ftp117_session *s)
{
    unsigned n = len70(s->path);
    if (n < 12)
        return -1;
    unsigned parent = n - 11; /* includes the final slash */
    for (unsigned i = 0; i < parent; i++)
        s->temp[i] = s->path[i];
    for (unsigned trial = 0; trial < 16; trial++)
    {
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
        rede_request54 f;
        if (!fs72(R54_CREATE, s->temp, 0, 0, 0, &f))
        {
            s->upload_created = 1;
            return 0;
        }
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
        if (!s->upload_created || len70(s->temp) != n + 12 || !prefix117(dir, s->temp))
            continue;
        unsigned j = 0;
        while (j < 11 && s->temp[n + 1 + j] == name[j])
            j++;
        if (j == 11)
            return 1;
    }
    return 0;
}
static unsigned list117(ftp117_session *s, const rede_dirent54 *e)
{
    char *p = (char *)s->payload;
    unsigned n = 0;
    if (e->name[0] == '.' || (e->attr & 8) || hidden_temp117(s->path, e->name))
        return 0;
    if (s->detailed)
    {
        const char *mode = (e->attr & 16)  ? "drwxr-xr-x 1 rede rede "
                           : (e->attr & 1) ? "-r--r--r-- 1 rede rede "
                                           : "-rw-r--r-- 1 rede rede ";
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
    n += unpack72(e->name, p + n);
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
        answer117(s, "211-Features\r\n EPSV\r\n PASV\r\n SIZE\r\n211 End\r\n");
        return;
    }
    if (eq70(verb, "USER"))
    {
        data_reset117(s);
        s->auth = 0;
        s->username = eq70(tail, "rede");
        copy117(s->cwd, root);
        answer117(s, "331 Password required\r\n");
        return;
    }
    if (eq70(verb, "PASS"))
    {
        if (s->transfer)
            data_reset117(s);
        s->auth = s->username && password117(tail);
        wipe70(s->line, sizeof s->line);
        if (s->auth)
        {
            s->failures = 0;
            answer117(s, "230 Logged in\r\n");
        }
        else if (++s->failures >= 3)
        {
            answer117(s, "421 Too many login failures\r\n");
            s->quit = 1;
        }
        else
            answer117(s, "530 Login incorrect\r\n");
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
    if (eq70(verb, "TYPE") && (eq70(tail, "I") || eq70(tail, "A")))
    {
        s->binary = eq70(tail, "I");
        answer117(s, "200 Type set\r\n");
        return;
    }
    if (eq70(verb, "OPTS") && eq70(tail, "UTF8 ON"))
    {
        answer117(s, "504 Only ASCII short names supported\r\n");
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
        if (!file117(s, tail, target) || busy117(s, target) || fs72(R54_OPEN, target, 0, 0, 0, &f))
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
        int ok = file117(s, tail, target) && !busy117(s, s->rename_from) && !busy117(s, target) &&
                 !rename117(R54_RENAME117, s->rename_from, target);
        s->rename_from[0] = 0;
        answer117(s, ok ? "250 File renamed\r\n"
                        : "550 Rename failed; same directory and unused name required\r\n");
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
            answer117(s, "227 Entering Passive Mode (");
            for (unsigned i = 0; i < 4; i++)
            {
                number117(s, (s->local_ip >> (24 - i * 8)) & 255);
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
    if (eq70(verb, "NLST") || eq70(verb, "LIST") || eq70(verb, "RETR") || eq70(verb, "STOR"))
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
            if (!file117(s, tail, target) || busy117(s, target) ||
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
            if (!path117(s, *tail ? tail : ".", target) || fs72(R54_DIR, target, 0, 0, 0, &f))
            {
                answer117(s, "550 Directory unavailable\r\n");
                return;
            }
            s->detailed = eq70(verb, "LIST");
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
        if (!file117(s, tail, target) || busy117(s, target) ||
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
            answer117(s, "257 \"");
            append117(s, tail);
            append117(s, "\" created\r\n");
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
    if (s->transfer == FTP117_STOR)
    {
        if (!s->upload_created ||
            rename117(s->overwrite ? R54_REPLACE117 : R54_RENAME117, s->temp, s->path))
        {
            transfer_error117(s, "451 Upload commit failed; check disk\r\n");
            return;
        }
        s->upload_created = 0;
    }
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
static void upload117(ftp117_session *s)
{
    if (!s->closing)
    {
        rede_request54 f;
        if (!s->upload_created && create_temp117(s))
        {
            transfer_error117(s, "550 Cannot create temporary upload\r\n");
            return;
        }
        int n = RedeSocketRecv(s->data, s->payload, sizeof s->payload);
        if (n > 0)
        {
            if ((unsigned)n > sizeof s->payload || s->offset > 0xffffffffu - (unsigned)n ||
                fs72(R54_EXTEND, s->temp, s->offset, s->payload, (unsigned)n, &f) ||
                f.result != (unsigned)n)
            {
                transfer_error117(s, "452 Write failed; check disk\r\n");
                return;
            }
            s->offset += (unsigned)n;
            s->deadline = tick + FTP117_DATA_IDLE;
            return;
        }
        if (n == N70_AGAIN)
            return;
        if (n || RedeSocketStatus(s->data) != WS_CLOSE_WAIT)
        {
            transfer_error117(s, "426 Upload disconnected\r\n");
            return;
        }
        s->closing = 1;
    }
    int st = RedeSocketStatus(s->data);
    if (st == WS_CLOSE_WAIT)
    {
        int n = RedeSocketShutdown(s->data);
        if (n && n != N70_AGAIN)
            transfer_error117(s, "426 Upload close failed\r\n");
    }
    else if (st == WS_CLOSED || st == WS_TIME_WAIT)
        transfer_done117(s);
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
            rede_dirent54 e;
            if (fs72(R54_LIST, s->path, s->offset, &e, 1, &f))
            {
                transfer_error117(s, "451 Directory read failed\r\n");
                return;
            }
            if (f.result)
            {
                s->offset++;
                s->pending = list117(s, &e);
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
            transfer_error117(s, "426 Data timeout\r\n");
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
        if (c < 32 || c > 126 || s->used >= sizeof s->line - 1)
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
    s->passport = port + 1 + slot;
    copy117(s->cwd, root);
    s->deadline = tick + (reject ? FTP117_DATA_IDLE : FTP117_IDLE);
    s->quit = reject;
    answer117(s, reject ? "421 Server full (32 clients)\r\n"
                        : "220 ReactOS DE FTP Stage 117 (read/write)\r\n");
}
static void server_tick117(void)
{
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
            release117(&listeners[a].handle);
            listeners[a].ip = 0;
        }
    }
    for (unsigned i = 0; i < FTP117_CLIENTS; i++)
        client_step117(&clients[i]);
    for (unsigned i = 0; i < FTP117_ADAPTERS; i++)
        client_step117(&rejects[i]);
}
static void status117(rede_app70 *r)
{
    out70(r, background ? "FTP Stage 117 (background)\n" : "FTP Stage 117 (foreground)\n");
    out70(r, "Clients: ");
    num70(r, active117());
    out70(r, "/32\nPassive ports: ");
    num70(r, port + 1);
    out70(r, "-");
    num70(r, port + FTP117_CLIENTS);
    out70(r, "\n");
    for (unsigned i = 0; i < FTP117_ADAPTERS; i++)
        if (listeners[i].handle)
        {
            out70(r, "Listening: ");
            ip70(r, listeners[i].ip);
            out70(r, ":");
            num70(r, port);
            out70(r, "\n");
        }
}
static int args117(char *input)
{
    char *tail, *dir = token70(input, &tail);
    port = 2121;
    bind_mode = BIND117_SELECTED;
    bind_ip = 0;
    background = 0;
    int haveport = 0, havebind = 0;
    if (len70(dir) < 3 || !root72(dir, root) || !*root)
        return 0;
    while (*tail)
    {
        char *rest, *arg = token70(tail, &rest);
        tail = rest;
        if (eq70(arg, "/bg"))
        {
            background = 1;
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
        if (option117(arg, "/bind:"))
        {
            if (havebind || !parse_ip70(arg + 6, &bind_ip))
                return 0;
            bind_mode = bind_ip ? BIND117_IP : BIND117_ALL;
            havebind = 1;
            continue;
        }
        if (haveport || !number70(arg, &port, 65535u - FTP117_CLIENTS) || port < 1024)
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
        if (!args117(r->input))
            return fail70(r, "Usage: FTPSRV C:\\SHARE [port 1024-65503] [/all|/bind:IP] [/bg]");
        if (fs72(R54_MOUNT, "", 0, 0, 0, &f))
            return fail70(r, "C: mount failed; use DISKINFO C:");
        if (!f.writable)
            return fail70(r, "C: is read-only; FTP server not started");
        if (fs72(R54_DIR, root, 0, 0, 0, &f))
            return fail70(r, "Shared directory unavailable");
        phase = 1;
        out70(r, "FTP read/write, max 32 clients. User: rede. Plaintext credentials.\n");
    }
    if (phase == 1)
    {
        if (r->op == APP70_INPUT)
        {
            unsigned n = len70(r->input);
            int valid = n >= 8 && n < sizeof password;
            for (unsigned i = 0; i < n; i++)
                if ((uint8_t)r->input[i] < 33 || (uint8_t)r->input[i] > 126)
                    valid = 0;
            if (!valid)
                out70(r, "Use 8-63 printable non-space characters.\n");
            else
            {
                copy117(password, r->input);
                if (!refresh117(1))
                {
                    stop117();
                    return fail70(r, "No matching IPv4 adapter or listen failed");
                }
                serial = tick;
                phase = 2;
                status117(r);
                out70(r, background ? "FTPSRV STATUS / FTPSRV STOP.\n" : "ESC stops server.\n");
            }
        }
        if (phase == 1)
        {
            prompt70(r, "Server password: ", 1);
            return 0;
        }
    }
    if (phase == 2)
    {
        server_tick117();
        r->status = background ? APP70_BACKGROUND : APP70_RUNNING;
        return 0;
    }
    return fail70(r, "FTP server not running");
}
