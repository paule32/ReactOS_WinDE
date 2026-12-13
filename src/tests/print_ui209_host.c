#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../userland/printing/settings209.h"
#include "../userland/shell32/gui.h"
#include "../userland/win32/panel159.h"
#include "../userland/user32/messagebox.h"
static print_settings209 stored;static unsigned saved;
uint32_t RedeFsCall(rede_request54 *q){switch(q->op){case R54_PRINT_GET209:if(!saved)return 1;memcpy(q->path,&stored,sizeof stored);return 0;case R54_PRINT_SET209:memcpy(&stored,q->path,sizeof stored);assert(psvalid209(&stored));saved++;return 0;case R54_MOUNT:case R54_MKDIR:return 0;case R54_LIST:q->result=0;return 0;default:return 1;}}
int MessageBoxA(uint32_t h,const char *t,const char *c,uint32_t m){(void)h;(void)t;(void)c;(void)m;return IDNO;}
uint32_t panel_entry159(panel159_wire *);int gui_entry(rede_gui *);
static panel159_wire panel={.version=PANEL159_ABI,.kind=16};
static void keyp(unsigned ch,unsigned scan){panel.op=3;panel.a=ch;panel.b=scan;assert(!panel_entry159(&panel));assert(panel.op==3&&panel.a==ch&&panel.b==scan);}
static void clickp(unsigned row){panel.op=2;panel.a=row+10;assert(!panel_entry159(&panel));assert(panel.op==2);}
static rede_gui gui={.version=GUI_ABI,.kind=GUI_PRINTSET209,.id=1};
static void keyg(unsigned ch,unsigned scan){gui.op=GUI_KEY;gui.ch=ch;gui.scan=scan;assert(!gui_entry(&gui)&&gui.status==GUI_LIVE);}
static int contains(const char *s){unsigned len=strlen(s);for(unsigned i=0;i+len<GUI_CELLS;i++){unsigned j=0;for(;j<len;j++)if((gui.cells[i+j]&255)!=(unsigned char)s[j])break;if(j==len)return 1;}return 0;}
int main(void){assert(!panel_entry159(&panel));clickp(11);assert(strstr(panel.lines[0],"10.0.2.2"));clickp(3);const char *token="long_print_token_209";for(unsigned i=0;token[i];i++)keyp(token[i],0);assert(strchr(panel.lines[3],'*')&&!strstr(panel.lines[3],token));clickp(4);assert(saved==1&&!strcmp(stored.token,token));assert(strstr(panel.status,"saved"));
    gui.op=GUI_OPEN;assert(!gui_entry(&gui)&&gui.status==GUI_LIVE);assert(contains("10.0.2.2")&&!contains(token));keyg(9,0x0f);keyg(8,0x0e);keyg('1',0);keyg(13,0x1c);assert(saved==2&&!strcmp(stored.port,"9201"));
    keyp(0,0x3c);assert(strstr(panel.lines[1],"9201"));keyp(27,1);assert(saved==2);puts("Stage209 both print-manager UIs: settings, masking, keyboard, mouse, save/reload OK");return 0;}
