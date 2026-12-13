#ifndef SHARE122_H
#define SHARE122_H
#include "files.h"
#include "../../common/sha25675.h"
/* Stage 122: local administrator-managed FTP account database. CP1252 text,
 * Windows-style INI, fixed-size records; no native pointers on disk. */
#define SHARE122_MAX 64u
#define SHARE122_CAP 32768u
#define SHARE122_ROUNDS 20000u
#define FTP129_SLOTS 32u
#define FTP129_TIMEOUT_DEFAULT 60u
#define FTP129_TIMEOUT_MAX 3600u
#define SHARE122_DIR "DBASE      "
#define SHARE122_INI "DBASE      /SHARE   INI"
#define SHARE122_TMP "DBASE      /SHARE   TMP"
typedef struct
{
    unsigned id, blocked, sealed;
    char user[33], first[33], last[33], pass[25]; /* pass is an unsaved edit only */
    uint8_t salt[16], verifier[32];
} share122_user;
typedef struct
{
    unsigned port, next, count;
    char root[121];
    share122_user users[SHARE122_MAX];
    unsigned passive_start, passive_end, data_timeout, nat_mode;
    uint32_t pasv_ip;
} share122_config;
static inline void shcopy122(char *d, const char *s)
{
    while ((*d++ = *s++))
        ;
}
static inline void defaults122(share122_config *c)
{
    wipe70(c, sizeof *c);
    c->port = 2121;
    c->next = 2;
    c->data_timeout = FTP129_TIMEOUT_DEFAULT;
    c->pasv_ip = 0x7f000001u;
    shcopy122(c->root, "C:\\SHARE\\");
}
static inline int umlaut122(unsigned c)
{
    return c == 0xe4 || c == 0xf6 || c == 0xfc || c == 0xc4 || c == 0xd6 || c == 0xdc || c == 0xdf;
}
static inline int username122(const char *s)
{
    unsigned n = 0;
    for (; *s; s++, n++)
    {
        unsigned c = (uint8_t)*s;
        if (!((c >= 48 && c <= 57) || (c >= 65 && c <= 90) || (c >= 97 && c <= 122) ||
              umlaut122(c)))
            return 0;
    }
    return n && n <= 32;
}
static inline int user_eq122(const char *a, const char *b)
{
    while (*a && *b)
    {
        unsigned x = (uint8_t)*a++, y = (uint8_t)*b++;
        if (x == 0xe4 || x == 0xf6 || x == 0xfc)
            x -= 32;
        if (y == 0xe4 || y == 0xf6 || y == 0xfc)
            y -= 32;
        if (up70(x) != up70(y))
            return 0;
    }
    return !*a && !*b;
}
static inline int find122(const share122_config *c, const char *s)
{
    for (unsigned i = 0; i < c->count; i++)
        if (user_eq122(c->users[i].user, s))
            return (int)i;
    return -1;
}
static inline void id122(unsigned id, char *s)
{
    s[6] = 0;
    for (int i = 5; i >= 0; i--)
    {
        s[i] = (char)('0' + id % 10);
        id /= 10;
    }
}
static inline int field122(const char *s, unsigned max)
{
    unsigned n = 0;
    while (*s)
    {
        unsigned c = (uint8_t)*s++;
        if (!((c >= 32 && c <= 126) || umlaut122(c)) || ++n > max)
            return 0;
    }
    return 1;
}
/* The desktop uses CP1252. Accept the UTF-8 encodings of the seven supported
 * German letters on the FTP wire as well as native CP1252 bytes. */
