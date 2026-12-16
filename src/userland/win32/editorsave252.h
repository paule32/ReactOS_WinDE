/* DBIDE stores packed 8.3 paths relative to C: in its project catalogue.
   Keep the editable display strings separate from the selected MDI document. */
#ifdef _WIN32
#include <stddef.h>
void *memcpy(void *, const void *, size_t);
void *memmove(void *, const void *, size_t);
#define ALLOC247(n) HeapAlloc(GetProcessHeap(), 0, n)
#define RESIZE247(p, n) HeapReAlloc(GetProcessHeap(), 0, p, n)
static int abs(int n)
{
    return n < 0 ? -n : n;
}
#else
#include <stdlib.h>
#include <string.h>
#define ALLOC247(n) malloc(n)
#define RESIZE247(p, n) realloc(p, n)
#endif
enum
{
    BLACK = 0,
    GRAY = 0x8410
};
static int W, H, saveOwner252, after259, pathFocus259;
static mdi240 *wire;
static char name[128];
static int low(int a, int b)
{
    return min(a, b);
}
static int high(int a, int b)
{
    return max(a, b);
}
static int inside(int x, int y, int left, int top, int w, int h)
{
    return contains((Rect){left, top, w, h}, x, y);
}
static void text(int x, int y, int w, const char *s, int color)
{
    label(x, y, w, s, color);
}
static void request250(rede_request54 *r, unsigned op, char drive, unsigned generation,
                       const char *file)
{
    (void)drive;
    (void)generation;
    *r = (rede_request54){.version = REDE54_ABI, .op = op};
    copy(r->path, sizeof r->path, file);
}
#include "filedialog252.h"
#undef RESIZE247
#undef ALLOC247
static int accepts252(const char *file)
{
    if (sf.folderOnly)
        return 0;
    int n = length(file);
    return n > 4 && file[n - 4] == '.' && equal(file + n - 3, extension241[targetCat246]);
}
static void folderChanged252(int ok)
{
    path_text241(sf.directory, sizeof sf.directory, sf.nodes[sf.cur].dir);
    if (sf.editDir)
    {
        if (sf.focus == TREE250)
            sf.editDir = 0;
        sf.scroll = sf.anchor = 0;
        sf.caret = length(entry252());
    }
    if (sf.folderOnly)
    {
        note250(ok ? "Choose a project folder on C: and press Open." : "Cannot read this folder.");
        return;
    }
    if (targetCat246 == 7)
    {
        note250(!ok ? "Cannot read this folder." : sf.loading
            ? "Select a .PRJ file or type its path. Double-click to open."
            : projectMode247 == 1 ? "New empty project. Use an unused 8.3 name (.PRJ)."
                                  : "Use a new name. Linked files stay in their current folders.");
        return;
    }
    char hint[96] = "Choose an unused .";
    append(hint, sizeof hint, extension241[targetCat246]);
    append(hint, sizeof hint, " name on C: (8.3). Existing files are protected.");
    note250(ok ? hint : "Cannot read this folder. Check drive C:.");
}
static void fileGlyph252(int m, int b)
{
    ink250(m - 11, b, 22, 26, INK);
    ink250(m - 10, b + 1, 20, 24, WHITE);
    ink250(m - 9, b + 2, 18, 5, targetCat246 == 0 ? BLUE : TEAL);
    if (targetCat246 == 0)
        box250(m - 7, b + 10, 14, 10, FACE, 1);
    else
        for (int i = 0; i < 3; i++)
            ink250(m - 7, b + 10 + i * 4, 14 - i * 2, 2, SHADOW);
}
static void fileMessage252(int x, int y, int w)
{
    if (sf.folderOnly)
    {
        text(x + 10, y + 5, w - 20, "Open Folder Help", WHITE);
        text(x + 11, y + 34, w - 22, "Select a folder or type a path such as C:/WORK.", INK);
        text(x + 11, y + 55, w - 22, "Open changes the base for relative project paths.", INK);
        text(x + 11, y + 76, w - 22, "Existing files stay in place.", INK);
        button250(0, "OK");
        return;
    }
    if (targetCat246 == 7)
    {
        text(x + 10, y + 5, w - 20, "Project files", WHITE);
        text(x + 11, y + 34, w - 22, "Choose a folder and an 8.3 name on C:.", INK);
        text(x + 11, y + 55, w - 22, "The .PRJ extension is optional.", INK);
        text(x + 11, y + 76, w - 22, "Save As copies the list and its base path.", INK);
        text(x + 11, y + 97, w - 22, "Save edited files before changing projects.", INK);
        button250(0, "OK");
        return;
    }
    text(x + 10, y + 5, w - 20, "Save File Help", WHITE);
    text(x + 11, y + 34, w - 22, "Select a folder or type C:/WORK in Save in.", INK);
    text(x + 11, y + 55, w - 22, "Enter a new 8.3 name. The extension is optional.", INK);
    text(x + 11, y + 76, w - 22, "Save switches this editor to the new copy.", INK);
    text(x + 11, y + 97, w - 22, "Reset restores the original folder and name.", INK);
    button250(0, "OK");
}
static int slash252(char c)
{
    return c == '/' || c == '\\';
}
/* Parse one component at a time. Never silently truncate a folder, a name
   or an extension. Both paths and filenames may be pasted into File name. */
