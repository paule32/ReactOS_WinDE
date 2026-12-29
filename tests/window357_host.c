#include "../src/userland/user32/window357.h"
#include "../src/userland/user32/paint358.h"
#include "../src/userland/win32/hosted359.h"
#include "../src/userland/shell32/heap.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static unsigned allocated;
void *VirtualAlloc(void *a,uint32_t size,uint32_t t,uint32_t p)
{
    assert(!a && t==0x3000 && p==4);
    void *result=calloc(1,size);
    if(result) ++allocated;
    return result;
}
int VirtualFree(void *a,uint32_t size,uint32_t t)
{
    assert(a && !size && t==0x8000 && allocated);
    free(a);
    --allocated;
    return 1;
}

static REDE_HWND button,edit,check;
static unsigned commands,paints,key_down,key_up,mouse_move;
static unsigned user_messages,destroyed;
static REDE_LPARAM REDE_GDI_CALL proc(REDE_HWND h,uint32_t m,REDE_WPARAM a,REDE_LPARAM b)
{
    switch(m) {
    case REDE_WM_CREATE: {
        const REDE_CREATESTRUCTA *cs=(const REDE_CREATESTRUCTA *)(uintptr_t)b;
        assert(cs && cs->cx==160 && !strcmp(cs->title,"Demo"));
        button=CreateWindowExA(0,"BUTTON","Apply",REDE_WS_CHILD|REDE_WS_VISIBLE,10,10,60,22,h,1,0,0);
        edit=CreateWindowExA(0,"EDIT","",REDE_WS_CHILD|REDE_WS_VISIBLE,10,38,120,23,h,2,0,0);
        check=CreateWindowExA(0,"BUTTON","Active",REDE_WS_CHILD|REDE_WS_VISIBLE|REDE_BS_AUTOCHECKBOX,
                             10,68,100,20,h,3,0,0);
        assert(button && edit && check);
        return 0;
    }
    case REDE_WM_DESTROY: ++destroyed; return 0;
    case REDE_WM_COMMAND: assert((a==1 && b==button)||(a==3 && b==check)); ++commands; return 0;
    case REDE_WM_KEYDOWN: ++key_down; return 0;
    case REDE_WM_KEYUP: ++key_up; return 0;
    case REDE_WM_MOUSEMOVE: ++mouse_move; return 0;
    case REDE_WM_PAINT: ++paints; break;
    case 0x400: ++user_messages; return 9;
    }
    return DefWindowProcA(h,m,a,b);
}

static REDE_LPARAM point(unsigned x,unsigned y) { return x|(y<<16); }

static REDE_HWND child_button,child_edit,child_spin,child_combo;
static unsigned action358;
static REDE_LPARAM REDE_GDI_CALL controls_proc(REDE_HWND h,uint32_t m,REDE_WPARAM a,REDE_LPARAM b)
{
    if (m==REDE_WM_COMMAND) { action358=(unsigned)a; return 0; }
    return DefWindowProcA(h,m,a,b);
}

static void pointer_event(REDE_HWND h,unsigned msg,unsigned x,unsigned y)
{
    assert(RedeHostInput(h,msg,0,point(x,y)));
}

static void click_at(REDE_HWND h,unsigned x,unsigned y)
{
    pointer_event(h,REDE_WM_LBUTTONDOWN,x,y);
    pointer_event(h,REDE_WM_LBUTTONUP,x,y);
}

static void edit_click359(hosted359 *host,REDE_HWND h,unsigned x,unsigned tick)
{
    panel159_wire event={.op=MDI_DOWN,.a=(uint32_t)point(x+4,66+24),.b=tick};
    hosted_pointer359(host,h,&event);
    event.op=MDI_UP;
    hosted_pointer359(host,h,&event);
}

