#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../userland/win32/regedit160.c"
#include "../userland/user32/paint358.h"

static unsigned captured_size, broker_result, use_cd;
static rede_app_dialog379 dialog_request;
static rede_dialog_answer379 dialog_answer;
static unsigned dialog_result;

void *VirtualAlloc(void *address,uint32_t size,uint32_t type,uint32_t protect)
{
    (void)address; (void)type; (void)protect;
    return calloc(1,size);
}
int VirtualFree(void *address,uint32_t size,uint32_t type)
{
    (void)size; (void)type;
    free(address);
    return 1;
}

uint32_t RedeClipboardSize(void) { return 0; }
int RedeClipboardSet(const void *src,uint32_t n) { (void)src; (void)n; return 0; }
int RedeClipboardGet(void *dst,uint32_t n) { (void)dst; (void)n; return 0; }
static const char file_text[]="REGEDIT4\r\n[HKEY_CURRENT_USER]\r\n@=\"Sample\"\r\n";

uint32_t RedeFsCall(rede_request54 *r)
{
    if (r->op==R54_PRINT_GET209) return 1;
    if (r->op==R54_FETCH250)
    {
        assert(!strcmp(r->path,"SAMPLE  REG") && r->length==REG378_LIMIT);
        memcpy((void *)(uintptr_t)r->buffer,file_text,sizeof file_text-1);
        r->result=sizeof file_text-1;
        return 0;
    }
    assert(r->op==R54_SAVE_DIALOG362);
    if (r->offset==OPEN363_START)
    {
        const REDE_OPENFILEA *options=(const void *)(uintptr_t)r->buffer;
        assert(!strcmp(options->extensions[0],"REG"));
    }
    else if (r->offset==OPEN363_RESULT)
    {
        REDE_OPENFILE_RESULTA *pick=(void *)(uintptr_t)r->buffer;
        if (broker_result==REDE_OPEN_SELECTED)
        {
            pick->drive=use_cd ? 'D' : 'C';
            strcpy(pick->path,use_cd ? "D:/SAMPLE.REG" : "SAMPLE  REG");
        }
        r->result=broker_result;
    }
    else if (r->offset==SAVE362_START)
    {
        const rede_savefile362 *save=(const void *)(uintptr_t)r->buffer;
        assert(!strcmp(save->options.extension,"REG"));
        assert(!strcmp(save->options.filename,"BRANCH.REG"));
        assert(save->data==(uint32_t)(uintptr_t)reg_file378);
        captured_size=save->size;
    }
    else if (r->offset==SAVE362_RESULT)
        r->result=broker_result;
    else if (r->offset==APP379_START)
        dialog_request=*(const rede_app_dialog379 *)(uintptr_t)r->buffer;
    else if (r->offset==APP379_RESULT) {
        *(rede_dialog_answer379 *)(uintptr_t)r->buffer=dialog_answer;
        r->result=dialog_result;
    }
    else
        assert(0);
    return 0;
}

uint32_t RedeCdStat(rede_cd56 *r)
{
    assert(r->op==R56_STAT && !strcmp(r->path,"D:/SAMPLE.REG"));
    r->size=sizeof file_text-1;
    return 0;
}

uint32_t RedeCdRead(rede_cd56 *r)
{
    if (!strcmp(r->path,"D:/WIN32/FONTS/ui10.a8") || !strcmp(r->path,"D:/WIN32/FONTS/ui11.a8"))
        return REDE54_ERR;
    assert(r->op==R56_READ && !r->offset && r->length==sizeof file_text-1);
    memcpy((void *)(uintptr_t)r->buffer,file_text,sizeof file_text-1);
    r->result=r->length;
    return 0;
}

static registry160_wire w;

static void event(unsigned op, unsigned a, int b)
{
    w.panel.op=op;
    w.panel.a=a;
    w.panel.b=(uint32_t)b;
    assert(!registry_model382(&w.panel));
    assert(reg374_view_valid(&w.view,editor.width,editor.height));
}

static void record(unsigned row, unsigned key, const char *name, unsigned type,
                   const void *data, unsigned len)
{
    reg160_value *v=&w.values[row];
    v->key=key;
    v->type=type;
    v->length=len;
    strcpy(v->name,name);
    memcpy(v->data,data,len);
}

static void type_text(const char *s)
{
    event(3,1,0x1e);
    for (; *s; s++) event(3,(unsigned char)*s,0);
}

