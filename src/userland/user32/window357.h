#ifndef REDE_WINDOW357_H
#define REDE_WINDOW357_H
#include "../../common/popup383.h"
#include "controls356.h"
typedef uint32_t REDE_HWND;
typedef uintptr_t REDE_WPARAM;
typedef intptr_t REDE_LPARAM;
typedef void (REDE_GDI_CALL *REDE_LISTTEXTA)(void *,unsigned,char *);
typedef REDE_LPARAM (REDE_GDI_CALL *REDE_WNDPROC)(REDE_HWND,uint32_t,REDE_WPARAM,REDE_LPARAM);
typedef struct {
    uint32_t style;
    REDE_WNDPROC procedure;
    int32_t cls_extra,wnd_extra;
    uintptr_t instance,icon,cursor,background;
    const char *menu,*name;
} REDE_WNDCLASSA;
typedef struct { int32_t x,y; } REDE_POINT;
typedef GDI_RECT REDE_RECT;
typedef uint32_t REDE_HMENU;
typedef struct {
    REDE_HWND hwnd;
    uint32_t message;
    REDE_WPARAM wParam;
    REDE_LPARAM lParam;
    uint32_t time;
    REDE_POINT point;
    uint32_t reserved;
} REDE_MSG;
typedef struct {
    GDIHANDLE hdc;
    int32_t erase;
    REDE_RECT rect;
    int32_t restore,incremental;
    uint8_t reserved[32];
} REDE_PAINTSTRUCT;
typedef struct {
    void *parameter;
    uintptr_t instance,menu;
    REDE_HWND parent;
    int32_t cy,cx,y,x,style;
    const char *title,*class_name;
    uint32_t ex_style;
} REDE_CREATESTRUCTA;

enum {
    REDE_WM_CREATE=1, REDE_WM_DESTROY=2, REDE_WM_SIZE=5,
    REDE_WM_SETFOCUS=7, REDE_WM_KILLFOCUS=8, REDE_WM_GETTEXT=13,
    REDE_WM_SETTEXT=12, REDE_WM_GETTEXTLENGTH=14, REDE_WM_PAINT=15,
    REDE_WM_CLOSE=16, REDE_WM_NOTIFY=0x4e, REDE_WM_COMMAND=0x111, REDE_WM_HSCROLL=0x114, REDE_WM_VSCROLL=0x115,
    REDE_WM_KEYDOWN=0x100, REDE_WM_KEYUP=0x101, REDE_WM_CHAR=0x102,
    REDE_WM_MOUSEMOVE=0x200, REDE_WM_LBUTTONDOWN=0x201, REDE_WM_LBUTTONUP=0x202,
    REDE_WM_RBUTTONDOWN=0x204, REDE_WM_RBUTTONUP=0x205, REDE_WM_MOUSEWHEEL=0x20a,
    REDE_WM_CANCELMODE=0x1f, REDE_WM_CUT=0x300, REDE_WM_COPY=0x301,
    REDE_WM_PASTE=0x302, REDE_WM_CLEAR=0x303,
    REDE_EM_GETSEL=0xb0, REDE_EM_SETSEL=0xb1,
    REDE_CB_ADDSTRING=0x143, REDE_CB_GETCOUNT=0x146, REDE_CB_GETCURSEL=0x147,
    REDE_CB_RESETCONTENT=0x14b, REDE_CB_SETCURSEL=0x14e, REDE_CB_SHOWDROPDOWN=0x14f,
    REDE_UDM_SETRANGE32=0x46f, REDE_UDM_SETPOS32=0x471, REDE_UDM_GETPOS32=0x472,
    REDE_LB_ADDSTRING=0x180, REDE_LB_SETCURSEL=0x186, REDE_LB_GETCURSEL=0x188, REDE_LB_RESETCONTENT=0x184,
    REDE_TBM_GETPOS=0x400, REDE_TBM_SETPOS=0x405, REDE_TBM_SETRANGEMAX=0x408,
    REDE_TCM_GETCURSEL=0x130b, REDE_TCM_SETCURSEL=0x130c, REDE_TCM_INSERTITEMA=0x1307,
    REDE_BM_GETCHECK=0xf0, REDE_BM_SETCHECK=0xf1, REDE_BM_CLICK=0xf5
};
#define REDE_WS_CHILD UINT32_C(0x40000000)
#define REDE_WS_VISIBLE UINT32_C(0x10000000)
#define REDE_WS_DISABLED UINT32_C(0x08000000)
#define REDE_WS_TABSTOP UINT32_C(0x00010000)
#define REDE_ES_TEXT192 UINT32_C(0x0080)
#define REDE_WS_GROUP UINT32_C(0x00020000)
#define REDE_BS_AUTOCHECKBOX 3u
#define REDE_BS_RADIOBUTTON 4u
#define REDE_BS_AUTORADIOBUTTON 9u
#define REDE_BS_GROUPBOX 7u
#define REDE_BS_FOLDERADD 0x0040u
#define REDE_LBS_FOLDERICON 0x0100u
#define REDE_LBS_FILEICON 0x0200u
#define REDE_LBS_CLICKAGAIN 0x0400u
#define REDE_SS_CENTER 0x0001u
#define REDE_SS_SUNKEN 0x1000u
#define REDE_TCIF_TEXT 1u
#define REDE_TCS_PANE 0x0080u
#define REDE_PM_REMOVE 1u
#define REDE_SW_HIDE 0
#define REDE_SW_SHOW 5
#define REDE_MF_STRING 0u
#define REDE_MF_GRAYED 1u
#define REDE_MF_POPUP 16u
#define REDE_FONT_UNDERLINE 1u
#define REDE_FONT_OVERLINE 2u

