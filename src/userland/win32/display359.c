#include "display359_wire.h"
#include "hosted359.h"
#include "display_panel350.h"
#include "../user32/messagebox.h"
#include "../user32/savefile362.h"
#include "../shell32/heap.h"
#include "../advapi32/advapi32.h"
#include "../../common/registry336.h"
#include "../../common/wallpaper361.h"
#define REDE_WALLPAPER_CODEC361
#include "codec247.h"

enum { BACKGROUND, SAVER, APPEARANCE, SETTINGS, ADVANCED, SAVE_PROMPT, MODE_TRIAL, SMALL_VIEW, PATTERN_VIEW361 };
enum { CLOSE=1, ABOUT=2, TABS=10, CHOICE, SPIN, PREVIEW, DEPTH, RESOLUTION, ADVANCE, BACK,
       ACTIVE=20, DIMENSIONS, MONITOR, POSITION, HARDWARE, STATUS, TRIAL_COUNTDOWN, RESTORE_DEFAULT,
       BROWSE361=111, PATTERN361, APPLY_WALL361, WALL_FIT361,
       PAT_BLACK361=124, PAT_WHITE361, PAT_INVERT361, PAT_CLEAR361,
       PAT_LOAD361, PAT_SAVE361, PAT_CANCEL361, PAT_USE361, ACTION=400 };
typedef struct { unsigned key; const char *label; int x,y; } display_button;

static const display_button advanced_buttons[]={
    {'P',"Prev. monitor",190,60},{'N',"Next monitor",296,60},
    {'T',"Make primary",190,89},{'M',"Driver mode",296,89},
    {'A',"X -100",190,118},{'D',"X +100",296,118},
    {'I',"Y -100",190,147},{'K',"Y +100",296,147},
    {'F',"Defaults",190,176},{'R',"Reload",296,176}
};
static const char *const pages[]={"Background","Screen Saver","Appearance","Settings"};
static const char *const choices[][3]={
    {0,0,0},
    {"Off","Orbit","Pulse"},
    {"Slate","Ocean","Copper"}
};
static const char *const depth_names[]={"High Color (16 bit)","True Color (24 bit)","True Color (32 bit)"};
static const unsigned depths[]={16,24,32};
static const REDE_RECT preview_area={24,65,171,199};

static hosted359 host={.width=DISPLAY359_WIDTH,.height=DISPLAY359_HEIGHT};
static uint16_t frame[800*600];
static REDE_HWND dialog,tabs,status;
static REDE_HMENU display_menu361;
static unsigned wallpaper_modal361;
static struct { REDE_HWND w; unsigned id; } children[28];
static unsigned child_count,slot359,resolution_count;
static unsigned page=SETTINGS,view=~0u,pick[3],advanced,wait_minutes=1;
static unsigned playing,phase,ticks,preview_started;
static int build_failed;

static void append(char *dst,unsigned capacity,const char *src)
{
    unsigned i=0;
    while (i<capacity && dst[i]) ++i;
    while (i+1<capacity && *src) dst[i++]=*src++;
    if (i<capacity) dst[i]=0;
}
static void number(char *out,unsigned cap,uint32_t value)
{
    char reversed[10], text[11];
    unsigned n=0;
    do { reversed[n++]=(char)('0'+value%10); value/=10; } while (value);
    for (unsigned i=0;i<n;++i) text[i]=reversed[n-i-1];
    text[n]=0;
    append(out,cap,text);
}
static void signed_number(char *out,unsigned cap,int32_t value)
{
    if (value<0) append(out,cap,"-");
    number(out,cap,value<0?0u-(uint32_t)value:(uint32_t)value);
}

