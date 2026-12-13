#define REDE_PRINT207 1
#define REDE_PRINT_TEST207 1
#define main stage144_main
#include "dbasec144_host.c"
#undef main
static char source[10004], readback[10004];
int main(int argc,char **argv)
{
    mock_init122();textui_init();
    assert(!enabled(A_PRINT207));
    assert(gui_launch(GUI_EDIT,'C',0,""));
    int editor_slot=gui_focus;
    assert(enabled(A_PRINT207));
    if(argc>1&&!strcmp(argv[1],"syntax")){
        const char *code="CLASS Foo OF FORM\n? \"CLASS < &\" // ENDCLASS\nENDCLASS\n";
        assert(RedeClipboardSet(code,strlen(code)));gui_edit_action141(editor_slot,GUI_ED_PASTE);
        key(0x19,16,32);assert(print_calls207==1);
        assert(!strcmp(print_command207,"AUTO C:\\SPOOL\\P0000001.RPT"));
        int n=mock_read122("SPOOL      /P0000001RPT",readback,sizeof readback-1);assert(n>0);readback[n]=0;
        assert(strstr(readback,"<b>CLASS</b> Foo <b>OF</b> FORM"));
        assert(strstr(readback,"<color value=\"#404040\">// ENDCLASS</color>"));
        assert(strstr(readback,"\"CLASS &lt; &amp;\""));
        puts("Stage215: real dBASE Ctrl+P keyword/comment RPT spool OK");return 0;
    }
    assert(!strcmp(menu_shortcut144("Print  Ctrl+P"),"Ctrl+P"));
    key(0x19,16,32); /* empty editor: no spooling or dispatch */
    assert(s.modal==M_PRINT_ERROR207 && !print_calls207 && gui_count==1);
    key(0,13,0);
    memset(source,'a',10000); memcpy(source,"Gr\xc3\xbc\xc3\x9f" "e\n",8);
    assert(RedeClipboardSet(source,10000));gui_edit_action141(editor_slot,GUI_ED_PASTE);
    assert(RedeClipboardSet("unchanged",9));
    mock_fail_next122(R54_EXTEND);key(0x19,16,32);
    assert(s.modal==M_PRINT_ERROR207 && !print_calls207 && gui_count==1);
    assert(mock_read122("SPOOL      /P0000001TXT",readback,sizeof readback)<0);
    assert(mock_read122("SPOOL      /P0000001TMP",readback,sizeof readback)<0);
    key(0,13,0);
    if(argc>1 && !strcmp(argv[1],"menu")) {
        /* Actual File popup and click on the Print row. */
        mouse(menus[0].x*8+4-s.mx,8-s.my,1,0);mouse(0,0,0,0);
        assert(s.menu==0);
        int row=0;while(row<menus[0].count && menus[0].items[row].action!=A_PRINT207)row++;
        assert(row<menus[0].count && enabled(A_PRINT207));
        mouse((menus[0].x+1)*8+4-s.mx,(row+2)*16+8-s.my,1,0);mouse(0,0,0,0);
    } else key(0x19,16,32);
    assert(print_calls207==1 && gui_count==2 && gui_views[gui_focus].kind==GUI_CONSOLE);
    assert(!strcmp(print_command207,"AUTO C:\\SPOOL\\P0000001.TXT"));
    assert(!token(gui_focus,"Print token:",-1));
    assert(token(gui_focus,"Durably queued",-1));
    assert(mock_read122("SPOOL      /P0000001TXT",readback,sizeof readback)==10000);
    assert(!memcmp(source,readback,10000));
    assert(clipboard_size==9 && !memcmp(clipboard,"unchanged",9));
    gui_begin(editor_slot,GUI_SOURCE);assert(gui_reply(editor_slot)&&gui_request.search_result==2);
    assert(gui_request.cliplen==GUI_CLIP_CAP&&!memcmp(gui_request.clip,source,GUI_CLIP_CAP));
    gui_begin(editor_slot,GUI_SOURCE);gui_request.field=GUI_CLIP_CAP;
    assert(gui_reply(editor_slot)&&gui_request.search_result==1);
    assert(gui_request.cliplen==10000-GUI_CLIP_CAP&&!memcmp(gui_request.clip,source+GUI_CLIP_CAP,10000-GUI_CLIP_CAP));
    assert(network_items121[(sizeof network_items121/sizeof network_items121[0])-2].action==A_FTP122);
    assert(network_items121[(sizeof network_items121/sizeof network_items121[0])-1].action==A_PRINTSET209);
    for(unsigned i=0;i<(sizeof gadget_items/sizeof gadget_items[0]);i++)assert(gadget_items[i].action!=A_PRINTSET209);
    action(A_DISPLAY50_211);assert(H==50);
    gui_begin(editor_slot,GUI_SOURCE);assert(gui_reply(editor_slot)&&gui_request.search_result==2);
    assert(gui_request.cliplen==GUI_CLIP_CAP&&!memcmp(gui_request.clip,source,GUI_CLIP_CAP));
    action(A_DISPLAY25_211);assert(H==25);
    gui_help(6);assert(s.help_open&&!s.help_error);render();
    free(clipboard);
    puts("Stage207: real dBASE menu/Ctrl+P, unsaved UTF-8 snapshot, FAT spool, automatic transfer, failure and unchanged clipboard OK");return 0;
}