static void check_edit_dialog(void)
{
    event(0,0,0);
    event(2,REG375_OPEN_VALUE,0);
    assert(w.dialog.type==REG375_SZ && !strcmp(w.dialog.name,"(Standard)") && !w.dialog.text[0]);
    type_text("A new default");
    event(2,REG375_OK,0);
    assert(w.edit.key==1 && w.edit.before==0 && w.edit.length==14 &&
           !strcmp((char *)w.edit.data,"A new default"));
    event(2,REG375_RESULT,REG375_STORAGE);
    assert(w.dialog.type==REG375_SZ && strstr(w.dialog.message,"Could not write") &&
           !strcmp(w.dialog.text,"A new default"));
    event(3,27,1);
    assert(!w.dialog.type && !w.edit.key && !strcmp(w.view.values[0].data,"(not set)"));

    event(2,REG374_SELECT_KEY,2);
    event(2,REG375_OPEN_VALUE,1);
    assert(w.dialog.type==REG375_SZ && !strcmp(w.dialog.text,"Test"));
    type_text("Updated");
    event(3,13,0x1c);
    assert(w.edit.key==3 && w.edit.type==1 && w.edit.before==8 &&
           !memcmp(w.edit.old_data,"Test\0X",7) && !strcmp((char *)w.edit.data,"Updated"));
    record(0,3,"Name",1,w.edit.data,w.edit.length);
    event(2,REG375_RESULT,REG375_SAVED);
    assert(!w.dialog.type && !strcmp(w.view.values[1].data,"Updated"));

    event(2,REG375_OPEN_VALUE,2);
    assert(w.dialog.type==REG375_BINARY && !strcmp(w.dialog.text,"00 11 AB FF"));
    type_text("1G");
    event(2,REG375_OK,0);
    assert(!w.edit.key && strstr(w.dialog.message,"hexadecimal"));
    type_text("DE ad 00 FF");
    event(2,REG375_OK,0);
    assert(w.edit.type==3 && w.edit.length==4 && !memcmp(w.edit.data,"\xde\xad\0\xff",4));
    event(3,1,0x1e);
    event(3,8,0x0e);
    event(2,REG375_OK,0);
    assert(w.edit.key==3 && !w.edit.length && w.edit.before==5);
    event(2,REG375_CANCEL,0);

    event(2,REG375_OPEN_VALUE,4);
    assert(w.dialog.type==4 && !strcmp(w.dialog.text,"FFFFFFFF"));
    event(2,REG375_DECIMAL,0);
    assert(!(w.dialog.flags&REG375_BASE_HEX) && !strcmp(w.dialog.text,"4294967295"));
    type_text("4294967296");
    event(2,REG375_OK,0);
    assert(!w.edit.key && strstr(w.dialog.message,"4294967295"));
    type_text("305419896");
    event(2,REG375_HEX,0);
    assert((w.dialog.flags&REG375_BASE_HEX) && !strcmp(w.dialog.text,"12345678"));
    event(2,REG375_OK,0);
    assert(w.edit.type==4 && w.edit.length==4 && !memcmp(w.edit.data,"\x78\x56\x34\x12",4));
    event(2,REG375_RESULT,REG375_CHANGED);
    assert(w.dialog.type==4 && strstr(w.dialog.message,"value changed"));
    event(2,REG375_CANCEL,0);

    event(2,REG375_OPEN_VALUE,6);
    assert(!w.dialog.type);
    event(2,REG375_OPEN_VALUE,8);
    assert(w.dialog.type==3 && strlen(w.dialog.text)==191);
    event(3,0,0x4f);
    assert(w.dialog.first>0 && w.dialog.caret==191);
    event(2,REG375_OK,0);
    assert(w.edit.length==64 && w.edit.data[63]==0x11);
}