#define REDE_SBS_HORZ 0u
#define REDE_SBS_VERT 1u
enum { REDE_SB_HORZ, REDE_SB_VERT, REDE_SB_CTL };
enum { REDE_SB_LINEUP, REDE_SB_LINEDOWN, REDE_SB_PAGEUP, REDE_SB_PAGEDOWN,
       REDE_SB_THUMBPOSITION, REDE_SB_THUMBTRACK, REDE_SB_TOP, REDE_SB_BOTTOM,
       REDE_SB_ENDSCROLL };
enum { REDE_SIF_RANGE=1, REDE_SIF_PAGE=2, REDE_SIF_POS=4, REDE_SIF_DISABLENOSCROLL=8,
       REDE_SIF_TRACKPOS=16, REDE_SIF_ALL=23 };
typedef struct {
    uint32_t cbSize, fMask;
    int32_t nMin, nMax;
    uint32_t nPage;
    int32_t nPos, nTrackPos;
} REDE_SCROLLINFO;

typedef struct {
    uint32_t flags, id;
    char text[48];
} REDE_MENUITEMA;

/* Virtual rows for the shared SysTreeView32 and SysListView32 controls.
 * All coordinates used by the control are client pixels. */
enum { REDE_VIEW_COLUMNS=3, REDE_VIEW_ROWS=38, REDE_VIEW_TEXT=192,
       REDE_VIEW_LINE=16, REDE_VIEW_BAR=14, REDE_VIEW_HEADER=24 };
enum { REDE_VIEW_LEAF, REDE_VIEW_OPEN, REDE_VIEW_CLOSED };
enum { REDE_VIEW_SELECT=1, REDE_VIEW_TOGGLE, REDE_VIEW_ACTIVATE, REDE_VIEW_CONTEXT,
       REDE_VIEW_VERTICAL, REDE_VIEW_HORIZONTAL, REDE_VIEW_DIVIDER, REDE_VIEW_SPLIT };
typedef struct {
    unsigned depth, branch;
    char text[REDE_VIEW_COLUMNS][REDE_VIEW_TEXT];
} REDE_VIEWROWA;
typedef struct {
    unsigned count, selected, focused, top, range, left, horizontal;
    unsigned columns, edge[REDE_VIEW_COLUMNS-1]; /* Header dividers from the left edge. */
} REDE_VIEWPORT;
typedef struct {
    unsigned action, row;
    int x,y,value;
} REDE_VIEWNOTIFY;

typedef struct {
    uint32_t mask,state,state_mask;
    const char *text;
    int32_t text_capacity,image;
    REDE_LPARAM parameter;
} REDE_TCITEMA;

REDE_CONTROLS_API uint16_t REDE_GDI_CALL RegisterClassA(const REDE_WNDCLASSA *);
REDE_CONTROLS_API REDE_HWND REDE_GDI_CALL CreateWindowExA(uint32_t,const char *,const char *,
    uint32_t,int32_t,int32_t,int32_t,int32_t,REDE_HWND,uintptr_t,uintptr_t,void *);
