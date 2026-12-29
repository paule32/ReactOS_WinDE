#define REDE_SHELL54 1
#define REDE_NETWORK70 1
#define REDE_TEXTUI_MODULE 1
#define REDE_GUI_EXTERNAL 1
#define REDE_EDIT_EXTERNAL 1
#define REDE_EMBEDDED_HELP 1
#include "../native/textui/textui.c"
#include "../native/textui/prg_highlight.h"
#include "../../tests/share122_fatmock.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int console_a_entry(rede_gui *), console_b_entry(rede_gui *), edit_a_entry(rede_gui *),
    edit_b_entry(rede_gui *);
static int present_reject213;
static unsigned last_present213;
static int active = -1, live[4], running[4], stopped[4], steps[4];
static u32 host_tick142 = 100;
static int (*const entries[4])(rede_gui *) = {console_a_entry, console_b_entry, edit_a_entry,
                                              edit_b_entry};
u32 RedePresent(const uint16_t *p, int c)
{
    (void)p;
    last_present213=(unsigned)c;
    if(present_reject213&&((unsigned)c&0xfff80000u)==REDE213_FRAME&&(((unsigned)c>>16)&7u)>=3)return REDE54_ERR;
    return 0;
}
u32 RedeGetDate(void)
{
    return 0x5d83;
}
u32 RedeBeep(void)
{
    return 0;
}
u32 RedeCdStat(rede_cd56 *r)
{
    (void)r;
    return REDE54_ERR;
}
u32 RedeCdNext(rede_cd56 *r)
{
    (void)r;
    return REDE54_ERR;
}
u32 RedeCdRead(rede_cd56 *r)
{
    (void)r;
    return REDE54_ERR;
}
u32 RedeNetCall(rede_net70 *r)
{
    (void)r;
    return 1;
}
u32 RedeAppCall(rede_app70 *r)
{
    assert(active >= 0 && active < 2);
    r->length = 0;
    if (r->op == APP70_START)
    {
        running[active] = 1;
        r->status = APP70_RUNNING;
    }
    else if (r->op == APP70_STEP)
    {
        assert(running[active]);
        steps[active]++;
        r->status = APP70_RUNNING;
    }
    else if (r->op == APP70_STOP)
    {
        running[active] = 0;
        stopped[active]++;
        r->status = APP70_DONE;
    }
    else
        assert(0);
    return 0;
}
u32 RedeGuiCall(rede_gui *r)
{
    int i = -1;
    rede_gui copy = *r;
    if (r->op == GUI_OPEN)
    {
        int base = r->kind == GUI_CONSOLE ? 0 : 2;
        for (int j = base; j < base + 2; j++)
            if (!live[j])
            {
                i = j;
                break;
            }
        assert(i >= 0);
        live[i] = 1;
        copy.id = 100 + i;
    }
    else
        i = (int)r->id - 100;
    assert(i >= 0 && i < 4 && live[i]);
    copy.kind = i < 2 ? GUI_CONSOLE : GUI_EDIT;
    copy.tick = host_tick142;
    active = i;
    int rc = entries[i](&copy);
    if (rc)
        fprintf(stderr, "child %d op %u rc %d\n", i, copy.op, rc);
    assert(rc == 0);
    active = -1;
    *r = copy;
    if (r->status != GUI_LIVE)
        live[i] = 0;
    return 0;
}
static void type(const char *t)
{
    while (*t)
        gui_key(0, (u8)*t++);
}
static int token(int slot, const char *t, int attr)
{
    const u16 *f = gui_views[slot].cells;
    int n = length(t);
    for (int y = 1; y < H - 1; y++)
        for (int x = 0; x + n <= W; x++)
        {
            int k = 0;
            while (k < n && (f[y * W + x + k] & 255) == (u8)t[k] &&
                   (attr < 0 || (f[y * W + x + k] >> 8) == attr))
                k++;
            if (k == n)
                return 1;
        }
    return 0;
}
/* Real SHELL32 renderer plus pure RTC format/decoding: no host clock. */
static void clock_test152(void)
{
    char out[9];
    u16 screen[MAX_W213 * MAX_H211] = {0};
    u32 event[4] = {3, 0, 0, 0};
    assert(clock_decode152(0x59, 0x59, 0x23, 2) == 86400u);
    assert(clock_decode152(59, 59, 23, 6) == 86400u);
    assert(clock_decode152(0, 0, 0x12, 0) == 1u);
    assert(clock_decode152(0, 0, 0x92, 0) == 43201u);
    assert(!clock_decode152(0x6a, 0, 0x12, 0));
    assert(!clock_decode152(0, 0, 0, 0));
    assert(!clock_decode152(0, 0, 0x80, 6));
    clock_format152(0, out);
    assert(!strcmp(out, "--:--:--"));
    textui_present(screen);
    for (int i = 0; i < 8; i++)
        assert(screen[W - 8 + i] == (0x7000u | (u8)out[i]));
    event[1] = 86400u;
    textui_event(event);
    assert(!s.dirty && menu_clock_dirty152);
    textui_present(screen);
    clock_format152(event[1], out);
    assert(!strcmp(out, "23:59:59"));
    for (int i = 0; i < 8; i++)
        assert(screen[W - 8 + i] == (0x7000u | (u8)out[i]));
    event[1] = 1u;
    textui_event(event);
    assert(!s.dirty && menu_clock_dirty152);
    textui_present(screen);
    clock_format152(event[1], out);
    assert(!strcmp(out, "00:00:00"));
    for (int i = 0; i < 8; i++)
        assert(screen[W - 8 + i] == (0x7000u | (u8)out[i]));
    event[1] = 0;
    textui_event(event);
    assert(!s.dirty);
    event[1] = 1;
    textui_event(event);
    assert(!s.dirty && !menu_clock_dirty152);
    /* Mouse over the last clock digit is preserved on a clock-only update. */
    s.mx = 79 * 8;
    s.my = 0;
    s.dirty = 1;
    textui_present(screen);
    u16 mouse_cell = screen[79];
    event[1] = 2;
    textui_event(event);
    textui_present(screen);
    assert(screen[79] == mouse_cell);
    s.mx = 639;
    s.my = 399;
    s.dirty = 1;
    textui_present(screen);
    assert(screen[79] == 0x7031u);
    puts("Stage152: RTC BCD/binary 12/24h, midnight, menu clock and unchanged ticks OK");
}
/* Stage216: inspect every cell, not merely the first status shortcut. */
static void bars216(void)
{
    u16 screen[MAX_W213 * MAX_H211 + 2];
    u16 *f=screen+1;
    for (unsigned mode=0;mode<DISPLAY213_COUNT;mode++) {
        display_change213(mode);
        s.mx=8*40;s.my=16*10;s.dirty=1;
        for (unsigned i=0;i<sizeof(screen)/sizeof(screen[0]);i++) screen[i]=0xdead;
        textui_present(f);
        assert(screen[0]==0xdead && f[W*H]==0xdead);
        for (int x=0;x<W;x++) {
            unsigned a=f[x]>>8;
            assert(a==0x70 || a==0x78 || a==0x2f);
            assert((f[(H-1)*W+x]>>8)==0x30);
        }
        for (int y=1;y<H-1;y++) for (int x=0;x<W;x++) {
            if(x==40 && y==10) continue;
            assert(f[y*W+x]==0x19b0);
        }
    }
    /* A mode change preserves the accessory's original position and cells. */
    display_change213(0);TGadgetOpen(1,RedeGetDate());
    s.mx=79*8;s.my=24*16;s.dirty=1;textui_present(f);
    u16 reference[80*25];memcpy(reference,f,sizeof(reference));
    for(unsigned mode=3;mode<DISPLAY213_COUNT;mode++) {
        display_change213(mode);s.mx=(W-1)*8;s.my=(H-1)*16;s.dirty=1;
        textui_present(f);
        for(int y=1;y<24;y++) {
            for(int x=0;x<80;x++) assert(f[y*W+x]==reference[y*80+x]);
            for(int x=80;x<W;x++) assert(f[y*W+x]==0x19b0);
        }
    }
    TGadgetOpen(0,0);
    /* A file dialog below the old 25-row boundary retains its caret and
       must not affect the real last row. */
    display_change213(6);of_show();of.y=25;of.focus=0;
    s.mx=131*8;s.my=10*16;s.dirty=1;textui_present(f);
    assert(s.caret==27*W+17);
    for(int x=0;x<W;x++) assert((f[(H-1)*W+x]>>8)==0x30);
    of.y=H-2;s.dirty=1;textui_present(f);
    assert(s.caret==NONE);
    for(int x=0;x<W;x++) assert((f[(H-1)*W+x]>>8)==0x30);
    of.open=0;textui_init();
    puts("Stage216: full-width menu/status, accessory position and file-dialog clipping OK");
}
static void gadget_edges(void)
{
    static const int widths[] = {36, 26, 25, 25};
    static const int heights[] = {13, 15, 12, 12};
    static const int starts_x[] = {5, 5, 35, 53};
    u16 screen[MAX_W213 * MAX_H211 + 2], *f = screen + 1;
    for (unsigned mode = 0; mode < DISPLAY213_COUNT; ++mode)
    {
        display_change213(mode);
        for (int kind = 0; kind < 4; ++kind)
        {
            action(A_ASCII + kind);
            assert(TGadgetActive() == kind + 1);
            s.mx = (starts_x[kind] + 5) * 8;
            s.my = (kind == 1 ? 7 : 3) * 16;
            mouse(0, 0, 1, 0);
            mouse(640, 400, 1, 0);
            mouse(640, 400, 1, 0);
            mouse(0, 0, 0, 0);
            screen[0] = f[W * H] = 0xdead;
            s.dirty = 1;
            textui_present(f);
            int x = W - widths[kind], y = H - 1 - heights[kind];
            assert((f[y * W + x] & 255) == 218);
            assert((f[(H - 2) * W + W - 1] & 255) == 217);
            assert((f[(H - 1) * W + x] >> 8) == 0x30);
            assert(screen[0] == 0xdead && f[W * H] == 0xdead);
            s.mx = (x + 2) * 8;
            s.my = y * 16;
            mouse(0, 0, 1, 0);
            mouse(0, 0, 0, 0);
            assert(!TGadgetCount());
        }
    }

    /* Shrinking with a window open keeps it visible and preserves its data. */
    action(A_CALC);
    key(0, '7', 0);
    s.mx = 10 * 8;
    s.my = 7 * 16;
    mouse(0, 0, 1, 0);
    mouse(640, 400, 1, 0);
    mouse(640, 400, 1, 0);
    display_change213(0);
    mouse(-640, -400, 1, 0);
    mouse(0, 0, 0, 0);
    assert(TGadgetActive() == 2);
    s.mx = 0;
    s.my = 0;
    s.dirty = 1;
    textui_present(f);
    assert((f[(H - 2) * W + W - 1] & 255) == 217);
    assert((f[(H - 1 - 15 + 2) * W + W - 26 + 4] & 255) == '7');
    textui_init();
    puts("Text accessories: all seven modes, edge drawing and clicks, resize and state OK");
}
int main(void)
{
    mock_init122();
    const char prg[] =
        "class OF ENDCLASS\nprocedure FUNCTION return\n// grey && **\n/* block\nreturn */\n";
    assert(mock_binary122("SAMPLE  PRG", (const u8 *)prg, sizeof(prg) - 1));
    textui_init();
    bars216();
    gadget_edges();
    clock_test152();
    assert(gui_launch(GUI_CONSOLE, 'C', 0, ""));
    int a = gui_focus;
    assert(gui_launch(GUI_CONSOLE, 'C', 0, ""));
    int b = gui_focus;
    assert(a != b && token(a, "DOS Prompt", -1) && token(b, "DOS Prompt", -1));
    key(0x0f, 0, 4);
    assert(gui_focus == a);
    key(0x0f, 0, 4);
    assert(gui_focus == b);
    key(0x0f, 0, 12);
    assert(gui_focus == a);
    gui_raise(a);
    type("edit SAMPLE.PRG");
    gui_key(0, 13);
    int first_edit = gui_focus;
    assert(first_edit != a && gui_views[first_edit].kind == GUI_EDIT);
    key(0x0f, 0, 4);
    assert(gui_focus == a);
    key(0x0f, 0, 4);
    assert(gui_focus == b);
    key(0x0f, 0, 4);
    assert(gui_focus == first_edit);
    gui_raise(a);
    type("ping 127.0.0.1");
    gui_key(0, 13);
    gui_raise(b);
    type("ping 127.0.0.1");
    gui_key(0, 13);
    assert(running[0] && running[1]);
    gui_tick140();
    assert(steps[0] == 1 && steps[1] == 1);
    gui_begin(a, GUI_CLOSE);
    gui_finish(a);
    assert(!gui_views[a].id && stopped[0] && running[1]);
    gui_tick140();
    assert(steps[1] == 2);
    gui_begin(b, GUI_CLOSE);
    gui_finish(b);
    assert(stopped[1]);
    a = first_edit;
    gui_raise(a);
    assert(token(a, "class", 0x1f) && token(a, "OF", 0x1f) && token(a, "procedure", 0x16) &&
           token(a, "grey", 0x17) && token(a, "return */", 0x17));
    gui_edit_action141(a, GUI_ED_ALL);
    gui_edit_action141(a, GUI_ED_COPY);
    assert(s.cliplen == (int)sizeof(prg) - 1);
    assert(gui_launch(GUI_EDIT, 'C', 0, ""));
    b = gui_focus;
    assert(a != b);
    gui_edit_action141(b, GUI_ED_PASTE);
    assert(token(b, "class", 0x1f));
    gui_key(0, 'X');
    assert(token(a, "class", 0x70));
    gui_begin(b, GUI_FIND);
    strcpy(gui_request.path, "FUNCTION");
    gui_finish(b);
    assert(token(b, "FUNCTION", 0x70));
    const unsigned char code[] = "CLASS // OF ** &&\n** && RETURN\n/* /* */ FUNCTION\n\"//\" OF";
    unsigned char colors[sizeof code];
    prg_highlight141(code, sizeof code - 1, colors);
    assert(colors[0] == 0x1f && colors[6] == 0x17 && colors[18] == 0x17);
    assert(colors[strstr((const char *)code, "FUNCTION") - (const char *)code] == 0x16);
    assert(colors[sizeof code - 3] == 0x1f);
    /* Stage 142: Save As belongs to b; Ctrl+S belongs to a. Real FAT contents. */
    gui_raise(b);
    gui_available220=1;
    action(A_POWER228);modal_accept(0);
    assert(!power_pending228 && gui_views[b].id && of.open && of.save == 2 && of_editor_id142 == gui_views[b].id);
    assert(of_w130(1) == 45 && of_w130(0) == 17);
    strcpy(of.input, "COPY.PRG");
    of_accept();
    assert(!of.open && !strcmp(gui_views[b].path, "COPY    PRG"));
    char data[CAP + 1];
    int n = mock_read122("COPY    PRG", data, sizeof data);
    assert(n == (int)sizeof(prg) && data[n - 1] == 'X');
    assert(mock_read122("SAMPLE  PRG", data, sizeof data) == (int)sizeof(prg) - 1 &&
           !memcmp(data, prg, sizeof(prg) - 1));
    gui_raise(a);
    gui_edit_action141(a, GUI_ED_ALL);
    gui_key(0, 'A');
    key(0, 19, 0);
    assert(mock_read122("SAMPLE  PRG", data, sizeof data) == 1 && data[0] == 'A');
    /* No repeated write; new modification within 35 ticks is queued. */
    key(0, 19, 0);
    assert(!gui_views[a].save_pending);
    gui_key(0, 'B');
    key(0, 19, 0);
    assert(gui_views[a].save_pending);
    assert(mock_read122("SAMPLE  PRG", data, sizeof data) == 1);
    host_tick142 += 35;
    gui_tick140();
    assert(!gui_views[a].save_pending && mock_read122("SAMPLE  PRG", data, sizeof data) == 2 &&
           !strcmp(data, "AB"));
    /* Failure before replacement leaves original content and retains dirty buffer. */
    host_tick142 += 35;
    gui_key(0, 'C');
    mock_fail_next122(R54_EXTEND);
    key(0, 19, 0);
    assert(s.modal == M_SAVE_ERROR142);
    assert(mock_read122("SAMPLE  PRG", data, sizeof data) == 2 && !strcmp(data, "AB"));
    modal_accept(0);
    host_tick142 += 35;
    key(0, 19, 0);
    assert(mock_read122("SAMPLE  PRG", data, sizeof data) == 3 && !strcmp(data, "ABC"));
    gui_raise(b);
    action(A_SAVE_AS142);
    assert(of.open && of.save == 2 && !strcmp(of.input, "COPY.PRG"));
    strcpy(of.input, "OTHER.PRG");
    of_accept();
    assert(!of.open && !strcmp(gui_views[b].path, "OTHER   PRG"));
    assert(mock_read122("OTHER   PRG", data, sizeof data) == n);
    assert(mock_read122("COPY    PRG", data, sizeof data) == n);
    action(A_SAVE_AS142);
    strcpy(of.input, "COPY.PRG");
    of_accept();
    assert(of.confirm == 1);
    of_confirm_action(1);
    assert(of.open && !of.confirm);
    of.open = 0;
    /* Stage211: both open editors survive a mode switch; 50-row surfaces are
       drawn, hit tested and restored without discarding unsaved content. */
    gui_available220=0;
    action(A_START_GUI219);
    assert(!start_gui219 && gui_views[a].id && gui_views[b].id);
    gui_available220=1;
    action(A_DISPLAY50_211);
    assert(H==50 && gui_views[a].id && gui_views[b].id);
    gui_raise(b);
    gui_begin(b,GUI_MOUSE);gui_request.x=12;gui_request.y=6;gui_request.pressed=1;gui_request.held=1;gui_finish(b);
    gui_begin(b,GUI_MOUSE);gui_request.x=12;gui_request.y=35;gui_request.held=1;gui_finish(b);
    gui_begin(b,GUI_MOUSE);gui_request.x=12;gui_request.y=35;gui_finish(b);
    /* Independently check the high-mode compositor and lower status bar. */
    s.dirty=1;u16 highscreen[MAX_W213*MAX_H211]={0};textui_present(highscreen);
    assert((highscreen[49*W+1]&255)=='F');
    assert((highscreen[40*W+79]&255)!=0);
    action(A_DISPLAY60_212);assert(H==60 && gui_views[a].id && gui_views[b].id);
    s.dirty=1;textui_present(highscreen);assert((highscreen[59*W+1]&255)=='F');
    for(unsigned mode=3;mode<7;mode++){
        action(A_DISPLAY25_211+(int)mode);
        assert(W==132&&H==(int)display213_rows(mode)&&gui_views[a].id&&gui_views[b].id);
        assert(gui_views[a].cols==132&&gui_views[b].cols==132);
        s.dirty=1;textui_present(highscreen);assert((highscreen[(H-1)*W+1]&255)=='F');
        assert((highscreen[(H-2)*W+131]&255)!=0);
    }
    action(A_DISPLAY25_211);assert(W==80 && H==25 && gui_views[a].id && gui_views[b].id);
    s.dirty=1;textui_present(highscreen);assert((highscreen[24*W+1]&255)=='F');
    /* Dirty named documents must be saved before any editor closes. */
    gui_raise(b);gui_edit_action141(b,GUI_ED_ALL);gui_key(0,'B');gui_key(0,'2');
    gui_raise(a);gui_key(0,'D');
    assert((gui_views[a].editor_flags&GUI_EDIT_DIRTY220) && (gui_views[b].editor_flags&GUI_EDIT_DIRTY220));
    mock_fail_next122(R54_EXTEND);action(A_START_GUI219);
    assert(!start_gui219 && gui_views[a].id && gui_views[b].id && s.modal==M_SAVE_ERROR142);
    assert(mock_read122("SAMPLE  PRG",data,sizeof data)==3);
    modal_accept(0);
    mock_fail_next122(R54_EXTEND);action(A_POWER228);modal_accept(0);
    assert(!power_pending228 && gui_views[a].id && gui_views[b].id && s.modal==M_SAVE_ERROR142);
    modal_accept(0);
    action(A_POWER228);modal_accept(0);
    assert(power_pending228 && !gui_count);power_pending228=0;
    assert(mock_read122("SAMPLE  PRG",data,sizeof data)==4 && !strcmp(data,"ABCD"));
    assert(mock_read122("OTHER   PRG",data,sizeof data)==2 && !strcmp(data,"B2"));
    start_gui219=0;
    rede_request54 r={.version=REDE54_ABI,.op=R54_DISPLAY_SET213,.offset=6};
    assert(!RedeFsCall(&r));
    assert(!shell_entry(REDE54_INIT,0,0,1,0));
    assert(W==132&&H==60&&((last_present213>>16)&7u)==6);
    action(A_DISPLAY13243_213);assert(!shell_entry(REDE54_REFRESH,0,0,0,0));
    r.op=R54_DISPLAY_GET213;assert(!RedeFsCall(&r)&&r.offset==4);
    mock_fail_next122(R54_DISPLAY_SET213);action(A_DISPLAY50_211);assert(!shell_entry(REDE54_REFRESH,0,0,0,0));
    assert(H==50&&s.modal==M_DISPLAY_SAVE213);assert(!RedeFsCall(&r)&&r.offset==4);
    s.modal=0;present_reject213=1;action(A_DISPLAY13260_213);assert(!shell_entry(REDE54_REFRESH,0,0,0,0));
    assert(W==80&&H==25&&s.modal==M_DISPLAY_UNSUPPORTED213);assert(!RedeFsCall(&r)&&r.offset==4);
    present_reject213=0;s.modal=0;
    for(unsigned mode=0;mode<7;mode++){
        action(A_DISPLAY25_211+(int)mode);assert(!shell_entry(REDE54_REFRESH,0,0,0,0));
        int cols=W,rows=H;
        action(A_DISPLAY211);render();
        assert(SUB_COUNT211==11 && !SUB_ITEMS211[8].action && SUB_ITEMS211[9].action==A_START_GUI219 && SUB_ITEMS211[10].action==A_POWER228);
        const char *label="Start GUI Desktop";
        for(int j=0;label[j];j++)assert((s.frame[(SUB_Y211+10)*W+NETWORK_X121+2+j]&255)==(unsigned char)label[j]);
        assert(!shell_entry(REDE54_EVENT,1,0x48,0,0));assert(s.network_row121==10);
        assert(!shell_entry(REDE54_EVENT,1,0x1c,13,0));assert(s.modal==M_POWER_CONFIRM228);
        assert(!shell_entry(REDE54_EVENT,1,0x1c,13,0));assert(!s.modal && !power_pending228);
        action(A_DISPLAY211);
        assert(!shell_entry(REDE54_EVENT,1,0x48,0,0));
        assert(!shell_entry(REDE54_EVENT,1,0x48,0,0));assert(s.network_row121==9);
        assert(shell_entry(REDE54_EVENT,1,0x1c,13,0)==REDE219_START_GUI);
        assert(W==cols && H==rows && !start_gui219);
        assert(!shell_entry(REDE54_EVENT,REDE219_GUI_FAILED_EVENT,REDE219_GUI_UNSUPPORTED,0,0));
        assert(s.modal==M_GUI_UNSUPPORTED219);
        modal_accept(0);
        assert(!enabled(A_START_GUI219));
        action(A_DISPLAY211);render();
        assert((s.frame[(SUB_Y211+10)*W+NETWORK_X121+2]>>8)==0x78);
        assert(!shell_entry(REDE54_EVENT,1,0x48,0,0));assert(s.network_row121==10);
        assert(!shell_entry(REDE54_EVENT,1,0x48,0,0));assert(s.network_row121==7);
        s.mx=(NETWORK_X121+3)*8;s.my=(SUB_Y211+10)*16;s.buttons=0;
        assert(!shell_entry(REDE54_EVENT,2,0,0,1));
        assert(!shell_entry(REDE54_EVENT,2,0,0,0));
        assert(!start_gui219 && !enabled(A_START_GUI219));
        gui_available220=1;
        action(A_DISPLAY211);render();
        int x=NETWORK_X121+3,y=SUB_Y211+10;
        s.mx=x*8;s.my=y*16;s.buttons=0;
        assert(!shell_entry(REDE54_EVENT,2,0,0,0));
        assert(shell_entry(REDE54_EVENT,2,0,0,1)==REDE219_START_GUI);
        assert(!shell_entry(REDE54_EVENT,2,0,0,0));
        assert(!shell_entry(REDE54_EVENT,REDE219_GUI_FAILED_EVENT,REDE219_GUI_RESOURCES,0,0));
        assert(s.modal==M_GUI_RESOURCES219);modal_accept(0);
        r.op=R54_DISPLAY_GET213;assert(!RedeFsCall(&r)&&r.offset==mode);
        gui_available220=0;
        action(A_DISPLAY211);
        assert(!shell_entry(REDE54_EVENT,1,0x48,0,0));assert(s.network_row121==10);
        assert(!shell_entry(REDE54_EVENT,1,0x1c,13,0));assert(s.modal==M_POWER_CONFIRM228);
        assert(shell_entry(REDE54_EVENT,1,0x15,'y',0)==REDE228_POWER_OFF);
        assert(!shell_entry(REDE54_EVENT,REDE228_POWER_FAILED_EVENT,0,0,0));
        assert(s.modal==M_POWER_ERROR228);modal_accept(0);gui_available220=1;
    }
    puts("Stage228: Power Off in seven modes, Cancel, Save As, failed save, two modified files and failure event OK");
    puts("Stage219: final menu entry, keyboard/mouse launch, busy and rollback handling in all seven modes OK");
    puts("Stage213: saved boot geometry, commit after present, failed save and rejected mode fallback OK");
    puts("Stage211: live editor display change and lower status row OK");
    puts(
        "Stage142: DOS EDIT launch, targeted Ctrl+S, Save As, overwrite cancellation, deferred save and failed-write preservation OK");
    puts(
        "Stage141: two independent console/editor states, cooperative ticks, targeted stop, clipboard, search and PRG colors OK");
    return 0;
}
