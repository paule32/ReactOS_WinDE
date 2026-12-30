/* Menu state is owned by USER32. A single painter handles attached bars and
 * popups opened by an application or by one of the built-in controls. */
enum { MENU_COUNT=REDE_POPUP_PANEL_LIMIT, MENU_ITEMS=16, MENU_ICON=16,
       MENU_ARROW=12, MENU_MIN_WIDTH=76 };
typedef struct {
    unsigned generation,live,popup,count;
    REDE_HMENU parent;
    REDE_MENUITEMA item[MENU_ITEMS];
} menu;
static menu menus[MENU_COUNT];
static REDE_HMENU attached_menu,edit_menu;
static REDE_RECT bar_rect;
static int custom_bar,bar_hot=-1;
static REDE_RECT popup_desktop;
typedef struct {
    REDE_HMENU id;
    REDE_RECT rect;
    int hot,first,end;
    GDIHANDLE dc,bitmap;
    const uint32_t *raster;
    uint16_t *pixels;
} menu_panel;
static struct {
    menu_panel panels[MENU_COUNT];
    REDE_HWND owner;
    unsigned count, pressed_panel;
    int pressed_row, heading, desktop;
} popup;

static menu_panel *active_popup(void)
{
    return popup.count ? &popup.panels[popup.count-1] : 0;
}

static int menu_font_height(int heading)
{
    return heading<0?REDE_MENU_LINE_HEIGHT:REDE_UI_LINE_HEIGHT;
}

static int menu_row_height(void)
{
    return menu_font_height(popup.heading)+1;
}

static REDE_RECT popup_surface(void)
{
    return popup.desktop?popup_desktop:client_rect();
}

static void mark_popup(menu_panel *panel,REDE_RECT rect)
{
    if (!popup.desktop) { mark(rect); return; }
    int first=rect.top-panel->rect.top, end=rect.bottom-panel->rect.top;
    if (panel->first==panel->end) { panel->first=first; panel->end=end; }
    else {
        if (first<panel->first) panel->first=first;
        if (end>panel->end) panel->end=end;
    }
}

static void release_popup_surface(menu_panel *panel)
{
    if (panel->dc) DeleteDC(panel->dc);
    if (panel->bitmap) DeleteObject(panel->bitmap);
    if (panel->pixels) VirtualFree(panel->pixels,0,MEM_RELEASE);
}

static menu *get_menu(REDE_HMENU h)
{
    unsigned slot=h&255u;
    if (!slot || slot>MENU_COUNT) return 0;
    menu *m=&menus[slot-1];
    return m->live && m->generation==(h>>8) ? m : 0;
}

static REDE_HMENU new_menu(unsigned is_popup)
{
    for (unsigned i=0;i<MENU_COUNT;++i) {
        menu *m=&menus[i];
        if (m->live) continue;
        m->generation=(m->generation+1u)&0x00ffffffu;
        if (!m->generation) m->generation=1;
        m->live=1; m->count=0; m->popup=is_popup; m->parent=0;
        return (m->generation<<8)|(i+1);
    }
    return 0;
}

REDE_HMENU REDE_GDI_CALL CreateMenu(void) { return new_menu(0); }
REDE_HMENU REDE_GDI_CALL CreatePopupMenu(void) { return new_menu(1); }

static REDE_RECT menu_bar(void)
{
    REDE_RECT r=custom_bar ? bar_rect : (REDE_RECT){0,0,surface.width,19};
    return intersection(r,client_rect());
}

static REDE_RECT heading_rect(int heading)
{
    const menu *m=get_menu(attached_menu);
    if (!m || heading<0 || (unsigned)heading>=m->count) return (REDE_RECT){0};
    REDE_RECT bar=menu_bar(), r=bar;
    r.left+=2;
    for (int i=0;i<heading;++i) r.left+=rede_text_width(m->item[i].text)+12;
    r.right=r.left+rede_text_width(m->item[heading].text)+12;
    --r.bottom;
    return intersection(bar,r);
}