static inline int credential122(const char *s, char *d, unsigned cap)
{
    unsigned n = 0;
    while (*s)
    {
        unsigned c = (uint8_t)*s++;
        if (c == 0xc3)
        {
            unsigned q = (uint8_t)*s;
            if (q == 0x84 || q == 0x96 || q == 0x9c || q == 0x9f || q == 0xa4 || q == 0xb6 ||
                q == 0xbc)
            {
                c = q + 0x40;
                s++;
            }
        }
        if (!((c >= 32 && c <= 126) || umlaut122(c)) || n + 1 >= cap)
        {
            wipe70(d, cap);
            return 0;
        }
        d[n++] = (char)c;
    }
    d[n] = 0;
    return n != 0;
}
static inline char *put122(char *p, const char *s)
{
    while (*s)
        *p++ = *s++;
    return p;
}
static inline char *dec122(char *p, unsigned v)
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
static inline char *path_text122(char *p, const share122_config *c, unsigned id)
{
    char n[7];
    id122(id, n);
    p = put122(p, c->root);
    if (p[-1] != '\\')
        *p++ = '\\';
    p = put122(p, n);
    *p++ = '\\';
    *p = 0;
    return p;
}
static inline int canonical122(share122_config *c)
{
    char packed[256], out[121], *p = out;
    const char *s = packed;
    if (!root72(c->root, packed) || !*packed || len70(packed) > 231)
        return 0;
    p = put122(p, "C:\\");
    while (*s)
    {
        char name[13];
        unsigned n = unpack72(s, name);
        if ((unsigned)(p - out) + n + 1 >= sizeof out)
            return 0;
        p = put122(p, name);
        *p++ = '\\';
        s += 11;
        if (*s)
            s++;
    }
    *p = 0;
    shcopy122(c->root, out);
    return 1;
}
/* Zero/zero means the legacy automatic range, only used for old files and
 * in-memory defaults. New files contain the effective numeric range. */
static inline unsigned passive_default129(unsigned port)
{
    return port >= 1024 && port <= 65535u - FTP129_SLOTS ? port + 1 : 49152u;
}
static inline unsigned passive_start129(const share122_config *c)
{
    return c->passive_start ? c->passive_start : passive_default129(c->port);
}
static inline unsigned passive_end129(const share122_config *c)
{
    return c->passive_end ? c->passive_end : passive_default129(c->port) + FTP129_SLOTS - 1;
}
static inline int valid_pasv_ip129(uint32_t ip)
{
    return (ip >> 24) > 0 && (ip >> 24) < 224;
}
static inline int valid_nat129(const share122_config *c)
{
    unsigned lo = passive_start129(c), hi = passive_end129(c);
    if ((!c->passive_start) != (!c->passive_end) || lo < 1024 || hi > 65535 || hi < lo ||
        hi - lo + 1 < FTP129_SLOTS)
        return 0;
    if (c->port >= lo && c->port <= hi)
        return 0;
    if (!c->data_timeout || c->data_timeout > FTP129_TIMEOUT_MAX || c->nat_mode > 1)
        return 0;
    return (!c->pasv_ip && !c->nat_mode) || valid_pasv_ip129(c->pasv_ip);
}
static inline char *ip_text129(char *p, uint32_t ip)
{
    for (unsigned i = 0; i < 4; i++)
    {
        p = dec122(p, (ip >> (24 - i * 8)) & 255);
        if (i != 3)
            *p++ = '.';
    }
    *p = 0;
    return p;
}
static inline int valid122(const share122_config *c)
{
    char p[256];
    if (!valid_nat129(c))
        return 0;
    if (!c->port || c->port > 65535 || c->next < 2 || c->next > 1000000 ||
        c->count > SHARE122_MAX || len70(c->root) > 120 || !root72(c->root, p) || !*p ||
        len70(p) > 231)
        return 0;
    for (unsigned i = 0; i < c->count; i++)
    {
        const share122_user *u = &c->users[i];
        if (u->id < 2 || u->id >= c->next || u->blocked > 1 || !username122(u->user) ||
            !field122(u->first, 32) || !field122(u->last, 32) || !field122(u->pass, 24) ||
            (!u->sealed && !*u->pass))
            return 0;
        for (unsigned j = 0; j < i; j++)
            if (u->id == c->users[j].id || user_eq122(u->user, c->users[j].user))
                return 0;
    }
    return 1;
}
static inline int dir122(const share122_config *c, unsigned id, char *p)
{
    char r[256], n[7];
    if (id < 1 || id > 999999)
        return 0;
    id122(id, n);
    return root72(c->root, r) && file_path72(r, n, p);
}
/* PBKDF2-HMAC-SHA256, 1 block, big-endian block index 1. This prototype's
 * work factor is deliberately bounded for the cooperative i386 guest. */