static REDE_HWND control(unsigned id)
{
    for (unsigned i=0;i<child_count;++i)
        if (children[i].id==id) return children[i].w;
    return 0;
}
static REDE_HWND child(const char *class_name,const char *text,unsigned id,unsigned style,
                       int x,int y,int w,int h)
{
    if (child_count>=sizeof children/sizeof children[0]) { build_failed=1; return 0; }
    REDE_HWND ctl=CreateWindow(class_name,text,REDE_WS_CHILD|REDE_WS_VISIBLE|style,x,y,w,h,dialog,id,0,0);
    if (!ctl) { build_failed=1; return 0; }
    children[child_count].w=ctl;
    children[child_count++].id=id;
    return ctl;
}
static void button(unsigned id,const char *text,int x,int y,int w,int h)
{
    child("BUTTON",text,id,0,x,y,w,h);
}
static void label(unsigned id,const char *text,int x,int y,int w,int h)
{
    child("STATIC",text,id,0,x,y,w,h);
}
static void group(unsigned id,const char *text,int x,int y,int w,int h)
{
    child("BUTTON",text,id,REDE_BS_GROUPBOX,x,y,w,h);
}
static void set_text(REDE_HWND h,const char *text)
{
    if (h) SendMessageA(h,REDE_WM_SETTEXT,0,(REDE_LPARAM)(uintptr_t)text);
}
static void send_text(REDE_HWND h,unsigned msg,const char *text)
{
    if (SendMessageA(h,msg,0,(REDE_LPARAM)(uintptr_t)text)<0) build_failed=1;
}
#include "file_picker361.h"
#include "wallpaper361.inc"

static void save_wait(void)
{
    REDE_HWND spin=control(SPIN);
    if (!spin) return;
    int bad;
    unsigned value=(unsigned)SendMessageA(spin,REDE_UDM_GETPOS32,0,(REDE_LPARAM)(uintptr_t)&bad);
    if (!bad && value>=1 && value<=30) wait_minutes=value;
}
static void change_page(unsigned next)
{
    if (next>=4 || next==page || owned351 || confirm350) return;
    save_wait();
    page=next;
    advanced=playing=0;
}

static void make_page(unsigned next)
{
    while (child_count) DestroyWindow(children[--child_count].w);
    view=next;
    const int modal=next==PATTERN_VIEW361 || next==MODE_TRIAL;
    EnableWindow(tabs,!modal && next!=SAVE_PROMPT && next!=SMALL_VIEW);
    ShowWindow(tabs,modal?REDE_SW_HIDE:REDE_SW_SHOW);
    SetMenu(dialog,modal?0:display_menu361);
    if (next==PATTERN_VIEW361) {
        pattern_controls361();
    } else if (next==BACKGROUND) {
        background_controls361();
    } else if (next==SMALL_VIEW) {
        label(100,"Enlarge this window to use Display Settings.",10,49,390,18);
    } else {
        if (next<=APPEARANCE) {
            group(101,next==APPEARANCE?"Color scheme":"Animation",
                  186,56,214,next==SAVER?152:86);
            REDE_HWND list=child("LISTBOX","",CHOICE,0,190,73,206,50);
            for (unsigned i=0;i<3;++i) send_text(list,REDE_LB_ADDSTRING,choices[next][i]);
            if (next==SAVER) {
                button(PREVIEW,"Start preview",190,137,206,23);
                label(102,"Idle delay draft (minutes)",190,165,155,20);
                REDE_HWND spin=child("SpinEdit","",SPIN,0,340,167,56,0);
                SendMessageA(spin,REDE_UDM_SETRANGE32,1,30);
                SendMessageA(spin,REDE_UDM_SETPOS32,0,wait_minutes);
            }
            button(CLOSE,"Close",311,344,97,24);
        } else if (next==SETTINGS) {
            child("STATIC","",MONITOR,REDE_SS_CENTER,18,44,392,17);
            group(101,"Color depth",20,207,174,70);
            group(102,"Resolution",205,207,194,70);
            REDE_HWND combo=child("COMBOBOX","",DEPTH,0,27,227,161,22);
            for (unsigned i=0;i<3;++i) send_text(combo,REDE_CB_ADDSTRING,depth_names[i]);
            child("msctls_trackbar32","",RESOLUTION,0,227,229,153,23);
            resolution_count=0;
            label(DIMENSIONS,"",229,253,151,18);
            label(ACTIVE,"",25,293,240,23);
            button(ADVANCE,"Advanced...",276,293,119,27);
            button(ACTION+'V',"Test mode",8,344,103,23);
            button(RESTORE_DEFAULT,"Standard wiederherstellen",116,344,164,23);
            button(CLOSE,"Close",281,344,48,23);
            button(ACTION+'S',"Apply",333,344,75,23);
        } else if (next==ADVANCED) {
            for (unsigned i=0;i<sizeof advanced_buttons/sizeof advanced_buttons[0];++i) {
                const display_button *b=&advanced_buttons[i];
                button(ACTION+b->key,b->label,b->x,b->y,100,23);
            }
            label(MONITOR,"",25,146,153,16);
            label(DIMENSIONS,"",25,164,153,16);
            label(POSITION,"",25,182,153,16);
            label(ACTIVE,"",25,211,367,17);
            label(HARDWARE,"",25,230,367,17);
            button(BACK,"Back",311,344,97,23);
        } else if (next==MODE_TRIAL) {
            group(101,"Confirm display mode",22,94,384,145);
            label(ACTIVE,"",36,119,355,20);
            label(TRIAL_COUNTDOWN,"",36,148,355,18);
            label(102,"Choose Reset to revert or Apply to keep this mode.",36,169,355,19);
            button(ACTION+27,"Reset",104,201,100,24);
            button(ACTION+13,"Apply",224,201,100,24);
            SetFocus(control(ACTION+27));
        } else {
            label(101,"Save this display preference?",32,90,365,22);
            button(ACTION+13,"Save",190,344,100,24);
            button(ACTION+27,"Cancel",296,344,100,24);
        }
    }
    InvalidateRect(dialog,0,1);
}