int REDE_GDI_CALL RedeGetMenuItemA(REDE_HMENU h,unsigned i,REDE_MENUITEMA *out)
{
    menu *m=get_menu(h);
    if (!m || i>=m->count || !out) return 0;
    *out=m->item[i];
    return 1;
}

int REDE_GDI_CALL AppendMenuA(REDE_HMENU h,uint32_t flags,uintptr_t id,const char *label)
{
    menu *m=get_menu(h);
    if (!m || m->count==MENU_ITEMS || !id || !label || !*label ||
        (flags&~(REDE_MF_POPUP|REDE_MF_GRAYED))) return 0;
    if (flags&REDE_MF_POPUP) {
        menu *child=get_menu((REDE_HMENU)id);
        if (!child || !child->popup || child->parent) return 0;
        /* An existing subtree cannot become an ancestor of itself. */
        for (REDE_HMENU ancestor=h;ancestor;ancestor=get_menu(ancestor)->parent)
            if (ancestor==(REDE_HMENU)id) return 0;
        child->parent=h;
    } else if (id>65535) return 0;
    REDE_MENUITEMA *item=&m->item[m->count++];
    *item=(REDE_MENUITEMA){.flags=flags,.id=(uint32_t)id};
    copy(item->text,sizeof item->text,label);
    if (h==attached_menu) mark(menu_bar());
    return 1;
}

static void close_popup_panels(unsigned keep)
{
    while (popup.count>keep) {
        menu_panel *panel=&popup.panels[--popup.count];
        if (popup.desktop) release_popup_surface(panel);
        else mark(panel->rect);
    }
    popup.pressed_panel=0;
}

static void dismiss_popup(void)
{
    if (!popup.count) return;
    close_popup_panels(0);
    if (popup.heading>=0) mark(heading_rect(popup.heading));
    popup.owner=0;
    bar_hot=-1;
}

int REDE_GDI_CALL DestroyMenu(REDE_HMENU h)
{
    menu *m=get_menu(h);
    if (!m || m->parent || h==attached_menu) return 0;
    for (menu *owner=popup.count?get_menu(popup.panels[0].id):0;owner;owner=get_menu(owner->parent))
        if (owner==m) { dismiss_popup(); break; }
    for (unsigned i=0;i<m->count;++i) {
        if (!(m->item[i].flags&REDE_MF_POPUP)) continue;
        menu *child=get_menu(m->item[i].id);
        if (child) {
            child->parent=0;
            DestroyMenu(m->item[i].id);
        }
    }
    m->live=0;
    return 1;
}

int REDE_GDI_CALL SetMenu(REDE_HWND h,REDE_HMENU id)
{
    menu *m=get_menu(id);
    if (!h || h!=root || (id && (!m || m->popup))) return 0;
    dismiss_popup();
    bar_hot=-1;
    attached_menu=id;
    mark(menu_bar());
    return 1;
}

int REDE_GDI_CALL RedeSetMenuBarRect(REDE_HWND h,const REDE_RECT *r)
{
    if (!h || h!=root || (r && (r->left<0 || r->top<0 || r->right>REDE_DESKTOP_WIDTH ||
        r->bottom>REDE_DESKTOP_HEIGHT || r->right<=r->left || r->bottom-r->top<9))) return 0;
    if (attached_menu) mark(menu_bar());
    dismiss_popup();
    custom_bar=r!=0;
    if (r) bar_rect=*r;
    if (attached_menu) mark(menu_bar());
    return 1;
}

static const char *shortcut(const char *text)
{
    while (*text && *text!='\t') ++text;
    return *text ? text+1 : text;
}

static int popup_width(const menu *m,int font_height)
{
    int width=MENU_MIN_WIDTH;
    for (unsigned i=0;i<m->count;++i) {
        const REDE_MENUITEMA *item=&m->item[i];
        const char *key=shortcut(item->text);
        int n=rede_text_width_at_height(item->text,font_height)+16+MENU_ICON;
        if (*key) n+=rede_text_width_at_height(key,font_height)+16;
        if (item->flags&REDE_MF_POPUP) n+=MENU_ARROW;
        if (width<n) width=n;
    }
    return width;
}