static void check_context_actions(void)
{
    event(0,0,0);
    event(2,REG377_CONTEXT_KEY,1);
    assert(w.view.tree_selected==1 && (w.dialog.menu_mask&3)==1); /* Protected value in subtree. */
    event(2,REG377_NEW_KEY,0);
    assert(w.dialog.action==REG377_KEY_CREATE && !strcmp(w.dialog.name,"Software"));
    type_text("bad/path");
    event(2,REG375_OK,0);
    assert(!w.edit.key && strstr(w.dialog.message,"contain"));
    type_text("Subkey");
    event(2,REG375_OK,0);
    assert(w.edit.key==2 && !strcmp(w.edit.new_name,"Subkey"));
    event(2,REG375_RESULT,REG377_DUPLICATE);
    assert(w.dialog.action==REG377_KEY_CREATE && strstr(w.dialog.message,"exists"));
    w.keys[4].parent=2;
    strcpy(w.keys[4].name,"Subkey");
    event(2,REG375_RESULT,(5u<<8)|REG375_SAVED);
    assert(!w.dialog.type && !strcmp(w.view.tree[w.view.tree_selected].name,"Subkey"));

    event(2,REG377_CONTEXT_VALUE,-1);
    event(2,REG377_NEW_DWORD,0);
    assert(w.dialog.action==REG377_VALUE_CREATE);
    type_text("Example");
    event(3,13,0x1c);
    assert(w.edit.type==REG375_DWORD && w.edit.action==REG377_VALUE_CREATE);
    static const char zero[4]={0};
    record(9,5,"Example",4,zero,4);
    event(2,REG375_RESULT,10u<<8);
    assert(!w.dialog.type && w.view.value_selected==1);
    event(2,REG377_CONTEXT_VALUE,1);
    event(2,REG377_RENAME_VALUE,0);
    assert(w.dialog.action==REG377_VALUE_RENAME && !strcmp(w.dialog.text,"Example"));
    type_text("Changed");
    event(2,REG375_OK,0);
    assert(w.edit.before==5 && w.edit.type==4 && !strcmp(w.edit.new_name,"Changed"));
    strcpy(w.values[9].name,"Changed");
    event(2,REG375_RESULT,10u<<8);
    event(2,REG377_CONTEXT_VALUE,1);
    event(2,REG377_DELETE_VALUE,0);
    assert(w.dialog.action==REG377_VALUE_DELETE && !w.edit.key);
    event(2,REG375_CANCEL,0);
    assert(!w.dialog.type && w.view.value_visible==2);

    unsigned row=w.view.tree_selected;
    event(2,REG377_CONTEXT_KEY,(int)row);
    event(2,REG377_DELETE_KEY,0);
    assert(w.dialog.action==REG377_KEY_DELETE && !w.edit.key);
    event(2,REG375_OK,0);
    assert(w.edit.key==5 && w.edit.parent==2 && w.edit.stamp);
    w.keys[4].parent=0;
    w.values[9].key=0;
    event(2,REG375_RESULT,2u<<8);
    assert(!w.dialog.type && !strcmp(w.view.tree[w.view.tree_selected].name,"Software"));
}

static void check_file_actions(void)
{
    event(0,0,0);
    event(2,REG374_SELECT_KEY,1);
    event(2,REG378_EXPORT_BRANCH,0);
    assert(captured_size>2 && reg_file378[0]==0xff && reg_file378[1]==0xfe);
    char text[4096];
    assert(captured_size/2<sizeof text);
    for (unsigned i=1; i<captured_size/2; ++i) text[i-1]=(char)reg_file378[2*i];
    text[captured_size/2-1]=0;
    assert(strstr(text,"[Software]") && strstr(text,"[Software\\ReactOS]"));
    assert(!strstr(text,"[Hardware]") && !strstr(text,"PrintToken"));
    broker_result=REDE_SAVE_WRITTEN;
    event(6,0,REDE_FILE_DIALOG_EVENT);
    assert(strstr(w.panel.status,"exported") && strstr(w.panel.status,"omitted"));

    for (use_cd=0; use_cd<2; ++use_cd)
    {
        event(2,REG378_IMPORT,0);
        broker_result=REDE_OPEN_SELECTED;
        event(6,0,REDE_FILE_DIALOG_EVENT);
        assert(w.dialog.action==REG378_CONFIRM_IMPORT && !w.import_size);
        dialog_result=REDE_SAVE_WRITTEN;
        dialog_answer.choice=1;
        event(6,0,REDE_FILE_DIALOG_EVENT);
        assert(w.import_address==(uint32_t)(uintptr_t)reg_file378 &&
               w.import_size==sizeof file_text-1 && !memcmp(reg_file378,file_text,w.import_size));
        event(2,REG378_RESULT,(3<<8)|REG378_SYNTAX);
        assert(w.dialog.type && strstr(w.dialog.message,"Line 3") && !w.import_size);
        dialog_result=REDE_SAVE_CANCELLED;
        event(6,0,REDE_FILE_DIALOG_EVENT);
        assert(!w.dialog.type && !w.import_size);
    }
}

