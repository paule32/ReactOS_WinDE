/* Standalone Ring-3 DOS Prompt file commands. Only KERNEL32 sees the
   volume service. Never overwrite a destination or remove an unverified source. */
#include "common.h"
#include "../shell32/abi.h"
#include "../shell32/heap.h"

static int call261(unsigned op, const char *path, void *data, unsigned size, unsigned *value)
{
    rede_request54 r = {
        .version = REDE54_ABI, .op = op, .length = size, .buffer = (uint32_t)(uintptr_t)data};
    unsigned n = len70(path);
    if (n >= sizeof r.path)
        return 0;
    for (unsigned i = 0; i <= n; i++)
        r.path[i] = path[i];
    if (RedeFsCall(&r))
        return 0;
    if (value)
        *value = op == R54_OPEN ? r.size : r.result;
    if (op == R54_MOUNT)
        return r.writable != 0;
    return (op != R54_FETCH250 && op != R54_STORE250) || r.result == size;
}
static int sameFolder261(const char *a, const char *b)
{
    unsigned n = len70(a);
    if (n < 11 || n != len70(b))
        return 0;
    for (unsigned i = 0; i < n - 11; i++)
        if (a[i] != b[i])
            return 0;
    return 1;
}
/* Convert an ISO leaf only if it is representable without information loss. */
static int isoLeaf261(const char *s, char out[12])
{
    const char *leaf = s;
    while (*s)
        if (*s++ == '/')
            leaf = s;
    unsigned pos = 0, dot = 0;
    for (unsigned i = 0; i < 11; i++)
        out[i] = ' ';
    out[11] = 0;
    while (*leaf)
    {
        int c = up70(*leaf++);
        if (c == '.' && !dot && pos)
        {
            pos = 8;
            dot = 1;
            continue;
        }
        if (pos >= (dot ? 11u : 8u) ||
            !((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-'))
            return 0;
        out[pos++] = (char)c;
    }
    return pos && (!dot || pos > 8);
}
static int readIso261(rede_cd56 *cd, unsigned char *data, unsigned n)
{
    cd->op = R56_READ;
    for (unsigned off = 0; off < n;)
    {
        cd->offset = off;
        cd->length = n - off > REDE54_IO ? REDE54_IO : n - off;
        cd->buffer = (uint32_t)(uintptr_t)(data + off);
        if (RedeCdRead(cd) || cd->result != cd->length)
            return 0;
        off += cd->length;
    }
    return 1;
}
static int transfer261(rede_app70 *r, const char *source, const char *dest, int move)
{
    unsigned n = 0;
    int iso = source[0] == 'D';
    const char *from = source + 2;
    rede_cd56 cd = {.version = REDE54_ABI, .op = R56_STAT};
    if (iso)
    {
        for (unsigned i = 0; source[i]; i++)
            cd.path[i] = source[i];
        if (RedeCdStat(&cd) || cd.attr & 16)
            return fail70(r, "ISO source file not found.");
        n = cd.size;
    }
    else if (!call261(R54_OPEN, from, 0, 0, &n))
        return fail70(r, "Source file not found.");
    char to[256];
    unsigned k = len70(dest);
    for (unsigned i = 0; i <= k; i++)
        to[i] = dest[i];
    if (!k || call261(R54_DIR, to, 0, 0, 0))
    {
        if (k + 13 > sizeof to)
            return fail70(r, "Destination path too long.");
        if (k)
            to[k++] = '/';
        if (iso)
        {
            if (!isoLeaf261(source, to + k))
                return fail70(r, "Specify an explicit 8.3 file name.");
        }
        else
        {
            const char *leaf = from + len70(from) - 11;
            for (unsigned i = 0; i < 12; i++)
                to[k + i] = leaf[i];
        }
    }
    if (call261(R54_OPEN, to, 0, 0, 0) || call261(R54_DIR, to, 0, 0, 0))
        return fail70(r, "Destination already exists. Nothing overwritten.");
    if (move && sameFolder261(from, to))
    {
        if (!call261(R54_RENAME117, from, to, len70(to) + 1, 0))
            return fail70(r, "Rename failed. Check source and permissions.");
    }
    else
    {
        unsigned char *data = HeapAlloc(GetProcessHeap(), 0, n ? n : 1);
        if (!data)
            return fail70(r, "Insufficient memory for file transfer.");
        int ok = iso ? readIso261(&cd, data, n) : call261(R54_FETCH250, from, data, n, 0);
        static rede_store250 d;
        d = (rede_store250){(uint32_t)(uintptr_t)data, 0, 0};
        int saved = ok && call261(R54_STORE250, to, &d, n, 0);
        HeapFree(GetProcessHeap(), 0, data);
        if (!ok)
            return fail70(r, "Cannot read source. Nothing copied.");
        if (!saved)
            return fail70(r, "Copy failed. Check folder, disk space and permissions.");
        if (move && !call261(R54_DELETE, from, 0, 0, 0))
            return fail70(r,
                          "Destination verified, but source could not be deleted. Both retained.");
    }
    num70(r, n);
    out70(r, move ? " bytes moved.\n" : " bytes copied.\n");
    return done70(r);
}
int app_entry(rede_app70 *r)
{
    if (!r || r->version != REDE_APP70_ABI)
        return 1;
    r->length = 0;
    if (r->op != APP70_START)
        return done70(r);
    r->input[APP70_IN - 1] = 0;
    const char *a = r->input;
    unsigned n = len70(a);
    const char *b = n + 1 < APP70_IN ? a + n + 1 : "";
    int md = FILE_ROLE261 == 1, cp = FILE_ROLE261 == 2, mv = FILE_ROLE261 == 3;
    if (n < 3 || a[1] != ':' || ((cp || mv) ? !*b : !!*b))
        return fail70(r, md   ? "Usage: MD directory / MKDIR directory"
                         : cp ? "Usage: COPY source destination"
                         : mv ? "Usage: MOVE source destination"
                              : "Usage: DEL file / DELETE file / RM file");
    if ((a[0] != 'C' && !(cp && a[0] == 'D')) ||
        (*b && ((b[0] != 'C' && b[0] != 'F') || b[1] != ':')))
        return fail70(r, "Write access only on C:. COPY can read D:.");
    if (a[0] == 'C' && (n - 2) % 12 != 11)
        return fail70(r, "Invalid source path.");
    if (!call261(R54_MOUNT, "", 0, 0, 0))
        return fail70(r, "C: unavailable or read-only. Run DISKINFO C:.");
    if (b[0] == 'F' && !call261(R54_DIR, b + 2, 0, 0, 0))
        return fail70(r, "Destination directory not found.");
    if (cp || mv)
        return transfer261(r, a, b + 2, mv);
    if (!call261(md ? R54_MKDIR : R54_DELETE, a + 2, 0, 0, 0))
        return fail70(r, md ? "Cannot create directory. Check parent and existing names."
                            : "Cannot delete file. Check name and permissions.");
    out70(r, md ? "Directory created.\n" : "File deleted.\n");
    return done70(r);
}