static void push_popup(REDE_HMENU id,int x,int y,int width,int height)
{
    REDE_RECT area=popup_surface();
    if (y>area.bottom-height) y=area.bottom-height;
    if (y<area.top) y=area.top;
    menu_panel *panel=&popup.panels[popup.count++];
    *panel=(menu_panel){.id=id,.rect={x,y,x+width,y+height},.hot=-1};
    mark_popup(panel,panel->rect);
}

static int open_popup(REDE_HWND owner,REDE_HMENU id,int x,int y,int heading)
{
    menu *m=get_menu(id);
    if (!get(owner) || !m || !m->count || !surface.dc ||
        (!m->popup && (id==attached_menu || m->parent || heading>=0))) return 0;
    int desktop=heading<0 && nonempty(popup_desktop);
    REDE_RECT area=desktop?popup_desktop:client_rect();
    int font=menu_font_height(heading);
    int width=popup_width(m,font), height=(int)m->count*(font+1)+2;
    if (width>area.right-area.left || height>area.bottom-area.top) return 0;
    if (x>area.right-width) x=area.right-width;
    if (x<area.left) x=area.left;
    dismiss_popup();
    popup.owner=owner; popup.heading=heading; popup.desktop=desktop;
    bar_hot=heading;
    push_popup(id,x,y,width,height);
    if (heading>=0) mark(heading_rect(heading));
    return 1;
}

int REDE_GDI_CALL RedeOpenPopupMenu(REDE_HWND h,REDE_HMENU m,int32_t x,int32_t y)
{
    return open_popup(h,m,x,y,-1);
}

int REDE_GDI_CALL RedeSetPopupDesktop(REDE_HWND h,int32_t x,int32_t y,uint32_t w,uint32_t height)
{
    if (!h || h!=root || w>REDE_POPUP_MAX_WIDTH || height>REDE_POPUP_MAX_HEIGHT ||
        x<-(int)REDE_POPUP_MAX_WIDTH || x>(int)REDE_POPUP_MAX_WIDTH ||
        y<-(int)REDE_POPUP_MAX_HEIGHT || y>(int)REDE_POPUP_MAX_HEIGHT) return 0;
    REDE_RECT area={0};
    if (w && height) area=(REDE_RECT){-x,-y,(int)w-x,(int)height-y};
    if (area.left!=popup_desktop.left || area.top!=popup_desktop.top ||
        area.right!=popup_desktop.right || area.bottom!=popup_desktop.bottom) {
        if (popup.desktop) dismiss_popup();
        popup_desktop=area;
    }
    return 1;
}

static int heading_at(int x,int y,int *left)
{
    const menu *m=get_menu(attached_menu);
    REDE_RECT r=menu_bar();
    if (!m || !contains(r,x,y)) return -1;
    int pos=r.left+2;
    for (unsigned i=0;i<m->count && pos<r.right;++i) {
        int next=pos+rede_text_width(m->item[i].text)+12;
        if (x>=pos && x<next) { *left=pos; return (int)i; }
        pos=next;
    }
    return -1;
}

static void menu_command(REDE_HWND owner,unsigned id)
{
    SendMessageA(owner,REDE_WM_COMMAND,id,0);
}

static REDE_RECT popup_row(const menu_panel *panel,int row)
{
    REDE_RECT r=panel->rect;
    r.top+=1+row*menu_row_height();
    r.bottom=r.top+menu_row_height();
    ++r.left; --r.right;
    return r;
}

static void menu_hover(menu_panel *panel,int row)
{
    if (row==panel->hot) return;
    if (panel->hot>=0) mark_popup(panel,popup_row(panel,panel->hot));
    panel->hot=row;
    if (row>=0) mark_popup(panel,popup_row(panel,row));
}