static void edit_keys359(hosted359 *host,REDE_HWND h,unsigned modifier,unsigned scan)
{
    panel159_wire event={.b=modifier};
    hosted_key359(host,h,&event);
    event.b=scan;
    hosted_key359(host,h,&event);
    event.b|=0x100;
    hosted_key359(host,h,&event);
    event.b=modifier|0x100;
    hosted_key359(host,h,&event);
}

static void edit_state355(REDE_HWND h,const char *expected,unsigned first,unsigned last)
{
    char text[192];
    assert(SendMessageA(h,REDE_WM_GETTEXT,sizeof text,(REDE_LPARAM)(uintptr_t)text)==(REDE_LPARAM)strlen(expected));
    assert(!strcmp(text,expected) && SendMessageA(h,REDE_EM_GETSEL,0,0)==(first|(last<<16)));
}

static void edit_controls355(REDE_HWND h,uint16_t *frame)
{
    hosted359 host={0};
    REDE_RECT damage;
    const char *initial="alpha beta";
    assert(SendMessageA(child_edit,REDE_WM_SETTEXT,0,(REDE_LPARAM)(uintptr_t)initial));
    SetFocus(child_edit);
    assert(RedeHostUpdate565(h,frame,250,230,&damage));
    unsigned beta=12+(unsigned)rede_text_width("alpha b");
    edit_click359(&host,h,beta,100);
    edit_click359(&host,h,beta,110);
    edit_state355(child_edit,initial,6,10);
    edit_click359(&host,h,beta,130);
    edit_click359(&host,h,beta,140);
    edit_state355(child_edit,initial,0,10);
    assert(RedeHostUpdate565(h,frame,250,230,&damage));
    assert(damage.left==10 && damage.right==120 && damage.top==60 && damage.bottom==60+REDE_UI_LINE_HEIGHT+4);
    unsigned middle=12+(unsigned)rede_text_width("al");
    edit_click359(&host,h,middle,200);
    edit_state355(child_edit,initial,2,2);
    edit_click359(&host,h,middle,260);
    edit_state355(child_edit,initial,2,2);

    assert(RedeHostInput(h,REDE_WM_KEYDOWN,35,0)); /* End */
    edit_keys359(&host,h,0x2a,0x24b);
    edit_keys359(&host,h,0x2a,0x24b);
    edit_state355(child_edit,initial,8,10);
    assert(RedeHostInput(h,REDE_WM_KEYDOWN,36,0)); /* Home */
    edit_keys359(&host,h,0x36,0x24d);
    edit_keys359(&host,h,0x36,0x24d);
    edit_state355(child_edit,initial,0,2);
    edit_keys359(&host,h,0x1d,0x2e); /* Ctrl+C */
    edit_state355(child_edit,initial,0,2);
    assert(RedeHostInput(h,REDE_WM_KEYDOWN,35,0));
    edit_keys359(&host,h,0x1d,0x2f); /* Ctrl+V */
    edit_state355(child_edit,"alpha betaal",12,12);
    edit_keys359(&host,h,0x1d,0x1e); /* Ctrl+A */
    edit_state355(child_edit,"alpha betaal",0,12);
    edit_keys359(&host,h,0x1d,0x252); /* Ctrl+Insert */
    edit_state355(child_edit,"alpha betaal",0,12);
    char copied[12];
    assert(RedeClipboardSize()==sizeof copied && RedeClipboardGet(copied,sizeof copied) &&
           !memcmp(copied,"alpha betaal",sizeof copied));
    edit_keys359(&host,h,0x1d,0x2d); /* Ctrl+X */
    edit_state355(child_edit,"",0,0);
    edit_keys359(&host,h,0x2a,0x252); /* Shift+Insert */
    edit_state355(child_edit,"alpha betaal",12,12);
}

