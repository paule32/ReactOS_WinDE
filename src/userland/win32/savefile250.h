/* PAINT.EXE owns its modal state. The desktop receives only clipped drawing
   commands on top of the immutable canvas and the union of damaged cells. */
#ifdef REDE_LEGACY_FILE_PICKER_TEST
static void canvas250(void);
#endif
static void file247(int op);
static void begin250(int loading);
static struct
{
    char file[PATH241], drive;
    unsigned ticket;
    int previous, phase;
    byte247 *snapshot;
} job250;
#ifdef REDE_LEGACY_FILE_PICKER_TEST
static int imageName250(const char *s)
{
    int n = length(s);
    if (n < 5 || s[n - 4] != '.')
        return 0;
    char e[4] = {0};
    for (int i = 0; i < 3; i++)
    {
        char c = s[n - 3 + i];
        e[i] = c >= 'a' && c <= 'z' ? c - 32 : c;
    }
    return equal(e, "BMP") || equal(e, "GIF") || equal(e, "ICO") || equal(e, "PNG") ||
           equal(e, "JPG");
}

static int accepts252(const char *file)
{
    return imageName250(file);
}
static int enterDirectory252(void)
{
    return 0;
}
#include "filedialog252.h"
static void folderChanged252(int ok)
{
    int row = sf.cur;
    note250(!ok          ? "Cannot read this drive or folder."
            : sf.loading ? "Select a picture and click Load, or double-click its icon."
            : sf.nodes[row].drive == 'D' ? "Read-only CD. Choose a writable drive."
                                         : "BMP, ICO, PNG, JPG or GIF   |   8.3 file name");
}
static void fileGlyph252(int m, int b)
{
    ink250(m - 15, b, 31, 25, BLACK);
    ink250(m - 14, b + 1, 29, 23, FACE);
    ink250(m - 12, b + 3, 25, 18, 0x867f);
    ink250(m + 4, b + 5, 5, 5, 0xffe0);
    for (int k = 0; k < 7; k++)
    {
        ink250(m - 5 - k, b + 10 + k, 1 + 2 * k, 1, 0x03a0);
        ink250(m + 3 - k, b + 12 + k, 1 + 2 * k, 1, 0x05a0);
    }
    ink250(m - 12, b + 17, 25, 4, 0x05a0);
}
static void fileMessage252(int x, int y, int w)
{
    text(x + 9, y + 5, w - 18,
         sf.modal == TIPS250 ? (sf.loading ? "Open File Help" : "Save File Help") : "Paint", WHITE);
    if (sf.modal == TIPS250)
    {
        text(x + 11, y + 34, w - 22, "Choose a folder and type an 8.3 file name.", 0);
        text(x + 11, y + 55, w - 22, "Use BMP, PNG, GIF, JPG or ICO.", 0);
        text(x + 11, y + 76, w - 22,
             sf.loading ? "Double-click an icon or choose Load."
                        : "No extension saves a BMP. D: is read-only.",
             0);
        text(x + 11, y + 97, w - 22, "Discard drops edits. Cancel keeps them.", 0);
        button250(0, "OK");
    }
    else
    {
        char title[80] = "Replace ";
        if (sf.modal == CONFIRM250)
        {
            char n[13];
            short241(n, job250.file);
            append(title, sizeof title, n);
            append(title, sizeof title, "?");
        }
        else
            copy(title, sizeof title, "Discard unsaved changes?");
        text(x + 13, y + 41, w - 26, title, BLACK);
        button250(0, sf.modal == CONFIRM250 ? "Replace" : "Discard");
        button250(1, "Cancel");
    }
}
static void begin250(int loading)
{
    dialog = 3;
    hold = 0;

    initPicker252(loading);
    if (loading)
        setName250("");
    else if (*path)
    {
        char t[13];
        short241(t, path);
        setName250(t);
    }
    else
        setName250("PICTURE.BMP");
    int root = 0;
    for (char drive = 'C'; drive <= 'Z'; drive++)
    {
        node250 node = {0};
        node.drive = drive;
        if (drive == 'D')
            copy(node.dir, sizeof node.dir, "D:/");
        else if (drive == 'C')
        {
            if (fat_call(R54_DIR, "", 0, 0, 0) < 0)
                fat_call(R54_MOUNT, "", 0, 0, 0);
        }
        else
        {
            rede_request54 r;
            request250(&r, R54_MOUNT, drive, 0, "");
            if (RedeFsCall(&r) || !r.flags)
                continue;
            node.ticket = r.flags;
        }
        node.label[0] = drive;
        node.label[1] = ':';
        append(node.label, sizeof node.label,
               drive == 'D'   ? "  CD-ROM"
               : drive == 'C' ? "  Local disk"
                              : "  USB");
        if (!add250(sf.nt, &node))
            break;
        if (drive == disk250 && node.ticket == ticket250)
            root = sf.nt - 1;
    }

    revealFolder252(root, path);
}
#endif
static void clearJob250(void)
{
    if (job250.snapshot)
        FREE247(job250.snapshot);
    job250.snapshot = 0;
    job250.phase = 0;
}
static void queue250(const char *f, char drive, unsigned ticket, int previous)
{
    copy(job250.file, sizeof job250.file, f);
    job250.drive = drive;
    job250.ticket = ticket;
    job250.previous = previous;
    job250.phase = 1;
    status("Saving and verifying picture ...");
#ifdef REDE_LEGACY_FILE_PICKER_TEST
    note250(message);
#endif
}
static void finish250(void)
{
    int saved = write247(job250.file, job250.drive, job250.ticket,
                         job250.snapshot ? job250.snapshot : raw, job250.previous);
    clearJob250();
    if (!saved)
    {
#ifdef REDE_LEGACY_FILE_PICKER_TEST
        if (dialog != 3)
            begin250(0);
        note250(message);
#else
        begin250(0);
#endif
        return;
    }
    int q = after;
    dialog = after = 0;
    if (q)
        file247(q);
    if (!wire->panel.mode)
        wire->panel.mode = 4;
}
#ifdef REDE_LEGACY_FILE_PICKER_TEST
static void openPicture251(const node250 *node, const char *file)
{
    if (!load251(file, node->drive, node->ticket, 0))
    {
        note250(message);
        return;
    }
    dialog = after = sf.grab = sf.menuOpen = 0;
    wire->panel.mode = 4;
}
static void openCD251(const node250 *node)
{
    const char *s = sf.selected >= 0 && sf.selected < sf.nf ? sf.images[sf.selected].iso : name;
    char file[256];
    if (!imageName250(s) || length(node->dir) + length(s) + 2 > sizeof file)
    {
        note250("Choose a CD picture with a supported file extension.");
        return;
    }
    copy(file, sizeof file, node->dir);
    if (file[length(file) - 1] != '/')
        append(file, sizeof file, "/");
    append(file, sizeof file, s);
    openPicture251(node, file);
}
static void accept250(void)
{
    if (!sf.nt)
        return;
    node250 *node = sf.nodes + sf.cur;
    if (node->drive == 'D')
    {
        if (sf.loading)
            openCD251(node);
        else
            note250("CD-ROM is read-only. Choose a writable drive.");
        return;
    }
    char file[PATH241], leaf[12] = "        BMP";
    int n = 0;
    while (name[n] && name[n] != '.')
        n++;
    if (n < 1 || n > 8 || (name[n] && length(name + n) != 4))
    {
        note250("Use a file name with up to 8 letters and a 3-letter extension.");
        return;
    }
    for (int i = 0; i < n; i++)
        leaf[i] = name[i];
    if (name[n])
        copy(leaf + 8, 4, name + n + 1);
    if (length(node->dir) + 12 >= sizeof file)
    {
        note250("Folder path too long. Choose a higher folder.");
        return;
    }
    copy(file, sizeof file, node->dir);
    if (*file)
        append(file, sizeof file, "/");
    append(file, sizeof file, leaf);
    if (!valid241(5, file))
    {
        note250("Choose BMP, ICO, PNG, JPG or GIF.");
        return;
    }
    if (sf.loading)
    {
        openPicture251(node, file);
        return;
    }
    int same = node->drive == disk250 && equal(file, path) && node->ticket == ticket250;
    if (same && protectOriginal)
    {
        note250("Use a new name to preserve the original GIF or ICO.");
        return;
    }
    rede_request54 r;
    request250(&r, R54_OPEN, node->drive, node->ticket, file);
    int present = !RedeFsCall(&r);
    if (same && original >= 0 && !present)
    {
        note250("Original no longer available. Save under a new name.");
        return;
    }
    if (present)
    {
        if (r.size > FILE_MAX247)
        {
            note250("Target too large to compare. Choose a new name.");
            return;
        }
        int old = original;
        if (!same || original < 0)
        {
            int cap = (int)r.size;
            job250.snapshot = ALLOC247(high(1, cap));
            if (!job250.snapshot)
            {
                note250("Not enough memory to verify the target.");
                return;
            }
            request250(&r, R54_FETCH250, node->drive, node->ticket, file);
            r.buffer = (uint32_t)(uintptr_t)job250.snapshot;
            r.length = high(1, cap);
            if (RedeFsCall(&r) || r.result != (unsigned)cap)
            {
                clearJob250();
                note250("Cannot verify target.");
                return;
            }
            old = cap;
        }
        copy(job250.file, sizeof job250.file, file);
        job250.drive = node->drive;
        job250.ticket = node->ticket;
        job250.previous = old;
        sf.modal = CONFIRM250;
        return;
    }
    queue250(file, node->drive, node->ticket, -1);
}
static void close250(void)
{
    sf.press = (tv_press242){0};
    sf.grab = sf.menuOpen = 0;
    clearJob250();
    if (sf.modal)
    {
        sf.modal = 0;
        return;
    }
    dialog = after = 0;
}
static void discard250(void)
{
    int q = after;
    if (q)
    {
        int was = dirty;
        dialog = after = dirty = sf.modal = 0;
        file247(q);
        if (q == 2)
            dirty = was;
        return;
    }
    if (snapshotSize250 > 0)
    {
        int w, h;
        unsigned *img = decode247(raw, snapshotSize250, &w, &h);
        if (!img)
        {
            note250("Cannot restore the last saved image.");
            sf.modal = 0;
            return;
        }
        memcpy(pic, img, w * h * 4);
        FREE247(img);
        iw = w;
        ih = h;
        reset247();
        dirty = 0;
    }
    else
        blank(640, 480);
    status("Changes discarded.");
    sf.modal = dialog = 0;
    wire->panel.mode = 4;
}
static void click250(int i)
{
    if (sf.modal)
    {
        if (i || sf.modal == TIPS250)
            close250();
        else if (sf.modal == DROP250)
            discard250();
        else
        {
            sf.modal = 0;
            job250.phase = 1;
            note250("Saving and verifying picture ...");
        }
        return;
    }
    if (i == 0)
        accept250();
    if (i == 1)
    {
        if (dirty)
            sf.modal = DROP250;
        else
            close250();
    }
    if (i == 2)
        close250();
    if (i == 3)
        sf.modal = TIPS250;
}
#else
#include "file_overlay364.h"
#include "paint_dialog364.h"
#endif
static int saveInput250(panel159_wire *p)
{
    if (p->op <= 1)
        return 0;
    if (job250.phase)
    {
        if (p->op == MDI_WHEEL && p->b == 0x53415645u)
            finish250();
        return 1;
    }
#ifndef REDE_LEGACY_FILE_PICKER_TEST
    return paint_prompt_reply385(p) || picture_dialog_event364(p);
#else
    return dialog==3 && dialogInput252(p);
#endif
}
#ifdef REDE_LEGACY_FILE_PICKER_TEST
/* Double-buffered command lists. The overlay has no direct access to either
   framebuffer. Text must be compared by value, not just by string offset. */
