/* Form Designer lives in the same MDI document as the WFM editor. Motion
   only changes the preview. Commit on release through the editor history. */
#include "formsource273.h"
#include "properties275.h"
enum { DRAG_FORM273 = 273, CREATE273 = 16, MIN_W273 = 16, MIN_H273 = 12 };
static struct
{
    int id, x, y, operation;
    Rect before, preview;
} gesture273;
static void tool273(Form273 *d, int add)
{
    if (add && d->count >= MAX_BUTTONS273)
    {
        status("This form already has 8192 components, the designer limit.");
        return;
    }
    d->type=PUSH275;
    d->adding = add;
    if (add)
        d->selected = -1;
    status(add ? "Click to place a PUSHBUTTON or drag to draw its size. Esc cancels."
               : "Drag a button to move it. Drag a square handle to resize.");
}
static void begin273(int action, int arg, int x, int y)
{
    Form273 *d = edit241.design;
    if (!d)
        return;
    Rect r;
    int op = 0;
    if (d->adding)
    {
        if (!contains(d->client, x, y) || d->count >= MAX_BUTTONS273)
            return;
        op = CREATE273;
        r.w = min(d->type==GRID275?186:d->type==PUSH275?106:124,d->client.w);
        r.h = min(d->type==LIST275||d->type==GRID275||d->type==EDITOR292||d->type==RICHEDIT292||d->type==TREEVIEW292||d->type==NOTEBOOK292||d->type==BROWSE292?80:26,d->client.h);
        r.x = limit(x - d->client.x, 0, d->client.w - r.w);
        r.y = limit(y - d->client.y, 0, d->client.h - r.h);
    }
    else
    {
        if (action == CANVAS273)
        {
            if(d->selected>=0) edit241.dock.propTop[0]=0;
            d->selected = -1;
            return;
        }
        if (action == WIDGET273)
        {
            if(d->selected<0) edit241.dock.propTop[0]=0;
            d->selected = arg;
            d->collapsed=0;
            if (arg<edit241.dock.treeTop || arg>=edit241.dock.treeTop+d->rows276[0])
                edit241.dock.treeTop=max(0,arg-d->rows276[0]+1);
        }
        else
            op = arg;
        if (d->selected < 0 || d->selected >= d->count)
            return;
        r = d->buttons[d->selected].bounds;
    }
    motion243 = DRAG_FORM273;
    gesture273.id = active;
    gesture273.x = x;
    gesture273.y = y;
    gesture273.operation = op;
    gesture273.before = gesture273.preview = r;
}
static void motion273(int event, int x, int y)
{
    if (active != gesture273.id || (x == -32768 && y == -32768))
    {
        motion243 = 0;
        if (active == gesture273.id && edit241.design)
            edit241.design->adding = 0;
        status("Layout change cancelled.");
        return;
    }
    Form273 *d = edit241.design;
    int dx = x - gesture273.x, dy = y - gesture273.y;
    int op = gesture273.operation;
    Rect r = gesture273.before, area = {0, 0, d->client.w, d->client.h};
    if (op == CREATE273)
    {
        if (dx > 3 || dx < -3 || dy > 3 || dy < -3)
        {
            int u = gesture273.x - d->client.x, v = gesture273.y - d->client.y;
            int endX = limit(u + dx, 0, area.w), endY = limit(v + dy, 0, area.h);
            r.w = min(area.w, max(MIN_W273, max(u, endX) - min(u, endX)));
            r.h = min(area.h, max(MIN_H273, max(v, endY) - min(v, endY)));
            r.x = min(min(u, endX), area.w - r.w);
            r.y = min(min(v, endY), area.h - r.h);
        }
    }
    else if (dx || dy)
    {
        /* Use WDM's frame math, with the form client as the bounding box.
           Keep a pre-existing, partially clipped button's dimensions on move. */
        if (!op)
        {
            r.x = limit(r.x + dx, 0, max(0, area.w - r.w));
            r.y = limit(r.y + dy, 0, max(0, area.h - r.h));
        }
        else
            WdmMdiAdjust245(&r, &area, op, dx, dy, min(MIN_W273, r.w), min(MIN_H273, r.h));
    }
    if (r.w <= 0 || r.h <= 0 || r.w > DB_PIXEL_MAX272 || r.h > DB_PIXEL_MAX272)
        r = gesture273.before;
    gesture273.preview = r;
    if (event == MDI_UP)
    {
        motion243 = 0;
        d->adding = 0;
        commit273(d, r, op == CREATE273);
    }
}
static void design_thumb273(int axis, int value)
{
    edit241.design->scroll[axis] = value;
}
static void scroll273(Form273 *d, int axis, int delta)
{
    d->scroll[axis] = limit(d->scroll[axis] + delta, 0, code243.bar[axis].range);
}
#include "docks275.h"
/* Tab also selects overlapped or off-screen controls. */
static void cycle273(Form273 *d, int reverse)
{
    d->adding = 0;
    if (d->selected < 0)
        d->selected = reverse ? d->count-1 : 0;
    else
        d->selected = (d->selected + (reverse ? d->count-1 : 1)) % d->count;
    select275(d,d->selected);
    Rect b = d->buttons[d->selected].bounds;
    scroll273(d, 1, d->client.x + b.x - d->viewport.x - (d->viewport.w - b.w)/2);
    scroll273(d, 0, d->client.y + b.y - d->viewport.y - (d->viewport.h - b.h)/2);
}
static void scroll_event273(Form273 *d, int action, int arg, int x, int y)
{
    if (action == TEXT_THUMB243)
        code_scroll_event243(action, arg, x, y);
    else if (action == TEXT_BAR243)
        scroll273(d, arg / 2, arg % 2 ? 16 : -16);
    else
        scroll273(d, arg, ((arg ? x : y) < code243.bar[arg].thumb ? -1 : 1) *
                        (arg ? d->viewport.w : d->viewport.h));
}
static void handles273(Rect r)
{
    int a = r.x - 2, b = r.y - 2, u = r.x + r.w + 1, v = r.y + r.h + 1;
    fill(a, b, u-a+1, 1, BLUE);
    fill(a, v, u-a+1, 1, BLUE);
    fill(a, b, 1, v-b+1, BLUE);
    fill(u, b, 1, v-b+1, BLUE);
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < 3; i++)
        {
            int edges = (i == 0 ? WDM153_LEFT : i == 2 ? WDM153_RIGHT : 0) |
                        (j == 0 ? WDM153_TOP : j == 2 ? WDM153_BOTTOM : 0);
            if (!edges)
                continue;
            int x = (i == 0 ? r.x : i == 2 ? r.x+r.w-1 : r.x+r.w/2) - 3;
            int y = (j == 0 ? r.y : j == 2 ? r.y+r.h-1 : r.y+r.h/2) - 3;
            fill(x, y, 7, 7, NAVY);
            fill(x+1, y+1, 5, 5, WHITE);
            hit(x-1, y-1, 9, 9, HANDLE273, edges);
        }
}
static void draw_widget273(Rect r, const char *caption, int index)
{
    Rect saved = clip;
    clip = intersect(saved, r);
    if(clip.w<=0 || clip.h<=0){clip=saved;return;}
    Form273 *d=edit241.design;
    widget_face275(r,index<0 ? d->type : d->buttons[index].kind,caption,
                   index<0 ? 0 : d->buttons[index].state,0,0,index);
    hit(r.x, r.y, r.w, r.h, WIDGET273, index);
    clip = saved;
}
static void draw_designer273(int x, int y, int w, int h)
{
    Form273 *d = edit241.design;
    int dragging = motion243 == DRAG_FORM273 && owner == gesture273.id;
    int creating = dragging && gesture273.operation == CREATE273;
    int selected = d->selected;
    int a = x + 7, t = y + 29;
    int wide = w >= 485;
    button(a, t, 64, 24, "Select", TOOL273, 0);
    int toolWidth = w >= 330 ? 126 : 108;
    button(a+68, t, toolWidth, 24, "+ PUSHBUTTON", TOOL273, 1);
    if (!d->adding || d->type==PUSH275)
        fill(a + (d->adding ? 69 : 1), t+21, d->adding ? toolWidth-2 : 62, 3, BLUE);
    if (w >= 550)
    {
        if (selected >= 0)
            button(a+200, t, 72, 24, "Delete", DELETE_BUTTON273, 0);
        else
        {
            box(a+200, t, 72, 24, FACE, 1);
            label(a+215, t+4, 53, "Delete", SHADOW);
        }
    }
    if (wide)
    {
        button(x+w-260, t, 66, 24, "Save", SAVE_DOC246, 0);
        button(x+w-190, t, 76, 24, "Run F2", EDIT_EXEC, 0);
    }
    button(x+w-110, t, 100, 24, "Source F4", SWITCH273, 0);
    Rect area = arrange_docks275(d,(Rect){a+2,t+27,w-18,h-84});
    int sw = max(7,d->form.bounds.w), sh = max(28,d->form.bounds.h);
    int vertical = sh + 16 > area.h;
    int horizontal = sw + 16 > area.w - vertical * 18;
    vertical |= sh + 16 > area.h - horizontal * 18;
    area.w -= vertical * 18;
    area.h -= horizontal * 18;
    d->viewport = area;
    d->scroll[0] = limit(d->scroll[0], 0, max(0, sh + 16 - area.h));
    d->scroll[1] = limit(d->scroll[1], 0, max(0, sw + 16 - area.w));
    if (vertical)
        code_bar243(area.x + area.w, area.y, area.h, 0, d->scroll[0], sh+16, area.h);
    else
        code243.bar[0].range = 0;
    if (horizontal)
        code_bar243(area.x, area.y + area.h, area.w, 1, d->scroll[1], sw+16, area.w);
    else
        code243.bar[1].range = 0;
    int fx = area.x + max(8, (area.w - sw)/2) - d->scroll[1];
    int fy = area.y + max(8, (area.h - sh)/2) - d->scroll[0];
    Rect client = d->client = (Rect){fx+3, fy+24, sw-6, sh-27};
    box(area.x-2, area.y-2, area.w+4, area.h+4, 0x7430, 2);
    Rect saved = clip;
    clip = intersect(saved, area);
    hit(fx,fy,sw,sh,CANVAS273,0);
    fill(fx+3, fy+3, sw, sh, 0x39e8);
    box(fx, fy, sw, sh, FACE, 1);
    fill(fx+3, fy+3, sw-6, 21, NAVY);
    label(fx+10, fy+5, sw-17, d->form.text, WHITE);
    clip = intersect(clip, client);
    hit(client.x, client.y, client.w, client.h, CANVAS273, 0);
    /* Reference dots are visual only. Movement stays pixel-accurate. */
    for (int j = client.y+12; j < clip.y+clip.h; j += 20)
        if (j >= clip.y)
            for (int i = client.x+12; i < clip.x+clip.w; i += 20)
                if (i >= clip.x)
                    fill(i, j, 1, 1, 0x94b2);
    Rect current = d->form.bounds;
    for (int i = 0; i < d->count; i++)
    {
        if (i == selected)
            continue;
        Rect b = d->buttons[i].bounds;
        b.x += client.x;
        b.y += client.y;
        draw_widget273(b, d->buttons[i].text, i);
    }
    if (selected >= 0 || creating)
    {
        current = dragging ? gesture273.preview : d->buttons[selected].bounds;
        Rect r = current;
        r.x += client.x;
        r.y += client.y;
        draw_widget273(r, creating ? names275[d->type] : d->buttons[selected].text, selected);
        handles273(r);
    }
    clip = saved;
    draw_docks275(d);
    char info[150], digitsText[12];
    copy(info, sizeof info, creating ? classes275[d->type] : selected >= 0 ?
         name273(&d->buttons[selected]) : "Form");
    int values[4];
    dimensions273(current, values);
    for (int j = selected >= 0 || creating ? 0 : 2; j < 4; j++)
    {
        append(info, sizeof info, "   ");
        if (wide)
            append(info, sizeof info, fields273[j]);
        else
        {
            char first[] = {fields273[j][0], 0};
            append(info, sizeof info, first);
        }
        append(info, sizeof info, " ");
        digits(digitsText, values[j]);
        append(info, sizeof info, digitsText);
    }
    append(info, sizeof info, " px");
    if (d->form.bounds.w<=6 || d->form.bounds.h<=27)
        append(info,sizeof info,"   Enlarge Width / Height for a usable client.");
    box(a, y+h-26, w-14, 21, FACE, 2);
    label(a+6, y+h-24, w-26, info, NAVY);
}
