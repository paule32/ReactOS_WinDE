/* Translate standard USER32 notifications into Registry Editor commands. */
#include "hosted359.h"

enum { TREE382=101, VALUES382, SPLIT382, STATUS382, CLOSE382, FIND382, NEXT382 };
static hosted359 reg_host382;
static REDE_HWND reg_root382, reg_tree382, reg_values382, reg_split382, reg_status382;
static REDE_HMENU reg_popup382;
static unsigned reg_command382, reg_argument382, reg_context382;
static int reg_x382, reg_y382;
static unsigned reg_close382;
static uint16_t reg_pixels382[800*600];

static REDE_LPARAM REDE_GDI_CALL reg_host_proc382(REDE_HWND h,uint32_t msg,REDE_WPARAM a,REDE_LPARAM b)
{
    if (msg==REDE_WM_COMMAND) {
        reg_command382=(unsigned)a&65535u;
        reg_argument382=0;
        return 0;
    }
    if (msg==REDE_WM_NOTIFY) {
        const REDE_VIEWNOTIFY *n=(const REDE_VIEWNOTIFY *)(uintptr_t)b;
        int tree_pane=a==TREE382;
        reg_argument382=n->row;
        switch (n->action) {
        case REDE_VIEW_SELECT: reg_command382=tree_pane?REG374_SELECT_KEY:REG374_SELECT_VALUE; break;
        case REDE_VIEW_TOGGLE: reg_command382=REG374_TOGGLE_KEY; break;
        case REDE_VIEW_ACTIVATE: reg_command382=REG375_OPEN_VALUE; break;
        case REDE_VIEW_CONTEXT:
            reg_command382=tree_pane?REG377_CONTEXT_KEY:REG377_CONTEXT_VALUE;
            reg_context382=(unsigned)a;
            reg_x382=n->x;
            reg_y382=n->y;
            break;
        case REDE_VIEW_VERTICAL:
            reg_command382=tree_pane?REG379_SCROLL_TREE:REG379_SCROLL_VALUES;
            reg_argument382=(unsigned)n->value;
            break;
        case REDE_VIEW_HORIZONTAL:
            reg_command382=tree_pane?REG379_LEFT_TREE:REG379_LEFT_VALUES;
            reg_argument382=(unsigned)n->value;
            break;
        case REDE_VIEW_DIVIDER:
            reg_command382=n->row?REG374_DATA_EDGE:REG374_TYPE_EDGE;
            reg_argument382=(unsigned)(n->value+4);
            break;
        case REDE_VIEW_SPLIT:
            reg_command382=REG374_SPLIT;
            reg_argument382=(unsigned)(n->value+4);
            break;
        }
        return 0;
    }
    return DefWindowProcA(h,msg,a,b);
}

static int reg_menu382(unsigned flags,int values_pane)
{
    if (reg_popup382) DestroyMenu(reg_popup382);
    reg_popup382=CreateMenu();
    if (!reg_popup382) return 0;
    if (values_pane) {
        REDE_HMENU types=CreatePopupMenu();
        if (!types) return 0;
        if (!AppendMenuA(reg_popup382,REDE_MF_POPUP,types,"Neu")) {
            DestroyMenu(types);
            return 0;
        }
        if (!AppendMenuA(types,0,REG377_NEW_SZ,"REG_SZ") ||
            !AppendMenuA(types,0,REG377_NEW_BINARY,"REG_BINARY") ||
            !AppendMenuA(types,0,REG377_NEW_DWORD,"REG_DWORD")) return 0;
        flags>>=2;
    } else if (!AppendMenuA(reg_popup382,0,REG377_NEW_KEY,"Neuer Schl\xfc" "ssel ...")) return 0;
    return AppendMenuA(reg_popup382,flags&1u?0:REDE_MF_GRAYED,
                       values_pane?REG377_RENAME_VALUE:REG377_RENAME_KEY,"Umbenennen ...") &&
           AppendMenuA(reg_popup382,flags&2u?0:REDE_MF_GRAYED,
                       values_pane?REG377_DELETE_VALUE:REG377_DELETE_KEY,"L\xf6" "schen ...") &&
           RedeOpenPopupMenu(reg_root382,reg_popup382,reg_x382,reg_y382);
}

