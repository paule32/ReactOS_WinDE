/* Each entry contains an 8.3 path, not an array index or a pointer into the
 * current list. Open documents retain their own paths across list mutations. */
enum
{
    PER_GROUP241 = 128,
    PROJECT_CAP241 = PATH241 + 16 + 7 * PER_GROUP241 * (PATH241 + 1)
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
static int locked241, pendingProject261;
static char selectedLabel241[13];

/* Live document paths remain absolute (relative to C:/) even if the
 * project base changes. DBIDE02 stores member names relative to that base.
 * Files selected outside it use the high bit of the category byte. */
static char projectBase259[PATH241];
static int under259(const char *file, const char *base)
{
    if (!*base)
        return 1;
    while (*base && *file == *base)
    {
        file++;
        base++;
    }
    return !*base && *file == '/';
}
static int join259(char *outPath, const char *folder, const char *file)
{
    if (length(folder) + !!*folder + length(file) >= PATH241)
        return 0;
    copy(outPath, PATH241, folder);
    if (*folder)
        append(outPath, PATH241, "/");
    append(outPath, PATH241, file);
    return 1;
}
static int validBase259(const char *base)
{
    char test[PATH241];
    return join259(test, base, fatnames[0]) && valid241(0, test);
}
static int projectFile259(char *path)
{
    char shortName[PATH241];
    copy(shortName, PATH241, path);
    return join259(path, projectBase259, shortName);
}
static int changeBase259(const char *folder)
{
    if (!validBase259(folder) || fat_call(R54_MOUNT, "", 0, 0, 0) < 0 ||
        fat_call(R54_DIR, folder, 0, 0, 0) < 0)
    {
        status("Choose an existing folder on C: (8.3).");
        return 0;
    }
    if (equal(folder, projectBase259))
        return 1;
    /* Stage the result before changing any live entry. */
    static Path241 staged[7][PER_GROUP241];
    unsigned skip = length(projectBase259) + !!*projectBase259;
    for (int c = 0; c < 7; c++)
        for (int i = 0; i < catalog[c].count; i++)
        {
            const char *src = catalog[c].entries[i].path;
            char *dst = staged[c][i].path;
            if (under259(src, projectBase259))
            {
                if (!join259(dst, folder, src + skip))
                {
                    status("Project path too long for one or more files.");
                    return 0;
                }
            }
            else
                copy(dst, PATH241, src);
            for (int j = 0; j < i; j++)
                if (equal(staged[c][j].path, dst))
                {
                    status("Duplicate file paths. Project folder unchanged.");
                    return 0;
                }
        }
    for (int c = 0; c < 7; c++)
        for (int i = 0; i < catalog[c].count; i++)
            catalog[c].entries[i] = staged[c][i];
    copy(projectBase259, PATH241, folder);
    pendingProject261 = 1;
    status("Project folder changed. Ctrl+S saves the project. Open files keep their paths.");
    return 1;
}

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
    projectBase259[0] = 0;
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
/* Shared kernel service compares the old file, writes a free temporary
   name in the same folder and verifies the entire copy before publishing. */
static int publish241(const char *path, const unsigned char *bytes, int n, const unsigned char *old,
                      int original)
{
    if (fat_call(R54_MOUNT, "", 0, 0, 0) <= 0)
    {
        status("A writable ReactOS DE drive C: is required.");
        return 0;
    }
    static rede_store250 d;
    d = (rede_store250){(uint32_t)(uintptr_t)bytes, (uint32_t)(uintptr_t)old, original + 1};
    rede_request54 r = {.version = REDE54_ABI, .op = R54_STORE250,
                        .buffer = (uint32_t)(uintptr_t)&d, .length = n};
    copy(r.path, sizeof r.path, path);
    if (!RedeFsCall(&r) && r.result == (unsigned)n)
        return 1;
    switch (r.result)
    {
    case STORE250_CHANGED:
        status(original < 0 ? "File already exists. Use Add."
                            : "File changed on disk or is read-only. Check before saving.");
        break;
    case STORE250_CREATE:
    {
        char parent[PATH241];
        copy(parent, leaf241(path) == path ? 1 : (int)(leaf241(path) - path), path);
        status(fat_call(R54_DIR, parent, 0, 0, 0) < 0
            ? "Target folder unavailable. Check Project path or use Save As."
            : "Cannot create a temporary file. Check free space and write access.");
        break;
    }
    case STORE250_VERIFY:
        status("Read-back verification failed. Original file retained.");
        break;
    case STORE250_RENAME:
        status("Cannot publish file. Check the directory and disk.");
        break;
    default:
        status("Save failed. Check free space and drive access.");
    }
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
    int based = !b[7] && equal((char *)b, "DBIDE02");
    if (b[7] || (!based && !equal((char *)b, "DBIDE01")))
        goto corrupt;
    unsigned sum = digest241(b, n - 4);
    for (int i = 0; i < 4; i++)
        if (b[n - 4 + i] != (unsigned char)(sum >> (i * 8)))
            goto corrupt;
    for (int i = 0; i < 7; i++)
        catalog[i].count = 0;
    int p = 8;
    if (based)
    {
        while (p < n - 4 && b[p])
            p++;
        if (p >= n - 4 || p - 8 >= PATH241 || !validBase259((char *)b + 8))
            goto corrupt;
        copy(projectBase259, PATH241, (char *)b + 8);
        p++;
    }
    while (p < n - 4)
    {
        unsigned c = b[p++];
        int start = p;
        while (p < n - 4 && b[p])
            p++;
        char absolute[PATH241];
        int external = based && (c & 128);
        if (external)
            c &= 127;
        if (p >= n - 4 || c >= 7 ||
            !join259(absolute, external ? "" : projectBase259, (char *)b + start) ||
            !insert241(c, absolute))
            goto corrupt;
        p++;
    }
    projectSize241 = n;
    pendingProject261 = 0;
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
    copy((char *)b, 8, *projectBase259 ? "DBIDE02" : "DBIDE01");
    int n = 8;
    if (*projectBase259)
    {
        copy((char *)b + n, PATH241, projectBase259);
        n += length(projectBase259) + 1;
    }
    for (int c = 0; c < 7; c++)
        for (int i = 0; i < catalog[c].count; i++)
        {
            const char *path = catalog[c].entries[i].path;
            int relative = under259(path, projectBase259);
            if (relative && *projectBase259)
                path += length(projectBase259) + 1;
            b[n++] = c | (relative ? 0 : 128);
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
    pendingProject261 = 0;
    return 1;
}