static void find_text(const char *text,unsigned options)
{
    event(3,6,0x21);
    assert(dialog_request.input && dialog_request.buttons==2 &&
           !strcmp(dialog_request.title,"Find in Registry") &&
           !strcmp(dialog_request.caption[0],"Find Next") &&
           dialog_request.checks.count==4 &&
           dialog_request.checks.required_any==REG380_FIND_FIELDS &&
           !strcmp(dialog_request.checks.label[3],"Ganze Zeichenfolge vergleichen"));
    dialog_answer.choice=1;
    dialog_answer.checked=options;
    strcpy(dialog_answer.text,text);
    dialog_result=REDE_SAVE_WRITTEN;
    event(6,0,REDE_FILE_DIALOG_EVENT);
}

static void check_search_results(void)
{
    event(0,0,0);
    event(2,REG374_TOGGLE_KEY,1);
    assert(w.view.tree_visible==3);
    event(3,6,0x21);
    assert(dialog_request.checks.selected==REG380_FIND_FIELDS);
    dialog_result=REDE_SAVE_CANCELLED;
    event(6,0,REDE_FILE_DIALOG_EVENT);
    find_text("rEACToS",REG380_FIND_FIELDS);
    assert(editor.key==3 && !editor.focus && w.view.tree_visible==4);
    find_text("aB fF",REG380_FIND_FIELDS);
    assert(editor.key==3 && editor.focus &&
           !strcmp(w.view.values[w.view.value_selected].name,"Bytes"));
    find_text("0x",REG380_FIND_FIELDS);
    assert(editor.value==3);
    event(3,0,0x3d);
    assert(editor.value==4);
    event(3,0,0x3d);
    assert(editor.value==5);
    event(3,0,0x3d);
    assert(editor.value==3);
    find_text("sample-value",REG380_FIND_FIELDS);
    assert(strstr(w.panel.status,"No matching"));
    find_text("endian",REG380_FIND_FIELDS);
    assert(editor.value==5);
    event(3,6,0x21);
    assert(!strcmp(dialog_request.initial,"endian"));
    dialog_result=REDE_SAVE_CANCELLED;
    event(6,0,REDE_FILE_DIALOG_EVENT);
    assert(!w.dialog.type && !strcmp(query379,"endian"));

}

static void host_event382(unsigned op,unsigned a,unsigned b)
{
    w.panel.op=op; w.panel.a=a; w.panel.b=b;
    assert(!panel_entry159(&w.panel));
    assert(w.panel.op==op && w.panel.a==a && w.panel.b==b);
}

static unsigned point382(unsigned x,unsigned y) { return x|(y<<16); }

static void host_click382(unsigned x,unsigned y,unsigned tick)
{
    host_event382(MDI_DOWN,point382(x,y),tick);
    host_event382(MDI_UP,point382(x,y),tick+1);
}

static uint16_t menu_pixel382(int x,int y)
{
    return reg_pixels382[(y+24)*reg_host382.width+x+4];
}

static void check_menu_damage382(REDE_RECT r)
{
    assert(w.frame.dirty_from==point382((unsigned)r.left+4,(unsigned)r.top+24));
    assert(w.frame.dirty_to==point382((unsigned)r.right+4,(unsigned)r.bottom+24));
}

