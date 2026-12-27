/* Exercise the actual DBIDE event loop with a small in-memory FAT fixture.
 * The 32-bit ABI requires non-PIE static data for every I/O buffer. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define APP160_ROLE 17
#include "../userland/win32/mdi240.c"
static mdi240 packet;
typedef struct
{
    char name[PATH241];
#ifndef TEST_FILE_CAP261
#define TEST_FILE_CAP261 65536
#endif
    unsigned char data[TEST_FILE_CAP261];
    unsigned size, dir;
} TestFile;
static TestFile disk[20];
static int diskFull, readOnly;
#ifdef REDE_TEST_MEMO270
static int failDbf270;
#endif

static TestFile *lookup(const char *s)
{
    for (unsigned i = 0; i < sizeof disk / sizeof *disk; i++)
        if (!strcmp(disk[i].name, s))
            return disk + i;
    return NULL;
}
uint32_t RedeCdStat(rede_cd56 *r)
{
    (void)r;
    return REDE54_ERR;
}
uint32_t RedeCdRead(rede_cd56 *r)
{
    (void)r;
    return REDE54_ERR;
}
uint32_t RedeGetDate(void)
{
    return (46 << 9) | (12 << 5) | 13;
}
static rede_save_options364 requested365;
static REDE_OPENFILE_RESULTA picked365;
static rede_save_payload364 published365;
static unsigned operation365, outcome365, reports365, requests365;
static uint32_t ide_service_fixture365(rede_request54 *r)
{
    void *buf=(void *)(uintptr_t)r->buffer;
    switch (r->offset) {
    case OPEN364_START:
    case SAVE364_START:
        assert(r->length==sizeof requested365);
        requested365=*(const rede_save_options364 *)buf;
        operation365=r->offset;
        outcome365=0;
        ++requests365;
        return 0;
    case OPEN363_RESULT:
        assert(operation365==OPEN364_START && r->length==sizeof picked365);
        if (outcome365==REDE_OPEN_SELECTED) *(REDE_OPENFILE_RESULTA *)buf=picked365;
        r->result=outcome365;
        return 0;
    case SAVE364_TARGET:
        assert(operation365==SAVE364_START && r->length==sizeof picked365);
        *(REDE_OPENFILE_RESULTA *)buf=picked365;
        return 0;
    case SAVE365_PUBLISHED:
        assert(operation365==SAVE364_START && r->length==sizeof published365);
        published365=*(const rede_save_payload364 *)buf;
        ++reports365;
        return 0;
    case SAVE362_RESULT:
        assert(operation365==SAVE364_START && !r->length);
        r->result=outcome365;
        return 0;
    }
    assert(0);
    return REDE54_ERR;
}
uint32_t RedeFsCall(rede_request54 *r)
{
    if (r->op==R54_SAVE_DIALOG362) return ide_service_fixture365(r);
    TestFile *f = lookup(r->path);
    void *buf = (void *)(uintptr_t)r->buffer;
    switch (r->op)
    {
    case R54_MOUNT:
        r->writable = !readOnly;
        return 0;
    case R54_OPEN:
        if (!f)
            return REDE54_ERR;
        r->size = f->size;
        return 0;
    case R54_FETCH250:
        if (!f || f->dir || f->size > r->length)
            return REDE54_ERR;
        memcpy(buf, f->data, f->size);
        r->result = f->size;
        return 0;
    case R54_STORE250:
    {
        const rede_store250 *d = buf;
        if (readOnly || diskFull || r->length > sizeof disk[0].data)
        {
            r->result = STORE250_WRITE;
            return REDE54_ERR;
        }
        if (d->expectedPlusOne ? (!f || f->size + 1 != d->expectedPlusOne ||
            (f->size && memcmp(f->data, (void *)(uintptr_t)d->expected, f->size))) : f != NULL)
        {
            r->result = STORE250_CHANGED;
            return REDE54_ERR;
        }
        if (!f)
        {
            f = lookup("");
            assert(f);
            strcpy(f->name, r->path);
        }
        f->size = r->result = r->length;
        if (r->length)
            memcpy(f->data, (void *)(uintptr_t)d->data, r->length);
        return 0;
    }
    case R54_MKDIR:
        if (f || readOnly)
            return REDE54_ERR;
        f = lookup("");
        assert(f);
        strcpy(f->name, r->path);
        f->dir = 1;
        return 0;
    case R54_CREATE:
        if (f || readOnly)
            return REDE54_ERR;
        f = lookup("");
        assert(f);
        strcpy(f->name, r->path);
        f->size = 0;
        return 0;
    case R54_DELETE:
        assert(f && !readOnly);
        f->name[0] = 0;
        return 0;
    case R54_RENAME117:
    case R54_REPLACE117:
    {
#ifdef REDE_TEST_MEMO270
        if (failDbf270 && !strcmp(leaf241(r->path), "DB242   TMP"))
        {
            failDbf270 = 0;
            return REDE54_ERR;
        }
#endif
        TestFile *prev = lookup(buf);
        assert(f && !readOnly && !!prev == (r->op == R54_REPLACE117));
        if (prev)
            prev->name[0] = 0;
        strcpy(f->name, buf);
        return 0;
    }
    case R54_EXTEND:
        if (diskFull)
            return REDE54_ERR;
        assert(f && !readOnly && r->offset == f->size && f->size + r->length <= sizeof f->data);
        memcpy(f->data + f->size, buf, r->length);
        f->size += r->length;
        r->result = r->length;
        return 0;
    case R54_READ:
        assert(f && r->offset + r->length <= f->size);
        memcpy(buf, f->data + r->offset, r->length);
        r->result = r->length;
        return 0;
    case R54_DIR:
        return !*r->path || (f && f->dir) ? 0 : REDE54_ERR;
    case R54_LIST:
    {
        unsigned skip = r->offset;
        size_t prefix = strlen(r->path);
        if (prefix && (!f || !f->dir))
            return REDE54_ERR;
        for (unsigned i = 0; i < sizeof disk / sizeof *disk && r->result < r->length; i++)
        {
            const char *entry = disk[i].name;
            if (prefix)
            {
                if (strncmp(entry, r->path, prefix) || entry[prefix] != '/')
                    continue;
                entry += prefix + 1;
            }
            if (!*entry || strchr(entry, '/'))
                continue;
            if (skip)
            {
                skip--;
                continue;
            }
            rede_dirent54 *e = (rede_dirent54 *)buf + r->result++;
            memset(e, 0, sizeof *e);
            assert(strlen(entry) == 11);
            strcpy(e->name, entry);
            e->attr = disk[i].dir ? 16 : 0;
        }
        return 0;
    }
    default:
        assert(0);
        return REDE54_ERR;
    }
}
static void send(unsigned op, unsigned a, unsigned b)
{
    packet.panel = (panel159_wire){.version = PANEL159_ABI, .kind = 17, .op = op, .a = a, .b = b};
    assert(!panel_entry159(&packet.panel));
    assert(packet.used < MDI_TEXT && packet.count < MDI_COMMANDS);
    for (unsigned i = 0; i < packet.count; i++)
    {
        draw240 d = packet.items[i];
        assert(d.x >= 4 && d.y >= 23 && d.x + d.w <= width - 4 && d.y + d.h <= height - 4);
        assert(d.style < 4 ||
               ((d.h==16 || d.h==MDI_MENU_LINE361) &&
                (d.style & 0x3fff)>=4 && (d.style & 0x3fff)<4+packet.used));
    }
}
static void cancel_dialog365(void)
{
    assert(ide_picker365.mode);
    outcome365=REDE_SAVE_CANCELLED;
    send(MDI_WHEEL,0,REDE_FILE_DIALOG_EVENT);
    assert(!ide_picker365.mode);
}
static void open_dialog_file365(char drive,const char *path)
{
    assert(ide_picker365.mode && operation365==OPEN364_START);
    picked365=(REDE_OPENFILE_RESULTA){.drive=drive};
    copy(picked365.path,sizeof picked365.path,path);
    outcome365=REDE_OPEN_SELECTED;
    send(MDI_WHEEL,0,REDE_FILE_DIALOG_EVENT);
    assert(!ide_picker365.mode);
}
static int save_dialog_file365(const char *path)
{
    assert(ide_picker365.mode && operation365==SAVE364_START);
    picked365=(REDE_OPENFILE_RESULTA){.drive='C'};
    copy(picked365.path,sizeof picked365.path,path);
    unsigned reports=reports365;
    for (unsigned i=0;i<400 && reports==reports365;++i)
        send(MDI_WHEEL,0,REDE_FILE_PREPARE364);
    assert(reports365==reports+1);
    if (published365.error[0]) return 0;
    outcome365=REDE_SAVE_WRITTEN;
    send(MDI_WHEEL,0,REDE_FILE_DIALOG_EVENT);
    return 1;
}
static void popup(int x, int y)
{
    send(MDI_DOWN, x + (y << 16), ~0u);
    assert(dialog241 == POP241);
}
static void pick_action(int i)
{
    send(MDI_DOWN, menuX241 + 17 + ((popup243.rows[i].y + 8) << 16), 10);
}
static const char file[] = "DEMO    PRG";
static const char sub[] = "TEST       /DEMO    PRG";
static const unsigned char code[] = "? 42\r\n";
int main(void)
{
    send(0, 0, 0);
    popup(250, 191);
    assert(allowItem241 && strstr(message, "D:/WIN32/PROJECT/"));
    send(MDI_KEY, 27, 0);
    manage241(0);
    send(1, 748, 522);
    assert(dialog241 == NEW241);
    send(MDI_KEY, 'a', 0);
    assert(!strcmp(typed241, "A"));
    send(MDI_KEY, 27, 0);
    send(MDI_DOWN, 85 + (194 << 16), 1);
    assert(selected == 1);
    popup(400, 265);
    assert(!allowItem241);
    pick_action(5);
    assert(!dialog241 && catalog[1].count == 1);
    assert(publish241(file, code, sizeof code - 1, NULL, -1));
    assert(!publish241(file, code, sizeof code - 1, NULL, -1));
    popup(400, 265);
    pick_action(2);
    assert(dialog241 == ADD241 && picks241 == 1);
    send(MDI_KEY, 13, 0);
    assert(catalog[1].count == 2 && !strcmp(chosen241(1), file));
    assert(!add_path241(file, 0));
    assert(!add_path241("OTHER   PRG", 0));
    assert(!add_path241("DEMO    DBF", 0));
    popup(360, 191);
    pick_action(1);
    assert(!dialog241 && document246(active) && edit241.n == 6);
    send(MDI_KEY, 0, 0x4f);
    send(MDI_KEY, 8, 0);
    send(MDI_KEY, '8', 0);
    assert(edit241.dirty);
    send(MDI_KEY, 27, 0);
    assert(dialog241 == ASK241);
    send(MDI_KEY, 27, 0);
    assert(!dialog241 && document246(active));
    diskFull = 1;
    send(MDI_KEY, 19, 0);
    assert(edit241.dirty && lookup(file)->data[3] == '2' && !lookup("DB241   TMP"));
    diskFull = 0;
    send(MDI_KEY, 19, 0);
    assert(!edit241.dirty && !memcmp(lookup(file)->data, "? 48\r\n", 6));
    send(MDI_KEY, 27, 0);
    popup(360, 191);
    pick_action(0);
    assert(packet.run.action == RUN_OPEN && !strcmp(packet.run.path, file));
    close_child(PROGRAM);
    assert(add_path241(sub, 1));
    load_catalog241();
    assert(!locked241 && catalog[1].count == 3 && position241(1, sub) == 2);
    send(1, 748, 522);
    popup(470, 191);
    assert(!strcmp(message, "C:/TEST/DEMO.PRG"));
    pick_action(5);
    assert(!erase241);
    send(MDI_KEY, 13, 0);
    assert(lookup(sub) && catalog[1].count == 2);
    popup(360, 191);
    pick_action(5);
    send(MDI_KEY, ' ', 0);
    diskFull = 1;
    send(MDI_KEY, 13, 0);
    assert(lookup(file) && catalog[1].count == 2 && dialog241 == DELETE241);
    diskFull = 0;
    send(MDI_KEY, 13, 0);
    assert(!lookup(file) && catalog[1].count == 1);
    popup(250, 191);
    pick_action(5);
    assert(!canErase241);
    send(MDI_KEY, 13, 0);
    load_catalog241();
    assert(!catalog[1].count && !locked241);
    popup(250, 191);
    pick_action(2);
    assert(picks241 == 1 && !strcmp(pick241[0].file.path, fatnames[1]));
    send(MDI_KEY, 13, 0);
    assert(catalog[1].count == 1);
    readOnly = 1;
    assert(!add_path241(sub, 0));
    readOnly = 0;
    for (int cat = 0; cat < 7; cat++)
    {
        char name[16];
        for (int i = 1; i < PER_GROUP241; i++)
        {
            snprintf(name, sizeof name, "ITEM%04d%s", i, extension241[cat]);
            assert(insert241(cat, name));
        }
        assert(!insert241(cat, sub));
    }
    assert(save_catalog241() && projectSize241 > 4096);
    load_catalog241();
    assert(catalog[1].count == PER_GROUP241);
    dispatch(LIST_PAGE, 1, 0, 0, 0);
    assert(catalog[1].page == 1 && catalog[1].index == 8);
    lookup(projectName241)->data[10] ^= 1;
    assert(!save_catalog241());
    load_catalog241();
    assert(locked241 && !save_catalog241());
    assert(!valid241(1, "../EXTRA   PRG"));
    assert(!valid241(1, "DEMO    WFM"));
    assert(valid241(1, sub));
    puts("Project file actions, editor, nested paths, rollback, persistence and paging OK");
    return 0;
}