static struct
{
    draw240 items[MDI_COMMANDS];
    char text[MDI_TEXT];
    unsigned count, base, used;
    int live, hadMenu, w, h;
    char title[96];
} prev250;
static void damage250(const draw240 *d, int *l, int *t, int *r, int *b)
{
    *l = low(*l, d->x);
    *t = low(*t, d->y);
    *r = high(*r, d->x + d->w);
    *b = high(*b, d->y + d->h);
}
static void render250(void)
{
    panel159_wire *p = &wire->panel;
    int cacheable = (!dialog || dialog == 3 || dialog == 6) && W >= 356 && H >= 348;
    int reuse = cacheable && prev250.live && prev250.w == W && prev250.h == H && p->op > 1 &&
                (dialog == 3 || dialog == 6 || menu >= 0 || prev250.hadMenu) && !job250.phase && !p->mode;
    p->fields[0][0] = reuse;
    if (!reuse)
    {
        canvas250();
        prev250.base = wire->count;
        prev250.used = wire->used;
    }
    else
    {
        wire->count = prev250.base;
        wire->used = prev250.used;
        memcpy(wire->items, prev250.items, wire->count * sizeof(draw240));
        memcpy(wire->text, prev250.text, wire->used);
        p->adapter = (uint32_t)(uintptr_t)screen;
    }
    /* The window caption is outside the client damage rectangle. */
    if (!equal(prev250.title, p->status))
    {
        copy(prev250.title, sizeof prev250.title, p->status);
        if (p->op > 1 && !p->mode)
            p->mode = 4;
    }
    prev250.live = cacheable;
    prev250.hadMenu = menu >= 0;
    if (cacheable)
    {
        p->focus = hold != 0;
        p->help = menu >= 0;
#ifdef REDE_LEGACY_FILE_PICKER_TEST
        if (dialog == 3)
        {
            p->focus = sf.grab != 0;
            p->help = (sf.menuOpen ? 5 : 8) | ((sf.hover || sf.grab == GRIP250) ? 16 : 0);
            drawSave250();
        }
        else
#endif
        if (dialog == 6)
            prompt();
        else if (menu >= 0)
            drawMenu251();
        if (reuse)
        {
            int l = W, t = H, r = 0, b = 0;
            for (unsigned i = prev250.base; i < prev250.count || i < wire->count; i++)
            {
                draw240 *a = prev250.items + i, *d = wire->items + i;
                if (i < prev250.count && i < wire->count && sameBytes250(a, d, sizeof *d) &&
                    (d->style < 4 || equal(prev250.text + (a->style & 0x3fff) - 4,
                                           wire->text + (d->style & 0x3fff) - 4)))
                    continue;
                if (i < prev250.count)
                    damage250(a, &l, &t, &r, &b);
                if (i < wire->count)
                    damage250(d, &l, &t, &r, &b);
            }
            p->available = l + (t << 16);
            p->selected = r + (b << 16);
        }
        prev250.w = W;
        prev250.h = H;
        prev250.count = wire->count;
        memcpy(prev250.items, wire->items, wire->count * sizeof(draw240));
        memcpy(prev250.text, wire->text, wire->used);
    }
    if (job250.phase)
    {
        p->help = 2;
        p->focus = 0;
    }
}
#endif