static inline void derive122(const char *password, const uint8_t salt[16], uint8_t out[32])
{
    uint8_t block[20], u[32];
    unsigned n = len70(password);
    for (unsigned i = 0; i < 16; i++)
        block[i] = salt[i];
    block[16] = block[17] = block[18] = 0;
    block[19] = 1;
    hmac_sha25675(password, n, block, sizeof block, u);
    for (unsigned i = 0; i < 32; i++)
        out[i] = u[i];
    for (unsigned j = 1; j < SHARE122_ROUNDS; j++)
    {
        hmac_sha25675(password, n, u, sizeof u, u);
        for (unsigned i = 0; i < 32; i++)
            out[i] ^= u[i];
    }
    wipe70(block, sizeof block);
    wipe70(u, sizeof u);
}
static inline int checkpass122(const share122_user *u, const char *pass)
{
    uint8_t v[32];
    unsigned diff = 0;
    if (!u->sealed || !*pass || !field122(pass, 24))
        return 0;
    derive122(pass, u->salt, v);
    for (unsigned i = 0; i < 32; i++)
        diff |= v[i] ^ u->verifier[i];
    wipe70(v, sizeof v);
    return !diff;
}
/* No CSPRNG API is available in this guest. Salt diversification uses the
 * date, network clock/MAC, monotonic account ID and per-process counter;
 * these are uniqueness inputs, NOT a source of secret random numbers. */
static inline void seal122(share122_config *c)
{
    static unsigned serial;
    rede_net70 q = {0};
    uint32_t date = RedeGetDate();
    (void)call105(&q, N70_INFO);
    for (unsigned i = 0; i < c->count; i++)
    {
        share122_user *u = &c->users[i];
        if (!*u->pass)
            continue;
        sha25675 h;
        uint8_t digest[32];
        unsigned nonce = ++serial;
        sha256_init75(&h);
        sha256_update75(&h, &date, sizeof date);
        sha256_update75(&h, &q.now, sizeof q.now);
        sha256_update75(&h, q.mac, sizeof q.mac);
        sha256_update75(&h, &nonce, sizeof nonce);
        sha256_update75(&h, &u->id, sizeof u->id);
        sha256_update75(&h, u->user, len70(u->user));
        sha256_update75(&h, c->root, len70(c->root));
        sha256_update75(&h, u->salt, sizeof u->salt);
        sha256_final75(&h, digest);
        for (unsigned j = 0; j < 16; j++)
            u->salt[j] = digest[j];
        derive122(u->pass, u->salt, u->verifier);
        u->sealed = 1;
        wipe70(u->pass, sizeof u->pass);
        wipe70(digest, sizeof digest);
    }
}
static inline char *hex122(char *p, const uint8_t *s, unsigned n)
{
    const char *h = "0123456789ABCDEF";
    while (n--)
    {
        unsigned c = *s++;
        *p++ = h[c >> 4];
        *p++ = h[c & 15];
    }
    return p;
}
static inline int unhex122(uint8_t *d, unsigned n, const char *s)
{
    if (len70(s) != n * 2)
        return 0;
    while (n--)
    {
        unsigned v = 0;
        for (int i = 0; i < 2; i++)
        {
            int c = up70((uint8_t)*s++);
            if (c >= '0' && c <= '9')
                c -= '0';
            else if (c >= 'A' && c <= 'F')
                c = c - 'A' + 10;
            else
                return 0;
            v = v * 16 + c;
        }
        *d++ = (uint8_t)v;
    }
    return 1;
}
/* Call only with validated and sealed records. Maximum encoded size is
 * bounded by SHARE122_MAX and the fixed-length fields (under 32 KiB). */
