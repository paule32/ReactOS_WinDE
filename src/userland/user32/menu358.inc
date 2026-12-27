/* Menu state is owned by USER32. A single painter handles attached bars and
 * popups opened by an application or by one of the built-in controls. */
enum { MENU_COUNT=24, MENU_ITEMS=16, MENU_ROW=REDE_UI_LINE_HEIGHT+1, MENU_ICON=16 };
typedef struct {
    unsigned generation,live,popup,count;
    REDE_HMENU parent;
    REDE_MENUITEMA item[MENU_ITEMS];
} menu;
static menu menus[MENU_COUNT];
static REDE_HMENU attached_menu,edit_menu;
static REDE_RECT bar_rect;
static int custom_bar,bar_hot=-1;
static struct {
    REDE_HMENU id;
    REDE_HWND owner;
    REDE_RECT rect;
    int hot,pressed,heading;
} popup;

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

static void dismiss_popup(void)
{
    if (!popup.id) return;
    mark(popup.rect);
    if (popup.heading>=0) mark(menu_bar());
    popup.id=0;
    bar_hot=-1;
}

int REDE_GDI_CALL DestroyMenu(REDE_HMENU h)
{
    menu *m=get_menu(h);
    if (!m || m->parent || h==attached_menu) return 0;
    for (menu *owner=get_menu(popup.id);owner;owner=get_menu(owner->parent))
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
    if (!h || h!=root || (r && (r->left<0 || r->top<0 || r->right>800 ||
        r->bottom>600 || r->right<=r->left || r->bottom-r->top<9))) return 0;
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

static int open_popup(REDE_HWND owner,REDE_HMENU id,int x,int y,int heading)
{
    menu *m=get_menu(id);
    if (!get(owner) || !m || !m->popup || !m->count || !surface.dc) return 0;
    int width=76,height=(int)m->count*MENU_ROW+2;
    for (unsigned i=0;i<m->count;++i) {
        const char *text=m->item[i].text, *key=shortcut(text);
        int n=rede_text_width(text)+16+MENU_ICON;
        if (*key) n+=rede_text_width(key)+16;
        if (width<n) width=n;
    }
    if (width>surface.width || height>surface.height) return 0;
    dismiss_popup();
    if (x>surface.width-width) x=surface.width-width;
    if (y>surface.height-height) y=surface.height-height;
    if (x<0) x=0;
    if (y<0) y=0;
    popup.id=id; popup.owner=owner; popup.heading=heading;
    popup.hot=popup.pressed=-1;
    popup.rect=(REDE_RECT){x,y,x+width,y+height};
    bar_hot=heading;
    mark(popup.rect);
    if (heading>=0) mark(menu_bar());
    return 1;
}

int REDE_GDI_CALL RedeOpenPopupMenu(REDE_HWND h,REDE_HMENU m,int32_t x,int32_t y)
{
    return open_popup(h,m,x,y,-1);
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

static void menu_hover(int row);

static void choose_menu_item(int row)
{
    menu *m=get_menu(popup.id);
    if (!m || row<0 || (unsigned)row>=m->count || (m->item[row].flags&REDE_MF_GRAYED)) return;
    REDE_HWND owner=popup.owner;
    unsigned id=m->item[row].id;
    if (m->item[row].flags&REDE_MF_POPUP) {
        if (open_popup(owner,id,popup.rect.left,popup.rect.top,popup.heading))
            menu_hover(0);
        return;
    }
    int edit=popup.id==edit_menu;
    dismiss_popup();
    if (edit) {
        if (id==REDE_EM_SETSEL) SendMessageA(owner,id,0,-1);
        else SendMessageA(owner,id,0,0);
    } else menu_command(owner,id);
}

static void menu_hover(int row)
{
    if (row==popup.hot) return;
    if (popup.hot>=0) mark((REDE_RECT){popup.rect.left+1,popup.rect.top+1+popup.hot*MENU_ROW,
        popup.rect.right-1,popup.rect.top+1+(popup.hot+1)*MENU_ROW});
    popup.hot=row;
    if (row>=0) mark((REDE_RECT){popup.rect.left+1,popup.rect.top+1+row*MENU_ROW,
        popup.rect.right-1,popup.rect.top+1+(row+1)*MENU_ROW});
}

static int menu_input(unsigned message,int x,int y)
{
    if (!popup.id && !attached_menu) return 0;
    int left=0, head=heading_at(x,y,&left);
    if (head>=0 && (message==REDE_WM_LBUTTONDOWN ||
        (message==REDE_WM_MOUSEMOVE && popup.id && popup.heading>=0 && head!=popup.heading))) {
        menu *m=get_menu(attached_menu);
        REDE_MENUITEMA item=m->item[head];
        if (popup.id && head==popup.heading) dismiss_popup();
        else if (!(item.flags&REDE_MF_GRAYED)) {
            if (item.flags&REDE_MF_POPUP) open_popup(root,item.id,left,menu_bar().bottom,head);
            else if (message==REDE_WM_LBUTTONDOWN) menu_command(root,item.id);
        }
        return 1;
    }
    if (!popup.id) return 0;
    int row=-1;
    menu *m=get_menu(popup.id);
    REDE_RECT r=popup.rect;
    if (m && x>r.left && x<r.right-1 && y>r.top && y<r.bottom-1)
        row=(y-r.top-1)/MENU_ROW;
    if (message==REDE_WM_MOUSEMOVE) menu_hover(row);
    if (message==REDE_WM_LBUTTONDOWN) {
        if (row>=0) { popup.pressed=row; menu_hover(row); }
        else dismiss_popup();
    }
    if (message==REDE_WM_LBUTTONUP && popup.pressed>=0) {
        if (popup.pressed==row) choose_menu_item(row);
        else dismiss_popup();
        popup.pressed=-1;
    }
    if (message==REDE_WM_RBUTTONDOWN && row<0) dismiss_popup();
    return 1;
}

static int open_heading_key359(int step)
{
    menu *bar=get_menu(attached_menu);
    if (!bar || !bar->count) return 0;
    int n=(int)bar->count;
    int heading=popup.id?popup.heading:(step>0?n-1:0);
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
        menu *m=get_menu(popup.id);
        for (unsigned j=0;j<m->count;++j)
            if (!(m->item[j].flags&REDE_MF_GRAYED)) { menu_hover((int)j); break; }
        return 1;
    }
    return 0;
}

static int menu_key(unsigned message,unsigned key)
{
    if (!popup.id) return message==REDE_WM_KEYDOWN && key==121 && open_heading_key359(1);
    if (message==REDE_WM_KEYDOWN) {
        menu *m=get_menu(popup.id);
        menu *parent=m?get_menu(m->parent):0;
        if ((key==27 || key==37) && parent && parent->popup) {
            REDE_HMENU child=popup.id;
            if (open_popup(popup.owner,m->parent,popup.rect.left,popup.rect.top,popup.heading))
                for (unsigned i=0;i<parent->count;++i)
                    if (parent->item[i].id==child && (parent->item[i].flags&REDE_MF_POPUP))
                        { menu_hover((int)i); break; }
        }
        else if (key==27 || key==121) dismiss_popup();
        else if (key==39 && m && popup.hot>=0 && (m->item[popup.hot].flags&REDE_MF_POPUP))
            choose_menu_item(popup.hot);
        else if ((key==37 || key==39) && popup.heading>=0) open_heading_key359(key==37?-1:1);
        else if (key==13) choose_menu_item(popup.hot);
        else if (key==38 || key==40) {
            menu *m=get_menu(popup.id);
            int row=popup.hot;
            if (m) {
                for (unsigned i=0;i<m->count;++i) {
                    int n=(int)m->count;
                    row=(row+(key==38?(row<0?n:n-1):1))%n;
                    if (!(m->item[row].flags&REDE_MF_GRAYED)) { menu_hover(row); break; }
                }
            }
        }
    }
    return 1;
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
    m=get_menu(popup.id);
    r=popup.rect;
    if (!m || !overlaps(r,paint_rect)) return;
    rede_fill(p,r.left,r.top,r.right-r.left,r.bottom-r.top,FACE);
    rede_edges(p,r.left,r.top,r.right-r.left,r.bottom-r.top,0,0);
    for (unsigned i=0;i<m->count;++i) {
        int y=r.top+1+(int)i*MENU_ROW;
        const REDE_MENUITEMA *item=&m->item[i];
        int hot=(int)i==popup.hot && !(item->flags&REDE_MF_GRAYED);
        unsigned color=hot ? LIGHT : (item->flags&REDE_MF_GRAYED) ? MUTED : INK;
        if (hot) rede_fill(p,r.left+1,y,r.right-r.left-2,MENU_ROW,NAVY);
        const char *key=shortcut(item->text);
        int right=r.right-6, key_x=right-rede_text_width(key);
        rede_text(p,r.left+6+MENU_ICON,y,*key?key_x-6:right,MENU_ROW,item->text,color);
        if (*key) rede_text(p,key_x,y,right,MENU_ROW,key,color);
        else if (item->flags&REDE_MF_POPUP) rede_text(p,right-9,y,right,MENU_ROW,">",color);
    }
}