static int reg_init382(void)
{
    if (reg_root382) return 1;
    const REDE_WNDCLASSA wc={.name="RedeRegistryEditor",.procedure=reg_host_proc382};
    if (!RegisterClassA(&wc)) return 0;
    reg_root382=CreateWindow(wc.name,"Registry Editor",REDE_WS_VISIBLE,0,0,
                             REG374_DEFAULT_W-8,REG374_DEFAULT_H-28,0,0,0,0);
    if (!reg_root382) return 0;
    const unsigned style=REDE_WS_CHILD|REDE_WS_VISIBLE;
    reg_tree382=CreateWindow("SysTreeView32","",style,4,24,16,16,reg_root382,TREE382,0,0);
    reg_values382=CreateWindow("SysListView32","",style,32,24,16,16,reg_root382,VALUES382,0,0);
    reg_split382=CreateWindow("RedeSplitter","",style,24,24,8,16,reg_root382,SPLIT382,0,0);
    reg_status382=CreateWindow("STATIC","",style|REDE_SS_SUNKEN,4,70,100,18,reg_root382,STATUS382,0,0);
    REDE_HMENU bar=CreateMenu(), file=CreatePopupMenu(), edit=CreatePopupMenu();
    return reg_tree382 && reg_values382 && reg_split382 && reg_status382 && bar && file && edit &&
           AppendMenuA(bar,REDE_MF_POPUP,file,"File") && AppendMenuA(bar,REDE_MF_POPUP,edit,"Edit") &&
           AppendMenuA(file,0,REG378_IMPORT,"Import .reg ...") &&
           AppendMenuA(file,0,REG378_EXPORT_ALL,"Export All ...") &&
           AppendMenuA(file,0,REG378_EXPORT_BRANCH,"Export Selected Branch ...") &&
           AppendMenuA(file,0,CLOSE382,"Close") &&
           AppendMenuA(edit,0,FIND382,"Find ...\tCtrl+F") && AppendMenuA(edit,0,NEXT382,"Find Next\tF3") &&
           SetMenu(reg_root382,bar);
}

static int reg_update382(registry160_wire *w)
{
    unsigned width=editor.width, height=editor.height;
    if (!RedeHostResize(reg_root382,(int)width-8,(int)height-28)) return 0;
    const reg374_view *v=&w->view;
    const reg379_scrolls *s=&w->scroll;
    const REDE_HWND panes[]={reg_tree382,reg_values382,reg_split382};
    for (unsigned i=0;i<3;++i) ShowWindow(panes[i],v->right?REDE_SW_SHOW:REDE_SW_HIDE);
    if (v->right) {
        unsigned left=v->split+REG374_GAP;
        unsigned height_px=v->bottom-REG374_TOP;
        if (!RedeSetChildRect(reg_tree382,4,REG374_TOP-24,v->split-8,height_px) ||
            !RedeSetChildRect(reg_values382,left-4,REG374_TOP-24,v->right-left,height_px) ||
            !RedeSetChildRect(reg_split382,v->split-4,REG374_TOP-24,REG374_GAP,height_px)) return 0;
        static REDE_VIEWROWA rows[REDE_VIEW_ROWS];
        REDE_VIEWPORT tree_view={.count=v->tree_visible,.selected=v->tree_selected,.focused=!v->focus,
            .top=s->tree_top,.range=s->tree_total>s->tree_rows?s->tree_total-s->tree_rows:0,
            .left=s->tree_left,.horizontal=s->tree_max,.columns=1};
        for (unsigned i=0;i<v->tree_visible;++i) {
            rows[i].depth=v->tree[i].depth;
            rows[i].branch=v->tree[i].branch;
            literal(rows[i].text[0],sizeof rows[i].text[0],v->tree[i].name);
        }
        if (!RedeSetReportViewA(reg_tree382,&tree_view,rows,0)) return 0;
        REDE_VIEWPORT value_view={.count=v->value_visible,.selected=v->value_selected,.focused=v->focus,
            .top=s->value_top,.range=s->value_total>v->rows?s->value_total-v->rows:0,
            .left=s->value_left,.horizontal=s->value_max,.columns=3,
            .edge={v->type_x-left,v->data_x-left}};
        for (unsigned i=0;i<v->value_visible;++i) {
            rows[i].depth=rows[i].branch=0;
            literal(rows[i].text[0],sizeof rows[i].text[0],v->values[i].name);
            literal(rows[i].text[1],sizeof rows[i].text[1],v->values[i].type);
            literal(rows[i].text[2],sizeof rows[i].text[2],v->values[i].data);
        }
        static const char *const headings[]={"Name","Type","Data"};
        if (!RedeSetReportViewA(reg_values382,&value_view,rows,headings)) return 0;
    }
    if (height>=70) {
        ShowWindow(reg_status382,REDE_SW_SHOW);
        if (!RedeSetChildRect(reg_status382,4,(int)height-48,(int)width-16,18)) return 0;
        SendMessageA(reg_status382,REDE_WM_SETTEXT,0,(REDE_LPARAM)(uintptr_t)w->panel.status);
    } else ShowWindow(reg_status382,REDE_SW_HIDE);
    reg_host382.width=width;
    reg_host382.height=height;
    return 1;
}