static void menu_highlight_first(menu_panel *panel)
{
    const menu *m=get_menu(panel->id);
    for (unsigned i=0;i<m->count;++i)
        if (!(m->item[i].flags&REDE_MF_GRAYED)) { menu_hover(panel,(int)i); break; }
}

static void open_submenu(unsigned index,int row,REDE_HMENU id,int keyboard)
{
    const menu *m=get_menu(id);
    if (!m || !m->count || index+1==MENU_COUNT) return;
    menu_panel *parent=&popup.panels[index];
    if (popup.count>index+1 && popup.panels[index+1].id==id) return;
    REDE_RECT area=popup_surface();
    int width=popup_width(m,menu_font_height(popup.heading)),height=(int)m->count*menu_row_height()+2;
    int left=parent->rect.left-area.left, right=area.right-parent->rect.right;
    int use_left=width>right && (width<=left || left>right);
    int available=use_left?left:right;
    /* Keep both panels visible when neither side has the preferred width. */
    if (height>area.bottom-area.top || available<MENU_MIN_WIDTH/2) return;
    if (width>available) width=available;
    int x=use_left?parent->rect.left-width:parent->rect.right;
    close_popup_panels(index+1);
    menu_hover(parent,row);
    push_popup(id,x,popup_row(parent,row).top,width,height);
    if (keyboard) menu_highlight_first(active_popup());
}

static void choose_menu_item(unsigned index,int row,int keyboard)
{
    menu_panel *panel=&popup.panels[index];
    const menu *m=get_menu(panel->id);
    if (!m || row<0 || (unsigned)row>=m->count || (m->item[row].flags&REDE_MF_GRAYED)) return;
    REDE_HWND owner=popup.owner;
    unsigned id=m->item[row].id;
    if (m->item[row].flags&REDE_MF_POPUP) {
        open_submenu(index,row,id,keyboard);
        return;
    }
    int edit=panel->id==edit_menu;
    dismiss_popup();
    if (edit) {
        if (id==REDE_EM_SETSEL) SendMessageA(owner,id,0,-1);
        else SendMessageA(owner,id,0,0);
    } else menu_command(owner,id);
}

static unsigned popup_at(int x,int y,int *row)
{
    for (unsigned i=popup.count;i>0;--i) {
        REDE_RECT r=popup.panels[i-1].rect;
        if (!contains(r,x,y)) continue;
        if (x>r.left && x<r.right-1 && y>r.top && y<r.bottom-1)
            *row=(y-r.top-1)/menu_row_height();
        return i;
    }
    return 0;
}

static int menu_input(unsigned message,int x,int y)
{
    if (!popup.count && !attached_menu) return 0;
    int row=-1;
    unsigned panel=popup_at(x,y,&row);
    int left=0, head=panel?-1:heading_at(x,y,&left);
    if (head>=0 && (message==REDE_WM_LBUTTONDOWN ||
        (message==REDE_WM_MOUSEMOVE && popup.count && popup.heading>=0 && head!=popup.heading))) {
        menu *m=get_menu(attached_menu);
        REDE_MENUITEMA item=m->item[head];
        if (popup.count && head==popup.heading) dismiss_popup();
        else if (!(item.flags&REDE_MF_GRAYED)) {
            if (item.flags&REDE_MF_POPUP) open_popup(root,item.id,left,menu_bar().bottom,head);
            else if (message==REDE_WM_LBUTTONDOWN) menu_command(root,item.id);
        }
        return 1;
    }
    if (!popup.count) return 0;
    if (message==REDE_WM_MOUSEMOVE && (!panel || panel==popup.count))
        menu_hover(active_popup(),row);
    if (message==REDE_WM_LBUTTONDOWN) {
        if (!panel) dismiss_popup();
        else if (row>=0) {
            popup.pressed_panel=panel;
            popup.pressed_row=row;
            if (panel==popup.count) menu_hover(active_popup(),row);
        }
    }
    if (message==REDE_WM_LBUTTONUP && popup.pressed_panel) {
        unsigned pressed_panel=popup.pressed_panel;
        popup.pressed_panel=0;
        if (pressed_panel==panel && popup.pressed_row==row) choose_menu_item(panel-1,row,0);
        else if (!panel) dismiss_popup();
    }
    if (message==REDE_WM_RBUTTONDOWN && !panel) dismiss_popup();
    return 1;
}

