#include "retro30.h"
#if defined(REDE_FREESTANDING)
_Static_assert(sizeof(void *) == 4, "Retro kernel requires 32-bit pointers");
#if !defined(__i386__)
#error Retro kernel requires the i386 target
#endif
#endif
#define W 800
#define H 600
#define RGB(r,g,b) ((u16)(((r)>>3)<<11|((g)>>2)<<5|((b)>>3)))
#define BLUE RGB(0,86,173)
#define WHITE 0xffffu
#define BLACK 0u
#define ORANGE RGB(255,136,0)
#define GRAY RGB(170,170,170)
#define C64_BORDER RGB(87,87,255)
#define C64_BG RGB(0,0,168)
#define C64_FG RGB(87,255,255)
/* 40 columns * 25 rows, 2x nearest-neighbour scaling. Both ROM banks
 * are traversed in order, repeating after 512 glyphs (no PETSCII remap). */
void retro_c64_draw(const u8 *rom,u16 *surface){
 for(u32 i=0;i<W*H;i++)surface[i]=C64_BORDER;
 for(u32 cell=0;cell<1000;cell++){
  u32 x=80+(cell%40)*16,y=100+(cell/40)*16;
  const u8 *glyph=rom+(cell&511u)*8;
  for(u32 gy=0;gy<8;gy++)for(u32 gx=0;gx<8;gx++){
   u16 color=(glyph[gy]&(0x80u>>gx))?C64_FG:C64_BG;
   u16 *p=surface+(y+gy*2)*W+x+gx*2;
   p[0]=p[1]=p[W]=p[W+1]=color;
  }
 }
}
/* Workbench owns its background surface only while boot target 4 is active.
 * UI changes redraw this RAM surface once; motion restores only the old
 * cursor rectangle and draws the new cursor. Hardware pitch may exceed W*2. */
typedef struct {int x,y,w,h,open,kind;} Win;
typedef struct {int x,y,w,h,id;const char *name;} Icon;
static u16 *scene;static volatile u16 *screen;static u32 stride;
static const u8 *font_chars,*font_rows;
static Win win[2];static int front,mx,my,selection,drag,dragx,dragy,menu,hover,last_id;
static u32 previous,last_click;
static char memory_text[32];
static const char *const names[]={"RAM DISK","Workbench1.3","Utilities","System","Expansion","Empty","Shell","Prefs","Trashcan","Preferences","CopyPrefs","Pointer","Printer","Serial","About"};
static const Icon diskicons[]={{678,68,110,62,0,"RAM DISK"},{670,127,126,60,1,"Workbench1.3"}};
static const Icon mainicons[]={{32,26,92,57,2,"Utilities"},{140,26,92,57,3,"System"},{246,26,96,57,4,"Expansion"},{354,26,90,57,5,"Empty"},{32,89,92,60,6,"Shell"},{140,89,92,60,7,"Prefs"},{354,96,92,60,8,"Trashcan"}};
static const Icon prefsicons[]={{99,28,102,63,9,"Preferences"},{278,28,110,63,10,"CopyPrefs"},{15,96,66,61,11,"Pointer"},{108,96,90,61,12,"Printer"},{218,96,88,61,13,"Serial"}};
static const char *const tabs[]={"Workbench","Disk","Special"};
static const char *const items[3][3]={{"Open","Close","Redraw"},{"Open RAM Disk","Open Workbench","Close Drawer"},{"About","Reset Layout","Redraw"}};
static int clamp(int x,int a,int b){return x<a?a:x>b?b:x;}
static int inside(int x,int y,int l,int t,int w,int h){return x>=l&&y>=t&&x<l+w&&y<t+h;}
static void box(int x,int y,int w,int h,u16 c){int x0=clamp(x,0,W),x1=clamp(x+w,0,W),y0=clamp(y,0,H),y1=clamp(y+h,0,H);for(int j=y0;j<y1;j++)for(int i=x0;i<x1;i++)scene[j*W+i]=c;}
static void frame(int x,int y,int w,int h,u16 c){box(x,y,w,1,c);box(x,y+h-1,w,1,c);box(x,y,1,h,c);box(x+w-1,y,1,h,c);}
static int slen(const char*s){int n=0;while(s[n])n++;return n;}
/* Use the existing kernel bitmap glyphs, vertically doubled for the tall
 * narrow appearance of the reference. No bundled host fonts. */
