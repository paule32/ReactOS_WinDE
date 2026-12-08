#ifndef AMIGA174_H
#define AMIGA174_H
#define A174_ROWS 32
#define A174_COLS 248
#define A174_INPUT 240
#define A174_INIT 1
#define A174_KEY 2
#define A174_RESULT 3
#define A174_GEOMETRY 4
#define A174_WM_INIT 5
#define A174_MOUSE 6
#define A174_WINDOWS 16
typedef struct {int x,y,w,h,open,kind,sx,sy,selected;} amiga_window174;
typedef struct {amiga_window174 win[A174_WINDOWS];int order[A174_WINDOWS];int front,mx,my,selection,drag,menu,hover,selected_window,screen_top,shell_slot;int dirty,dirty_slot,shell_opened;} amiga_wm174;
/* Kernel copies the wire to the user stack; no kernel pointers cross it. */
typedef struct {
 unsigned op,scan,ascii,flags;
 int count,len,close,clear;
 char lines[A174_ROWS][A174_COLS+1],input[A174_INPUT+1];
 char program[16],argument[256],output[512];
 unsigned success;
 int x,y,w,h,dx,dy,edges;
 amiga_wm174 wm;
} amiga174;
#ifdef _WIN32
#ifdef AMIGA_WDM_BUILD
#define AWDM __declspec(dllexport)
#else
#define AWDM __declspec(dllimport)
#endif
#else
#define AWDM
#endif
AWDM void AmigaGeometry174(amiga174 *r);
AWDM void AmigaWindowEvent174(amiga174 *r);
#endif
