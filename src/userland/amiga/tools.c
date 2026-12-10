#include "adf.h"
#include "../netapps/common.h"
#include "../shell32/abi.h"
#ifndef AMIGA_TOOL_ROLE
#define AMIGA_TOOL_ROLE 0
#endif
static char file[12];
static int formatting179;
static unsigned allocated179;
static unsigned skip, seen, emitted;
static int graphical;
static char directory[128];
static int pack(const char *s)
{
    unsigned n = 0, e = 0;
    for (unsigned i = 0; i < 11; i++)
        file[i] = ' ';
    file[11] = 0;
    while (*s && *s != '.')
    {
        int c = up70(*s++);
        if (n == 8 || !((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-'))
            return 0;
        file[n++] = c;
    }
    if (!n || *s++ != '.')
        return 0;
    while (*s)
    {
        if (e == 3)
            return 0;
        file[8 + e++] = up70(*s++);
    }
    return e == 3 && file[8] == 'A' && file[9] == 'D' && file[10] == 'F';
}
static void req(rede_request54 *r, unsigned op)
{
    *r = (rede_request54){0};
    r->version = REDE54_ABI;
    r->op = op;
    for (unsigned i = 0; i < 12; i++)
        r->path[i] = file[i];
}
static int io(unsigned op, unsigned n, void *b)
{
    rede_request54 r;
    req(&r, op);
    r.offset = n * 512;
    r.length = 512;
    r.buffer = (uint32_t)(uintptr_t)b;
    return !RedeFsCall(&r) && r.result == 512;
}
static void select_file177(void *c)
{
    if (c)
        for (unsigned i = 0; i < 12; i++)
            file[i] = ((const char *)c)[i];
}
static int rd(void *c, unsigned n, unsigned char *b)
{
    select_file177(c);
    return io(R54_READ, n, b);
}
static int wr(void *c, unsigned n, const unsigned char *b)
{
    select_file177(c);
    return io(R54_WRITE, n, (void *)b);
}
static int visit(void *c, const char *s, int dir, unsigned size)
{
    rede_app70 *r = c;
    if (seen++ < skip)
        return 1;
    if (r->length + len70(s) + 24 >= APP70_OUT)
        return 0;
    if (graphical)
    {
        out70(r, dir ? "D" : "F");
        out70(r, s);
        out70(r, "\n");
        emitted++;
        return 1;
    }
    out70(r, s);
    out70(r, dir ? " <DIR>\n" : " ");
    if (!dir)
    {
        num70(r, size);
        out70(r, " bytes\n");
    }
    emitted++;
    return 1;
}
static int listing(rede_app70 *r)
{
    adf174 d = {0, rd, wr};
    seen = emitted = 0;
    if (graphical && !skip)
    {
        unsigned free, total;
        if (!adf_space(&d, &free, &total))
            return fail70(r, "Invalid ADF bitmap");
        out70(r, "S");
        num70(r, free);
        out70(r, "/");
        num70(r, total);
        out70(r, "\n");
    }
    int rc = adf_dir(&d, directory, visit, r);
    skip += emitted;
    if (!rc)
        return fail70(r, "DIR failed (path, invalid image or I/O error)");
    if (rc == 2)
    {
        r->status = APP70_RUNNING;
        return 0;
    }
    if (!skip && !graphical)
        out70(r, "Empty directory.\n");
    return done70(r);
}
static char *field177(char *s)
{
    while (*s && *s != 31)
        s++;
    if (!*s)
        return 0;
    *s = 0;
    return s + 1;
}
static int transfer177(rede_app70 *r, char *p)
{
    char src[12], dst[12];
    for (unsigned i = 0; i < 12; i++)
        src[i] = file[i];
    adf174 a = {src, rd, wr}, b = {dst, rd, wr};
    unsigned mode = (unsigned char)*p++;
    if (mode == 'D')
    {
        if (!adf_remove(&a, p))
            return fail70(r, "Delete failed (protected, invalid or I/O error)");
        out70(r, "Deleted.\n");
        return done70(r);
    }
    char *target = field177(p);
    if (!target)
        return fail70(r, "Invalid transfer arguments");
    char *path = field177(target);
    if (!path || !pack(target))
        return fail70(r, "Invalid target image");
    for (unsigned i = 0; i < 12; i++)
        dst[i] = file[i];
    rede_request54 q;
    req(&q, R54_OPEN);
    if (RedeFsCall(&q) || q.size != ADF_BYTES)
        return fail70(r, "Target ADF not found");
    int same = eq70(src, dst), inside = 0;
    if (mode == 'M' && same)
    {
        char parent[128];
        unsigned len = len70(p), split = 0;
        if (len >= sizeof parent)
            return fail70(r, "Invalid source path");
        for (unsigned i = 0; i < len; i++)
            if (p[i] == '/')
                split = i;
        for (unsigned i = 0; i < split; i++)
            parent[i] = p[i];
        parent[split] = 0;
        if (eq70(parent, path))
        {
            out70(r, "Already in target directory.\n");
            return done70(r);
        }
        inside = adf_inside(&a, p, path);
        if (inside < 0)
            return fail70(r, "Invalid move destination");
    }
    if ((mode != 'C' && mode != 'M') || !adf_clone(&a, p, &b, path))
        return fail70(r, "Copy failed (space, invalid tree or I/O error)");
    if (mode == 'M' && !inside)
    {
        if (!adf_remove(&a, p))
            return fail70(r, "Copy succeeded, source retained (delete failed)");
        out70(r, "Moved.\n");
    }
    else
        out70(r, "Copied.\n");
    return done70(r);
}
static int format_fail179(rede_app70 *r)
{
    rede_request54 q;
    formatting179 = 0;
    req(&q, R54_DELETE);
    if (RedeFsCall(&q))
        return fail70(r, "ADF format failed; incomplete file could not be removed");
    return fail70(r, "ADF format failed");
}
static int format_progress179(rede_app70 *r, unsigned percent)
{
    out70(r, "P");
    num70(r, percent);
    r->status = APP70_RUNNING;
    return 0;
}
static int format_step179(rede_app70 *r)
{
    if (allocated179 < ADF_BYTES)
    {
        rede_request54 q;
        req(&q, R54_TRUNCATE);
        unsigned n = allocated179 + 128u * 1024u;
        if (n > ADF_BYTES)
            n = ADF_BYTES;
        q.length = n;
        if (RedeFsCall(&q) || q.size != n)
            return format_fail179(r);
        allocated179 = n;
        return format_progress179(r, allocated179 * 95u / ADF_BYTES);
    }
    if (allocated179 == ADF_BYTES)
    {
        adf174 d = {0, rd, wr};
        if (!adf_format_empty179(&d, "Empty") || !adf_probe(&d))
            return format_fail179(r);
        allocated179++;
        return format_progress179(r, 100);
    }
    formatting179 = 0;
    out70(r, "880 KiB OFS image created.\n");
    return done70(r);
}
#ifdef _WIN32
/* SYS: is a read-only alias of the actual ISO application directory. */
static int sys_dir181(rede_app70 *r)
{
    rede_cd56 q = {0};
    const char *p = "D:/AMIGA/APPS";
    for (unsigned i = 0; p[i]; i++)
        q.path[i] = p[i];
    for (unsigned i = 0; i < 64; i++)
    {
        if (RedeCdNext(&q))
            return fail70(r, "SYS: unavailable");
        if (!q.result)
            return done70(r);
        if (eq70(q.name, ".") || eq70(q.name, ".."))
            continue;
        if (r->length + len70(q.name) + 2 >= APP70_OUT)
            return fail70(r, "SYS: listing too long");
        out70(r, q.name);
        out70(r, "\n");
    }
    return fail70(r, "SYS: listing limit");
}
#endif
int app_entry(rede_app70 *r)
{
#ifdef _WIN32
    if (r->op == APP70_START && AMIGA_TOOL_ROLE == 3 && eq70(r->input, ":SYS"))
        return sys_dir181(r);
#endif
    if (r->op == APP70_STEP)
        return formatting179 ? format_step179(r) : listing(r);
    if (r->op != APP70_START)
        return done70(r);
    char *p = r->input;
    while (*p && *p != '|')
        p++;
    if (*p != '|')
        return fail70(r, "Missing image/path separator");
    *p++ = 0;
    if (!pack(r->input))
        return fail70(r, "ADF filename must use 8.3 format");
    rede_request54 q = {0};
    q.version = REDE54_ABI;
    q.op = R54_MOUNT;
    if (RedeFsCall(&q))
    {
        if (q.result == D115_BLANK)
            return fail70(r, "C: blank disk; prepare the FAT32 carrier separately");
        if (q.result == D115_SIGNATURE)
            return fail70(r, "C: not a ReactOS DE FAT32 carrier");
        if (q.result == D115_MIRROR)
            return fail70(r, "C: FAT32 mirror mismatch");
        return fail70(r, "C: FAT32 unavailable");
    }
    adf174 d = {0, rd, wr};
    req(&q, R54_OPEN);
    int exists = !RedeFsCall(&q);
    if (AMIGA_TOOL_ROLE == 1 || (!AMIGA_TOOL_ROLE && eq70(r->program, "FORMAT.EXE")))
    {
        if (exists)
            return fail70(r, "Image already exists; choose a new name");
        req(&q, R54_CREATE);
        if (RedeFsCall(&q))
            return fail70(r, "Cannot create ADF");
        formatting179 = 1;
        allocated179 = 0;
        return format_progress179(r, 0);
    }

    if (!exists || q.size != ADF_BYTES)
        return fail70(r, "ADF not found or invalid size");
    if (!adf_probe(&d))
        return fail70(r, "Invalid or unsupported ADF (OFS/bitmap)");
    if (AMIGA_TOOL_ROLE == 5 || (!AMIGA_TOOL_ROLE && eq70(r->program, "FILEOP.EXE")))
        return transfer177(r, p);
    if (AMIGA_TOOL_ROLE == 4 || (!AMIGA_TOOL_ROLE && eq70(r->program, "MOUNT.EXE")))
    {
        out70(r, "ADF mounted (OFS).\n");
        return done70(r);
    }
    int dir_tool = AMIGA_TOOL_ROLE == 3 || (!AMIGA_TOOL_ROLE && eq70(r->program, "DIR.EXE"));
    if (dir_tool && eq70(p, ":MOUNT"))
    {
        out70(r, "ADF mounted (OFS).\n");
        return done70(r);
    }
    if (dir_tool && p[0] == ':' && p[1] == 'C' && p[2] == 'D' && p[3] == '/')
    {
        if (!adf_isdir(&d, p + 4))
            return fail70(r, "Directory not found");
        return done70(r);
    }
    if (AMIGA_TOOL_ROLE == 2 || (!AMIGA_TOOL_ROLE && eq70(r->program, "MKDIR.EXE")))
    {
        if (!adf_mkdir(&d, p))
            return fail70(r, "MKDIR failed (path, duplicate, bitmap or I/O error)");
        out70(r, "Directory created.\n");
        return done70(r);
    }
    graphical = p[0] == ':' && p[1] == 'G' && p[2] == 'U' && p[3] == 'I' && p[4] == '/';
    if (graphical)
        p += 5;
    if (len70(p) >= sizeof directory)
    {
        return fail70(r, "Path too long");
    }
    unsigned i = 0;
    do
    {
        directory[i] = p[i];
    } while (p[i++]);
    skip = 0;
    return listing(r);
}
