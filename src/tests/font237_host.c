/* Exercise the actual Ring-3 list model with a deterministic ISO directory. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define APP160_ROLE 8
#include "../userland/win32/apps160.c"
static unsigned scans;
void *GetProcessHeap(void) { return 0; }
void *HeapAlloc(void *h, uint32_t f, uint32_t n) { (void)h; (void)f; return malloc(n); }
int HeapFree(void *h, uint32_t f, void *p) { (void)h; (void)f; free(p); return 1; }
uint32_t RedeFsCall(rede_request54 *r) { (void)r; return REDE54_ERR; }
uint32_t RedeCdRead(rede_cd56 *r) { (void)r; return REDE54_ERR; }
uint32_t RedeCdNext(rede_cd56 *r) {
    assert(!strcmp(r->path,"D:/WIN32/FONTS"));
    scans++;
    unsigned n=r->offset++;
    if (n>=42) { r->result=0; return 0; }
    r->result=1; r->attr=n==0?16:0; r->size=1000+n;
    if (n==1) strcpy(r->name,"README.TXT");
    else snprintf(r->name,sizeof r->name,"Font%02u.TTF",n);
    return 0;
}
static void ev(font160_wire *w,unsigned op,unsigned a,unsigned b) {
    w->panel.version=PANEL159_ABI; w->panel.kind=8; w->panel.op=op;
    w->panel.a=a; w->panel.b=b; assert(!panel_entry159(&w->panel));
    assert(w->visible<=w->rows && w->rows<=12 && w->top+w->visible<=w->total);
}
int main(void) {
    font160_wire w={0};
    ev(&w,0,0,0);
    assert(w.total==40 && w.top==0 && w.visible==12 && scans==43);
    assert(!strcmp(w.panel.lines[0],"Font02.TTF"));
    ev(&w,2,30,1);
    assert(w.top==1 && !strcmp(w.panel.lines[0],"Font03.TTF"));
    ev(&w,2,30,99999);
    assert(w.top==28 && !strcmp(w.panel.lines[11],"Font41.TTF"));
    ev(&w,3,0,0x47); /* Home */
    assert(w.top==0 && w.panel.selected==0);
    ev(&w,3,0,0x4f); /* End */
    assert(w.top==28 && w.panel.selected==11);
    ev(&w,1,440,182); /* 6 rows */
    assert(w.rows==6 && w.top==34 && w.panel.selected==5);
    ev(&w,3,0,0x49);
    assert(w.top==28 && w.panel.selected==0);
    ev(&w,2,10,100); /* click, then single-line scroll resets double click */
    ev(&w,2,30,29);
    ev(&w,2,10,110);
    assert(w.panel.mode==0 && w.top==29 && w.panel.selected==0);
    assert(scans==43); /* no disk enumeration while scrolling */
    free(font_files237);
    puts("Stage 237 font index, keyboard, viewport and absolute scrolling OK");
    return 0;
}