static inline unsigned encode122(const share122_config *c, char *b)
{
    char *p = b, n[7];
    p = put122(p, "[FTP]\r\nVersion=1\r\nPort=");
    p = dec122(p, c->port);
    p = put122(p, "\r\nNextID=");
    p = dec122(p, c->next);
    p = put122(p, "\r\nShare=");
    p = put122(p, c->root);
    p = put122(p, "\r\nPASVAddress=");
    p = ip_text129(p, c->pasv_ip);
    p = put122(p, "\r\nPassivePortStart=");
    p = dec122(p, passive_start129(c));
    p = put122(p, "\r\nPassivePortEnd=");
    p = dec122(p, passive_end129(c));
    p = put122(p, "\r\nDataTimeout=");
    p = dec122(p, c->data_timeout);
    p = put122(p, "\r\nNATMode=");
    p = dec122(p, c->nat_mode);
    p = put122(p, "\r\n\r\n[Public]\r\nID=000001\r\nReadOnly=1\r\nPath=");
    p = path_text122(p, c, 1);
    p = put122(p, "\r\n");
    for (unsigned i = 0; i < c->count; i++)
    {
        const share122_user *u = &c->users[i];
        id122(u->id, n);
        p = put122(p, "\r\n[User");
        p = put122(p, n);
        p = put122(p, "]\r\nUsername=");
        p = put122(p, u->user);
        p = put122(p, "\r\nFirstName=");
        p = put122(p, u->first);
        p = put122(p, "\r\nLastName=");
        p = put122(p, u->last);
        p = put122(p, "\r\nSalt=");
        p = hex122(p, u->salt, 16);
        p = put122(p, "\r\nVerifier=");
        p = hex122(p, u->verifier, 32);
        p = put122(p, "\r\nBlocked=");
        p = dec122(p, u->blocked);
        p = put122(p, "\r\nPath=");
        p = path_text122(p, c, u->id);
        p = put122(p, "\r\n");
    }
    *p = 0;
    return (unsigned)(p - b);
}
static inline int section_ok122(int section, unsigned seen)
{
    return (section == 1 && (seen == 15 || seen == 511)) || (section == 2 && seen == 7) ||
           (section == 3 && seen == 127);
}
static inline int decode122(share122_config *c, char *b)
{
    defaults122(c);
    int section = 0, public_seen = 0;
    unsigned seen = 0;
    share122_user *u = 0;
    while (*b)
    {
        char *l = b;
        while (*b && *b != '\n')
            b++;
        if (*b)
            *b++ = 0;
        unsigned n = len70(l);
        if (n && l[n - 1] == '\r')
            l[--n] = 0;
        if (!n || *l == ';' || *l == '#')
            continue;
        if (*l == '[')
        {
            if (section && !section_ok122(section, seen))
                return 0;
            if (section == 3)
                u->sealed = 1;
            seen = 0;
            if (eq70(l, "[FTP]") && !section)
            {
                section = 1;
                continue;
            }
            if (eq70(l, "[Public]") && section == 1)
            {
                section = 2;
                public_seen = 1;
                continue;
            }
            if (!public_seen || section < 2 || n != 12 || l[11] != ']' || l[1] != 'U' ||
                l[2] != 's' || l[3] != 'e' || l[4] != 'r' || c->count == SHARE122_MAX)
                return 0;
            l[11] = 0;
            u = &c->users[c->count++];
            if (!number70(l + 5, &u->id, 999999))
                return 0;
            section = 3;
            continue;
        }
        char *v = l;
        while (*v && *v != '=')
            v++;
        if (!*v)
            return 0;
        *v++ = 0;
        unsigned bit = 0;
        if (section == 1)
        {
            if (eq70(l, "Version"))
            {
                bit = 1;
                if (!eq70(v, "1"))
                    return 0;
            }
            else if (eq70(l, "Port"))
            {
                bit = 2;
                if (!number70(v, &c->port, 65535))
                    return 0;
            }
            else if (eq70(l, "NextID"))
            {
                bit = 4;
                if (!number70(v, &c->next, 1000000))
                    return 0;
            }
            else if (eq70(l, "Share"))
            {
                bit = 8;
                if (len70(v) > 120)
                    return 0;
                shcopy122(c->root, v);
                if (!canonical122(c))
                    return 0;
            }
            else if (eq70(l, "PASVAddress"))
            {
                bit = 16;
                if (!parse_ip70(v, &c->pasv_ip))
                    return 0;
            }
            else if (eq70(l, "PassivePortStart"))
            {
                bit = 32;
                if (!number70(v, &c->passive_start, 65535) || !c->passive_start)
                    return 0;
            }
            else if (eq70(l, "PassivePortEnd"))
            {
                bit = 64;
                if (!number70(v, &c->passive_end, 65535) || !c->passive_end)
                    return 0;
            }
            else if (eq70(l, "DataTimeout"))
            {
                bit = 128;
                if (!number70(v, &c->data_timeout, FTP129_TIMEOUT_MAX))
                    return 0;
            }
            else if (eq70(l, "NATMode"))
            {
                bit = 256;
                if (!number70(v, &c->nat_mode, 1))
                    return 0;
            }
        }
        else if (section == 2)
        {
            if (eq70(l, "ID"))
            {
                bit = 1;
                if (!eq70(v, "000001"))
                    return 0;
            }
            else if (eq70(l, "ReadOnly"))
            {
                bit = 2;
                if (!eq70(v, "1"))
                    return 0;
            }
            else if (eq70(l, "Path"))
            {
                char expected[140];
                path_text122(expected, c, 1);
                bit = 4;
                if (!eq70(v, expected))
                    return 0;
            }
        }
        else if (section == 3)
        {
            if (eq70(l, "Username"))
            {
                bit = 1;
                if (!username122(v))
                    return 0;
                shcopy122(u->user, v);
            }
            else if (eq70(l, "FirstName"))
            {
                bit = 2;
                if (!field122(v, 32))
                    return 0;
                shcopy122(u->first, v);
            }
            else if (eq70(l, "LastName"))
            {
                bit = 4;
                if (!field122(v, 32))
                    return 0;
                shcopy122(u->last, v);
            }
            else if (eq70(l, "Salt"))
            {
                bit = 8;
                if (!unhex122(u->salt, 16, v))
                    return 0;
            }
            else if (eq70(l, "Verifier"))
            {
                bit = 16;
                if (!unhex122(u->verifier, 32, v))
                    return 0;
            }
            else if (eq70(l, "Blocked"))
            {
                bit = 32;
                if (!number70(v, &u->blocked, 1))
                    return 0;
            }
            else if (eq70(l, "Path"))
            {
                char expected[140];
                path_text122(expected, c, u->id);
                bit = 64;
                if (!eq70(v, expected))
                    return 0;
            }
        }
        if (!bit || (seen & bit))
            return 0;
        seen |= bit;
    }
    if (section == 3 && section_ok122(section, seen))
        u->sealed = 1;
    return public_seen && section_ok122(section, seen) && valid122(c);
}
/* Distinguish an absent file from an unreadable one by checking the directory.
 * Do not substitute defaults on a failed directory read. */