static void text(int x,int y,const char*s,u16 c){while(*s){u32 n=0;while(font_chars[n]&&font_chars[n]!=(u8)*s)n++;if(font_chars[n])for(int row=0;row<7;row++){u8 b=font_rows[n*7+(u32)row];for(int i=0;i<5;i++)if(b&(16>>i))box(x+i,y+row*2,1,2,c);}x+=7;s++;}}
static void center(int x,int y,int w,const char*s,u16 c){text(x+(w-slen(s)*7)/2,y,s,c);}
static void bevel(int x,int y,int w,int h){box(x,y,w,h,WHITE);frame(x,y,w,h,BLACK);box(x+2,y+h-3,w-3,1,GRAY);box(x+w-3,y+2,1,h-3,GRAY);}
static void gadget(int x,int y,int kind){bevel(x,y,18,18);if(kind==0){box(x+5,y+5,8,8,BLACK);box(x+7,y+7,4,4,WHITE);}else if(kind==1){frame(x+4,y+3,10,9,BLACK);frame(x+7,y+7,8,8,BLACK);}else{frame(x+4,y+4,10,10,BLACK);box(x+5,y+10,8,2,BLACK);}}
/* Original-style four-colour pixel-art, not a pasted screenshot. */
static void arrow_icon(int x,int y){for(int i=0;i<14;i++){box(x+i,y+i,7,5,BLACK);box(x+i+1,y+i+1,5,3,ORANGE);}box(x,y,13,9,BLACK);box(x+1,y+1,10,6,ORANGE);box(x+1,y+1,7,1,WHITE);}
static void icon(const Icon *a,int ox,int oy){int x=a->x+ox,y=a->y+oy,m=x+a->w/2;u16 label=WHITE;int id=a->id;
 if(selection==id){box(x,y,a->w,a->h,ORANGE);label=BLACK;}
 if(id<2){bevel(m-14,y,28,34);box(m-10,y+2,20,10,BLACK);box(m-7,y+2,10,7,ORANGE);box(m-9,y+20,18,10,id?ORANGE:WHITE);}
 else if(id>=2&&id<=5){box(m-35,y+6,72,29,BLACK);bevel(m-37,y+2,72,28);frame(m-29,y+7,56,17,BLACK);box(m-16,y+15,28,3,BLACK);box(m-17,y+14,28,1,GRAY);}
 else if(id==6){bevel(m-28,y+1,56,35);box(m-25,y+4,50,27,BLUE);text(m-21,y+7,"1>",WHITE);}
 else if(id==7||id==9||id==10){bevel(m-32,y+9,64,24);box(m-16,y+1,32,8,BLACK);box(m-13,y+3,26,5,ORANGE);text(m-4,y+10,"?",BLACK);if(id==10){bevel(m+20,y+3,14,24);}}
 else if(id==8){box(m-22,y+3,44,6,BLACK);box(m-18,y+9,36,37,ORANGE);frame(m-18,y+9,36,37,BLACK);for(int i=0;i<3;i++)box(m-11+i*10,y+14,2,26,BLACK);box(m-12,y,24,4,ORANGE);}
 else if(id==11)arrow_icon(m-15,y+3);
 else if(id==12){bevel(m-24,y+12,48,25);bevel(m-17,y+1,34,19);for(int i=0;i<5;i++)box(m-13,y+5+i*2,26,1,BLACK);box(m-15,y+29,30,3,BLACK);}
 else {bevel(m-25,y+14,50,22);box(m-30,y+3,60,9,BLACK);box(m-26,y+4,52,5,WHITE);box(m-15,y+18,30,3,BLACK);}
 center(x,y+a->h-15,a->w,a->name,label);
}
static void defaults(void){win[0]=(Win){66,90,478,200,1,1};win[1]=(Win){228,310,420,193,1,7};front=1;selection=-1;drag=-1;menu=-1;hover=-1;last_id=-1;}
static void draw_window(int n){Win *v=win+n;int x=v->x,y=v->y,w=v->w,h=v->h;if(!v->open)return;box(x,y,w,h,WHITE);frame(x,y,w,h,BLACK);frame(x+2,y+2,w-4,h-4,BLACK);box(x+4,y+22,w-26,h-45,BLUE);box(x+5,y+23,9,h-48,ORANGE);gadget(x+3,y+3,0);gadget(x+w-40,y+3,1);gadget(x+w-21,y+3,2);text(x+24,y+4,names[v->kind],BLACK);
 /* Fine horizontal title stripes, classic white scroll tracks. */
 int line=x+26+slen(names[v->kind])*7;for(int i=0;i<4;i++)box(line,y+5+i*3,x+w-43-line,1,BLACK);
 frame(x+w-21,y+23,18,h-45,BLACK);frame(x+15,y+h-21,w-36,18,BLACK);bevel(x+w-18,y+26,12,16);bevel(x+w-18,y+h-40,12,15);bevel(x+17,y+h-18,15,12);bevel(x+w-40,y+h-18,16,12);frame(x+w-20,y+h-20,16,16,BLACK);box(x+w-16,y+h-16,9,9,BLACK);
 if(n==0){for(u32 i=0;i<sizeof mainicons/sizeof *mainicons;i++)icon(mainicons+i,x,y);}
 else if(v->kind==7){for(u32 i=0;i<sizeof prefsicons/sizeof *prefsicons;i++)icon(prefsicons+i,x,y);}
 else if(v->kind==14){text(x+24,y+35,"ReactOS DE Workbench preview",WHITE);text(x+24,y+59,"Native RGB565 / USB HID",WHITE);text(x+24,y+83,"No AmigaOS emulation",WHITE);}
 else {text(x+24,y+34,"Drawer preview",WHITE);text(x+24,y+58,"No Amiga filesystem mounted",WHITE);}
}
static void draw_scene(void){box(0,0,W,H,BLUE);bevel(46,36,710,23);if(menu<0){text(51,40,"Workbench release.",BLACK);text(264,40,memory_text,BLACK);}else for(int i=0;i<3;i++){int x=49+i*112;if(menu==i)box(x,38,112,19,BLACK);text(x+4,40,tabs[i],menu==i?WHITE:BLACK);}gadget(718,38,1);gadget(737,38,2);
 for(u32 i=0;i<sizeof diskicons/sizeof *diskicons;i++)icon(diskicons+i,0,0);
 draw_window(front^1);draw_window(front);
 if(menu>=0){int x=49+menu*112;bevel(x,58,158,66);for(int i=0;i<3;i++){if(hover==i)box(x+2,60+i*20,154,20,BLACK);text(x+7,63+i*20,items[menu][i],hover==i?WHITE:BLACK);}}
}
static void copy_rect(int x,int y,int w,int h){int x1=clamp(x+w,0,W),y1=clamp(y+h,0,H);x=clamp(x,0,W);y=clamp(y,0,H);for(int j=y;j<y1;j++)for(int i=x;i<x1;i++)screen[(u32)j*stride+(u32)i]=scene[j*W+i];}
/* 16x16 NW pointer, red-orange body, white highlight and black outline.
 * Transparent dots leave the clean scene intact; hotspot is the arrow tip. */