static void show_about(void)
{
    RedeHostInput(dialog,REDE_WM_CANCELMODE,0,0);
    MessageBoxA(slot359,"Use the tabs to preview backgrounds, screen savers and colors. "
                "Settings changes the draft resolution and color depth. Advanced opens monitor and driver options.",
                "About Display Settings",MB_OK|MB_ICONINFORMATION);
}

static void refresh(void)
{
    unsigned target=owned351 ? MODE_TRIAL :
        host.width<420 || host.height<DISPLAY359_HEIGHT ? SMALL_VIEW :
        confirm350 ? SAVE_PROMPT : wallpaper_modal361 ? wallpaper_modal361 :
        advanced ? ADVANCED : page;
    if (target!=view) make_page(target);
    if (build_failed) return;
    SendMessageA(tabs,REDE_TCM_SETCURSEL,page,0);
    if (view==SAVER || view==APPEARANCE) {
        SendMessageA(control(CHOICE),REDE_LB_SETCURSEL,pick[view],0);
        if (view==SAVER) {
            EnableWindow(control(PREVIEW),pick[SAVER]!=0);
            set_text(control(PREVIEW),playing?"Stop preview":"Start preview");
        }
    }
    if (view==SETTINGS || view==ADVANCED || view==MODE_TRIAL) {
        const video351_catalog *catalog=&capabilities351.catalog;
        char line[64]="Active: unavailable";
        if (v351_catalog_valid(catalog)) {
            const video351_mode *active=&catalog->modes[catalog->active];
            line[8]=0;
            append(line,sizeof line,catalog->backend==V351_BIOS?"BIOS ":"Driver ");
            number(line,sizeof line,active->width);
            append(line,sizeof line," x ");
            number(line,sizeof line,active->height);
            append(line,sizeof line," / ");
            number(line,sizeof line,active->bpp);
            append(line,sizeof line," bit");
        }
        set_text(control(ACTIVE),line);
    }
    if (view==SETTINGS || view==ADVANCED) {
        const vm293_monitor *m=&draft350.monitors[monitor350];
        char size[32]="";
        number(size,sizeof size,m->width);
        append(size,sizeof size," x ");
        number(size,sizeof size,m->height);
        append(size,sizeof size," pixels");
        set_text(control(DIMENSIONS),size);
        if (view==SETTINGS) {
            unsigned i=0;
            while (i+1<3 && depths[i]!=draft350.bpp) ++i;
            REDE_HWND depth=control(DEPTH);
            SendMessageA(depth,REDE_CB_SETCURSEL,i,0);
            const video351_catalog *catalog=&capabilities351.catalog;
            int other_depth=!(catalog->flags&V351_SWITCH);
            for (unsigned j=0;j<catalog->count && !other_depth;++j)
                other_depth=catalog->modes[j].bpp!=draft350.bpp;
            EnableWindow(depth,other_depth);
            set_text(control(MONITOR),catalog->monitor_name[0]?catalog->monitor_name:"Standard Monitor");
            REDE_HWND slider=control(RESOLUTION);
            unsigned mode=display355_mode_index(m),count=D355_MODE_COUNT;
            if (catalog->flags&V351_SWITCH) {
                count=catalog->count;
                mode=display351_match();
                if (mode>=count) mode=catalog->active;
            }
            if (count!=resolution_count) {
                SendMessageA(slider,REDE_TBM_SETRANGEMAX,1,count-1);
                resolution_count=count;
            }
            SendMessageA(slider,REDE_TBM_SETPOS,1,mode<count?(int)mode:0);
        } else {
            char mon[32]="Monitor ",pos[32]="X ",pci[55]="PCI displays: ";
            number(mon,sizeof mon,monitor350+1);
            append(mon,sizeof mon," / ");
            number(mon,sizeof mon,draft350.count);
            if (m->flags) append(mon,sizeof mon," (primary)");
            signed_number(pos,sizeof pos,m->x);
            append(pos,sizeof pos,"  Y ");
            signed_number(pos,sizeof pos,m->y);
            number(pci,sizeof pci,pci_display350);
            if (pci_partial350) append(pci,sizeof pci,"+");
            if (pci_display350) {
                unsigned n=0;
                append(pci,sizeof pci,"  ");
                while (pci[n]) ++n;
                dev295_hex(pci+n,pci_ids350&65535,4);
                pci[n+4]=':';
                dev295_hex(pci+n+5,pci_ids350>>16,4);
                pci[n+9]=0;
            }
            set_text(control(MONITOR),mon);
            set_text(control(POSITION),pos);
            set_text(control(HARDWARE),pci);
        }
    }
    if (view==MODE_TRIAL) {
        char countdown[64]="Previous mode will be restored in ";
        unsigned remaining=(capabilities351.remaining+V351_TICKS_PER_SECOND-1)/V351_TICKS_PER_SECOND;
        number(countdown,sizeof countdown,remaining);
        append(countdown,sizeof countdown,remaining==1?" second.":" seconds.");
        set_text(control(TRIAL_COUNTDOWN),countdown);
    }
    set_text(status,view==MODE_TRIAL?"":confirm350?"Save this display preference?":
        view==BACKGROUND || view==PATTERN_VIEW361?wallpaper_note361:
        view==APPEARANCE?"Color scheme preview":
        view==SAVER?"Screen saver preview (automatic activation unavailable)":status350?status350:"Ready");
}