#define CreateWindowEx CreateWindowExA
#define CreateWindowA(...) CreateWindowExA(0,__VA_ARGS__)
#define CreateWindow CreateWindowA
REDE_CONTROLS_API int REDE_GDI_CALL DestroyWindow(REDE_HWND);
REDE_CONTROLS_API int REDE_GDI_CALL EnableWindow(REDE_HWND,int);
REDE_CONTROLS_API int REDE_GDI_CALL ShowWindow(REDE_HWND,int);
REDE_CONTROLS_API int REDE_GDI_CALL RedeSetListModelA(REDE_HWND,unsigned,REDE_LISTTEXTA,void *);
REDE_CONTROLS_API int REDE_GDI_CALL IsWindow(REDE_HWND);
REDE_CONTROLS_API int REDE_GDI_CALL GetClientRect(REDE_HWND, REDE_RECT *);
REDE_CONTROLS_API REDE_HWND REDE_GDI_CALL RedeGetFocus(void);
REDE_CONTROLS_API REDE_HWND REDE_GDI_CALL SetFocus(REDE_HWND);
REDE_CONTROLS_API REDE_LPARAM REDE_GDI_CALL SendMessageA(REDE_HWND,uint32_t,REDE_WPARAM,REDE_LPARAM);
REDE_CONTROLS_API REDE_LPARAM REDE_GDI_CALL DefWindowProcA(REDE_HWND,uint32_t,REDE_WPARAM,REDE_LPARAM);
REDE_CONTROLS_API int REDE_GDI_CALL PostMessageA(REDE_HWND,uint32_t,REDE_WPARAM,REDE_LPARAM);
REDE_CONTROLS_API int REDE_GDI_CALL PeekMessageA(REDE_MSG *,REDE_HWND,uint32_t,uint32_t,uint32_t);
REDE_CONTROLS_API REDE_LPARAM REDE_GDI_CALL DispatchMessageA(const REDE_MSG *);
REDE_CONTROLS_API int REDE_GDI_CALL InvalidateRect(REDE_HWND,const REDE_RECT *,int);
REDE_CONTROLS_API GDIHANDLE REDE_GDI_CALL BeginPaint(REDE_HWND,REDE_PAINTSTRUCT *);
REDE_CONTROLS_API int REDE_GDI_CALL EndPaint(REDE_HWND,const REDE_PAINTSTRUCT *);
REDE_CONTROLS_API int32_t REDE_GDI_CALL SetScrollInfo(REDE_HWND,int,const REDE_SCROLLINFO *,int);
REDE_CONTROLS_API int REDE_GDI_CALL GetScrollInfo(REDE_HWND,int,REDE_SCROLLINFO *);
/* Copy application artwork into the active USER32 paint rectangle. */
REDE_CONTROLS_API int REDE_GDI_CALL RedePaintPixels565(REDE_HWND,const uint16_t *,uint32_t,uint32_t);

/* Height is the glyph height in pixels. Zero on a child selects the default. */
/* Edit/SpinEdit line height in pixels. Zero on a control inherits the default. */
REDE_CONTROLS_API int REDE_GDI_CALL RedeSetControlFont(REDE_HWND, unsigned height, unsigned flags);
REDE_CONTROLS_API REDE_HMENU REDE_GDI_CALL CreateMenu(void);
REDE_CONTROLS_API REDE_HMENU REDE_GDI_CALL CreatePopupMenu(void);
REDE_CONTROLS_API int REDE_GDI_CALL AppendMenuA(REDE_HMENU,uint32_t,uintptr_t,const char *);
REDE_CONTROLS_API int REDE_GDI_CALL DestroyMenu(REDE_HMENU);
REDE_CONTROLS_API int REDE_GDI_CALL SetMenu(REDE_HWND,REDE_HMENU);
REDE_CONTROLS_API int REDE_GDI_CALL RedeSetMenuBarRect(REDE_HWND,const REDE_RECT *);
REDE_CONTROLS_API int REDE_GDI_CALL RedeGetMenuItemA(REDE_HMENU,unsigned,REDE_MENUITEMA *);
REDE_CONTROLS_API int REDE_GDI_CALL RedeOpenPopupMenu(REDE_HWND,REDE_HMENU,int32_t,int32_t);

/* Cooperative ReactOS DE desktop bridge. The app supplies one root HWND.
 * The desktop owns the enclosing window and routes native events here. */
REDE_CONTROLS_API int REDE_GDI_CALL RedeHostResize(REDE_HWND,int32_t,int32_t);
/* The hosted desktop may give detached menus its work area in client coordinates. */
REDE_CONTROLS_API int REDE_GDI_CALL RedeSetPopupDesktop(REDE_HWND,int32_t,int32_t,uint32_t,uint32_t);
REDE_CONTROLS_API int REDE_GDI_CALL RedeHostPopupLayer(REDE_HWND,rede_popup_scene383 *);
REDE_CONTROLS_API int REDE_GDI_CALL RedeHostHorizontalResize(REDE_HWND);
REDE_CONTROLS_API int REDE_GDI_CALL RedeHostPopupActive(REDE_HWND);
/* Bounds of the deepest open menu in client coordinates. */
REDE_CONTROLS_API int REDE_GDI_CALL RedeHostPopupRect(REDE_HWND,REDE_RECT *);
REDE_CONTROLS_API int REDE_GDI_CALL RedeSetChildRect(REDE_HWND,int32_t,int32_t,int32_t,int32_t);
REDE_CONTROLS_API int REDE_GDI_CALL RedeSetReportViewA(REDE_HWND,const REDE_VIEWPORT *,
    const REDE_VIEWROWA *,const char *const *);
REDE_CONTROLS_API void REDE_GDI_CALL RedeHostPointerTime(REDE_HWND,uint32_t);
REDE_CONTROLS_API int REDE_GDI_CALL RedeMoveChild(REDE_HWND,int32_t,int32_t);
REDE_CONTROLS_API int REDE_GDI_CALL RedeHostInput(REDE_HWND,uint32_t,REDE_WPARAM,REDE_LPARAM);
REDE_CONTROLS_API int REDE_GDI_CALL RedeHostPaint565(REDE_HWND,uint16_t *,uint32_t,uint32_t);
/* Update a persistent front buffer and return the exclusive changed area. */
REDE_CONTROLS_API int REDE_GDI_CALL RedeHostUpdate565(REDE_HWND,uint16_t *,uint32_t,uint32_t,REDE_RECT *);
#endif
