/* Exercise the same entry points that receive desktop messages. For the host
 * fixture the PE ABI's 32-bit I/O addresses refer to non-PIE static buffers. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../userland/win32/mdi240.c"
static mdi240 packet;
uint32_t RedeFsCall(rede_request54 *r)
{
    (void)r;
    return REDE54_ERR;
}
uint32_t RedeGetDate(void)
{
    return (46 << 9) | (12 << 5) | 13;
}
uint32_t RedeCdStat(rede_cd56 *r)
{
    assert(!strncmp(r->path, "D:/WIN32/PROJECT/", 17));
    FILE *f = fopen(r->path + 17, "rb");
    if (!f)
        return REDE54_ERR;
    fseek(f, 0, SEEK_END);
    r->size = ftell(f);
    fclose(f);
    return 0;
}
uint32_t RedeCdRead(rede_cd56 *r)
{
    FILE *f = fopen(r->path + 17, "rb");
    assert(f);
    fseek(f, r->offset, SEEK_SET);
    r->result = fread((void *)(uintptr_t)r->buffer, 1, r->length, f);
    fclose(f);
    return 0;
}
static void event(unsigned op, unsigned a, unsigned b)
{
    packet.panel =
        (panel159_wire){.version = PANEL159_ABI, .kind = APP160_ROLE, .op = op, .a = a, .b = b};
    assert(!panel_entry159(&packet.panel));
    if (op == MDI_SERVICE)
        return;
    assert(packet.count > 0 && packet.count < MDI_COMMANDS && packet.used < MDI_TEXT);
    for (unsigned i = 0; i < packet.count; i++)
    {
        draw240 d = packet.items[i];
        assert(d.x >= 4 && d.y >= 23 && d.x + d.w <= width - 4 && d.y + d.h <= height - 4);
        /* The top two bits select styled source text. */
        assert(d.style < 4 || (d.h == 16 && (d.style & 0x3fff) >= 4 &&
                              (d.style & 0x3fff) < 4 + packet.used));
    }
}
#if APP160_ROLE == 17
static void click(int x, int y, int tick)
{
    event(MDI_DOWN, x + (y << 16), tick);
}
int main(void)
{
    event(0, 0, 0);
    assert(active == PROJECT);
    for (int i = 0; i < 7; i++)
    {
        click(85, 169 + i * 25, 1);
        assert(selected == i);
        click(197 + tabs[6 - i], 141, 2);
        assert(selected == 6 - i);
    }
    click(250, 191, 50);
    assert(!packet.run.action);
    click(250, 191, 120);
    assert(!packet.run.action);
    click(250, 191, 130);
    assert(packet.run.action == RUN_OPEN && !packet.run.file);
    packet.run = (run240){.form = 0, .position = {50, 50, 1}, .width = 354, .height = 226};
    event(MDI_REPLY, 0, 0);
    assert(active == FORM);
    assert(children[FORM].normal.x == 50 && children[FORM].normal.y == 50);
    assert(children[FORM].normal.w == 354 && children[FORM].normal.h == 226);
    dispatch(ZOOM, 0, 0, 0, 0);
    assert(children[FORM].state == 3);
    dispatch(MINIMIZE, 0, 0, 0, 0);
    assert(active == PROJECT && children[FORM].state == 2);
    reveal(FORM);
    assert(children[FORM].state == 1);
    close_child(FORM);
    assert(packet.run.action == RUN_STOP);
    event(1, 748, 522); /* Refresh hit regions after the direct close_child call. */
    click(100, 74, 201);
    assert(packet.panel.focus);
    event(MDI_MOVE, 330 + (340 << 16), 205);
    event(MDI_UP, 330 + (340 << 16), 207);
    assert(axis[0].max > 0 && axis[1].max > 0 && !packet.panel.focus);
    event(MDI_WHEEL, (unsigned)-1, 0);
    assert(axis[1].pos == 36);
    event(MDI_WHEEL, 1, 0);
    assert(!axis[1].pos);
    int thumb = axis[0].thumb;
    click(thumb + 5, 490, 300);
    event(MDI_UP, (thumb + 120) + (490 << 16), 310);
    assert(axis[0].pos > 0);
    dispatch(CASCADE, 0, 0, 0, 0);
    open_file(2);
    assert(active == DESIGN && table.count == 2);
    add_field();
    for (const char *p = "price"; *p; p++)
        event(MDI_KEY, *p, 0);
    for (const char *p = "\tn\t12\t2"; *p; p++)
        event(MDI_KEY, *p, 0);
    assert(encode_table(RedeGetDate()) == 130);
    assert(!memcmp(encoded + 96, "PRICE", 5) && encoded[107] == 'N' && encoded[112] == 12 &&
           encoded[113] == 2);
    assert(encoded[8] == 129 && encoded[10] == 53 && encoded[128] == 13 && encoded[129] == 26);
    assert(unpack_table(encoded, 130));
    encoded[4] = 1;
    assert(!unpack_table(encoded, 130));
    encoded[4] = 0;
    table.fields[2].dec = 13;
    assert(!encode_table(RedeGetDate()));
    table.fields[2].dec = 2;
    copy(table.fields[2].name, 11, "ID");
    assert(!encode_table(RedeGetDate()));
    copy(table.fields[2].name, 11, "PRICE");
    event(MDI_DOWN, ~0u, 0);
    assert(pending_close == EXIT && !packet.panel.mode);
    event(MDI_KEY, 27, 0);
    assert(!pending_close && table.dirty);
    event(MDI_KEY, 27, 0);
    assert(pending_close == CLOSE);
    dispatch(CONFIRM, 2, 0, 0, 0);
    assert(!children[DESIGN].state);
    for (int i = 2; i < 7; i++)
        open_file(i);
    for (int i = 0; i < 4; i++)
        assert(i==2 ? !sizes[i] : sizes[i] > 0);
    event(1, 420, 290);
    event(1, 800, 565);
    assert(count == 5);
    puts("Project, MDI, scrollbars, DBF round trip and close dialog OK");
    return 0;
}
#else
int main(void)
{
    packet.run = (run240){.action = RUN_OPEN};
    event(MDI_SERVICE, 0, 0);
    assert(!packet.run.failed && packet.run.form == 0 && packet.run.count == 1);
    assert(packet.run.width == 354 && packet.run.height == 226);
    assert(packet.run.buttons[0].w == 108 && packet.run.buttons[0].h == 24);
    packet.run.action = RUN_CLICK;
    packet.run.target = packet.run.buttons[0].id;
    event(MDI_SERVICE, 0, 0);
    assert(!strcmp(packet.run.output[0], "Hello from Welcome to dBASE"));
    packet.run.action = RUN_RESUME;
    packet.run.target = 0;
    event(MDI_SERVICE, 0, 0);
    assert(packet.run.form == -1 && !strcmp(packet.run.output[1], "Form closed"));
    packet.run = (run240){.action = RUN_OPEN, .file = 1};
    event(MDI_SERVICE, 0, 0);
    assert(!packet.run.failed && packet.run.lines == 4 && !strcmp(packet.run.output[2], "42"));
    event(0, 0, 0);
    assert(active == FORM);
    puts("DBASEW, modal form, click, resume, PRG output and standalone launch OK");
    return 0;
}
#endif