/* Paint only the artwork the application owns. USER32 renders the page
 * frame, text, controls and popups into the same clipped back buffer. */
static void fill(GDIHANDLE dc,int x,int y,int w,int h,GDICOLOR color)
{
    GDIHANDLE brush=CreateSolidBrush(color);
    if (!brush) return;
    GDIHANDLE previous=SelectObject(dc,brush);
    if (previous) {
        PatBlt(dc,x,y,w,h,GDI_PATCOPY);
        SelectObject(dc,previous);
    }
    DeleteObject(brush);
}
static void paint_preview(GDIHANDLE dc,int x,int y,int w,int h)
{
    const GDICOLOR border=GDI_RGB(109,115,128), silver=GDI_RGB(190,195,205);
    fill(dc,x,y,w,h,border);
    fill(dc,x+2,y+2,w-4,h-4,silver);
    fill(dc,x+6,y+6,w-12,h-12,GDI_RGB(22,28,40));
    fill(dc,x+w/2-19,y+h,38,7,border);
    fill(dc,x+w/2-35,y+h+7,70,7,silver);
    x+=9; y+=9; w-=18; h-=18;
    static const GDICOLOR scheme[]={GDI_RGB(144,121,156),GDI_RGB(0,177,200),GDI_RGB(228,111,125)};
    if (view==BACKGROUND && applied_mode361) {
        unsigned dw=800,dh=600;
        if (v351_catalog_valid(&capabilities351.catalog)) {
            const video351_mode *active=&capabilities351.catalog.modes[capabilities351.catalog.active];
            dw=active->width; dh=active->height;
        }
        unsigned mode=applied_mode361, sw=applied_w361, sh=applied_h361;
        wallpaper361_area area=wallpaper361_bounds(mode,sw,sh,dw,dh);
        const uint16_t *pixels=mode==WALL361_TILE?applied_tile361:applied_pixels361;
        fill(dc,x,y,w,h,GDI_RGB(0,128,128));
        for (int j=0;j<h;++j) {
            unsigned dy=(unsigned)j*dh/(unsigned)h;
            if (dy<area.top || dy>=area.top+area.height) continue;
            unsigned sy=wallpaper361_sample(mode,dy-area.top,sh,sw,dh,dw);
            for (int i=0;i<w;++i) {
                unsigned dx=(unsigned)i*dw/(unsigned)w;
                if (dx<area.left || dx>=area.left+area.width) continue;
                unsigned sx=wallpaper361_sample(mode,dx-area.left,sw,sh,dw,dh);
                uint16_t rgb=pixels[sy*sw+sx];
                SetPixel(dc,x+i,y+j,GDI_RGB(((rgb>>11)&31u)*255/31,
                                          ((rgb>>5)&63u)*255/63,(rgb&31u)*255/31));
            }
        }
    } else if (view==APPEARANCE) {
        fill(dc,x,y,w,h,scheme[pick[view]]);
        fill(dc,x+11,y+10,w-22,h-20,silver);
        fill(dc,x+11,y+10,w-22,10,GDI_RGB(0,0,128));
        fill(dc,x+18,y+28,w/2,2,border);
        fill(dc,x+18,y+35,w/2+6,2,border);
    } else if (view==SAVER) {
        fill(dc,x,y,w,h,GDI_RGB(8,12,23));
        if (playing && pick[SAVER]) {
            int dx=(int)phase*15;
            fill(dc,x+11+dx,y+24,18,18,GDI_RGB(82,182,219));
            fill(dc,x+31+dx,y+50,12,12,pick[SAVER]==1?GDI_RGB(195,222,102):GDI_RGB(252,149,58));
        }
    } else {
        fill(dc,x,y,w,h,GDI_RGB(25,92,111));
        fill(dc,x+w/4,y+h/5,w/2,h/2,GDI_RGB(217,222,236));
        fill(dc,x+w/4,y+h/5,w/2,8,GDI_RGB(0,0,128));
        fill(dc,x+3,y+h-10,w-6,7,silver);
    }
}
static void paint_dialog(REDE_HWND h)
{
    REDE_PAINTSTRUCT ps;
    GDIHANDLE dc=BeginPaint(h,&ps);
    if (!dc) return;
    REDE_RECT r=ps.rect;
    fill(dc,r.left,r.top,r.right-r.left,r.bottom-r.top,GDI_RGB(210,214,220));
    if ((view==SAVER || view==APPEARANCE) && r.left<preview_area.right && r.right>preview_area.left &&
        r.top<preview_area.bottom && r.bottom>preview_area.top)
        paint_preview(dc,24,65,146,117);
    if ((view==BACKGROUND || view==SETTINGS) &&
        r.left<monitor361.right && r.right>monitor361.left &&
        r.top<monitor361.bottom && r.bottom>monitor361.top)
        paint_preview(dc,120,61,189,122);
    if (view==PATTERN_VIEW361 && r.left<grid361.right && r.right>grid361.left &&
        r.top<grid361.bottom && r.bottom>grid361.top) {
        fill(dc,grid361.left,grid361.top,193,193,GDI_RGB(105,111,118));
        GDIHANDLE brushes[]={CreateSolidBrush(GDI_RGB(0,0,0)),CreateSolidBrush(GDI_RGB(255,255,255))};
        if (brushes[0] && brushes[1]) {
            GDIHANDLE old=SelectObject(dc,brushes[0]);
            for (int row=0;row<WALL361_PATTERN;++row)
                for (int col=0;col<WALL361_PATTERN;++col) {
                    int x=grid361.left+12*col, y=grid361.top+12*row;
                    if (x>=r.right || x+12<=r.left || y>=r.bottom || y+12<=r.top) continue;
                    SelectObject(dc,brushes[edit_pattern361[row*WALL361_PATTERN+col]]);
                    PatBlt(dc,x+1,y+1,11,11,GDI_PATCOPY);
                }
            SelectObject(dc,old);
        }
        if (brushes[0]) DeleteObject(brushes[0]);
        if (brushes[1]) DeleteObject(brushes[1]);
    }
    if (view==SETTINGS) {
        if (r.left<188 && r.right>28 && r.top<272 && r.bottom>256) {
            static const GDICOLOR spectrum[]={
                GDI_RGB(55,0,128),GDI_RGB(0,0,255),GDI_RGB(0,144,255),GDI_RGB(0,255,255),
                GDI_RGB(0,255,0),GDI_RGB(134,255,134),GDI_RGB(255,255,0),GDI_RGB(255,171,0),
                GDI_RGB(255,0,0),GDI_RGB(255,0,255),GDI_RGB(187,0,246),GDI_RGB(85,8,194)
            };
            for (unsigned i=0;i<sizeof spectrum/sizeof spectrum[0];++i)
                fill(dc,28+(int)i*13,256,13,15,spectrum[i]);
        }
    }
    if (view==ADVANCED && r.left<175 && r.right>24 && r.top<140 && r.bottom>59)
        paint_preview(dc,24,59,146,67);
    EndPaint(h,&ps);
}