uint32_t panel_entry159(panel159_wire *p)
{
    if (!p || p->version!=PANEL159_ABI || p->kind!=REG160_KIND || p->op>MDI_WHEEL) return 1;
    unsigned op=p->op, a=p->a, b=p->b;
    registry160_wire *w=(registry160_wire *)p;
    reg_command382=reg_argument382=reg_context382=0;
    int model=1;
    if (!op && !reg_init382()) return 1;
    if (!RedeSetPopupDesktop(reg_root382,(int16_t)w->client_origin,(int16_t)(w->client_origin>>16),
                             w->desktop_size&65535u,w->desktop_size>>16)) return 1;
    if (!op) {
        RedeHostInput(reg_root382,REDE_WM_CANCELMODE,0,0);
        reg_host382.captured=reg_close382=0;
    } else if (op==1) {
        p->a=min(p->a,REDE_DESKTOP_WIDTH); p->b=min(p->b,REDE_DESKTOP_HEIGHT);
    } else if (op==MDI_DOWN && reg_is_reply382(p->a) && p->b!=UINT32_MAX) {
        p->a&=~REG382_REPLY;
    } else if (op==MDI_KEY) {
        int popup=RedeHostPopupActive(reg_root382);
        unsigned scan=b&127u;
        hosted_key359(&reg_host382,reg_root382,p);
        p->b=scan;
        model=!(b&256u) && !popup && scan!=0x44;
    } else if (op!=MDI_WHEEL || b!=REDE_FILE_DIALOG_EVENT) {
        hosted_pointer359(&reg_host382,reg_root382,p);
        model=0;
    }

    if (reg_command382) {
        model=1;
        p->op=2; p->a=reg_command382; p->b=reg_argument382;
        if (reg_command382==FIND382 || reg_command382==NEXT382) {
            p->op=3; p->a=6; p->b=reg_command382==FIND382?0x21:0x3d;
        } else if (reg_command382==CLOSE382) {
            reg_close382=1; model=0;
        }
    }
    unsigned was_focus=w->view.focus;
    if (model) {
        if (registry_model382(p) || !reg_update382(w)) return 1;
        if (!op || was_focus!=w->view.focus)
            SetFocus(w->view.focus?reg_values382:reg_tree382);
        if (reg_context382)
            reg_menu382(reg_argument382==UINT32_MAX?0:w->dialog.menu_mask,reg_context382==VALUES382);
    } else {
        p->mode=dialog.type!=0;
        w->edit.key=0; w->import_size=0;
    }

    p->op=op; p->a=a; p->b=b;
    p->adapter=p->available=p->automatic=p->selected=0;
    p->help=RedeHostHorizontalResize(reg_root382);
    p->focus=reg_host382.captured;
    unsigned width=reg_host382.width;
    uint16_t *pixels=frame565_pixels(&reg_host382.expanded,reg_pixels382,width,reg_host382.height);
    REDE_RECT dirty;
    if (!pixels || !RedeHostUpdate565(reg_root382,pixels+24*width+4,width,reg_host382.height-24,&dirty) ||
        !RedeHostPopupLayer(reg_root382,&w->popups))
        return 1;
    w->frame=(reg382_frame){.pixels=(uint32_t)(uintptr_t)pixels,.close=reg_close382};
    if (dirty.left<dirty.right && dirty.top<dirty.bottom) {
        w->frame.dirty_from=(unsigned)(dirty.left+4)|((unsigned)(dirty.top+24)<<16);
        w->frame.dirty_to=(unsigned)(dirty.right+4)|((unsigned)(dirty.bottom+24)<<16);
    }
    return 0;
}