static int pack252(char *dst, const char *src, int withFile)
{
    if (src[0] && src[1] == ':')
    {
        if (src[0] != 'C')
            return 0;
        src += 2;
    }
    while (slash252(*src))
        src++;
    while (*src)
    {
        char part[12] = "           ";
        int i = 0;
        while (legal241((unsigned char)*src) && i < 8)
            part[i++] = *src++;
        if (!i)
            return 0;
        if (*src == '.')
        {
            src++;
            i = 8;
            while (legal241((unsigned char)*src) && i < 11)
                part[i++] = *src++;
            if (i == 8)
                return 0;
        }
        else if (!*src && withFile)
            copy(part + 8, 4, extension241[targetCat246]);
        if (*src && !slash252(*src))
            return 0;
        if (length(dst) + (*dst ? 12u : 11u) >= PATH241)
            return 0;
        if (*dst)
            append(dst, PATH241, "/");
        append(dst, PATH241, part);
        if (!*src)
            return 1;
        while (slash252(*src))
            src++;
    }
    return !withFile;
}
static int checkDirectory252(char *folder)
{
    if (!pack252(folder, sf.directory, 0) || !*sf.directory || length(folder) + 12 >= PATH241)
    {
        note250("Use C:/ or an existing folder on C: with 8.3 names.");
        return 0;
    }
    if (*folder && fat_call(R54_DIR, folder, 0, 0, 0) < 0)
    {
        note250("Folder not found on C:. Check Save in.");
        return 0;
    }
    return 1;
}
static int enterDirectory252(void)
{
    char folder[PATH241] = {0};
    if (!checkDirectory252(folder))
        return 0;
    /* Reveal the directory just like the parent of an existing document. */
    char path[PATH241 + 1];
    copy(path, sizeof path, folder);
    append(path, sizeof path, "/");
    revealFolder252(0, path);
    if (!sf.nt || !equal(sf.nodes[sf.cur].dir, folder))
    {
        copy(sf.directory, sizeof sf.directory, "C:/");
        if (*folder)
            path_text241(sf.directory, sizeof sf.directory, folder);
        sf.caret = length(sf.directory);
        sf.anchor = 0;
        note250("Cannot select this folder. Check the directory name.");
        return 0;
    }
    field252(0);
    return 1;
}
static void resetEditor252(void)
{
    char shortName[13];
    const char *source = sf.folderOnly ? projectBase259 :
                         targetCat246 == 7 ? projectName241 : edit241.path;
    if (sf.folderOnly || sf.loading)
        shortName[0] = 0;
    else if (targetCat246 == 7 && projectMode247 == 1)
        copy(shortName, sizeof shortName, "PROJECT1.PRJ");
    else
        short241(shortName, source);
    setName250(shortName);
    sf.focus = NAME250;
    sf.selected = -1;
    sf.nt = sf.nf = sf.cur = 0;
    sf.top[0] = sf.top[1] = 0;
    node250 root = {.drive = 'C', .label = "C:  Local disk"};
    int access = fat_call(R54_MOUNT, "", 0, 0, 0);
    if (access < 0 || (!sf.loading && !access) || !add250(0, &root))
    {
        note250(sf.loading ? "Cannot access drive C:." : "Cannot access a writable C: drive.");
        return;
    }
    if (sf.folderOnly)
    {
        char current[PATH241 + 1];
        copy(current, sizeof current, projectBase259);
        append(current, sizeof current, "/");
        sf.focus = TREE250;
        revealFolder252(0, current);
        return;
    }
    revealFolder252(0, source);
    /* A missing source folder must never silently redirect Save to C:/. */
    char dir[PATH241];
    copy(dir, sizeof dir, source);
    int end = leaf241(dir) - dir;
    dir[end ? end - 1 : 0] = 0;
    if (!equal(dir, sf.nodes[sf.cur].dir))
    {
        path_text241(sf.directory, sizeof sf.directory, dir);
        note250("Source folder unavailable. Choose a folder on C:.");
    }
}
static void project_dialog247(int mode)
{
    pathFocus259 = 0;
    after259 = ONLY_SAVE259;
    targetCat246 = 7;
    projectMode247 = mode;
    dialog241 = EDITOR_SAVE252;
    W = width;
    H = height;
    wire = out;
    initPicker252(mode == 0);
    sf.caption261 = mode == 0 ? "Open Project" : mode == 1 ? "New Project" : "Save Project As";
    resetEditor252();
}
static void beginEditor252(void)
{
    after259 = ONLY_SAVE259;
    pathFocus259 = 0;
    saveOwner252 = active;
    bind246(active);
    targetCat246 = edit241.cat;
    dialog241 = EDITOR_SAVE252;
    W = width;
    H = height;
    wire = out;
    initPicker252(0);
    resetEditor252();
}
static void saveNew259(int after)
{
    beginEditor252();
    after259 = after;
}
static void beginFolder259(void)
{
    pathFocus259 = 0;
    after259 = ONLY_SAVE259;
    dialog241 = EDITOR_SAVE252;
    W = width;
    H = height;
    wire = out;
    initPicker252(0);
    sf.folderOnly = 1;
    layout250();
    resetEditor252();
}
static void close250(void)
{
    sf.grab = sf.menuOpen = 0;
    sf.press = (tv_press242){0};
    if (sf.modal)
        sf.modal = 0;
    else
    {
        if (after259 == SAVE_CLOSE259)
            quit246 = 0;
        after259 = ONLY_SAVE259;
        cancel241();
    }
}
static void accept250(void)
{
    if (sf.folderOnly)
    {
        char folder[PATH241] = {0};
        if (sf.nt && checkDirectory252(folder))
        {
            if (changeBase259(folder))
                dialog241 = 0;
            else
                note250(message);
        }
        return;
    }
    static char dst[PATH241];
    if (!sf.nt || (targetCat246 != 7 && (active != saveOwner252 || !document246(active))))
        return;
    dst[0] = 0;
    if (!slash252(name[0]) && !(name[0] && name[1] == ':') && !checkDirectory252(dst))
        return;
    if (!pack252(dst, name, 1) || !valid241(targetCat246, dst))
    {
        note250(targetCat246 == 7 ? "Enter an 8.3 project name with extension .PRJ."
                                 : "Enter a new 8.3 file name with the original extension.");
        return;
    }
    /* Also validate folders supplied as part of the filename. */
    const char *leaf = leaf241(dst);
    if (leaf != dst)
    {
        char parent[PATH241];
        copy(parent, leaf - dst, dst);
        if (fat_call(R54_DIR, parent, 0, 0, 0) < 0)
        {
            note250("Folder not found on C:. Check the file path.");
            return;
        }
    }
    if (targetCat246 == 7)
    {
        if (projectMode247 && fat_call(R54_OPEN, dst, 0, 0, 0) >= 0)
        {
            note250("Project already exists. Choose a new name or use Open Project.");
            return;
        }
        project247(dst, projectMode247);
        if (dialog241)
            note250(message);
        return;
    }
    bind246(saveOwner252);
    save_to246(dst);
    if (dialog241)
        note250(message);
    else if (after259 == SAVE_RUN259)
        run_edit241();
    else if (after259 == SAVE_CLOSE259)
        answer246(0);
}
static void click250(int i)
{
    if (sf.modal || i == 2)
        close250();
    else if (i == 0)
        accept250();
    else if (i == 1)
        resetEditor252();
    else if (i == 3)
        sf.modal = TIPS250;
}
static void editorDialog252(void)
{
    nhits = 0;
    wire = out;
    W = width;
    H = height;
    if (W < 356 || H < 348)
    {
        box(4, 23, W - 8, H - 27, FACE, 1);
        label(12, 36, W - 24, "Enlarge the window or press Esc.", INK);
        return;
    }
    drawSave250();
}
#include "projectpath259.h"