static REDE_LPARAM REDE_GDI_CALL display_proc(REDE_HWND h,uint32_t msg,REDE_WPARAM a,REDE_LPARAM b)
{
    switch(msg) {
    case REDE_WM_PAINT: paint_dialog(h); return 0;
    case REDE_WM_DESTROY:
        if (view==PATTERN_VIEW361) SetMenu(h,display_menu361);
        free_pixels361(&staged_pixels361);
        free_pixels361(&applied_pixels361);
        return 0;
    case REDE_WM_SIZE: {
        REDE_RECT bar={0,0,(int32_t)(uint16_t)b,19};
        RedeSetMenuBarRect(h,&bar);
        InvalidateRect(h,0,1);
        return 0;
    }
    case REDE_WM_HSCROLL:
        if ((REDE_HWND)b==control(RESOLUTION) && view==SETTINGS) {
            unsigned index=(unsigned)a>>16;
            int changed=capabilities351.catalog.flags&V351_SWITCH?
                display351_draft(index):display355_set_mode(&draft350,monitor350,index);
            status350=changed?"Resolution exceeds the layout limits":"Resolution draft updated";
        }
        return 0;
    case REDE_WM_COMMAND: {
        unsigned id=(unsigned)a&65535u;
        if (view==MODE_TRIAL) {
            if (id==ACTION+13 || id==ACTION+27) display350_command(id-ACTION);
        } else if (view==PATTERN_VIEW361) pattern_command361(id);
        else if (id==BROWSE361 && view==BACKGROUND) open_picker361(PICK_IMAGE361);
        else if (id==PATTERN361 && view==BACKGROUND) {
            for (unsigned i=0;i<sizeof pattern361;++i)
                edit_pattern361[i]=pattern_ready361?pattern361[i]:1;
            brush_white361=pattern_drag361=0;
            wallpaper_note361="Left click paints. Right click paints white.";
            wallpaper_modal361=PATTERN_VIEW361;
        } else if (id==APPLY_WALL361 && view==BACKGROUND) apply_wallpaper361();
        else if (id==WALL_FIT361 && view==BACKGROUND) {
            unsigned fit=(unsigned)SendMessageA(control(id),REDE_CB_GETCURSEL,0,0);
            if (fit<=2) wallpaper_mode361=fit;
        } else if (id==CHOICE && view==BACKGROUND) {
            unsigned choice=(unsigned)SendMessageA(control(id),REDE_LB_GETCURSEL,0,0);
            if (choice==1 && !pattern_ready361) {
                SendMessageA(control(id),REDE_LB_SETCURSEL,wallpaper_choice361,0);
            } else if (choice<wallpaper_count361+2) wallpaper_choice361=choice;
        } else if (id==CLOSE) SendMessageA(h,REDE_WM_CLOSE,0,0);
        else if (id==ABOUT) show_about();
        else if (id==TABS) change_page((unsigned)SendMessageA(tabs,REDE_TCM_GETCURSEL,0,0));
        else if (id==CHOICE && view<=APPEARANCE) {
            unsigned selection=(unsigned)SendMessageA((REDE_HWND)b,REDE_LB_GETCURSEL,0,0);
            if (selection<3 && selection!=pick[view]) {
                pick[view]=selection;
                playing=phase=0;
                InvalidateRect(dialog,&preview_area,1);
            }
        } else if (id==SPIN) save_wait();
        else if (id==PREVIEW && view==SAVER && pick[SAVER]) {
            save_wait();
            playing=!playing;
            preview_started=ticks;
            phase=0;
            InvalidateRect(dialog,&preview_area,1);
        } else if (id==DEPTH && view==SETTINGS) {
            unsigned choice=(unsigned)SendMessageA((REDE_HWND)b,REDE_CB_GETCURSEL,0,0);
            if (choice<3) { draft350.bpp=depths[choice]; status350="Color depth draft updated"; }
        } else if (id==RESTORE_DEFAULT && view==SETTINGS) display351_restore_default();
        else if (id==ADVANCE) advanced=1;
        else if (id==BACK) advanced=0;
        else if (id>=ACTION) display350_command(id-ACTION);
        return 0;
    }
    }
    return DefWindowProcA(h,msg,a,b);
}

