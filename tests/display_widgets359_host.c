#include "display359_host.h"

static unsigned writes,wallpaper_updates;
static wallpaper361_request published;
static uint8_t saved_bmp[126];
static int saved_pattern;
static const uint8_t png[]={
    137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82,0,0,0,1,0,0,0,1,
    8,2,0,0,0,144,119,83,222,0,0,0,12,73,68,65,84,120,156,99,248,
    207,192,0,0,3,1,1,0,201,254,146,239,0,0,0,0,73,69,78,68,174,66,96,130};
uint32_t RedeFsCall(rede_request54 *r)
{
    assert(r->version==REDE54_ABI);
    if (r->op==R54_GRAPHICS_GET350) {
        vs297_config *out=(void *)(uintptr_t)r->buffer;
        *out=display350_default();
        r->offset=42;
        r->result=0;
        return 0;
    }
    if (r->op==R54_GRAPHICS_SET350) { ++writes; return 0; }
    if (r->op==R54_MOUNT) return r->path[0]?REDE54_ERR:0;
    if (r->op==R54_LIST) {
        assert(!r->path[0] && !r->offset);
        rede_dirent54 *rows=(void *)(uintptr_t)r->buffer;
        rows[0]=(rede_dirent54){.name="COLOR   PNG"};
        if (saved_pattern) rows[1]=(rede_dirent54){.name="PATTERN BMP"};
        r->result=saved_pattern?2:1;
        return 0;
    }
    if (r->op==R54_OPEN || r->op==R54_FETCH250) {
        const uint8_t *bytes;
        unsigned n;
        if (!strcmp(r->path,"COLOR   PNG")) { bytes=png; n=sizeof png; }
        else if (saved_pattern && !strcmp(r->path,"PATTERN BMP")) { bytes=saved_bmp; n=sizeof saved_bmp; }
        else return REDE54_ERR;
        r->size=n;
        if (r->op==R54_FETCH250) {
            assert(r->length==n);
            memcpy((void *)(uintptr_t)r->buffer,bytes,n);
            r->result=n;
        }
        return 0;
    }
    if (r->op==R54_STORE250) {
        assert(!strcmp(r->path,"PATTERN BMP") && r->length==sizeof saved_bmp);
        const rede_store250 *store=(const void *)(uintptr_t)r->buffer;
        assert(!store->expectedPlusOne);
        memcpy(saved_bmp,(const void *)(uintptr_t)store->data,sizeof saved_bmp);
        saved_pattern=1; r->result=sizeof saved_bmp;
        return 0;
    }
    if (r->op==R54_WALLPAPER361) {
        assert(r->length==sizeof published);
        published=*(const wallpaper361_request *)(uintptr_t)r->buffer;
        ++wallpaper_updates;
        return 0;
    }
    assert(r->op==R54_VIDEO_QUERY351);
    video351_view *out=(void *)(uintptr_t)r->buffer;
    *out=(video351_view){0};
    r->result=V351_UNAVAILABLE;
    return 0;
}
static uint16_t pixel(unsigned x,unsigned y)
{
    return frame[(y+24)*host.width+x+4];
}