static void check_context_cascade382(void)
{
    const int row_height=REDE_MENU_LINE_HEIGHT+1;
    REDE_RECT parent,child;
    host_event382(MDI_DOWN,point382(220,162),UINT32_MAX);
    assert(RedeHostPopupRect(reg_root382,&parent));
    assert(w.frame.dirty_to && (w.frame.dirty_to&65535u)<556);
    int x=parent.left+12, y=parent.top+1+row_height/2;
    uint16_t arrow=menu_pixel382(parent.right-11,y);
    uint16_t face=menu_pixel382(parent.right-12,y);
    assert(arrow!=face && menu_pixel382(parent.right-8,y)==arrow &&
           menu_pixel382(parent.right-8,y-1)==face);
    uint16_t covered=menu_pixel382(parent.right+12,parent.top+10);
    host_event382(MDI_DOWN,point382(x+4,y+24),123);
    uint16_t selected=menu_pixel382(x,y);
    host_event382(MDI_UP,point382(x+4,y+24),124);
    assert(RedeHostPopupRect(reg_root382,&child) && child.left==parent.right && child.top==parent.top+1);
    assert(menu_pixel382(x,y)==selected && menu_pixel382(child.left+12,child.top+9)==face);
    check_menu_damage382(child);
    host_event382(MDI_MOVE,point382(child.left+16,child.top+25+row_height),125);
    check_menu_damage382((REDE_RECT){child.left+1,child.top+1+row_height,child.right-1,child.top+1+2*row_height});
    assert(menu_pixel382(x,y)==selected);
    host_event382(MDI_MOVE,point382(child.left+16,child.top+25+row_height),126);
    assert(!w.frame.dirty_to);
    host_event382(MDI_KEY,27,0x01); /* Close only the child and restore its region. */
    check_menu_damage382(child);
    REDE_RECT remaining;
    assert(RedeHostPopupRect(reg_root382,&remaining) && !memcmp(&parent,&remaining,sizeof parent));
    assert(menu_pixel382(x,y)==selected && menu_pixel382(child.left+12,child.top+9)==covered);
    host_event382(MDI_KEY,0,0x24d); /* Right reopens the submenu by keyboard. */
    assert(RedeHostPopupRect(reg_root382,&remaining) && !memcmp(&child,&remaining,sizeof child));
    check_menu_damage382(child);
    host_event382(MDI_KEY,0,0x24b); /* Left leaves the parent open. */
    assert(RedeHostPopupRect(reg_root382,&remaining) && !memcmp(&parent,&remaining,sizeof parent));
    check_menu_damage382(child);
    host_click382(160,105,127); /* Outside both panels. */
    assert(!RedeHostPopupRect(reg_root382,&remaining));

    /* The menu near the lower-right reserves room on its left and clamps vertically. */
    host_event382(MDI_DOWN,point382(515,253),UINT32_MAX);
    assert(RedeHostPopupRect(reg_root382,&parent) && parent.right==552);
    host_click382(parent.left+16,parent.top+25+row_height/2,129);
    assert(RedeHostPopupRect(reg_root382,&child) && child.right==parent.left && child.bottom<=272);
    check_menu_damage382(child);
    /* The parent remains interactive while its child is open. */
    host_click382(parent.left+16,parent.top+25+row_height/2,131);
    assert(!w.frame.dirty_to && RedeHostPopupRect(reg_root382,&remaining) &&
           !memcmp(&remaining,&child,sizeof child));
    host_click382(child.left+16,child.top+25+row_height,133);
    assert(!RedeHostPopupActive(reg_root382) && !strcmp(dialog_request.title,"New Value"));
    dialog_result=REDE_SAVE_WRITTEN;
    dialog_answer.choice=1;
    strcpy(dialog_answer.text,"New REG_BINARY name");
    host_event382(MDI_WHEEL,0,REDE_FILE_DIALOG_EVENT);
    assert(w.edit.key==3 && w.edit.type==3 && w.edit.action==REG377_VALUE_CREATE);
    host_event382(MDI_DOWN,REG382_REPLY|REG375_RESULT,REG375_SAVED);
    assert(!w.dialog.type);
}

static void check_desktop_cascade383(void)
{
    const unsigned row=REDE_MENU_LINE_HEIGHT+1;
    w.client_origin=point382(80,35);
    w.desktop_size=point382(800,566);
    host_event382(MDI_DOWN,point382(444,170),UINT32_MAX);
    assert(w.popups.count==1);
    rede_popup_panel383 parent=w.popups.panels[0];
    const uint16_t *pixels=(const uint16_t *)(uintptr_t)parent.pixels;
    assert(parent.x==520 && parent.y==181 && parent.end==3*row+2);
    assert(parent.first==0 && pixels[(1+row/2)*parent.width+parent.width-8]!=
                              pixels[(1+row/2-1)*parent.width+parent.width-8]);
    host_event382(MDI_DOWN,point382(parent.x-80+20+4,parent.y-35+10+24),218);
    assert(w.popups.panels[0].first==1 && w.popups.panels[0].end==1+row && !w.frame.dirty_to);
    host_event382(MDI_UP,point382(parent.x-80+20+4,parent.y-35+10+24),219);
    assert(w.popups.count==2 && !w.frame.dirty_to);
    rede_popup_panel383 child=w.popups.panels[1];
    assert(child.x==parent.x+parent.width && child.x+child.width>80+552);
    assert(child.x+child.width<=800 && child.y==parent.y+1);
    assert(w.popups.panels[0].pixels==parent.pixels && !w.popups.panels[0].end && child.end==child.height);
    host_event382(MDI_MOVE,point382(child.x-80+12+4,child.y-35+row+9+24),220);
    assert(w.popups.panels[1].first==1+row && w.popups.panels[1].end==1+2*row);
    assert(!w.frame.dirty_to);
    host_event382(MDI_KEY,27,0x01);
    assert(w.popups.count==1 && !w.frame.dirty_to);
    host_event382(MDI_KEY,27,0x01);
    assert(!w.popups.count && !w.frame.dirty_to);

    /* Start the menu from the last visible line of a partly obscured client.
     * Its first item is above the owner and can still be clicked. */
    w.client_origin=point382(240,515);
    host_event382(MDI_DOWN,point382(530,74),UINT32_MAX);
    assert(w.popups.count==1);
    parent=w.popups.panels[0];
    assert(parent.x+parent.width==800 && parent.y+parent.height==566);
    assert(parent.y+3<515);
    host_click382(parent.x-240+16+4,parent.y-515+3+24,222);
    assert(w.popups.count==2 && !w.frame.dirty_to);
    child=w.popups.panels[1];
    assert(child.x+child.width==parent.x && child.y+child.height<=566);
    host_event382(MDI_UP,0x80008000u,0); /* Capture cancellation. */
    assert(!w.popups.count);
    w.client_origin=w.desktop_size=0;
}