static inline int entry122(const char *dir, const char *name, unsigned *attr)
{
    static rede_dirent54 entries[32];
    rede_request54 r;
    for (unsigned off = 0; off < 65536; off += 32)
    {
        if (fs72(R54_LIST, dir, off, entries, 32, &r) || r.result > 32)
            return -1;
        for (unsigned j = 0; j < r.result; j++)
            if (eq70(entries[j].name, name))
            {
                *attr = entries[j].attr;
                return 1;
            }
        if (r.result < 32)
            return 0;
    }
    return -1;
}
static inline int config_exists122(void)
{
    unsigned a;
    int rc = entry122("", SHARE122_DIR, &a);
    if (rc <= 0)
        return rc;
    if (!(a & 16))
        return -1;
    rc = entry122(SHARE122_DIR, "SHARE   INI", &a);
    return rc == 1 && (a & 16) ? -1 : rc;
}
static inline int load122(share122_config *c, char *b)
{
    rede_request54 r;
    defaults122(c);
#ifdef REDE_REGISTRY214
    if(fs72(R54_FTP_GET214,"",0,b,SHARE122_CAP,&r))return -1;
    if(r.result){if(r.result>=SHARE122_CAP)return -1;for(unsigned i=0;i<r.result;i++)if(!b[i])return -1;b[r.result]=0;return decode122(c,b)?1:-1;}
#endif
    int exists = config_exists122();
    if (exists <= 0)
        return exists;
    if (fs72(R54_OPEN, SHARE122_INI, 0, 0, 0, &r))
        return -1;
    unsigned size = r.size;
    if (!size || size >= SHARE122_CAP)
        return -1;
    for (unsigned off = 0; off < size;)
    {
        unsigned n = size - off;
        if (n > 4096)
            n = 4096;
        if (fs72(R54_READ, SHARE122_INI, off, b + off, n, &r) || r.result != n)
            return -1;
        off += n;
    }
    for (unsigned i = 0; i < size; i++)
        if (!b[i])
            return -1;
    b[size] = 0;
    if(!decode122(c,b))return -1;
#ifdef REDE_REGISTRY214
    /* Import validated legacy settings once; encode again because decode is destructive. */
    unsigned n=encode122(c,b);
    if(r.writable&&(n>=SHARE122_CAP||fs72(R54_FTP_SET214,"",0,b,n,&r)||r.result!=n))return -1;
#endif
    return 1;
}
static inline int mkdir122(const char *p)
{
    rede_request54 r;
    return fs72(R54_DIR, p, 0, 0, 0, &r) && fs72(R54_MKDIR, p, 0, 0, 0, &r);
}
static inline int mkdir_tree122(char *p)
{
    unsigned n = len70(p);
    for (unsigned i = 11; i < n; i += 12)
    {
        char ch = p[i];
        p[i] = 0;
        int rc = mkdir122(p);
        p[i] = ch;
        if (rc)
            return -1;
    }
    return mkdir122(p);
}
static inline int attr122(const char *p)
{
    rede_request54 r = {0};
    r.version = REDE54_ABI;
    r.op = R54_ATTR;
    r.flags = 2;
    shcopy122(r.path, p);
    return RedeFsCall(&r) || !(r.attr & 2) ? -1 : 0;
}
static inline int save122(share122_config *c, char *b)
{
    rede_request54 r;
    char p[256];
    if (!canonical122(c) || !valid122(c) || fs72(R54_MOUNT, "", 0, 0, 0, &r) || !r.writable ||
        mkdir122(SHARE122_DIR) || !root72(c->root, p) || mkdir_tree122(p))
        return 0;
    #ifndef REDE_REGISTRY214
    int exists = config_exists122();
    if (exists < 0)
        return 0;
    unsigned a;
    if (entry122(SHARE122_DIR, "SHARE   TMP", &a) != 0)
        return 0;
#endif
    for (unsigned i = 0; i <= c->count; i++)
    {
        if (!dir122(c, i ? c->users[i - 1].id : 1, p) || mkdir122(p))
            return 0;
    }
    seal122(c);
    unsigned n = encode122(c, b);
    #ifdef REDE_REGISTRY214
    return n<SHARE122_CAP&&!fs72(R54_FTP_SET214,"",0,b,n,&r)&&r.result==n;
#else
    if (n >= SHARE122_CAP || fs72(R54_CREATE, SHARE122_TMP, 0, 0, 0, &r))
        return 0;
    int ok = 0;
    if (attr122(SHARE122_TMP))
        goto done;
    for (unsigned off = 0; off < n;)
    {
        unsigned k = n - off;
        if (k > 4096)
            k = 4096;
        if (fs72(R54_EXTEND, SHARE122_TMP, off, b + off, k, &r) || r.result != k)
            goto done;
        off += k;
    }
    if (exists && attr122(SHARE122_INI))
        goto done;
    if (fs72(exists ? R54_REPLACE117 : R54_RENAME117, SHARE122_TMP, 0, (void *)SHARE122_INI,
             sizeof SHARE122_INI, &r))
        goto done;
    ok = 1;
done:
    if (!ok)
        (void)fs72(R54_DELETE, SHARE122_TMP, 0, 0, 0, &r);
    return ok;
#endif
}
#endif
