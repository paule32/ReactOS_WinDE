/* Exercise the actual FAT32/syscall shim, OFS driver, tools and WDM/Shell
 * protocol. No fake directory listing or mock clipboard is used. */
#define main stage176_main
#include "amiga176_fat_host.c"
#undef main
#include "../userland/amiga/amiga174.h"
extern int amiga_entry(amiga174 *);
static amiga174 w;
static void dispatch177(void)
{
    assert(!amiga_entry(&w));
    for (unsigned k = 0; w.program[0]; k++)
    {
        assert(k < 64);
        rede_app70 q = {0};
        q.version = REDE_APP70_ABI;
        q.op = APP70_START;
        strcpy(q.program, w.program);
        strcpy(q.input, w.argument);
        for (unsigned j = 0;; j++)
        {
            assert(j < 1760);
            q.length = 0;
            assert(!app_entry(&q));
            assert(q.length < APP70_OUT);
            memcpy(w.output, q.output, q.length);
            w.output[q.length] = 0;
            w.success = q.status == APP70_RUNNING ? 2 : q.status == APP70_DONE ? 1 : 0;
            w.op = A174_RESULT;
            assert(!amiga_entry(&w));
            if (q.status != APP70_RUNNING)
                break;
            q.op = APP70_STEP;
        }
    }
}
static void key177(unsigned scan, unsigned ascii, unsigned flags)
{
    w.op = A174_KEY;
    w.scan = scan;
    w.ascii = ascii;
    w.flags = flags;
    dispatch177();
}
static void type177(const char *s)
{
    while (*s)
        key177(0, (unsigned char)*s++, 0);
}
static void cmd177(const char *s)
{
    type177(s);
    key177(28, 13, 0);
}
static unsigned ticks177;
static void mouse177(int x, int y, unsigned buttons)
{
    w.op = A174_MOUSE;
    w.dx = x - w.wm.mx;
    w.dy = y - w.wm.my;
    w.flags = buttons;
    w.scan = ++ticks177;
    dispatch177();
}
static void click177(int x, int y, unsigned b)
{
    mouse177(x, y, b);
    mouse177(x, y, 0);
}
static int find177(int slot, const char *s)
{
    for (int i = 0; i < w.drawers[slot].count; i++)
        if (!strcmp(w.drawers[slot].item[i].name, s))
            return i;
    return -1;
}
static void itemxy177(int slot, int i, int *x, int *y)
{
    *x = w.wm.win[slot].x - w.wm.win[slot].sx + w.drawers[slot].item[i].x + 40;
    *y = w.wm.win[slot].y - w.wm.win[slot].sy + w.drawers[slot].item[i].y + 20;
}
static void folder177(int slot, const char *s)
{
    int x = w.wm.win[slot].x + 30, y = w.wm.win[slot].y + w.wm.win[slot].h - 50;
    click177(x, y, 2);
    assert(w.context_slot == slot);
    x = w.context_x;
    y = w.context_y;
    click177(x + 30, y + 128, 1);
    assert(w.context_new);
    click177(x + 235, y + 128, 1);
    assert(w.dialog);
    type177(s);
    key177(28, 13, 0);
    assert(!w.dialog);
}
static void create_file177(void)
{
    /* 80 OFS data blocks, including one extension block. */
    unsigned char r[512], h[512] = {0}, m[512], p[512];
    assert(image_read(&service.fs, ADF_ROOT, r));
    unsigned hash = 3;
    for (const char *s = "FOO"; *s; s++)
        hash = (hash * 13 + (unsigned)*s) & 2047;
    unsigned foo = getbe(r, 6 + hash % 72);
    assert(foo && image_read(&service.fs, foo, p));
    unsigned id = 100, ext = 181;
    hash = 4;
    for (const char *s = "FILE"; *s; s++)
        hash = (hash * 13 + (unsigned)*s) & 2047;
    hash %= 72;
    be(h, 0, 2);
    be(h, 1, id);
    be(h, 2, 72);
    be(h, 4, 101);
    be(h, 81, 80 * 488);
    be(h, 80, 0x10);
    be(h, 105, 1234);
    h[82 * 4] = 4;
    memcpy(h + 82 * 4 + 1, "note", 4);
    h[432] = 4;
    memcpy(h + 433, "File", 4);
    be(h, 124, getbe(p, 6 + hash));
    be(h, 125, foo);
    be(h, 126, ext);
    be(h, 127, 0xfffffffdu);
    for (unsigned i = 0; i < 72; i++)
        be(h, 77 - i, 101 + i);
    checksum(h, 5);
    assert(image_write(&service.fs, id, h));
    be(p, 6 + hash, id);
    checksum(p, 5);
    assert(image_write(&service.fs, foo, p));
    memset(h, 0, sizeof h);
    be(h, 0, 16);
    be(h, 1, ext);
    be(h, 2, 8);
    for (unsigned i = 0; i < 8; i++)
        be(h, 77 - i, 173 + i);
    be(h, 125, id);
    be(h, 127, 0xfffffffdu);
    checksum(h, 5);
    assert(image_write(&service.fs, ext, h));
    for (unsigned i = 0; i < 80; i++)
    {
        memset(h, 0, sizeof h);
        be(h, 0, 8);
        be(h, 1, id);
        be(h, 2, i + 1);
        be(h, 3, 488);
        be(h, 4, i == 79 ? 0 : 102 + i);
        for (unsigned j = 0; j < 488; j++)
            h[24 + j] = (unsigned char)((488 * i + j) % 251);
        checksum(h, 5);
        assert(image_write(&service.fs, 101 + i, h));
    }
    assert(image_read(&service.fs, 881, m));
    for (unsigned n = 100; n <= 181; n++)
    {
        unsigned i = 1 + (n - 2) / 32;
        be(m, i, getbe(m, i) & ~(1u << ((n - 2) % 32)));
    }
    checksum(m, 0);
    assert(image_write(&service.fs, 881, m));
}
static unsigned child177(unsigned parent, const char *name, unsigned char *h)
{
    unsigned hash = (unsigned)strlen(name);
    for (const char *s = name; *s; s++)
    {
        unsigned c = (unsigned char)*s;
        if (c >= 'a' && c <= 'z')
            c -= 32;
        hash = (hash * 13 + c) & 2047;
    }
    assert(image_read(&service.fs, parent, h));
    unsigned n = getbe(h, 6 + hash % 72);
    for (unsigned i = 0; n && i < ADF_BLOCKS; i++)
    {
        assert(image_read(&service.fs, n, h));
        if (h[432] == strlen(name) && !memcmp(h + 433, name, h[432]))
            return n;
        n = getbe(h, 124);
    }
    return 0;
}
int main(void)
{
    ul_backend backend;
    assert(ul_platform_backend(&p, &backend) && backend.create(backend.ctx, &space));
    assert(backend.map(backend.ctx, space, REQ, 0, 8192, 0xc0000000u));
    assert(!format_volume(0, rd, wr, SECTORS));
    service.probe = probe;
    service.read = rd;
    service.write = wr;
    w.op = A174_WM_INIT;
    dispatch177();
    click177(130, 200, 1);
    assert(w.wm.shell_slot >= 0);
    cmd177("FORMAT TEST.ADF");
    assert(!strcmp(w.mounts[0], "TEST.ADF"));
    cmd177("FORMAT TEST.ADF");
    assert(strstr(w.lines[w.count - 1], "already exists"));
    cmd177("MKDIR FOO");
    cmd177("MKDIR FOO/Tools");
    cmd177("FORMAT TARGET.ADF");
    assert(!strcmp(w.mounts[1], "TARGET.ADF"));
    cmd177("MKDIR test");
    cmd177("CD DF1:/test");
    cmd177("DF0:");
    assert(w.active_drive == 0);
    cmd177("CD FOO");
    cmd177("DF1:");
    assert(w.active_drive == 1 && !strcmp(w.lines[w.count - 2], "DF1:/test"));
    cmd177("MKDIR Here");
    expect("DIR.EXE", "target.adf|test", APP70_DONE, "Here <DIR>");
    cmd177("DF0:");
    assert(w.active_drive == 0);
    cmd177("MKDIR Remembered");
    expect("DIR.EXE", "test.adf|FOO", APP70_DONE, "Remembered <DIR>");
    cmd177("CD /");
    cmd177("UNMOUNT DF1:");
    cmd177("MOUNT.EXE TARGET.ADF");
    assert(!strcmp(w.mounts[1], "TARGET.ADF"));
    cmd177("FORMAT EXTRA.ADF");
    assert(!strcmp(w.mounts[2], "EXTRA.ADF"));
    cmd177("MOUNT EXTRA.ADF");
    assert(!strcmp(w.mounts[2], "EXTRA.ADF"));
    cmd177("UNMOUNT DF2:");
    assert(!w.mounts[2][0]);
    for (int i = 2; i < 10; i++)
    {
        char command[32], name[13];
        snprintf(name, sizeof name, "DISK%d.ADF", i);
        snprintf(command, sizeof command, "FORMAT %s", name);
        cmd177(command);
        assert(!strcmp(w.mounts[i], name));
    }
    cmd177("MOUNT EXTRA.ADF");
    assert(strstr(w.lines[w.count - 1], "already mounted"));
    for (int i = 2; i < 10; i++)
    {
        char command[32];
        snprintf(command, sizeof command, "UNMOUNT DF%d:", i);
        cmd177(command);
        assert(!w.mounts[i][0]);
    }
    create_file177();
    /* A real multi-block OFS file and its metadata survive self-copy. */
    expect("FILEOP.EXE", "test.adf|CFOO\037test.adf\037FOO", APP70_DONE, "Copied");
    adf174 d = {&service.fs, image_read, image_write,0};
    assert(adf_probe(&d));
    assert(adf_isdir(&d, "FOO/FOO/Tools"));
    assert(!adf_isdir(&d, "FOO/FOO/FOO"));
    count = 0;
    assert(adf_read_file(&d, "FOO/FOO/File", payload, 0) && count == 80 * 488);
    unsigned char meta[512];
    unsigned foo_id = child177(ADF_ROOT, "FOO", meta), copy = child177(foo_id, "FOO", meta),
             file_id = child177(copy, "File", meta);
    assert(file_id && getbe(meta, 80) == 0x10 && getbe(meta, 105) == 1234 && meta[328] == 4 &&
           !memcmp(meta + 329, "note", 4));
    assert(getbe(meta, 2) == 72 && getbe(meta, 126));
    assert(image_read(&service.fs, getbe(meta, 126), meta) && getbe(meta, 0) == 16 &&
           getbe(meta, 2) == 8 && getbe(meta, 125) == file_id);
    expect("FILEOP.EXE", "test.adf|CFOO/FOO\037test.adf\037FOO", APP70_DONE, "Copied");
    assert(adf_isdir(&d, "FOO/FOO.1/Tools"));
    expect("FILEOP.EXE", "test.adf|CFOO/FOO\037target.adf\037", APP70_DONE, "Copied");
    expect("DIR.EXE", "target.adf|FOO", APP70_DONE, "File");
    expect("FILEOP.EXE", "test.adf|DFOO/FOO.1", APP70_DONE, "Deleted");
    assert(!adf_isdir(&d, "FOO/FOO.1"));
    assert(adf_isdir(&d, "FOO/FOO"));
    unsigned free, total;
    assert(adf_space(&d, &free, &total) && free < total && total == 1756);
    /* Desktop icon movement, then actual double click and GUI listing. */
    mouse177(575, 80, 1);
    mouse177(620, 100, 1);
    mouse177(620, 100, 0);
    assert(w.offsets[A174_WINDOWS][A177_DISK_ID].x == 45);
    click177(620, 100, 1);
    click177(620, 100, 1);
    int root_slot = w.wm.front;
    assert(w.wm.win[root_slot].kind == A177_DRAWER);
    assert(find177(root_slot, "FOO") >= 0);
    assert(w.drawers[root_slot].free_blocks == free);
    folder177(root_slot, "New Folder");
    assert(find177(root_slot, "New Folder") >= 0);
    assert(adf_isdir(&d, "New Folder"));
    unsigned after_mkdir;
    assert(adf_space(&d, &after_mkdir, &total) && after_mkdir + 1 == free);
    assert(w.drawers[root_slot].free_blocks == after_mkdir);
    folder177(root_slot, "Delete Test");
    int di = find177(root_slot, "Delete Test"), xx, yy;
    assert(di >= 0);
    expect("MKDIR.EXE", "test.adf|Delete Test/Child", APP70_DONE, "Directory created");
    itemxy177(root_slot, di, &xx, &yy);
    click177(xx, yy, 1);
    key177(0x53, 0, 2);
    assert(w.dialog == 2 && adf_isdir(&d, "Delete Test/Child"));
    click177(380, 340, 1);
    assert(!w.dialog && adf_isdir(&d, "Delete Test/Child"));
    key177(0x53, 0, 2);
    assert(w.dialog == 2);
    click177(270, 340, 1);
    assert(!w.dialog && !adf_isdir(&d, "Delete Test"));
    int foo = find177(root_slot, "FOO"), x, y;
    itemxy177(root_slot, foo, &x, &y);
    click177(x, y, 1);
    click177(x, y, 1);
    int sub = w.wm.front;
    assert(sub != root_slot && !strcmp(w.drawers[sub].path, "FOO"));
    assert(find177(sub, "File") >= 0);
    /* Context keyboard Copy/Paste: selected file -> new root name. */
    int fileidx = find177(sub, "File");
    itemxy177(sub, fileidx, &x, &y);
    click177(x, y, 1);
    key177(0x1d, 0, 0);
    key177(0x2e, 3, 0);
    key177(0x1d, 0, 1);
    assert(!w.program[0]);
    /* Bring root to front by clicking its exposed left edge. */
    click177(w.wm.win[root_slot].x + 20, w.wm.win[root_slot].y + 45, 1);
    assert(w.wm.front == root_slot);
    key177(0x2f, 22, 0);
    assert(find177(root_slot, "File") >= 0);
    count = 0;
    assert(adf_read_file(&d, "File", payload, 0) && count == 80 * 488);
    key177(0x2f, 22, 0);
    assert(find177(root_slot, "File.1") >= 0);
    /* Move a folder onto another folder using the modifier + drag. */
    int j = find177(root_slot, "New Folder"), k = find177(root_slot, "FOO");
    assert(j >= 0 && k >= 0);
    int dx, dy;
    itemxy177(root_slot, j, &x, &y);
    itemxy177(root_slot, k, &dx, &dy);
    key177(0x1d, 0, 0);
    mouse177(x, y, 1);
    mouse177(dx, dy, 1);
    mouse177(dx, dy, 0);
    key177(0x1d, 0, 1);
    assert(adf_isdir(&d, "FOO/New Folder"));
    assert(!adf_isdir(&d, "New Folder"));
    /* Copy through a different window using the same actual Ctrl gesture. */
    click177(635, 150, 1);
    click177(635, 150, 1);
    int dst = w.wm.front;
    assert(w.wm.win[dst].kind == A177_DRAWER && w.drawers[dst].drive == 1);
    int tx = w.wm.win[dst].x + 60, ty = w.wm.win[dst].y + 10;
    mouse177(tx, ty, 1);
    mouse177(tx + 350, ty, 1);
    mouse177(tx + 350, ty, 0);
    int source = find177(root_slot, "File.1");
    assert(source >= 0);
    itemxy177(root_slot, source, &x, &y);
    key177(0x1d, 0, 0);
    mouse177(x, y, 1);
    mouse177(w.wm.win[dst].x + 150, w.wm.win[dst].y + 190, 1);
    mouse177(w.wm.win[dst].x + 150, w.wm.win[dst].y + 190, 0);
    key177(0x1d, 0, 1);
    expect("DIR.EXE", "target.adf|", APP70_DONE, "File.1");
    count = 0;
    assert(adf_read_file(&d, "File.1", payload, 0) && count == 80 * 488);
    assert(adf_probe(&d));
    backend.destroy(backend.ctx, space);
    for (unsigned i = 1; i < 32; i++)
        assert(!used[i]);
    puts(
        "Stage177: FAT32, mount table, recursive OFS file copy, conflict and self copy, GUI folder dialog, clipboard and ctrl drag OK");
    return 0;
}