static void check_hosted_controls382(void)
{
    host_event382(0,0,0);
    assert(w.frame.dirty_from==point382(4,24) && w.frame.dirty_to==point382(556,296));
    unsigned raster=w.frame.pixels;
    host_event382(MDI_MOVE,point382(45,82),100);
    assert(w.frame.pixels==raster && !w.frame.dirty_to);
    host_event382(MDI_DOWN,point382(60,85),110); /* ReactOS, below the Software node. */
    assert(editor.key==3 && !editor.focus);
    assert(w.frame.pixels==raster && w.frame.dirty_to);
    host_event382(MDI_UP,point382(60,85),111);
    host_event382(MDI_MOVE,point382(45,82),120);
    assert(!w.frame.dirty_to);

    check_context_cascade382();

    /* Header divider drag, shared scrollbar and clipped pixel publication. */
    unsigned edge=w.view.type_x;
    host_event382(MDI_DOWN,point382(edge,60),140);
    assert(w.panel.focus==1 && w.panel.help==1);
    host_event382(MDI_MOVE,point382(edge+24,60),141);
    host_event382(MDI_UP,point382(edge+24,60),142);
    assert(w.view.type_x==edge+24 && w.panel.help==1);
    unsigned old=w.scroll.value_left;
    host_click382(w.view.right-24,w.view.bottom-8,150);
    assert(w.scroll.value_left==old+1);
    unsigned split=w.view.split;
    host_event382(MDI_DOWN,point382(split+2,130),160);
    host_event382(MDI_MOVE,point382(split+12,130),161);
    host_event382(MDI_UP,point382(split+12,130),162);
    assert(w.view.split==split+10);

    unsigned scrollbar_x=w.view.right-8;
    host_event382(1,560,168);
    assert(w.view.value_visible<9 && w.frame.dirty_to==point382(556,164));
    unsigned initial_top=w.scroll.value_top;
    host_click382(scrollbar_x,w.view.bottom-22,170);
    assert(w.scroll.value_top==initial_top+1);
    host_event382(MDI_WHEEL,(unsigned)-1,point382(245,101));
    assert(w.scroll.value_top==min(initial_top+4,w.scroll.value_total-w.view.rows));
    host_event382(MDI_WHEEL,4,point382(245,101));
    assert(!w.scroll.value_top);
    host_event382(1,560,300);

    /* Confirm USER32 double-click and the hosted File menu. */
    host_click382(250,91,200);
    host_click382(250,91,203);
    assert(!strcmp(dialog_request.title,"Edit String"));
    dialog_answer.choice=2;
    host_event382(MDI_WHEEL,0,REDE_FILE_DIALOG_EVENT);
    host_click382(18,33,210);
    assert(RedeHostPopupActive(reg_root382));
    host_event382(MDI_KEY,0,0x250);
    host_event382(MDI_KEY,0,0x250);
    host_event382(MDI_KEY,0,0x250);
    host_event382(MDI_KEY,13,0x1c); /* Export Selected Branch */
    assert(captured_size && !RedeHostPopupActive(reg_root382));
    broker_result=REDE_SAVE_WRITTEN;
    host_event382(MDI_WHEEL,0,REDE_FILE_DIALOG_EVENT);
    assert(strstr(w.panel.status,"exported"));
    check_desktop_cascade383();
}