static int initialize(const dev295_snapshot *pci)
{
    static int registered;
    if (!registered) {
        REDE_WNDCLASSA wc={.procedure=display_proc,.name="RedeDisplaySettings"};
        if (!RegisterClassA(&wc)) return 0;
        registered=1;
    }
    REDE_HMENU menu=CreateMenu(), file=CreatePopupMenu(), help=CreatePopupMenu();
    if (!menu || !file || !help ||
        !AppendMenuA(file,0,CLOSE,"Close\tAlt + F4") || !AppendMenuA(help,0,ABOUT,"About\tF1") ||
        !AppendMenuA(menu,REDE_MF_POPUP,file,"File") || !AppendMenuA(menu,REDE_MF_POPUP,help,"Help")) {
        DestroyMenu(menu); DestroyMenu(file); DestroyMenu(help);
        return 0;
    }
    host=(hosted359){.width=DISPLAY359_WIDTH,.height=DISPLAY359_HEIGHT};
    dialog=CreateWindow("RedeDisplaySettings","Display Settings",REDE_WS_VISIBLE,
                        0,0,host.width-8,host.height-28,0,menu,0,0);
    if (!dialog) { DestroyMenu(menu); return 0; }
    display_menu361=menu;
    tabs=CreateWindow("SysTabControl32","",REDE_WS_VISIBLE|REDE_WS_CHILD|REDE_TCS_PANE,
                      8,19,400,317,dialog,TABS,0,0);
    status=CreateWindow("STATIC","",REDE_WS_VISIBLE|REDE_WS_CHILD|REDE_SS_SUNKEN,
                        5,373,422,19,dialog,STATUS,0,0);
    if (!tabs || !status) return 0;
    for (unsigned i=0;i<4;++i) {
        REDE_TCITEMA item={.mask=REDE_TCIF_TEXT,.text=pages[i]};
        if (SendMessageA(tabs,REDE_TCM_INSERTITEMA,i,(REDE_LPARAM)(uintptr_t)&item)<0) return 0;
    }
    SetFocus(tabs);
    pci_display350=pci_ids350=0;
    pci_partial350=pci->truncated || pci->count>64;
    for (unsigned i=0;i<pci->count && i<64;++i) {
        if ((pci->rows[i].cls>>24)!=3) continue;
        if (!pci_display350++) pci_ids350=pci->rows[i].ids;
    }
    page=SETTINGS; view=~0u; child_count=0; build_failed=0;
    pick[0]=pick[1]=pick[2]=advanced=playing=phase=owned351=0;
    wait_minutes=1;
    wallpaper_count361=wallpaper_choice361=wallpaper_mode361=staged_choice361=0;
    applied_mode361=applied_choice361=applied_w361=applied_h361=0;
    wallpaper_modal361=pattern_ready361=wallpaper_changed361=0;
    picker_mode361=PICK_NONE361;
    wallpaper_note361="Choose a wallpaper or create a pattern.";
    wallpaper_load336();
    display350_load();
    display351_poll();
    if (capabilities351.catalog.flags&V351_SWITCH)
        (void)display351_draft(capabilities351.catalog.active);
    if (capabilities351.last==V351_RESTORED || capabilities351.last==V351_SAVED_MODE_UNAVAILABLE)
        status350=display351_status(capabilities351.last);
    return 1;
}

