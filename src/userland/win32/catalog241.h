/* Each entry contains an 8.3 path, not an array index or a pointer into the
 * current list. Open documents retain their own paths across list mutations. */
enum
{
    PER_GROUP241 = 128,
    PROJECT_CAP241 = 16 + 7 * PER_GROUP241 * (PATH241 + 1)
};
typedef struct
{
    char path[PATH241];
} Path241;
typedef struct
{
    Path241 entries[PER_GROUP241];
    int count, index, page;
} Group241;
static Group241 catalog[7];
static Path241 opened241[7];
static char fileTitles241[7][48];
static char projectName241[PATH241] = "DBIDE   PRJ";
static unsigned char oldProject241[PROJECT_CAP241], newProject241[PROJECT_CAP241];
static int projectSize241;
static int locked241;
static char selectedLabel241[13];

static const char *chosen241(int cat)
{
    Group241 *g = catalog + cat;
    return g->count ? g->entries[g->index].path : "";
}
static void display_path241(char *dst, unsigned size, int cat, const char *path, int onDisk)
{
    if (!onDisk && equal(path, fatnames[cat]))
    {
        copy(dst, size, "D:/WIN32/PROJECT/");
        append(dst, size, files[cat]);
    }
    else
        path_text241(dst, size, path);
}
static void show_path241(int cat)
{
    const char *path = chosen241(cat);
    int local = !equal(path, fatnames[cat]) ||
                (fat_call(R54_MOUNT, "", 0, 0, 0) >= 0 && fat_call(R54_OPEN, path, 0, 0, 0) >= 0);
    display_path241(message, sizeof message, cat, path, local);
}
static const char *label241(int cat)
{
    const char *path = chosen241(cat);
    if (!*path)
        return "Empty category";
    if (equal(path, fatnames[cat]))
        return files[cat];
    short241(selectedLabel241, path);
    return selectedLabel241;
}
static int position241(int cat, const char *path)
{
    Group241 *g = catalog + cat;
    for (int i = 0; i < g->count; i++)
        if (equal(g->entries[i].path, path))
            return i;
    return -1;
}
static int insert241(int cat, const char *path)
{
    Group241 *g = catalog + cat;
    if (g->count == PER_GROUP241 || !valid241(cat, path) || position241(cat, path) >= 0)
        return 0;
    copy(g->entries[g->count++].path, PATH241, path);
    return 1;
}
static char projectTitle247[16] = "DBIDE.PRJ";
static void defaults241(void)
{
    for (int c = 0; c < 7; c++)
    {
        catalog[c].index = catalog[c].page = catalog[c].count = 0;
        insert241(c, fatnames[c]);
    }
}
static int same241(const char *path, const unsigned char *old, int original)
{
    int n = fat_call(R54_OPEN, path, 0, 0, 0);
    if (original < 0)
        return n < 0;
    if (n != original)
        return 0;
    static unsigned char block[4096];
    for (int off = 0; off < n; off += 4096)
    {
        int len = limit(n - off, 1, 4096);
        if (fat_call(R54_READ, path, off, block, len))
            return 0;
        for (int i = 0; i < len; i++)
            if (block[i] != old[off + i])
                return 0;
    }
    return 1;
}
/* Write and compare in the same FAT directory. Never truncate the original
 * document. A pre-existing temporary file belongs to somebody else. */
static int publish241(const char *path, const unsigned char *bytes, int n, const unsigned char *old,
                      int original)
{
    char tmp[PATH241];
    copy(tmp, sizeof tmp, path);
    copy(tmp + (leaf241(path) - path), 12, "DB241   TMP");
    if (fat_call(R54_MOUNT, "", 0, 0, 0) <= 0)
    {
        status("A writable ReactOS DE drive C: is required.");
        return 0;
    }
    if (!same241(path, old, original))
    {
        status(original < 0 ? "File already exists. Use Add."
                            : "File changed on disk. Reopen before editing.");
        return 0;
    }
    if (fat_call(R54_OPEN, tmp, 0, 0, 0) >= 0 || fat_call(R54_CREATE, tmp, 0, 0, 0))
    {
        status("Cannot create DB241.TMP in the target directory.");
        return 0;
    }
    for (int off = 0; off < n; off += 4096)
        if (fat_call(R54_EXTEND, tmp, off, (void *)(bytes + off), limit(n - off, 1, 4096)))
            goto failed;
    if (!same241(path, old, original) || fat_call(original < 0 ? R54_RENAME117 : R54_REPLACE117,
                                                  tmp, 0, (void *)path, length(path) + 1))
        goto failed;
    return 1;
failed:
    fat_call(R54_DELETE, tmp, 0, 0, 0);
    status("Save failed. Check space, permissions and external changes.");
    return 0;
}
static unsigned digest241(const unsigned char *b, int n)
{
    unsigned h = 2166136261u;
    for (int i = 0; i < n; i++)
        h = (h ^ b[i]) * 16777619u;
    return h;
}
static void load_catalog241(void)
{
    defaults241();
    short241(projectTitle247, projectName241);
    projectSize241 = -1;
    locked241 = 0;
#if APP160_ROLE == 17
    if (fat_call(R54_MOUNT, "", 0, 0, 0) < 0)
        return;
    int n = fat_call(R54_OPEN, projectName241, 0, 0, 0);
    if (n < 0)
        return;
    if (n < 12 || n > PROJECT_CAP241)
        goto corrupt;
    unsigned char *b = oldProject241;
    for (int off = 0; off < n; off += 4096)
        if (fat_call(R54_READ, projectName241, off, b + off, limit(n - off, 1, 4096)))
            goto corrupt;
    if (b[7] || !equal((char *)b, "DBIDE01"))
        goto corrupt;
    unsigned sum = digest241(b, n - 4);
    for (int i = 0; i < 4; i++)
        if (b[n - 4 + i] != (unsigned char)(sum >> (i * 8)))
            goto corrupt;
    for (int i = 0; i < 7; i++)
        catalog[i].count = 0;
    for (int p = 8; p < n - 4;)
    {
        unsigned c = b[p++];
        int start = p;
        while (p < n - 4 && b[p])
            p++;
        if (p >= n - 4 || c >= 7 || !insert241(c, (char *)b + start))
            goto corrupt;
        p++;
    }
    projectSize241 = n;
    return;
corrupt:
    defaults241();
    locked241 = 1;
    status("Invalid project. Showing examples. Project changes disabled.");
#endif
}
static int save_catalog241(void)
{
    if (locked241)
    {
        status("Cannot overwrite an invalid project.");
        return 0;
    }
    unsigned char *b = newProject241;
    copy((char *)b, 8, "DBIDE01");
    int n = 8;
    for (int c = 0; c < 7; c++)
        for (int i = 0; i < catalog[c].count; i++)
        {
            const char *path = catalog[c].entries[i].path;
            b[n++] = c;
            copy((char *)b + n, PATH241, path);
            n += length(path) + 1;
        }
    unsigned sum = digest241(b, n);
    for (int i = 0; i < 4; i++)
        b[n++] = sum >> (8 * i);
    if (!publish241(projectName241, b, n, oldProject241, projectSize241))
        return 0;
    for (int i = 0; i < n; i++)
        oldProject241[i] = b[i];
    projectSize241 = n;
    return 1;
}