static void controls358(void)
{
    REDE_WNDCLASSA wc={.procedure=controls_proc,.name="Controls358"};
    assert(RegisterClassA(&wc));
    REDE_HMENU menu=CreateMenu(), submenu=CreatePopupMenu();
    assert(menu && submenu && AppendMenuA(submenu,0,110,"First\tF1") &&
           AppendMenuA(menu,REDE_MF_POPUP,submenu,"File"));
    REDE_HWND h=CreateWindow(wc.name,"Controls",0,0,0,250,230,0,menu,0,0);
    assert(h && RedeHostResize(h,250,230));
    uint32_t style=REDE_WS_CHILD|REDE_WS_VISIBLE;
    child_button=CreateWindow("Button","OK",style,10,26,60,22,h,21,0,0);
    child_edit=CreateWindowExA(0,"Edit","abcdef",style,10,60,110,40,h,22,0,0);
    child_spin=CreateWindow("SpinEdit","8",style,10,100,100,0,h,23,0,0);
    child_combo=CreateWindow("ComboBox","",style,130,60,100,20,h,24,0,0);
    assert(child_button && child_edit && child_spin && child_combo);
    static uint16_t frame[250*230];
    REDE_RECT r;
    assert(RedeHostUpdate565(h,frame,250,230,&r) && r.right==250 && r.bottom==230);
    assert(RedeHostUpdate565(h,frame,250,230,&r) && r.bottom==0);
    assert(GetClientRect(child_edit,&r) && r.bottom==REDE_UI_LINE_HEIGHT+4);
    assert(GetClientRect(child_spin,&r) && r.bottom==REDE_UI_LINE_HEIGHT+4);
    assert(RedeSetControlFont(child_spin,9,REDE_FONT_UNDERLINE|REDE_FONT_OVERLINE));
    assert(GetClientRect(child_spin,&r) && r.bottom==13);
    assert(RedeSetControlFont(0,14,0) && GetClientRect(child_edit,&r) && r.bottom==18);
    assert(RedeSetControlFont(0,REDE_UI_LINE_HEIGHT,0));

    unsigned raised=frame[26*250+15];
    pointer_event(h,REDE_WM_LBUTTONDOWN,30,30);
    assert(RedeHostUpdate565(h,frame,250,230,&r) && frame[26*250+15]!=raised && !action358);
    pointer_event(h,REDE_WM_MOUSEMOVE,71,30);
    assert(RedeHostUpdate565(h,frame,250,230,&r) && frame[26*250+15]==raised);
    pointer_event(h,REDE_WM_MOUSEMOVE,30,30);
    pointer_event(h,REDE_WM_LBUTTONUP,30,30);
    assert(!action358);
    click_at(h,30,30);
    assert(action358==21);
    assert(RedeHostUpdate565(h,frame,250,230,&r) &&
           r.left==10 && r.top==26 && r.right==70 && r.bottom==48);
    assert(frame[26*250+15]==raised);

    unsigned end=12+(unsigned)rede_text_width("abc");
    pointer_event(h,REDE_WM_LBUTTONDOWN,12,66);
    pointer_event(h,REDE_WM_MOUSEMOVE,end,66);
    pointer_event(h,REDE_WM_LBUTTONUP,end,66);
    assert(SendMessageA(child_edit,REDE_EM_GETSEL,0,0)==(3u<<16));
    assert(RedeHostUpdate565(h,frame,250,230,&r) && frame[61*250+13]==0x0010);
    pointer_event(h,REDE_WM_RBUTTONDOWN,40,67);
    assert(RedeHostUpdate565(h,frame,250,230,&r));
    pointer_event(h,REDE_WM_MOUSEMOVE,50,94);
    assert(RedeHostUpdate565(h,frame,250,230,&r) && frame[94*250+41]==0x0010);
    click_at(h,50,94); /* Cut the three marked bytes. */
    char text[64];
    assert(SendMessageA(child_edit,REDE_WM_GETTEXT,sizeof text,(REDE_LPARAM)(uintptr_t)text)==3);
    assert(!strcmp(text,"def"));
    assert(SendMessageA(child_edit,REDE_WM_PASTE,0,0));
    assert(SendMessageA(child_edit,REDE_WM_GETTEXT,sizeof text,(REDE_LPARAM)(uintptr_t)text)==6);
    assert(!strcmp(text,"abcdef"));
    if (getenv("REDE_TEST_UI_FONT")) {
        assert(rede_text_width("WWW")>rede_text_width("iii")*2);
        assert(SendMessageA(child_edit,REDE_WM_SETTEXT,0,(REDE_LPARAM)(uintptr_t)"iiWi"));
        end=12+(unsigned)rede_text_width("iiW");
        pointer_event(h,REDE_WM_LBUTTONDOWN,12,66);
        pointer_event(h,REDE_WM_MOUSEMOVE,end,66);
        pointer_event(h,REDE_WM_LBUTTONUP,end,66);
        assert(SendMessageA(child_edit,REDE_EM_GETSEL,0,0)==(3u<<16));
    }
    click_at(h,17,105);
    assert(SetFocus(child_spin)==child_spin);
    pointer_event(h,REDE_WM_LBUTTONDOWN,12,105);
    pointer_event(h,REDE_WM_MOUSEMOVE,24,105);
    pointer_event(h,REDE_WM_LBUTTONUP,24,105);
    assert(SendMessageA(child_spin,REDE_EM_GETSEL,0,0)==(1u<<16));
    click_at(h,101,103);
    assert(SendMessageA(child_spin,REDE_UDM_GETPOS32,0,0)==9);

    for (unsigned i=0;i<10;++i) {
        char label[]="Item 0";
        label[5]=(char)('0'+i);
        assert(SendMessageA(child_combo,REDE_CB_ADDSTRING,0,(REDE_LPARAM)(uintptr_t)label)==i);
    }
    assert(SendMessageA(child_combo,REDE_CB_SETCURSEL,0,0)==0);
    click_at(h,214,67);
    assert(RedeHostUpdate565(h,frame,250,230,&r));
    assert(frame[80*250+130]==0x10e5 && frame[81*250+132]==0x0010);
    assert(RedeHostInput(h,REDE_WM_MOUSEWHEEL,(uint32_t)(uint16_t)-240<<16,point(150,90)));
    assert(RedeHostUpdate565(h,frame,250,230,&r) && r.top==80 && r.bottom==80+2+7*(REDE_UI_LINE_HEIGHT+1));
    click_at(h,150,90);
    assert(SendMessageA(child_combo,REDE_CB_GETCURSEL,0,0)==2 && action358==(24u|(1u<<16)));
    click_at(h,214,67);
    pointer_event(h,REDE_WM_LBUTTONDOWN,220,123);
    pointer_event(h,REDE_WM_MOUSEMOVE,220,169);
    pointer_event(h,REDE_WM_LBUTTONUP,220,169);
    click_at(h,150,90);
    assert(SendMessageA(child_combo,REDE_CB_GETCURSEL,0,0)==3);
    click_at(h,14,6);
    pointer_event(h,REDE_WM_MOUSEMOVE,10,26);
    assert(RedeHostUpdate565(h,frame,250,230,&r) && frame[26*250+4]==0x0010);
    click_at(h,10,26);
    assert(action358==110);
    REDE_HWND radio1=CreateWindow("Button","First",style|REDE_WS_GROUP|REDE_BS_AUTORADIOBUTTON,
                                  12,170,90,20,h,34,0,0);
    REDE_HWND radio2=CreateWindow("Button","Second",style|REDE_BS_AUTORADIOBUTTON,
                                  110,170,90,20,h,35,0,0);
    assert(radio1 && radio2);
    click_at(h,22,179);
    assert(action358==34 && SendMessageA(radio1,REDE_BM_GETCHECK,0,0)==1);
    assert(RedeHostUpdate565(h,frame,250,230,&r));
    click_at(h,122,179);
    assert(action358==35 && !SendMessageA(radio1,REDE_BM_GETCHECK,0,0));
    assert(SendMessageA(radio2,REDE_BM_GETCHECK,0,0)==1);
    assert(RedeHostUpdate565(h,frame,250,230,&r) && r.top==170 && r.bottom==190);
    edit_controls355(h,frame);
    assert(DestroyWindow(h) && !allocated);
}