static const char pointer[16][17]={
 "KKKKKKKKKK......","KWWWWWWKK.......","KWOOOOOK........","KWOOOOK.........","KWOOOOOK........","KWOOOOOOK.......","KWOKOOOOOK......","KK..KOOOOOK.....","K....KOOOOOK....","......KOOOOOK...",".......KOOOOOK..","........KOOOOOK.",".........KOOOK..","..........KKK...","................","................"};
static void cursor(void){for(int y=0;y<16&&my+y<H;y++)for(int x=0;x<16&&mx+x<W;x++){char c=pointer[y][x];if(c!='.')screen[(u32)(my+y)*stride+(u32)(mx+x)]=c=='K'?BLACK:c=='W'?WHITE:RGB(238,71,29);}}
static void publish(void){draw_scene();copy_rect(0,0,W,H);cursor();}
static void open_icon(int id){if(id<0)return;if(id==1){win[0].open=1;front=0;}else{win[1].kind=id;win[1].open=1;front=1;}}
static int hit_icons(const Icon *a,u32 count,int ox,int oy){for(u32 i=0;i<count;i++)if(inside(mx,my,a[i].x+ox,a[i].y+oy,a[i].w,a[i].h))return a[i].id;return -1;}
static int hit_window(void){for(int i=0;i<2;i++){int n=i?front^1:front;Win *v=win+n;if(v->open&&inside(mx,my,v->x,v->y,v->w,v->h))return n;}return -1;}
static int hit_icon(int n){if(n<0)return hit_icons(diskicons,2,0,0);Win *v=win+n;if(n==0)return hit_icons(mainicons,7,v->x,v->y);if(v->kind==7)return hit_icons(prefsicons,5,v->x,v->y);return -1;}
static void command(int tab,int row){if(tab==0){if(row==0)open_icon(selection);else if(row==1)win[front].open=0;}else if(tab==1){if(row==0)open_icon(0);else if(row==1)open_icon(1);else win[1].open=0;}else if(tab==2){if(row==0)open_icon(14);else if(row==1)defaults();}}
static void format_memory(u32 pages){char digits[10];u32 n=0,value=pages*4096u;do{digits[n++]=(char)('0'+value%10);value/=10;}while(value);u32 p=0;while(n)memory_text[p++]=digits[--n];const char*s=" free memory";while(*s)memory_text[p++]=*s++;memory_text[p]=0;}
int retro_wb_start(u16 *surface,volatile u16 *fb,u32 pitch,const u8 *chars,const u8 *rows,u32 free_pages){if(!surface||!fb||!chars||!rows||pitch<1600||(pitch&1)||pitch>65536)return -1;scene=surface;screen=fb;stride=pitch/2;font_chars=chars;font_rows=rows;format_memory(free_pages);defaults();mx=664;my=236;previous=0;last_click=0;publish();return 0;}
void retro_wb_mouse(int dx,int dy,u32 buttons,u32 ticks){if(!scene||!screen)return;int oldx=mx,oldy=my,dirty=0;mx=clamp(mx+clamp(dx,-W,W),0,W-1);my=clamp(my+clamp(dy,-H,H),0,H-1);buttons&=7;u32 press=buttons&~previous,release=previous&~buttons;
 /* Workbench 1.x right-button menu: hold, move over heading/item, release. */
 if(press&2){menu=0;hover=-1;drag=-1;dirty=1;}
 if(buttons&2){int tab=menu;if(my>=36&&my<58&&mx>=49&&mx<385)tab=(mx-49)/112;if(tab!=menu){menu=tab;dirty=1;}int row=-1;if(menu>=0&&inside(mx,my,49+menu*112,60,158,60))row=(my-60)/20;if(row!=hover){hover=row;dirty=1;}}
 if(release&2){if(menu>=0&&inside(mx,my,49+menu*112,60,158,60))command(menu,(my-60)/20);menu=hover=-1;dirty=1;}
 if(!(buttons&2)&&!(release&2)){
  if(press&1){int n=hit_window(),id=hit_icon(n);if(n>=0){Win *v=win+n;front=n;dirty=1;if(my<v->y+22){if(mx<v->x+22){v->open=0;last_id=-1;}else if(mx>=v->x+v->w-42){front=n^1;last_id=-1;}else{drag=n;dragx=mx-v->x;dragy=my-v->y;last_id=-1;}id=-1;}}
   if(id>=0){selection=id;if(id==last_id&&(u32)(ticks-last_click)<=50){open_icon(id);last_id=-1;}else{last_id=id;last_click=ticks;}dirty=1;}else if(n<0){selection=last_id=-1;dirty=1;}}
  if((buttons&1)&&drag>=0){Win *v=win+drag;int x=clamp(mx-dragx,0,W-v->w),y=clamp(my-dragy,62,H-v->h);if(x!=v->x||y!=v->y){v->x=x;v->y=y;dirty=1;}}
  if(release&1)drag=-1;
 }
 previous=buttons;if(dirty)publish();else if(mx!=oldx||my!=oldy){copy_rect(oldx,oldy,16,16);cursor();}
}
