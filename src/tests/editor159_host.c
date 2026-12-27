/* Exercise the exact graphical PE document code with a fake heap and file
 * service. This does not execute the PE in Ring 3 or the real ATA driver. */
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#ifndef TEST_SHARED_FILE_DIALOG364
#define REDE_LEGACY_FILE_PICKER_TEST
#endif
#include "../userland/win32/editor159.c"
static int deny_alloc, deny_write, exists;
static unsigned char disk[131072];
static u32 disk_len, write_calls;
void *GetProcessHeap(void)
{
    return (void *)1;
}
void *HeapAlloc(void *h, u32 flags, u32 n)
{
    (void)h;
    (void)flags;
    return deny_alloc ? 0 : malloc(n);
}
void *HeapReAlloc(void *h, u32 flags, void *p, u32 n)
{
    (void)h;
    (void)flags;
    return deny_alloc ? 0 : realloc(p, n);
}
int HeapFree(void *h, u32 flags, void *p)
{
    (void)h;
    (void)flags;
    free(p);
    return 1;
}
static char *clip;
static u32 clip_n;
u32 RedeClipboardSize(void)
{
    return clip_n;
}
int RedeClipboardSet(const void *p, u32 n)
{
    free(clip);
    clip = malloc(n);
    if (!clip)
        return 0;
    memcpy(clip, p, n);
    clip_n = n;
    return 1;
}
int RedeClipboardGet(void *p, u32 n)
{
    if (n != clip_n)
        return 0;
    memcpy(p, clip, n);
    return 1;
}
static int marker(void *c, u32 l, void *p)
{
    (void)c;
    (void)l;
    (void)p;
    return 0;
}
u32 shell_mount_error115(void) { return D115_PROBE; }
int shell_mount54(fat32 *f, u32 *c)
{
    f->write = marker;
    *c = 0;
    return 0;
}
int shell_mount_drive69(fat32 *f, u32 *c, char d)
{
    (void)f;
    (void)c;
    (void)d;
    return -1;
}
u32 RedeCdStat(rede_cd56 *r)
{
    (void)r;
    return REDE54_ERR;
}
u32 RedeCdRead(rede_cd56 *r)
{
    (void)r;
    return REDE54_ERR;
}
u32 RedeCdNext(rede_cd56 *r)
{
    (void)r;
    return REDE54_ERR;
}
#ifdef TEST_SHARED_FILE_DIALOG364
static unsigned open_calls,save_calls,payload_calls,simulated_result;
static REDE_OPENFILE_RESULTA test_target={.drive='C',.path="NOTE    TXT"};
static rede_save_payload364 submitted;
#endif
u32 RedeFsCall(rede_request54 *r)
{
#ifdef TEST_SHARED_FILE_DIALOG364
    if (r->op==R54_SAVE_DIALOG362) {
        void *buffer=(void *)(uintptr_t)r->buffer;
        switch (r->offset) {
        case OPEN364_START:
            assert(r->length==sizeof(rede_save_options364));
            ++open_calls;
            return 0;
        case SAVE364_START:
            assert(r->length==sizeof(rede_save_options364));
            ++save_calls;
            return 0;
        case SAVE364_TARGET:
            *(REDE_OPENFILE_RESULTA *)buffer=test_target;
            return 0;
        case SAVE364_SUPPLY:
            submitted=*(const rede_save_payload364 *)buffer;
            ++payload_calls;
            if (!submitted.error[0]) {
                assert(submitted.size<=sizeof disk);
                disk_len=submitted.size;
                memcpy(disk,(const void *)(uintptr_t)submitted.data,disk_len);
                exists=1;
            }
            return 0;
        case OPEN363_RESULT:
            if (simulated_result==REDE_OPEN_SELECTED) *(REDE_OPENFILE_RESULTA *)buffer=test_target;
            /* fall through */
        case SAVE362_RESULT:
            r->result=simulated_result;
            return 0;
        }
    }
#endif
    assert(r->op == R54_LIST);
    r->result = 0;
    return 0;
}
int fat_open(fat32 *f, const char *p, fatfile *d)
{
    if (!exists || (strcmp(p, "NOTE    TXT") && strcmp(p, "STYLE   RPT")))
        return -1;
    *d = (fatfile){0};
    d->fs = f;
    d->size = disk_len;
    return 0;
}
int fat_create(fat32 *f, const char *p, fatfile *d)
{
    if ((strcmp(p, "NOTE    TXT") && strcmp(p, "STYLE   RPT")))
        return -1;
    exists = 1;
    disk_len = 0;
    return fat_open(f, p, d);
}
int fat_read(fatfile *f, void *b, u32 n, u32 *got)
{
    if (n > disk_len - f->pos)
        n = disk_len - f->pos;
    memcpy(b, disk + f->pos, n);
    f->pos += n;
    *got = n;
    return 0;
}
int fat_write_extend(fatfile *f, const void *b, u32 n, u32 *got)
{
    if (deny_write || n > sizeof disk - f->pos)
        return -1;
    memcpy(disk + f->pos, b, n);
    f->pos += n;
    if (f->pos > disk_len)
        disk_len = f->pos;
    f->size = disk_len;
    *got = n;
    write_calls++;
    return 0;
}
int fat_truncate(fatfile *f, u32 n)
{
    if (deny_write || n > disk_len)
        return -1;
    disk_len = f->size = n;
    return 0;
}
int main(void)
{
    editor159_wire w = {.version = ED159_ABI};
    assert(!graph_editor_entry(&w));
    document159 *e = &document;
    fat32 fs = {.write = marker};
    for (unsigned i = 0; i < 5000; i++)
    {
        key(e, &fs, 'A', 0);
        key(e, &fs, 13, 0);
    }
    assert(e->len == 10000 && e->capacity > 4096 && e->cursor == 10000);
    layout(e, 40, 12, 0);
    snapshot(e, &w);
    assert(!strcmp(w.position, "5001 : 1"));
    assert(w.view.row == 11 && w.view.view == 0);
    u32 caret = e->cursor;
    layout(e, 40, 12, 3);
    snapshot(e, &w);
    assert(e->cursor == caret && w.view.row == 0xffffffffu);
    layout(e, 40, 12, -3);
    snapshot(e, &w);
    assert(w.view.row == 11);
    request(e, &fs, 3);
#ifdef TEST_SHARED_FILE_DIALOG364
    assert(e->file_dialog_mode364==2 && !e->mode && save_calls==1);
    w.op=ED_FILE_EVENT364; w.a=1;
    assert(!graph_editor_entry(&w));
    assert(payload_calls==1 && disk_len==15000 && !memcmp(disk,"A\r\n",3) && e->dirty && !e->path[0]);
    simulated_result=REDE_SAVE_CANCELLED;
    w.a=0;
    assert(!graph_editor_entry(&w));
    assert(!e->file_dialog_mode364 && e->dirty && !e->path[0]);
    request(e,&fs,4);
    w.a=1;
    assert(!graph_editor_entry(&w));
    simulated_result=REDE_SAVE_WRITTEN;
    w.a=0;
    assert(!graph_editor_entry(&w));
    assert(!e->dirty && !strcmp(e->path,"NOTE.TXT") && save_calls==2);
    request(e,&fs,2);
    assert(open_calls==1 && e->file_dialog_mode364==1);
    simulated_result=REDE_OPEN_SELECTED;
    assert(!graph_editor_entry(&w));
    assert(!e->dirty && e->len==10000 && !e->file_dialog_mode364 && !strcmp(e->path,"NOTE.TXT"));
    e->cursor=e->len;
#else
    assert(e->mode == 2);
    strcopy(e->name, "NOTE.TXT", 16);
    click(e, &fs, 1);
    assert(!e->mode && !e->dirty && disk_len == 15000 && write_calls > 1);
#endif
    unsigned prev = write_calls;
    request(e, &fs, 3);
    assert(write_calls == prev);
    key(e, &fs, 'Z', 0);
    deny_write = 1;
    request(e, &fs, 3);
    assert(e->dirty && !e->closed && strstr(e->status, "WARNING"));
    deny_write = 0;
    request(e, &fs, 3);
    assert(!e->dirty && disk_len == 15001);
    document159 other = {0};
    assert(load(&other, &fs, "NOTE.TXT"));
    assert(other.len == 10001 && other.data[10000] == 'Z');
    key(&other, &fs, 'B', 0);
    assert(e->data[0] == 'A' && other.data[0] == 'B');
    deny_alloc = 1;
    assert(!reserve(e, e->capacity + 1) && e->len == 10001);
    assert(!load(e, &fs, "NOTE.TXT") && e->len == 10001);
    deny_alloc = 0;
    request(&other, &fs, 5);
    assert(other.mode == 3);
    click(&other, &fs, 3);
    assert(!other.closed && other.dirty);
    request(&other, &fs, 5);
    click(&other, &fs, 2);
    assert(other.closed);
    /* Large line index and incremental updates, including joins/splits. */
    document159 large = {0};
    assert(reserve(&large, 600001));
    for (unsigned i = 0; i < 200000; i++)
    {
        large.data[i * 3] = 'A';
        large.data[i * 3 + 1] = 'B';
        large.data[i * 3 + 2] = '\n';
    }
    large.len = 600000;
    large.data[large.len] = 0;
    large.cursor = 599999;
    assert(index_build160(&large) && large.index_count == 200001);
    assert(index_find160(&large, 599999, 0) == 199999);
    assert(visual_end160(&large, 40) == 200000);
    assert(index_find160(&large, 199999, 1) == 199999);
    large.cursor = 300000;
    key(&large, &fs, 13, 0);
    assert(large.index_count == 200002 && large.index[100001].start == 300001);
    key(&large, &fs, 8, 0);
    assert(large.index_count == 200001 && large.index[100001].start == 300003);
    assert(visual_end160(&large, 40) == 200000);
    /* Stage161: exercise the wire protocol, not only individual helpers. */
    w.op = 0;
    assert(!graph_editor_entry(&w));
    w.op = 5;
    w.a = 8 | (6u << 16);
    w.b = 2 | (1u << 16);
    assert(!graph_editor_entry(&w));
    const char *sample = "abc def ghi\n1234567890123\nend";
    for (const char *p = sample; *p; p++)
    {
        w.op = 2;
        w.a = *p == '\n' ? 13 : (unsigned char)*p;
        w.b = 0;
        assert(!graph_editor_entry(&w));
    }
    assert((w.flags & 17) == 17 && !(w.flags & 32));
    w.op = 9;
    w.a = 0;
    w.b = 0;
    assert(!graph_editor_entry(&w));
    assert(!strncmp(w.view.data, "abc \ndef \n", 10));
    w.op = 3;
    w.a = 12;
    assert(!graph_editor_entry(&w));
    assert((w.flags & 48) == 48 && !(w.flags & 1) && w.total_rows == 3 && w.total_cols == 14);
    w.op = 9;
    w.a = 4;
    w.b = 1;
    assert(!graph_editor_entry(&w));
    assert(w.left == 4);
    w.op = 9;
    w.a = 0;
    w.b = 1;
    assert(!graph_editor_entry(&w));
    w.b = 0;
    assert(!graph_editor_entry(&w));
    w.op = 8;
    w.a = 0;
    w.b = 0;
    assert(!graph_editor_entry(&w));
    w.op = 2;
    w.a = 0;
    w.b = 0x14d;
    for (int i = 0; i < 3; i++)
        assert(!graph_editor_entry(&w));
    assert((w.flags & 8) && w.sel_lo[0] == 0 && w.sel_hi[0] == 3);
    w.op = 2;
    w.a = 3;
    w.b = 0;
    assert(!graph_editor_entry(&w));
    assert(clip_n == 3 && !memcmp(clip, "abc", 3));
    w.a = 24;
    assert(!graph_editor_entry(&w));
    assert(e->len == strlen(sample) - 3 && !strncmp(e->data, " def", 4));
    w.a = 26;
    assert(!graph_editor_entry(&w));
    assert(!strcmp(e->data, sample) && (w.flags & 4));
    w.a = 25;
    assert(!graph_editor_entry(&w));
    assert(e->len == strlen(sample) - 3);
    w.a = 22;
    assert(!graph_editor_entry(&w));
    assert(!strcmp(e->data, sample) && !(w.flags & 4));
    w.op = 9;
    w.a = w.b = 0;
    assert(!graph_editor_entry(&w));
    w.op = 8;
    w.a = 0;
    w.b = 1;
    assert(!graph_editor_entry(&w));
    w.a = 1u << 16;
    w.b = 4;
    assert(!graph_editor_entry(&w));
    assert((w.flags & 8) && w.sel_lo[0] == 1 && w.sel_hi[0] == 4);
    w.op = 2;
    w.a = 1;
    w.b = 0;
    assert(!graph_editor_entry(&w));
    w.a = 'X';
    assert(!graph_editor_entry(&w));
    assert(e->len == 1 && e->data[0] == 'X' && !(w.flags & 48));
    w.a = 26;
    assert(!graph_editor_entry(&w));
    assert(!strcmp(e->data, sample) && (w.flags & 4));
    w.a = '!';
    assert(!graph_editor_entry(&w));
    assert(!(w.flags & 4));
    puts(
        "editor161: word boundaries, wrap toggle, two bars, mouse/Shift selection, clipboard, undo/redo and redo invalidation OK");
    reset_history161(&large);
    reset_history161(&other);
    reset_history161(e);
    free(large.visual_offsets);
    free(other.visual_offsets);
    free(e->visual_offsets);
    free(clip);
    free(large.index);
    free(large.data);
    free(other.index);
    free(e->index);
    free(other.data);
    free(e->data);
    puts(
        "editor159: dynamic document, viewport, cursor, wheel, save gate, I/O failure and independent state OK");
    return 0;
}