static void check_search_options(void)
{
    record(24,2,"ReactOS",1,"First",sizeof "First");
    record(25,2,"Other",1,"ReactOS",sizeof "ReactOS");
    record(26,3,"ReactOS 2",1,"ReactOS prefix",sizeof "ReactOS prefix");
    record(27,4,"ReactOS",1,"Other",sizeof "Other");
    record(28,4,"DataOnly",1,"ReactOS",sizeof "ReactOS");

    event(0,0,0);
    event(2,REG374_TOGGLE_KEY,1);
    find_text("rEACT",REG380_FIND_KEYS|REG380_FIND_WHOLE);
    assert(!match_key379 && strstr(w.panel.status,"No matching"));
    find_text("rEACT",REG380_FIND_KEYS);
    assert(match_key379==3 && !match_value379 && !editor.focus && w.view.tree_visible==4);
    event(3,0,0x3d);
    assert(match_key379==3 && !match_value379);

    find_text("rEACTOS",REG380_FIND_NAMES|REG380_FIND_WHOLE);
    assert(match_value379==28 && editor.focus);
    event(3,0,0x3d);
    assert(match_value379==25);
    event(3,0,0x3d);
    assert(match_value379==28);

    find_text("rEACTOS",REG380_FIND_DATA|REG380_FIND_WHOLE);
    assert(match_value379==29);
    event(3,0,0x3d);
    assert(match_value379==26);
    event(3,0,0x3d);
    assert(match_value379==29);
    event(3,6,0x21);
    assert(dialog_request.checks.selected==(REG380_FIND_DATA|REG380_FIND_WHOLE));
    assert(!strcmp(dialog_request.initial,"rEACTOS"));
    dialog_answer=(rede_dialog_answer379){.choice=2,.checked=REG380_FIND_KEYS,.text="Other"};
    dialog_result=REDE_SAVE_WRITTEN;
    event(6,0,REDE_FILE_DIALOG_EVENT);
    event(3,0,0x3d);
    assert(match_value379==26 && find_options380==(REG380_FIND_DATA|REG380_FIND_WHOLE));

    find_text("prefix",REG380_FIND_DATA);
    assert(match_value379==27);
    find_text("0X12345678 (305419896)",REG380_FIND_DATA|REG380_FIND_WHOLE);
    assert(match_key379==3 && !strcmp(w.view.values[w.view.value_selected].name,"Endian"));
    find_text("sample-value",REG380_FIND_DATA|REG380_FIND_WHOLE);
    assert(!match_key379 && strstr(w.panel.status,"No matching"));
}

