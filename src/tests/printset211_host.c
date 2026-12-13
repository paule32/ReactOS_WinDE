#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../userland/printing/settings209.h"
#include "../userland/shell32/gui.h"
static print_settings209 stored;static unsigned saves;
static const char *names[]={"P0000003TXT","P0000001TXT","P0000012TXT","P0000002PRN","P0000009TXT","P0000008TXT","P0000004TXT","P0000007TXT","P0000005TXT","P0000006TXT","P0000010TXT","P0000011TXT","P0000013TMP","NOTAJOB TXT"};
uint32_t RedeFsCall(rede_request54 *q){
    if(q->op==R54_PRINT_GET209){memcpy(q->path,&stored,sizeof stored);return 0;}
    if(q->op==R54_PRINT_SET209){memcpy(&stored,q->path,sizeof stored);saves++;return 0;}
    if(q->op==R54_MOUNT)return 0;
    if(q->op==R54_LIST){rede_dirent54 *e=(void*)(((uintptr_t)q & ~(uintptr_t)0xffffffffu) | q->buffer);q->result=0;for(unsigned i=q->offset;i<sizeof names/sizeof names[0]&&q->result<q->length;i++){
            memset(&e[q->result],0,sizeof *e);memcpy(e[q->result++].name,names[i],11);
        }return 0;}return 1;
}
int gui_entry(rede_gui *);
static rede_gui r={.version=GUI_ABI,.kind=GUI_PRINTSET209,.id=1,.rows=25};
static void key(unsigned ch,unsigned scan){r.op=GUI_KEY;r.ch=ch;r.scan=scan;assert(!gui_entry(&r));}
static void mouse(int x,int y,int press,int held){r.op=GUI_MOUSE;r.x=x;r.y=y;r.pressed=press;r.held=held;r.wheel=0;assert(!gui_entry(&r));}
static void click(int x,int y){mouse(x,y,1,1);assert(r.capture);mouse(x,y,0,0);assert(!r.capture);}
static int at(int x,int y,const char *s){for(;*s;s++,x++)if((r.cells[y*80+x]&255)!=(unsigned char)*s)return 0;return 1;}
static void openui(void){r.op=GUI_OPEN;assert(!gui_entry(&r)&&r.status==GUI_LIVE);}
int main(void){psdefaults209(&stored);strcpy(stored.token,"test_token_stage211");openui();
    assert(at(13,16,"Save")||at(14,16,"Save"));
    click(43,16);assert(at(8,6,"P0000012.TXT"));assert(at(8,7,"P0000011.TXT"));assert(at(8,13,"P0000005.TXT"));
    key(0,0x51);assert(at(8,6,"P0000004.TXT"));assert(at(8,9,"P0000001.TXT"));
    click(58,16);assert(r.help==6);key(0,0x3c);assert(r.help==0);
    mouse(15,4,1,1);assert(r.capture);mouse(79,6,0,1);mouse(79,6,0,0);assert((r.cells[6*80+69]&255)==218);
    mouse(70,6,1,1);mouse(79,6,0,1);mouse(79,6,0,0);assert((r.cells[6*80+78]&255)==218);
    mouse(79,6,1,1);mouse(6,4,0,1);mouse(6,4,0,0);assert((r.cells[4*80+5]&255)==218);
    key(9,0x0f); /* focus moves from Jobs button to Help; navigate to Port */
    key(9,0x0f);key(9,0x0f);key(8,0x0e);key('1',0);click(12,16);assert(saves==1);
    key(9,0x0f);key('X',0);click(28,16);assert(r.status==GUI_CLOSED&&saves==1);
    openui();r.rows=50;r.op=GUI_DISPLAY211;assert(!gui_entry(&r));mouse(15,4,1,1);mouse(15,32,0,1);mouse(15,32,0,0);assert((r.cells[32*80+5]&255)==218);
    r.rows=60;r.op=GUI_DISPLAY211;assert(!gui_entry(&r));mouse(15,32,1,1);mouse(15,42,0,1);mouse(15,42,0,0);assert((r.cells[42*80+5]&255)==218);
    r.rows=25;r.op=GUI_DISPLAY211;assert(!gui_entry(&r));assert((r.cells[7*80+5]&255)==218);
    r.cols=132;r.rows=43;r.op=GUI_DISPLAY211;assert(!gui_entry(&r));
    mouse(6,7,1,1);mouse(131,20,0,1);mouse(131,20,0,0);
    assert((r.cells[20*132+130]&255)==218);
    r.cols=80;r.rows=25;r.op=GUI_DISPLAY211;assert(!gui_entry(&r));
    assert((r.cells[7*80+78]&255)==218);
    puts("Stage211 Print Manager: sorted/paged jobs, buttons, help, capture, right edge, cancel and display resize OK");return 0;}
