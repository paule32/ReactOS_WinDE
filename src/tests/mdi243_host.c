#define FIXTURE_ONLY243
#include "dbf242_host.c"

static void move243(int action, int id, int dx, int dy)
{
    Hit h = find242(action, id);
    int x = h.area.x + 2, y = h.area.y + 2;
    at242(MDI_DOWN, x, y);
    assert(packet.panel.focus);
    at242(MDI_MOVE, x + dx, y + dy);
    at242(MDI_UP, x + dx, y + dy);
    assert(!packet.panel.focus);
}
static void context_at243(int x, int y, int index)
{
    send(MDI_DOWN, x + (y << 16), ~0u);
    assert(context243 && popup243.count == 6 && !popup243.rows[4].name);
    assert(WdmMenuNext243(&popup243, 3, 1) == 5);
    WdmRow243 r = popup243.rows[index];
    at242(MDI_MOVE, r.x + 6, r.y + 4);
    assert(contextRow243 == index && popup243.rows[index].bg == NAVY);
    assert((packet.panel.available & 65535u) >= (unsigned)r.x);
    tap242(MENUITEM, index, 0);
    assert(!context243);
}
/* Last opaque fill below the caret/selection and text at this cell. */
static int cell_paper249(int col, int row)
{
    int x = edit241.ox + col * CODE_ADVANCE243 + 4;
    int y = edit241.oy + row * CODE_HEIGHT243 + 8;
    for (int i = (int)packet.count - 1; i >= 0; i--)
    {
        draw240 d = packet.items[i];
        if (!d.style && x >= d.x && x < d.x + d.w && y >= d.y && y < d.y + d.h)
            return d.color;
    }
    return -1;
}
static void editor243(void)
{
    tap242(HEADER, 0, 0);
    assert(menu == 0);
    Hit hd = find242(HEADER, 1);
    at242(MDI_MOVE, hd.area.x + 1, hd.area.y + 1);
    assert(menu == 1);
    send(MDI_KEY, 27, 0);
    manage241(0);
    send(1, 748, 522);
    assert(dialog241 == NEW241);
    tap242(EDIT_BACK, 0, 0);
    tap242(EDIT_BACK, 0, 0);
    assert(typedAll241);
    Hit name = find242(EDIT_BACK, 0);
    context_at243(name.area.x + 6, name.area.y + 8, 0);
    assert(!typed241[0]);
    context_at243(name.area.x + 6, name.area.y + 8, 2);
    assert(typed241[0]);
    send(MDI_KEY, 27, 0);
    int t = treeWidth243, ox = find242(ICON, 0).area.x;
    move243(SPLIT243, 0, 155, 0);
    assert(treeWidth243 == t + 155 && find242(ICON, 0).area.x > ox);
    move243(SPLIT243, 0, -155, 0);
    assert(treeWidth243 == t);
    Rect before = children[PROJECT].normal;
    tap242(FRAME242, WDM_MIN242, 0);
    assert(children[PROJECT].state == 2);
    {
        Hit t = find242(TITLE, 0);
        at242(MDI_DOWN, t.area.x + 48, t.area.y + 8);
        at242(MDI_UP, t.area.x + 48, t.area.y + 8);
    }
    assert(children[PROJECT].state == 2);
    {
        Hit t = find242(TITLE, 0);
        at242(MDI_DOWN, t.area.x + 48, t.area.y + 8);
        at242(MDI_UP, t.area.x + 48, t.area.y + 8);
    }
    assert(children[PROJECT].state == 1);
    assert(!memcmp(&before, &children[PROJECT].normal, sizeof before));
    static const char keywords[] =
        "Do WiTh Class OF FORM ENDCLASS PUSHBUTTON WITH ENDWITH THIS PROCEDURE FUNCTION RETURN EXIT BREAK IF ELSE ENDIF TRY CATCH FINALLY ENDTRY WHILE ENDWHILE FOR TO STEP ENDFOR DO LOCAL .T. .F. .NOT. .AND. .XOR. .OR.";
    static const char rest[] =
        "\r\n// IF\r\n** CLASS\r\n&& THIS\r\n/* IF\r\nENDCLASS */\r\n'// IF' CLASSIC";
    new_doc246(0);
    assert(document246(active) && !dialog241);
    strcpy((char *)edit241.data, keywords);
    strcat((char *)edit241.data, rest);
    for (int i = 0; i < 103; i++)
        strcat((char *)edit241.data, "\r\nfor i=1 to 5");
    edit241.n = strlen((char *)edit241.data);
    index243(1);

    send(1, 748, 522);
    assert(code243.lineCount == 110 && code243.gutter == 36);
    for (int i = 0; i < (int)strlen(keywords); i++)
        assert((attrs246[i] == CODE_BOLD243 || attrs246[i] == CODE_CALL249) == (keywords[i] != ' '));
    for (int i = 1; i <= 5; i++)
        assert(attrs246[starts246[i]] == CODE_COMMENT243);
    int green248=0;
    for(unsigned i=0;i<packet.count;i++)
        if((packet.items[i].style & 0x4000) && packet.items[i].color==0x0440)
            ++green248;
    assert(green248==5);
    int emphasized=0;
    for(unsigned i=0;i<packet.count;i++){
        draw240 d=packet.items[i];
        if((d.style & 0xc000)!=0xc000 || d.color!=0)continue;
        const char *word=packet.text+(d.style & 0x3fff)-4;
        if(!strcmp(word,"Do") || !strcmp(word,"WiTh"))emphasized++;
    }
    assert(emphasized==2);
    assert(cell_paper249(0,0)==0xdedc && cell_paper249(1,0)==0xdedc);
    assert(cell_paper249(2,0)==0xdedc && cell_paper249(3,0)==0xdedc);
    assert(cell_paper249(6,0)==0xdedc && cell_paper249(8,0)==0xdedc);
    for (int i = starts246[6]; i < end243(6); i++)
        assert(attrs246[i] == CODE_PLAIN243);
    send(MDI_KEY, 0, 0x84d);
    assert(edit241.pos == 1 && !code243.anchor);
    assert(cell_paper249(0,0)==0x961f && cell_paper249(1,0)==0xdedc);
    send(MDI_KEY, 0, 0x850);
    assert(edit241.pos == starts246[1] + 1 && !code243.anchor);
    assert(cell_paper249(0,1)==0x961f && cell_paper249(4,1)==0xdedc && cell_paper249(5,1)==0xdedc);
    int x = edit241.ox + 4, y = edit241.oy + 4, n = edit241.n;
    context_at243(x, y, 3);
    assert(edit241.pos == n && !code243.anchor);
    context_at243(x, y, 0);
    assert(!edit241.n && code243.lineCount == 1);
    context_at243(x, y, 2);
    assert(edit241.n == n && code243.lineCount == 110);
    send(MDI_KEY, 0, 0x2047);
    assert(!edit241.top && !edit241.pos);
    send(MDI_WHEEL, ~0u, 0);
    assert(edit241.top == 3);
    tap242(TEXT_BAR243, 1, 0);
    assert(edit241.top == 4);
    tap242(TEXT_BAR243, 3, 0);
    assert(edit241.left == 1);
    at242(MDI_DOWN, x - 15, y + 16);
    at242(MDI_UP, x - 15, y + 16);
    assert(edit241.pos == starts246[5]);
    move243(TEXT_THUMB243, 0, 155, 140);
    assert(edit241.top > 5);
    context_at243(x, y, 5);
    assert(editorHelp243);
    move243(FLOAT243, 3, 14, 30);
    tap242(TEXT_CLOSE243, 0, 0);
    assert(!editorHelp243);
    edit241.dirty = 0;
    close_child(active);
}
int main(void)
{
    send(0, 0, 0);
    editor243();
    selected = 2;
    assert(add_path241("SALES   DBF", 1));
    open_file(2);
    send(1, 748, 522);
    assert(active == DESIGN);
    tap242(FRAME242, WDM_CLOSE242, 0);
    tap242(ICON, 1, 0);
    tap242(ICON, 1, 0);
    assert(active == VIEWER);
    tap242(RECORD242, 1, 0);
    type242("123");
    tap242(RECORD242, 0, 0);
    complete242();
    tap242(VALUE242, 0, 0);
    tap242(VALUE242, 0, 0);
    assert(cell.pos == 3 && cell.anchor == 0);
    Hit h = find242(VALUE242, 0);
    int x = h.area.x + 4, y = h.area.y + 4;
    context_at243(x, y, 1);
    assert(!strcmp(clipboard242, "123"));
    context_at243(x, y, 3);
    assert(!cell.value[0]);
    context_at243(x, y, 2);
    assert(!strcmp(cell.value, "123"));
    context_at243(x, y, 5);
    assert(viewerHelp);
    int hx = floatX243[0], hy = floatY243[0];
    move243(FLOAT243, 0, 55, -38);
    assert(floatX243[0] == hx + 55 && floatY243[0] == hy - 38);
    tap242(VCONF242, 0, 0);
    send(MDI_KEY, 27, 0);
    tap242(RECORD242, 2, 0);
    assert(viewerAsk == 2);
    hx = floatX243[2];
    hy = floatY243[2];
    move243(FLOAT243, 2, -30, 45);
    assert(floatX243[2] == hx - 30 && floatY243[2] == hy + 45);
    tap242(VCONF242, 0, 0);
    assert(!viewerAsk && db242.live == 1);
    puts(
        "Stage 243 menu damage, splitter, restore, lexer, selection, scrolling, DBF and floating dialogs OK");
    return 0;
}