int main(void)
{
    w.panel.version=PANEL159_ABI;
    w.panel.kind=REG160_KIND;
    w.keys[0].parent=UINT32_MAX;
    w.keys[1].parent=1;
    strcpy(w.keys[1].name,"Software");
    w.keys[2].parent=2;
    strcpy(w.keys[2].name,"ReactOS");
    w.keys[3].parent=1;
    strcpy(w.keys[3].name,"Hardware");
    static const char name_data[]={'T','e','s','t',0,'X',0};
    static const unsigned char bytes[]={0,0x11,0xab,0xff}, zero[4]={0};
    static const unsigned char max[]={0xff,0xff,0xff,0xff}, endian[]={0x78,0x56,0x34,0x12};
    unsigned char long_binary[64];
    memset(long_binary,0x11,sizeof long_binary);
    record(0,3,"Name",1,name_data,sizeof name_data);
    record(1,3,"Bytes",3,bytes,sizeof bytes);
    record(2,3,"Zero",4,zero,sizeof zero);
    record(3,3,"Maximum",4,max,sizeof max);
    record(4,3,"Endian",4,endian,sizeof endian);
    record(5,3,"pRiNtToKeN",1,"sample-value",13);
    record(6,3,"Multi",7,"A\0B\0",5);
    record(7,3,"Long",3,long_binary,sizeof long_binary);

    event(0,0,0);
    reg374_view *v=&w.view;
    assert(v->tree_visible==4 && v->tree_selected==0);
    assert(!strcmp(v->tree[0].name,"Registry") && v->tree[0].branch==REG374_OPEN);
    assert(!strcmp(v->tree[1].name,"Software") && v->tree[1].depth==1);
    assert(!strcmp(v->tree[2].name,"ReactOS") && v->tree[2].depth==2);
    assert(v->value_visible==1 && !strcmp(v->values[0].name,"(Standard)") &&
           !strcmp(v->values[0].type,"REG_SZ") && !strcmp(v->values[0].data,"(not set)"));

    event(2,REG374_TOGGLE_KEY,1);
    assert(v->tree_visible==3 && v->tree[1].branch==REG374_CLOSED && v->tree_selected==1);
    assert(!strcmp(v->tree[2].name,"Hardware"));
    event(3,0,0x4d);
    assert(v->tree_visible==4 && v->tree[1].branch==REG374_OPEN && v->tree_selected==1);
    event(3,0,0x4d);
    assert(v->tree_selected==2);
    event(3,0,0x4b);
    assert(v->tree_selected==1 && v->tree[1].branch==REG374_OPEN);
    event(3,0,0x4b);
    assert(v->tree_visible==3 && v->tree[1].branch==REG374_CLOSED);
    event(2,REG374_TOGGLE_KEY,1);
    event(2,REG374_SELECT_KEY,2);
    assert(v->tree_selected==2 && v->value_visible==9);
    assert(!strcmp(v->values[1].name,"Name") && !strcmp(v->values[1].data,"Test"));
    assert(!strcmp(v->values[2].type,"REG_BINARY") && !strcmp(v->values[2].data,"00 11 AB FF"));
    assert(!strcmp(v->values[3].type,"REG_DWORD") && !strcmp(v->values[3].data,"0x00000000 (0)"));
    assert(!strcmp(v->values[4].data,"0xFFFFFFFF (4294967295)"));
    assert(!strcmp(v->values[5].data,"0x12345678 (305419896)"));
    assert(!strcmp(v->values[6].data,"(hidden)"));
    assert(!strcmp(v->values[7].type,"REG_MULTI_SZ") && !strcmp(v->values[7].data,"A | B"));
    assert(strlen(v->values[8].data)==191);
    event(2,REG374_SELECT_VALUE,2);
    assert(v->focus && v->value_selected==2);
    event(3,0,0x4d);
    assert(!strcmp(v->values[2].data,"11 AB FF"));
    event(3,0,0x4b);
    assert(!strcmp(v->values[2].data,"00 11 AB FF"));
    event(3,0,0x50);
    assert(v->value_selected==3);
    event(3,0,0x0f);
    assert(!v->focus);

    event(1,560,164); /* Three value rows, four tree rows. */
    assert(v->rows==3 && v->tree_visible==4 && v->value_visible==3);
    event(2,REG374_WHEEL_VALUES,INT_MAX);
    assert(v->value_visible==3 && !strcmp(v->values[2].name,"Long") && v->tree_selected==2);
    event(2,REG374_WHEEL_VALUES,INT_MIN);
    assert(!strcmp(v->values[0].name,"(Standard)"));
    event(1,560,153);
    event(2,REG379_SCROLL_TREE,-2);
    assert(!strcmp(v->tree[0].name,"Software") && v->tree_selected==1);
    event(2,REG379_SCROLL_VALUES,100);
    assert(w.scroll.value_top==7 && w.scroll.tree_top==1);
    event(2,REG379_LEFT_VALUES,-2);
    assert(w.scroll.value_left==1 && !w.scroll.tree_left);
    event(2,REG379_LEFT_VALUES,-1);
    assert(!w.scroll.value_left);
    event(1,172,153);
    event(2,REG379_LEFT_TREE,-2);
    assert(w.scroll.tree_left==1 && !w.scroll.value_left);
    event(2,REG379_LEFT_TREE,-1);
    assert(!w.scroll.tree_left);

    event(1,560,300);
    event(2,REG374_SPLIT,207);
    assert(v->split==207);
    unsigned type=v->type_x, data=v->data_x;
    event(2,REG374_TYPE_EDGE,(int)type+13);
    assert(v->type_x==type+13 && v->data_x==data+13 && v->split==207);
    type=v->type_x;
    event(2,REG374_DATA_EDGE,(int)v->data_x-11);
    assert(v->type_x==type && v->data_x==data+2 && v->split==207);
    event(2,REG374_SPLIT,INT_MIN);
    assert(v->split==84);
    event(2,REG374_SPLIT,INT_MAX);
    assert(v->split>207 && v->data_x<v->right);
    event(2,REG374_TYPE_EDGE,INT_MIN);
    event(2,REG374_DATA_EDGE,INT_MAX);
    event(1,128,110);
    assert(!v->right && !v->rows);
    event(1,100,100);
    assert(!v->right && !v->rows);
    event(1,560,300);
    assert(v->right==552 && v->rows && v->split>207);
    reg374_view check=*v;
    check.split=UINT32_MAX;
    assert(!reg374_view_valid(&check,560,300));
    check=*v;
    check.tree_visible=REG160_KEYS+1;
    assert(!reg374_view_valid(&check,560,300));

    record(8,3,"",1,"Set",4);
    event(1,560,300);
    assert(!strcmp(v->values[0].name,"(Standard)") && !strcmp(v->values[0].data,"Set"));
    check_edit_dialog();
    check_context_actions();
    check_file_actions();
    check_search_results();
    check_search_options();
    check_hosted_controls382();
    puts("Registry layout, edit commands and .reg file dialogs OK");
}