static int open_heading_key359(int step)
{
    menu *bar=get_menu(attached_menu);
    if (!bar || !bar->count) return 0;
    int n=(int)bar->count;
    int heading=popup.count?popup.heading:(step>0?n-1:0);
    if (heading<0) return 0;
    REDE_RECT r=menu_bar();
    for (int i=0;i<n;++i) {
        heading=(heading+n+step)%n;
        REDE_MENUITEMA *item=&bar->item[heading];
        if ((item->flags&(REDE_MF_POPUP|REDE_MF_GRAYED))!=REDE_MF_POPUP) continue;
        int left=r.left+2;
        for (int j=0;j<heading;++j) left+=rede_text_width(bar->item[j].text)+12;
        if (left>=r.right) continue;
        if (!open_popup(root,item->id,left,r.bottom,heading)) return 0;
        menu_highlight_first(active_popup());
        return 1;
    }
    return 0;
}

static int menu_key(unsigned message,unsigned key)
{
    menu_panel *panel=active_popup();
    if (!panel) return message==REDE_WM_KEYDOWN && key==121 && open_heading_key359(1);
    if (message!=REDE_WM_KEYDOWN) return 1;
    const menu *m=get_menu(panel->id);
    int row=panel->hot;
    if ((key==27 || key==37) && popup.count>1) close_popup_panels(popup.count-1);
    else if (key==27 || key==121) dismiss_popup();
    else if (key==13 || (key==39 && row>=0 && (m->item[row].flags&REDE_MF_POPUP)))
        choose_menu_item(popup.count-1,row,1);
    else if ((key==37 || key==39) && popup.heading>=0) open_heading_key359(key==37?-1:1);
    else if (key==38 || key==40) {
        int n=(int)m->count;
        for (int i=0;i<n;++i) {
            row=(row+(key==38?(row<0?n:n-1):1))%n;
            if (!(m->item[row].flags&REDE_MF_GRAYED)) { menu_hover(panel,row); break; }
        }
    }
    return 1;
}

static void paint_popup(control_painter *p,const menu_panel *panel,REDE_RECT clip)
{
    REDE_RECT r=panel->rect;
    const menu *m=get_menu(panel->id);
    if (!m || !overlaps(r,clip)) return;
    rede_fill(p,r.left,r.top,r.right-r.left,r.bottom-r.top,FACE);
    rede_edges(p,r.left,r.top,r.right-r.left,r.bottom-r.top,0,0);
    for (unsigned i=0;i<m->count;++i) {
        REDE_RECT line=popup_row(panel,(int)i);
        if (!overlaps(line,clip)) continue;
        const REDE_MENUITEMA *item=&m->item[i];
        int hot=(int)i==panel->hot && !(item->flags&REDE_MF_GRAYED);
        unsigned color=hot ? LIGHT : (item->flags&REDE_MF_GRAYED) ? MUTED : INK;
        if (hot) rede_fill(p,line.left,line.top,line.right-line.left,menu_row_height(),NAVY);
        int right=r.right-6;
        if (item->flags&REDE_MF_POPUP) {
            int x=right-5,y=line.top+menu_row_height()/2-3;
            for (int step=0;step<4;++step)
                rede_fill(p,x+step,y+step,1,7-2*step,color);
            right-=MENU_ARROW;
        }
        const char *key=shortcut(item->text);
        int text_x=r.left+6+MENU_ICON;
        if (right-text_x<24) text_x=r.left+6;
        int font=menu_font_height(popup.heading),row_height=menu_row_height();
        int key_x=right-rede_text_width_at_height(key,font);
        if (*key && key_x>text_x+6) {
            rede_text_at_height(p,key_x,line.top,right,row_height,key,color,font);
            right=key_x-6;
        }
        rede_text_at_height(p,text_x,line.top,right,row_height,item->text,color,font);
    }
}