static void display_key(const panel159_wire *p)
{
    unsigned scan=p->b&127u,key=p->a;
    if (owned351) {
        if (p->b&256u) return;
        if (scan==1) display350_command(27);
        else if (scan==0x1c || key==13) display350_command(RedeGetFocus()==control(ACTION+13)?13:27);
        else if (scan==0x0f || scan==0x4b || scan==0x4d)
            SetFocus(control(RedeGetFocus()==control(ACTION+13)?ACTION+27:ACTION+13));
        else if (key==' ') hosted_key359(&host,dialog,p);
        return;
    }
    if (p->b&256u) { hosted_key359(&host,dialog,p); return; }
    if (scan==0x3b) { show_about(); return; }
    if (RedeHostPopupActive(dialog)) { hosted_key359(&host,dialog,p); return; }
    if (view==PATTERN_VIEW361) {
        if (scan==1) pattern_command361(PAT_CANCEL361);
        else hosted_key359(&host,dialog,p);
        return;
    }
    if (confirm350) {
        if (scan==1 || scan==0x1c || key) display350_command(scan==0x1c?13:scan==1?27:key);
        return;
    }
    if (key>='1' && key<='4') {
        /* Digits still go to the idle-delay editor when it has focus. */
        if (!control(SPIN) || RedeGetFocus()!=control(SPIN)) { change_page(key-'1'); return; }
    }
    if (key==9 || scan==0x0f) { change_page((page+1)&3u); return; }
    if (key==' ') {
        REDE_HWND current=RedeGetFocus();
        if (view==SETTINGS && (current==tabs || current==dialog || current==control(DEPTH))) {
            REDE_HWND combo=control(DEPTH);
            SetFocus(combo);
            SendMessageA(combo,REDE_CB_SHOWDROPDOWN,1,0);
            return;
        }
        if (view==SAVER && pick[SAVER] &&
            (current==tabs || current==dialog || current==control(CHOICE))) {
            SendMessageA(dialog,REDE_WM_COMMAND,PREVIEW,(REDE_LPARAM)control(PREVIEW));
            return;
        }
    }
    if (key==27 || scan==1) {
        if (advanced) { advanced=0; return; }
        if (playing) { playing=0; InvalidateRect(dialog,&preview_area,1); return; }
    }
    if (key==13 && control(SPIN) && RedeGetFocus()==control(SPIN)) {
        save_wait();
        SendMessageA(control(SPIN),REDE_UDM_SETPOS32,0,wait_minutes);
        return;
    }
    if (key>='a' && key<='z') key-='a'-'A';
    for (const char *shortcut="RMVSUFNPWBTADIK";key && *shortcut;++shortcut) {
        if (key!=(unsigned char)*shortcut || (control(SPIN) && RedeGetFocus()==control(SPIN))) continue;
        change_page(SETTINGS);
        display350_command(key);
        return;
    }
    hosted_key359(&host,dialog,p);
}