int main(void)
{
    event(0,0,0);
    panel159_wire *wire=&test_packet.view.panel;
    assert(wire->available==client_point(0,0));
    assert(wire->selected==client_point(432,396));
    assert(test_packet.view.count==1 && test_packet.view.items[0].style==3);
    REDE_HWND depth=control(DEPTH), slider=control(RESOLUTION);
    assert(view==SETTINGS && depth && slider && SendMessageA(depth,REDE_CB_GETCOUNT,0,0)==3);
    mouse(MDI_MOVE,166,200); assert(!wire->selected); /* no redraw for an inert move */

    unsigned raised=pixel(278,293);
    mouse(MDI_DOWN,301,302);
    assert(pixel(278,293)!=raised && wire->focus);
    mouse(MDI_MOVE,269,302);
    assert(pixel(278,293)==raised);
    mouse(MDI_UP,301,302);
    assert(view==SETTINGS && !wire->focus);
    click(301,302);
    assert(view==ADVANCED && !IsWindow(depth) && !IsWindow(slider));
    click(330,350);
    assert(view==SETTINGS);

    click(170,236);
    mouse(MDI_MOVE,44,255);
    assert(pixel(29,252)==0x0010); /* selected USER32 drop-down row */
    click(53,284);
    assert(draft350.bpp==32 && !writes);
    click(165,235);
    key(0,0x248); key(0,0x248); key(13,0x1c);
    assert(draft350.bpp==16);
    mouse(MDI_DOWN,251,238);
    mouse(MDI_MOVE,337,238);
    mouse(MDI_UP,337,238);
    assert(draft350.monitors[0].width==1920 && label_has(DIMENSIONS,"1920 x 1080"));
    assert(wire->selected==0 || wire->selected>>16<300);
    click(335,351);
    assert(view==SAVE_PROMPT && !writes && !control(DEPTH));
    click(52,28);
    assert(view==SAVE_PROMPT && page==SETTINGS);
    click(321,352);
    assert(view==SETTINGS && !writes);

    REDE_HWND same_tabs=tabs;
    click(46,27);
    assert(view==BACKGROUND && control(CHOICE) && tabs==same_tabs);
    unsigned monitor=pixel(184,103);
    click(306,233);
    assert(view==BACKGROUND && control(CHOICE) && test_open_calls==1);
    assert(!strcmp(test_open_options.caption,"Browse Wallpaper") &&
           !strcmp(test_open_options.extensions[0],"BMP") &&
           !strcmp(test_open_options.extensions[1],"PNG"));
    test_open_result=REDE_OPEN_CANCELLED;
    event(MDI_WHEEL,0,REDE_FILE_DIALOG_EVENT);
    assert(view==BACKGROUND && !wallpaper_count361 && status_has("Open cancelled."));
    click(306,233);
    test_open_result=REDE_OPEN_SELECTED;
    test_open_file=(REDE_OPENFILE_RESULTA){.drive='C',.path="COLOR   PNG"};
    event(MDI_WHEEL,0,REDE_FILE_DIALOG_EVENT);
    assert(SendMessageA(control(CHOICE),REDE_LB_GETCURSEL,0,0)==2);
    assert(view==BACKGROUND && wallpaper_count361==1 && wallpaper_choice361==2);
    assert(pixel(184,103)==monitor && !wallpaper_updates);
    click(391,310);
    key(0,0x250); key(0,0x250); key(13,0x1c);
    assert(wallpaper_mode361==2);
    click(360,352);
    assert(wallpaper_updates==1 && published.mode==WALL361_STRETCH &&
           published.width==1 && published.height==1 && wire->mode==4);
    assert(pixel(184,103)==0xf800);

    click(322,261);
    assert(view==PATTERN_VIEW361);
    click(31,80);
    assert(edit_pattern361[0]==0 && edit_pattern361[1]==1);
    click(310,247); /* The Pattern page remains in its own application window. */
    assert(view==PATTERN_VIEW361 && test_begin362==1);
    assert(test_saved362[28]==1 && test_saved362[122]==127);
    memcpy(saved_bmp,test_saved362,sizeof saved_bmp);
    saved_pattern=1;
    test_save_result362=REDE_SAVE_WRITTEN;
    event(MDI_WHEEL,0,REDE_SAVEFILE_EVENT);
    assert(view==PATTERN_VIEW361 && status_has("Monochrome BMP saved."));
    click(310,180); /* Clear, then load the saved pattern */
    assert(edit_pattern361[0]==1);
    click(310,220);
    assert(view==PATTERN_VIEW361 && test_open_calls==3);
    assert(!strcmp(test_open_options.caption,"Load Pattern") &&
           !strcmp(test_open_options.extensions[0],"BMP") && !test_open_options.extensions[1][0]);
    /* A file that passes the extension filter can still fail image validation. */
    test_open_file=(REDE_OPENFILE_RESULTA){.drive='C',.path="COLOR   PNG"};
    event(MDI_WHEEL,0,REDE_FILE_DIALOG_EVENT);
    assert(view==PATTERN_VIEW361 && edit_pattern361[0]==1 && status_has("black and white"));
    click(310,220);
    test_open_file=(REDE_OPENFILE_RESULTA){.drive='C',.path="PATTERN BMP"};
    event(MDI_WHEEL,0,REDE_FILE_DIALOG_EVENT);
    assert(view==PATTERN_VIEW361 && edit_pattern361[0]==0 && edit_pattern361[1]==1);
    click(360,352);
    assert(view==BACKGROUND && wallpaper_choice361==1 && wallpaper_updates==1);
    click(360,352);
    assert(wallpaper_updates==2 && published.mode==WALL361_TILE &&
           published.width==16 && published.height==16 && applied_tile361[0]==0 &&
           applied_tile361[1]==0xffff && wire->mode==4);
    assert(published.pattern.flags==(WALL336_READY|WALL336_ACTIVE) && !published.pixels);
    test_registry_pattern336=published.pattern;
    applied_mode361=wallpaper_choice361=pattern_ready361=0;
    wallpaper_load336();
    assert(pattern_ready361 && wallpaper_choice361==1 && applied_mode361==WALL361_TILE &&
           applied_tile361[0]==0 && applied_tile361[1]==0xffff);
    click(145,27);
    assert(view==SAVER);
    click(230,96);
    assert(pick[SAVER]==1 && control(SPIN));
    click(388,170);
    assert(wait_minutes==2);
    click(250,144);
    assert(playing && wire->help==2);
    unsigned still=pixel(50,100);
    tick(42);
    assert(phase==2 && wire->available==client_point(24,65) && wire->selected==client_point(171,199));
    assert(pixel(50,100)!=still || pixel(74,100)!=still);
    click(245,27);
    assert(view==APPEARANCE && !playing && wire->help==0);
    click(238,98);
    assert(pick[APPEARANCE]==1);
    click(48,27);
    assert(SendMessageA(control(CHOICE),REDE_LB_GETCURSEL,0,0)==1 && tabs==same_tabs);

    event(1,370,350);
    assert(view==SMALL_VIEW && wire->selected==client_point(362,322));
    event(1,DISPLAY359_WIDTH,DISPLAY359_HEIGHT);
    assert(view==BACKGROUND);
    key(0,0x44); key(0,0x24d); key(13,0x1c);
    assert(about_calls==1);
    click(12,7); click(25,27);
    assert(wire->mode==1 && !wire->selected && !test_packet.view.count);
    event(7,0,0);
    assert(!test_allocations);
    puts("Project 359: hosted DISPLAY tabs, lists, spin, combo, slider, menus, modal states and dirty raster OK");
}