static void paint_menus(control_painter *p)
{
    const menu *m=get_menu(attached_menu);
    REDE_RECT r=menu_bar();
    if (m && overlaps(r,paint_rect)) {
        int x=r.left+2;
        rede_fill(p,r.left,r.top,r.right-r.left,r.bottom-r.top,FACE);
        rede_fill(p,r.left,r.bottom-1,r.right-r.left,1,SHADE);
        for (unsigned i=0;i<m->count && x<r.right;++i) {
            int w=rede_text_width(m->item[i].text)+12;
            int edge=x+w<r.right ? x+w : r.right;
            int hot=(int)i==bar_hot;
            if (hot) rede_fill(p,x,r.top,edge-x,r.bottom-r.top-1,NAVY);
            rede_text(p,x+6,r.top,edge,r.bottom-r.top-1,m->item[i].text,hot?LIGHT:INK);
            x+=w;
        }
    }
    if (!popup.desktop)
        for (unsigned i=0;i<popup.count;++i) paint_popup(p,&popup.panels[i],paint_rect);
}

static int popup_bitmap(menu_panel *panel,int width,int height)
{
    if (panel->dc) return 1;
    GDIHANDLE dc=CreateCompatibleDC(0);
    if (!dc) return 0;
    GDI_BITMAPINFOHEADER info={.size=sizeof info,.width=width,.height=-height,.planes=1,.bit_count=32};
    void *bits=0;
    GDIHANDLE bitmap=CreateDIBSection(dc,&info,GDI_DIB_RGB_COLORS,&bits,0,0);
    uint16_t *pixels=bitmap?VirtualAlloc(0,2u*(unsigned)width*height,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE):0;
    if (!pixels || !SelectObject(dc,bitmap)) {
        if (pixels) VirtualFree(pixels,0,MEM_RELEASE);
        if (bitmap) DeleteObject(bitmap);
        DeleteDC(dc);
        return 0;
    }
    panel->dc=dc; panel->bitmap=bitmap; panel->raster=bits; panel->pixels=pixels;
    return 1;
}

static int render_popup(menu_panel *panel,int width,int height)
{
    if (panel->first==panel->end) return 1;
    if (!popup_bitmap(panel,width,height)) return 0;
    menu_panel local=*panel;
    local.rect=(REDE_RECT){0,0,width,height};
    REDE_RECT clip={0,panel->first,width,panel->end};
    control_painter painter;
    RedeSetClipRect(panel->dc,&clip);
    if (!rede_painter_open(&painter,panel->dc)) return 0;
    paint_popup(&painter,&local,clip);
    if (!rede_painter_close(&painter)) return 0;
    for (int i=clip.top*width;i<clip.bottom*width;++i)
        panel->pixels[i]=pack565(panel->raster[i]);
    return 1;
}

int REDE_GDI_CALL RedeHostPopupLayer(REDE_HWND h,rede_popup_scene383 *scene)
{
    if (!h || h!=root || !scene) return 0;
    scene->count=0;
    if (!popup.desktop) return 1;
    for (unsigned i=0;i<popup.count;++i) {
        menu_panel *panel=&popup.panels[i];
        REDE_RECT r=panel->rect;
        int width=r.right-r.left,height=r.bottom-r.top;
        if (!render_popup(panel,width,height)) {
            dismiss_popup();
            return 1;
        }
        scene->panels[i]=(rede_popup_panel383){r.left-popup_desktop.left,r.top-popup_desktop.top,
            width,height,(uint32_t)(uintptr_t)panel->pixels,panel->first,panel->end};
    }
    scene->count=popup.count;
    for (unsigned i=0;i<popup.count;++i) popup.panels[i].first=popup.panels[i].end=0;
    return 1;
}