uint32_t panel_entry159(panel159_wire *p)
{
    if (!p || p->version!=PANEL159_ABI || p->kind!=DISPLAY359) return 1;
    if (p->op==7) {
        frame565_release(&host.expanded);
        if (IsWindow(dialog)) DestroyWindow(dialog);
        return 0;
    }
    display359_packet *packet=(display359_packet *)p;
    slot359=p->slot;
    ticks=packet->input.ticks;
    if (p->op==0) {
        if (!initialize(&packet->input.pci)) return 1;
    } else if (p->op==1) {
        if (!hosted_size359(&host,p->a,p->b)) return 1;
    } else if (p->op==MDI_DOWN && p->a==UINT32_MAX && !p->b) {
        SendMessageA(dialog,REDE_WM_CLOSE,0,0);
    } else if (p->op==MDI_KEY) {
        display_key(p);
    } else if (p->op==MDI_WHEEL && p->b==REDE_FILE_DIALOG_EVENT) {
        file_dialog_result363();
    } else if (p->op==MDI_WHEEL && p->b==DISPLAY359_SERVICE) {
        if (owned351) display351_poll();
        if (playing) {
            unsigned next=((ticks-preview_started)/20)&3u;
            if (next!=phase) { phase=next; InvalidateRect(dialog,&preview_area,1); }
        }
    } else if (!pattern_pointer361(p)) {
        hosted_pointer359(&host,dialog,p);
    }
    if (IsWindow(dialog)) {
        refresh();
        if (build_failed) return 1;
    }
    p->help=(playing || owned351)?2u:0u;
    unsigned result=hosted_present359(&host,dialog,&packet->view,frame);
    if (!result && wallpaper_changed361 && p->mode==0) p->mode=4;
    wallpaper_changed361=0;
    return result;
}
