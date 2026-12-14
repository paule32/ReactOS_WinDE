/* Actual SHELL32 UI and file proxy; mocked kernel endpoints. */
#define main old_dialog_test
#define RedeFsCall old_fs
#define RedeReadFile old_read
#define RedeWriteFile old_write
#include "dialog57_host.c"
#undef main
#undef RedeFsCall
#undef RedeReadFile
#undef RedeWriteFile
static int attached = 1, e_writes, e_reads, c_calls;
static unsigned gen = 1;
u32 RedeFsCall(rede_request54 *r)
{
    if (strncmp(r->path, "E:", 2))
    {
        c_calls++;
        return old_fs(r);
    }
    if (!attached)
    {
        r->writable = 0;
        return REDE54_ERR;
    }
    if (r->op == R54_MOUNT)
    {
        r->flags = gen << 16;
        r->writable = 1;
        r->capacity = 131072;
        r->spc = 1;
        return 0;
    }
    if ((r->flags >> 16) != gen)
    {
        r->writable = 0;
        return REDE54_ERR;
    }
    r->writable = 1;
    if (r->op == R54_LIST || r->op == R54_LIST130)
    {
        rede_dirent54 *e = ptr32(r->buffer, r);
        memset(e, 0, r->op == R54_LIST130 ? sizeof(rede_dirent130) : sizeof *e);
        memcpy(e->name, "USB     TXT", 11);
        e->attr = 32;
        r->result = 1;
        return 0;
    }
    if (r->op == R54_FREE)
    {
        r->result = 10000;
        return 0;
    }
    if (r->op == R54_DIR)
        return !strcmp(r->path, "E:") ? 0 : REDE54_ERR;
    if (r->op == R54_OPEN && !strcmp(r->path, "E:USB     TXT"))
    {
        r->size = 5;
        return 0;
    }
    if (r->op == R54_READ && !strcmp(r->path, "E:USB     TXT"))
    {
        e_reads++;
        memcpy(ptr32(r->buffer, r), &"HELLO"[r->offset], r -> length);
        r->result = r->length;
        r->size = 5;
        return 0;
    }
    if (r->op == R54_USB_EJECT69)
    {
        attached = 0;
        return 0;
    }
    if (r->op == R54_CREATE || r->op == R54_MKDIR || r->op == R54_EXTEND)
    {
        e_writes++;
        r->result = r->length;
        r->size = r->offset + r->length;
        return 0;
    }
    return REDE54_ERR;
}
u32 RedeReadFile(rede_request54 *r)
{
    return RedeFsCall(r);
}
u32 RedeWriteFile(rede_request54 *r)
{
    return RedeFsCall(r);
}
static void run(const char *s)
{
    char b[DOS_INPUT];
    strcpy(b, s);
    dos_command(b);
}
int main(void)
{
    textui_init();
    of_show();
    assert(!of_usb69 && of.count[1] == 1);
    of_switch(2);
    assert(of_usb69 && of.count[1] == 1 && !strcmp(of.names[1][0], "USB.TXT"));
    char p[DOS_LINE];
    assert(of_resolve("C:\\USB.TXT", p, 0));
    assert(!of_resolve("E:\\USB.TXT", p, 0) && !strcmp(p, "USB     TXT"));
    strcpy(of.input, "USB.TXT");
    of_accept();
    assert(!of.open && ed->len == 5 && !memcmp(ed->doc, "HELLO", 5));
    of_save_show();
    of_switch(2);
    strcpy(of.input, "NEW");
    int cw = c_calls;
    of_create_folder();
    assert(of.open && e_writes == 1 && c_calls == cw);
    attached = 0;
    of_refresh();
    assert(of.msg && !of.count[1]);
    of_create_folder();
    assert(e_writes == 1 && c_calls == cw);
    attached = 1;
    gen++;
    of_refresh();
    assert(!of.msg && of.count[1] == 1);
    of_create_folder();
    assert(e_writes == 2 && c_calls == cw);
    of_switch(0);
    assert(!of_usb69 && of.count[1] == 1);
    run("E:");
    assert(dos_usb_active69 && !cd_active56);
    dos_prompt_string(p);
    assert(!strcmp(p, "E:\\>"));
    cw = c_calls;
    run("DIR");
    run("TYPE USB.TXT");
    assert(e_reads == 2 && c_calls == cw);
    run("ECHO hello > NEW.TXT");
    assert(e_writes == 5 && c_calls == cw);
    fatfile old;
    assert(!fat_open(&dos_usb69, "USB     TXT", &old));
    gen++;
    run("E:");
    char b[5];
    u32 done;
    assert(fat_read(&old, b, 5, &done) && !done);
    run("EJECT E:");
    assert(!attached && !dos_usb_active69);
    run("C:");
    assert(!dos_usb_active69 && !cd_active56);
    run("DIR");
    assert(c_calls > cw);
    puts("USB69 dialog, console, stale file and drive isolation OK");
    return 0;
}
