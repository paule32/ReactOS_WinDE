#include "amiga174.h"
static int clamp(int x,int a,int b){return x<a?a:x>b?b:x;}
void AmigaGeometry174(amiga174 *r){
 int x=r->x,y=r->y,w=r->w,h=r->h,dx=r->dx,dy=r->dy,e=r->edges;
 if(!e){x=clamp(x+dx,36-w+24,764-24);y=clamp(y+dy,36+23-16,564-24);}
 else {if(e&1){int right=x+w;x=clamp(x+dx,right-800,right-150);w=right-x;}if(e&2)w=clamp(w+dx,150,800);if(e&4){int bottom=y+h;y=clamp(y+dy,bottom-600,bottom-90);h=bottom-y;}if(e&8)h=clamp(h+dy,90,600);}
 r->x=x;r->y=y;r->w=w;r->h=h;
}

/* Stateful window manager: only this PE DLL processes interactive Workbench
 * input when the external supervisor is active. The native side consumes a
 * validated presentation snapshot and never writes user pages directly. */
typedef unsigned u32;
typedef amiga_window174 Win;
typedef struct {int pos,len,thumb,thumb_len,max,view;} Scroll;
typedef struct {int x,y,w,h,id;const char *name;} Icon;
#define W 800
#define H 600
#define WB_MARGIN 36
#define WB_LEFT WB_MARGIN
#define WB_RIGHT (W-WB_MARGIN)
#define WB_BOTTOM (H-WB_MARGIN)
#define WB_BAR 23
#define WB_MIN_W 150
#define WB_MIN_H 90
#define EDGE_L 1
#define EDGE_R 2
#define EDGE_T 4
#define EDGE_B 8
#define DRAG_NONE (-1)
#define DRAG_SCREEN (-2)
#define DRAG_SCROLL (-3)
#define WB_WINDOWS A174_WINDOWS
#define STEP 16
static Win win[WB_WINDOWS],drag_original;
static int order[WB_WINDOWS],front,mx,my,selection,drag,dragx,dragy,menu,hover,last_id,last_window,selected_window;
static int scroll_window,scroll_axis,scroll_grab,shell_slot,screen_top,resize_edges,shell_opened;
static u32 previous,last_click;
static amiga174 *wire;
#define shell_count (wire->count)
#define shell_len (wire->len)
#define shell_lines (wire->lines)
#define shell_input (wire->input)
#include "layout174.h"
static int inside(int x,int y,int l,int t,int w,int h){return x>=l&&y>=t&&x<l+w&&y<t+h;}
static int slen(const char*s){int n=0;while(s[n])n++;return n;}
static int screen_offset(void){return screen_top-WB_MARGIN;}
static void raise_window(int n){
 int i=0;while(i<WB_WINDOWS&&order[i]!=n)i++;
 if(i==WB_WINDOWS)return;
 for(;i<WB_WINDOWS-1;i++)order[i]=order[i+1];
 order[WB_WINDOWS-1]=n;front=n;
}
static void refocus(void){front=-1;for(int i=WB_WINDOWS-1;i>=0;i--)if(win[order[i]].open){front=order[i];break;}}
static void close_window(int n){if(n<0)return;win[n].open=0;if(n==shell_slot)shell_slot=-1;if(selected_window==n){selection=-1;selected_window=-1;}last_id=-1;refocus();}
static void defaults(void){
 for(int i=0;i<WB_WINDOWS;i++){win[i]=(Win){0};order[i]=i;}
 win[0]=(Win){66,90,478,200,1,1,0,0,-1};win[1]=(Win){228,310,420,193,1,7,0,0,-1};
 raise_window(0);raise_window(1);selection=-1;selected_window=-1;drag=DRAG_NONE;menu=-1;hover=-1;last_id=-1;last_window=-2;screen_top=WB_MARGIN;resize_edges=0;shell_slot=-1;
}
static const Icon *drawer_icons(int kind,u32 *count){
 *count=0;if(kind==1){*count=sizeof mainicons/sizeof *mainicons;return mainicons;}
 if(kind==7){*count=sizeof prefsicons/sizeof *prefsicons;return prefsicons;}return 0;
}
static int shell_cols(const Win*v){return clamp((v->w-39)/7,1,A174_INPUT+8);}
static int shell_wrap(int n,int cols){return n?(n+cols-1)/cols:1;}
static int shell_rows(const Win*v){int cols=shell_cols(v),n=0;for(int i=0;i<shell_count;i++)n+=shell_wrap(slen(shell_lines[i]),cols);return n+(8+shell_len)/cols+1;}
static void content_size(const Win *v,int *w,int *h){
 u32 count;const Icon *a=drawer_icons(v->kind,&count);*w=0;*h=0;
 for(u32 i=0;i<count;i++){int r=a[i].x-15+a[i].w+4,b=a[i].y-23+a[i].h+4;if(r>*w)*w=r;if(b>*h)*h=b;}
 if(v->kind==14){*w=230;*h=80;}
 else if(v->kind==15){*w=v->w-37;*h=shell_rows(v)*16+4;}
}
static int scroll_max(const Win *v,int axis){int w,h;content_size(v,&w,&h);int n=axis?h-(v->h-45):w-(v->w-37);return n>0?n:0;}
static void clamp_scroll(Win *v){v->sx=clamp(v->sx,0,scroll_max(v,0));v->sy=clamp(v->sy,0,scroll_max(v,1));}
static Scroll scroll_geometry(const Win *v,int axis){
 int y=v->y+screen_offset(),view=axis?v->h-45:v->w-37;
 int pos=axis?y+42:v->x+34,len=axis?v->h-84:v->w-75;
 int max=scroll_max(v,axis),off=axis?v->sy:v->sx;
 int thumb_len=max?clamp(len*view/(view+max),len<=8?len-1:8,len-1):len;
 int thumb=pos+(max?(len-thumb_len)*off/max:0);
 return (Scroll){pos,len,thumb,thumb_len,max,view};
}
static void open_icon(int id){
 if(id<0||id>14)return;
 if(id==6&&shell_slot>=0){raise_window(shell_slot);return;}
 int n=-1;if(id==1&&!win[0].open)n=0;else if(id==7&&!win[1].open)n=1;
 if(n<0)for(int i=0;i<WB_WINDOWS;i++)if(!win[i].open){n=i;break;}
 if(n<0)return;
 int d=(n%8)*22;
 if(id==1&&n==0)win[n]=(Win){66,90,478,200,1,1,0,0,-1};
 else if(id==7&&n==1)win[n]=(Win){228,310,420,193,1,7,0,0,-1};
 else if(id==6){win[n]=(Win){40,350,720,200,1,15,0,0,-1};shell_slot=n;shell_count=shell_len=0;shell_input[0]=0;wire->count=wire->len=0;wire->input[0]=0;shell_opened=1;}
 else win[n]=(Win){80+d,80+d,420,220,1,id,0,0,-1};
 raise_window(n);
}
static int hit_icons(const Icon *a,u32 count,int ox,int oy){for(u32 i=0;i<count;i++)if(inside(mx,my,a[i].x+ox,a[i].y+oy,a[i].w,a[i].h))return a[i].id;return -1;}
static int hit_window(void){if(my<screen_top+WB_BAR)return -1;for(int i=WB_WINDOWS-1;i>=0;i--){int n=order[i];Win *v=win+n;if(v->open&&inside(mx,my,v->x,v->y+screen_offset(),v->w,v->h))return n;}return -1;}
static int hit_icon(int n){
 if(my<screen_top+WB_BAR)return -1;
 if(n<0)return hit_icons(diskicons,2,0,screen_offset());
 Win *v=win+n;int y=v->y+screen_offset();
 if(!inside(mx,my,v->x+15,y+23,v->w-37,v->h-45))return -1;
 u32 count;const Icon *a=drawer_icons(v->kind,&count);return hit_icons(a,count,v->x-v->sx,y-v->sy);
}
static int scrollbar_press(int n){
 Win *v=win+n;int x=v->x,y=v->y+screen_offset(),axis;
 if(inside(mx,my,x+v->w-21,y+23,18,v->h-45))axis=1;
 else if(inside(mx,my,x+5,y+v->h-21,v->w-26,18))axis=0;else return 0;
 Scroll g=scroll_geometry(v,axis);int p=axis?my:mx,*off=axis?&v->sy:&v->sx;
 if(p<g.pos)*off-=STEP;else if(p>=g.pos+g.len)*off+=STEP;
 else if(p<g.thumb)*off-=g.view;else if(p>=g.thumb+g.thumb_len)*off+=g.view;
 else if(g.max&&g.len>g.thumb_len){drag=DRAG_SCROLL;scroll_window=n;scroll_axis=axis;scroll_grab=p-g.thumb;}
 clamp_scroll(v);last_id=-1;return 1;
}
static int scrollbar_drag(void){
 Win *v=win+scroll_window;Scroll g=scroll_geometry(v,scroll_axis);int range=g.len-g.thumb_len;
 if(range<=0)return 0;
 int p=clamp((scroll_axis?my:mx)-scroll_grab-g.pos,0,range),*off=scroll_axis?&v->sy:&v->sx;
 int next=(p*g.max+range/2)/range;if(next==*off)return 0;*off=next;return 1;
}
static int resize_hit(const Win *v){
 int x=mx-v->x,y=my-v->y-screen_offset(),e=0;
 if(x>=v->w-21&&y>=v->h-21)return EDGE_R|EDGE_B;
 if(x<4)e|=EDGE_L;else if(x>=v->w-4)e|=EDGE_R;
 if(y<3)e|=EDGE_T;else if(y>=v->h-4)e|=EDGE_B;
 return e;
}
static void start_window_drag(int n,int edges){drag=n;resize_edges=edges;dragx=mx;dragy=my-screen_offset();drag_original=win[n];last_id=-1;}
static int update_window_drag(void){
 Win *v=win+drag,o=drag_original;int dx=mx-dragx,dy=my-screen_offset()-dragy;
 wire->x=o.x;wire->y=o.y;wire->w=o.w;wire->h=o.h;wire->dx=dx;wire->dy=dy;wire->edges=resize_edges;AmigaGeometry174(wire);
 o.x=wire->x;o.y=wire->y;o.w=wire->w;o.h=wire->h;
 if(v->x==o.x&&v->y==o.y&&v->w==o.w&&v->h==o.h)return 0;
 *v=o;clamp_scroll(v);return 1;
}
static void command(int tab,int row){if(tab==0){if(row==0)open_icon(selection);else if(row==1)close_window(front);}else if(tab==1){if(row==0)open_icon(0);else if(row==1)open_icon(1);else close_window(front);}else if(tab==2){if(row==0)open_icon(14);else if(row==1)defaults();}}
static void mouse(int dx,int dy,u32 buttons,u32 ticks){
 int dirty=0,partial=0,dirty_slot=-1;
 mx=clamp(mx+clamp(dx,-W,W),WB_LEFT,WB_RIGHT-1);
 /* During screen dragging the pointer may pull the title back upward. */
 my=clamp(my+clamp(dy,-H,H),drag==DRAG_SCREEN?WB_MARGIN:screen_top,WB_BOTTOM-1);
 int wheel=(int)(signed char)(buttons>>8);buttons&=7;u32 press=buttons&~previous,release=previous&~buttons;
 /* Workbench 1.x right-button menu: hold, move over heading/item, release. */
 if(press&2){menu=0;hover=-1;drag=DRAG_NONE;dirty=1;}
 if(buttons&2){
  int tab=menu;if(my>=screen_top&&my<screen_top+22&&mx>=49&&mx<385)tab=(mx-49)/112;
  if(tab!=menu){menu=tab;dirty=1;}
  int row=-1;if(menu>=0&&inside(mx,my,49+menu*112,screen_top+24,158,60))row=(my-screen_top-24)/20;
  if(row!=hover){hover=row;dirty=1;}
 }
 if(release&2){if(menu>=0&&inside(mx,my,49+menu*112,screen_top+24,158,60))command(menu,(my-screen_top-24)/20);menu=hover=-1;dirty=1;}
 if(!(buttons&2)&&!(release&2)){
  if(press&1){
   if(my<screen_top+WB_BAR){drag=DRAG_SCREEN;dragy=my-screen_top;last_id=-1;}
   else{
    int n=hit_window(),id=hit_icon(n);
    if(n>=0){Win *v=win+n;int y=v->y+screen_offset(),e=resize_hit(v);raise_window(n);dirty=1;
     if(e){start_window_drag(n,e);id=-1;}
     else if(scrollbar_press(n)){id=-1;}
     else if(my<y+22){
      if(mx<v->x+22){close_window(n);}
      else if(mx>=v->x+v->w-42){for(int i=WB_WINDOWS-1;i>0;i--)order[i]=order[i-1];order[0]=n;refocus();last_id=-1;}
      else start_window_drag(n,0);
      id=-1;
     }
    }
    if(id>=0){selection=id;selected_window=n;if(n>=0)win[n].selected=id;if(id==6|| (id==last_id&&n==last_window&&(u32)(ticks-last_click)<=50)){open_icon(id);last_id=-1;}else{last_id=id;last_window=n;last_click=ticks;}dirty=1;}
    else if(n<0){selection=last_id=-1;selected_window=-1;dirty=1;}else if(drag==DRAG_NONE){last_id=-1;}
   }
  }
  if(((buttons|release)&1)&&drag==DRAG_SCREEN){int t=clamp(my-dragy,WB_MARGIN,WB_BOTTOM-WB_BAR);if(t!=screen_top){screen_top=t;dirty=1;}}
  else if(((buttons|release)&1)&&drag==DRAG_SCROLL)dirty|=scrollbar_drag();
  else if(((buttons|release)&1)&&drag>=0){dirty_slot=drag;partial=update_window_drag();}
  if(release&1){drag=DRAG_NONE;resize_edges=0;}
 }
 if(wheel&&drag==DRAG_NONE&&menu<0){int n=hit_window();if(n>=0){Win *v=win+n;int old=v->sy;v->sy=clamp(old-wheel*STEP,0,scroll_max(v,1));dirty|=old!=v->sy;}}
 my=clamp(my,screen_top,WB_BOTTOM-1);
 previous=buttons;wire->wm.dirty=dirty?1:partial?2:0;wire->wm.dirty_slot=dirty_slot;
}

static void snapshot(amiga174*r){
 for(int i=0;i<WB_WINDOWS;i++){r->wm.win[i]=win[i];r->wm.order[i]=order[i];}
 r->wm.front=front;r->wm.mx=mx;r->wm.my=my;r->wm.selection=selection;r->wm.drag=drag;r->wm.menu=menu;r->wm.hover=hover;r->wm.selected_window=selected_window;r->wm.screen_top=screen_top;r->wm.shell_slot=shell_slot;r->wm.shell_opened=shell_opened;
}
void AmigaWindowEvent174(amiga174*r){wire=r;shell_opened=0;r->wm.dirty=0;r->wm.dirty_slot=-1;
 if(r->op==A174_WM_INIT){defaults();mx=664;my=236;previous=0;last_click=0;r->wm.dirty=1;}
 else if(r->op==A174_MOUSE)mouse(r->dx,r->dy,r->flags,r->scan);
 else if(r->op==A174_KEY||r->op==A174_RESULT){if(r->close)close_window(shell_slot);else if(shell_slot>=0){Win*v=win+shell_slot;v->sx=0;v->sy=scroll_max(v,1);}r->wm.dirty=1;}
 snapshot(r);wire=0;
}