int main(void)
{
    REDE_WNDCLASSA wc={.procedure=proc,.name="Wnd357"};
    assert(RegisterClassA(&wc) && !RegisterClassA(&wc));
    REDE_HWND h=CreateWindowExA(0,"Wnd357","Demo",REDE_WS_VISIBLE,0,0,160,100,0,0,0,0);
    assert(h && IsWindow(h) && !IsWindow(0));
    assert(!CreateWindowExA(0,"Wnd357","Second",0,0,0,160,100,0,0,0,0));
    assert(RedeHostResize(h,160,100));
    REDE_RECT r;
    assert(GetClientRect(h,&r) && r.right==160 && r.bottom==100);
    static uint16_t frame[160*100];
    assert(RedeHostPaint565(h,frame,160,100) && paints==1);
    assert(frame[10*160+20]==0xffffu);
    assert(RedeHostPaint565(h,frame,160,100) && paints==1);
    assert(PostMessageA(h,0x400,0,0));
    REDE_MSG m;
    assert(PeekMessageA(&m,h,0,0,0) && m.message==0x400);
    assert(PeekMessageA(&m,h,0x400,0x400,REDE_PM_REMOVE) && DispatchMessageA(&m)==9);
    assert(!PeekMessageA(&m,h,0,0,0) && user_messages==1);
    assert(RedeHostInput(h,REDE_WM_MOUSEMOVE,0,point(100,92)) && mouse_move==1);
    assert(RedeHostInput(h,REDE_WM_LBUTTONDOWN,1,point(20,18)));
    assert(RedeHostInput(h,REDE_WM_LBUTTONUP,0,point(140,90)) && commands==0);
    assert(RedeHostInput(h,REDE_WM_LBUTTONDOWN,1,point(20,18)));
    assert(RedeHostInput(h,REDE_WM_LBUTTONUP,0,point(20,18)) && commands==1);
    assert(RedeHostInput(h,REDE_WM_LBUTTONDOWN,1,point(20,73)));
    assert(RedeHostInput(h,REDE_WM_LBUTTONUP,0,point(20,73)) && commands==2);
    assert(SendMessageA(check,REDE_BM_GETCHECK,0,0)==1);
    assert(SetFocus(h)==check);
    assert(RedeHostInput(h,REDE_WM_KEYDOWN,'A',0) && key_down==1);
    assert(RedeHostInput(h,REDE_WM_KEYUP,'A',0) && key_up==1);
    assert(SetFocus(edit)==h);
    assert(RedeHostInput(h,REDE_WM_CHAR,'a',0));
    char text[8];
    assert(SendMessageA(edit,REDE_WM_GETTEXT,sizeof text,(REDE_LPARAM)(uintptr_t)text)==1);
    assert(!strcmp(text,"a"));
    assert(RedeHostPaint565(h,frame,160,100) && paints==2);
    assert(RedeHostInput(h,REDE_WM_CHAR,8,0));
    assert(SendMessageA(edit,REDE_WM_GETTEXTLENGTH,0,0)==0);
    assert(DestroyWindow(h) && destroyed==1 && !IsWindow(button) && !IsWindow(h));
    assert(!allocated);
    REDE_HWND after=CreateWindowExA(0,"Wnd357","Demo",0,0,0,160,100,0,0,0,0);
    assert(after && after!=h && !IsWindow(h));
    assert(DestroyWindow(after) && destroyed==2);
    controls358();
    puts("Project 358: button capture, edit selection, clipboard, SpinEdit, combo scrolling, menus and damage OK");
    puts("Project 357: HWND lifecycle, automatic control faces, keyboard, mouse, queue and PAINT OK");
    return 0;
}
