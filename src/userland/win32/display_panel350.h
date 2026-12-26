#ifndef REDE_DISPLAY_PANEL350_H
#define REDE_DISPLAY_PANEL350_H
#include "display350.h"
#include "display_menu358.h"
#include "../user32/window357.h"
#include "../user32/messagebox.h"
#include "../../drivers/video/video_modes351.h"
static unsigned pci_display350, pci_ids350, pci_partial350;
static vs297_config draft350, saved350, previous350;
static unsigned monitor350, generation350, loaded350, confirm350, undo350;
static const char *status350;
static video351_view capabilities351;
static unsigned owned351;
static const char *display351_status(unsigned rc){
    switch(rc){
    case V351_OK:return "Preview started; Enter keep, Esc revert";
    case V351_SAME:return "This is already the active mode";
    case V351_STALE:return "Mode list changed; select again";
    case V351_UNSUPPORTED:return "Live switch is not supported by this backend";
    case V351_BUSY:return "Another mode change is in progress";
    case V351_NOT_OWNER:return "This window does not own the mode trial";
    case V351_APPLY_FAILED:return "Switch failed; previous mode verified";
    case V351_CANCELLED:return "Previous mode restored";
    case V351_EXPIRED:return "Time expired; previous mode restored";
    case V351_CONFIRMED:return "Current mode kept; S saves preference separately";
    case V351_RECOVERY_FAILED:return "Recovery failed; switching disabled until reboot";
    case V351_LOST:return "Mode changed unexpectedly; previous mode restored";
    default:return "Mode unavailable or invalid";
    }
}
static unsigned display351_call(unsigned op,unsigned offset,unsigned flags){
    rede_request54 r={0};
    r.version=REDE54_ABI;r.op=op;r.offset=offset;r.flags=flags;
    r.buffer=(uint32_t)(uintptr_t)&capabilities351;r.length=sizeof capabilities351;
    if(RedeFsCall(&r)){
        capabilities351=(video351_view){0};
        return V351_UNAVAILABLE;
    }
    if(!v351_catalog_valid(&capabilities351.catalog))capabilities351.catalog=(video351_catalog){0};
    return r.result;
}
/* Only a single matching scanout may be tested. Logical multi-monitor
 * preferences remain separate from actual driver mode requests. */
static unsigned display351_match(void){
    const video351_catalog *c=&capabilities351.catalog;
    const vm293_monitor *m=&draft350.monitors[0];
    if(!v351_catalog_valid(c)||draft350.count!=1||m->adapter!=c->adapter||m->scanout!=c->scanout)
        return V351_MAX;
    for(unsigned i=0;i<c->count;i++)if(m->width==c->modes[i].width&&
        m->height==c->modes[i].height&&draft350.bpp==c->modes[i].bpp)return i;
    return V351_MAX;
}
static void display351_select(void){
    const video351_catalog *c=&capabilities351.catalog;
    if(!v351_catalog_valid(c)||draft350.count!=1){
        status350="Driver modes require a single logical monitor";return;
    }
    unsigned i=display351_match();
    i=i<c->count?(i+1)%c->count:c->active;
    vm293_monitor *m=&draft350.monitors[0];
    m->width=c->modes[i].width;m->height=c->modes[i].height;
    m->adapter=c->adapter;m->scanout=c->scanout;draft350.bpp=c->modes[i].bpp;
    status350="Verified driver mode selected as draft; V to test";
}
static void display350_load(void) {
    rede_request54 r={0};
    r.version=REDE54_ABI;r.op=R54_GRAPHICS_GET350;
    r.buffer=(uint32_t)(uintptr_t)&saved350;r.length=sizeof saved350;
    saved350=display350_default();
    loaded350=!RedeFsCall(&r)&&vs297_valid(&saved350);
    if(!loaded350)saved350=display350_default();
    draft350=saved350;generation350=r.offset;monitor350=confirm350=undo350=0;
    status350=loaded350?(r.result?"Default preference (not saved)":"Saved preference loaded"):
        "Registry unavailable; reload with R before saving";
}
static void display350_save(void) {
    rede_request54 r={0};
    confirm350=0;
    if(!loaded350||!vs297_valid(&draft350)){status350="Save refused; reload with R";return;}
    r.version=REDE54_ABI;r.op=R54_GRAPHICS_SET350;r.offset=generation350;
    r.buffer=(uint32_t)(uintptr_t)&draft350;r.length=sizeof draft350;
    if(RedeFsCall(&r)){
        status350=r.result==2?"Registry changed; R to reload":"Save failed; R to reload (verify disk)";
        loaded350=0;return;
    }
    previous350=saved350;undo350=1;saved350=draft350;generation350=r.offset;
    status350=r.flags?"Saved; backup hive needs repair":"Saved preference; hardware unchanged";
}
static void d350_num(char *d,unsigned cap,uint32_t v) {
    char n[16];dec(n,v);add(d,cap,n);
}
static void d350_signed(char *d,unsigned cap,int32_t v) {
    if(v<0)add(d,cap,"-");
    d350_num(d,cap,v<0?0u-(uint32_t)v:(uint32_t)v);
}
/* Presentation actions are mirrored by display_tabs354.asm. The wire
 * remains PANEL159_ABI. Focus is the active page, not a pushbutton state. */
enum {
    D354_BACKGROUND, D354_SAVER, D354_APPEARANCE, D354_SETTINGS,
    D354_TAB = 300, D354_CHOICE = 310,
    D354_PREVIEW = 320, D354_WAIT_LESS, D354_WAIT_MORE,
    D355_SLIDER = 330, D356_ADVANCED = 340, D356_DEPTH,
    D356_DEPTH_FIRST, D356_DISMISS = 345, D354_COMMAND = 400
};
static unsigned page354, background354, scheme354, saver354;
static unsigned advanced356, depth_open356, depth_cursor356;
static const unsigned depths356[] = {16,24,32};
static unsigned playing354, phase354, wait354, now354, started354;

static unsigned display354_event(unsigned op, unsigned a, unsigned scan)
{
    if (op == 0) {
        page354 = D354_SETTINGS;
        advanced356 = depth_open356 = 0;
        background354 = scheme354 = saver354 = playing354 = phase354 = 0;
        wait354 = 1;
        now354 = started354 = 0;
    }
    if (op == 1 || op == 2) now354 = scan;
    if (op == 1 && page354 == D354_SAVER && playing354)
        phase354 = ((now354 - started354) / 20) & 3u;
    if (op == 2 && a >= D354_COMMAND && a < D354_COMMAND + 128) {
        unsigned key = a - D354_COMMAND;
        if (page354 == D354_SETTINGS &&
            (!(owned351 || confirm350) || key == 13 || key == 27))
            return key;           /* same path as the established key actions */
        return 0;
    }
    if (owned351 || confirm350)
        return op == 3 ? a : 0;
    if (page354 == D354_SETTINGS) {
        if (depth_open356) {
            unsigned choice = 3;
            if (op == 3 && !a && (scan == 0x48 || scan == 0x50)) {
                if (scan == 0x48 && depth_cursor356 > 0) depth_cursor356--;
                if (scan == 0x50 && depth_cursor356 < 2) depth_cursor356++;
                return 0;
            }
            if (op == 2 && a >= D356_DEPTH_FIRST && a < D356_DEPTH_FIRST + 3)
                choice = a - D356_DEPTH_FIRST;
            else if (op == 3 && a == 13)
                choice = depth_cursor356;
            if (choice < 3) {
                draft350.bpp = depths356[choice];
                status350 = "Color depth draft updated";
            }
            if (op == 2 || op == 3) depth_open356 = 0;
            return 0;
        }
        if (op == 2 && a == D356_ADVANCED) {
            advanced356 = !advanced356;
            return 0;
        }
        if (advanced356 && op == 3 && a == 27) {
            advanced356 = 0;
            return 0;
        }
        if (!advanced356 && ((op == 2 && a == D356_DEPTH) || (op == 3 && a == 32))) {
            depth_open356 = 1;
            depth_cursor356 = 0;
            for (unsigned i=0; i<3; ++i)
                if (draft350.bpp==depths356[i]) depth_cursor356=i;
            return 0;
        }
        if (op == 2 && !advanced356 &&
            a >= D355_SLIDER && a < D355_SLIDER + D355_MODE_COUNT) {
            int changed = display355_set_mode(&draft350, monitor350, a - D355_SLIDER);
            status350 = changed ? "Resolution exceeds the layout limits" : "Resolution draft updated";
            return 0;
        }
    }
    unsigned next = page354;
    if (op == 2 && a >= D354_TAB && a < D354_TAB + 4)
        next = a - D354_TAB;
    else if (op == 3 && a >= '1' && a <= '4')
        next = a - '1';
    else if (op == 3 && (a == 9 || scan == 0x0f || (!a && scan == 0x4d)))
        next = (page354 + 1) & 3u;
    else if (op == 3 && !a && scan == 0x4b)
        next = (page354 + 3) & 3u;
    if (next != page354) {
        page354 = next;
        advanced356 = depth_open356 = 0;
        playing354 = 0;
        return 0;
    }
    if (op == 2 && a >= D354_CHOICE && a < D354_CHOICE + 3) {
        unsigned choice = a - D354_CHOICE;
        if (page354 == D354_BACKGROUND) background354 = choice;
        if (page354 == D354_APPEARANCE) scheme354 = choice;
        if (page354 == D354_SAVER) {
            saver354 = choice;
            playing354 = phase354 = 0;
        }
    }
    if (page354 == D354_SAVER) {
        if ((op == 2 && a == D354_PREVIEW) || (op == 3 && a == ' ')) {
            playing354 = saver354 && !playing354;
            started354 = now354;
            phase354 = 0;
        }
        if (op == 3 && a == 27) playing354 = 0;
        if (op == 2 && a == D354_WAIT_LESS && wait354 > 1) wait354--;
        if (op == 2 && a == D354_WAIT_MORE && wait354 < 30) wait354++;
    }
    return op == 3 ? a : 0;
}

static void display354_view(panel159_wire *w)
{
    const vm293_monitor *m = &draft350.monitors[monitor350];
    w->help = 1;
    w->focus = page354;
    w->mode = confirm350 != 0;
    w->automatic = owned351 != 0;
    if (page354 == D354_BACKGROUND) w->available = background354;
    if (page354 == D354_APPEARANCE) w->available = scheme354;
    if (page354 == D354_SAVER) {
        w->available = saver354;
        w->selected = playing354;
        /* Adapter is a legacy Boolean field. Use two validated bits for phase. */
        w->adapter = phase354 & 1u;
        w->fields[3][0] = (char)('0' + (phase354 >> 1));
        dec(w->fields[0], wait354);
        add(w->fields[0], 16, " min");
    }
    if (page354 == D354_SETTINGS) {
        w->adapter = advanced356;
        w->selected = depth_open356;
        for (unsigned i=0; i<3; ++i)
            if (draft350.bpp==depths356[i]) w->available=i;
        const video351_catalog *c = &capabilities351.catalog;
        cp(w->fields[0],16,"Monitor ");
        d350_num(w->fields[0],16,monitor350+1);
        add(w->fields[0],16," / ");
        d350_num(w->fields[0],16,draft350.count);
        d350_num(w->fields[1],16,m->width);
        add(w->fields[1],16," x ");
        d350_num(w->fields[1],16,m->height);
        d350_num(w->fields[2],16,draft350.bpp);
        add(w->fields[2],16," bit");
        w->fields[2][14] = (char)('0' + depth_cursor356);
        cp(w->fields[3],16,m->flags?"Primary":"Secondary");
        cp(w->fields[4],16,c->flags&V351_SWITCH?"Live preview":c->count?"Fixed scanout":"No driver modes");
        /* Byte 15 is reserved for termination. Store the thumb index in a
         * spare byte of the Settings-only resolution field. */
        w->fields[1][14] = (char)('0' + display355_mode_index(m));
    }
}

enum { DISPLAY_CLOSE=1, DISPLAY_ABOUT=56, DISPLAY_ABOUT_EVENT=390 };
static REDE_HMENU display_menu358;

static void display_menu_create358(void)
{
    if (display_menu358) return;
    REDE_HMENU bar=CreateMenu(), file=CreatePopupMenu(), help=CreatePopupMenu();
    if (bar && file && help &&
        AppendMenuA(file,REDE_MF_STRING,DISPLAY_CLOSE,"Close\tAlt + F4") &&
        AppendMenuA(help,REDE_MF_STRING,DISPLAY_ABOUT,"About\tF1") &&
        AppendMenuA(bar,REDE_MF_POPUP,file,"File") &&
        AppendMenuA(bar,REDE_MF_POPUP,help,"Help")) {
        display_menu358=bar;
        return;
    }
    DestroyMenu(bar);
    DestroyMenu(file);
    DestroyMenu(help);
}

/* The supervisor draws the application menu next to the native tab strip.
 * Transfer only bounded text and client geometry, never guest menu pointers. */
static void display_menu_view358(panel159_wire *w)
{
    display358_menu *out=&((display358_request *)w)->menu;
    *out=(display358_menu){.x=4,.y=23,.width=432,.height=20};
    for (unsigned i=0;i<2;++i) {
        REDE_MENUITEMA heading,item;
        if (!RedeGetMenuItemA(display_menu358,i,&heading) ||
            !RedeGetMenuItemA(heading.id,0,&item)) continue;
        cp(out->heading[i],sizeof out->heading[i],heading.text);
        const char *key=item.text;
        while (*key && *key!='\t') ++key;
        if (*key) {
            unsigned offset=(unsigned)(key-item.text);
            item.text[offset]=0;
            ++key;
        }
        cp(out->label[i],sizeof out->label[i],item.text);
        cp(out->key[i],sizeof out->key[i],key);
        out->command[i]=(uint16_t)item.id;
    }
}

static void display350_panel(panel159_wire *w,unsigned op,unsigned a) {
    if (op==0) display_menu_create358();
    if ((op==3 && (w->b&255u)==0x3bu) || (op==2 && a==DISPLAY_ABOUT_EVENT)) {
        MessageBoxA(w->slot,"Choose Background, Screen Saver, Appearance or Settings using the tabs. "
            "In Settings, choose a color depth and desktop area. Advanced shows monitor and driver options.",
            "About Display Settings",MB_OK|MB_ICONINFORMATION);
        op=1;
    }
    unsigned key = display354_event(op,a,w->b);
    if (op == 2 && key) { op = 3; a = key; }
    else if (op == 3) { a = key; if (!a) op = 1; }
    if(op==0||(op==3&&(a=='R'||a=='r'))){
        const dev295_snapshot *s=(const dev295_snapshot *)(w+1);
        pci_display350=pci_ids350=0;pci_partial350=s->truncated||s->count>64;
        for(unsigned i=0;i<s->count&&i<64;i++)if((s->rows[i].cls>>24)==3){
            if(!pci_display350)pci_ids350=s->rows[i].ids;
            pci_display350++;
        }
    }
    if(op==0){display350_load();owned351=0;}
    /* Query on every panel event; no disk reads or hardware writes here. */
    unsigned query351=display351_call(R54_VIDEO_QUERY351,0,0);
    if(owned351&&query351==V351_OK&&capabilities351.state!=V351_TRIAL)
        status350=display351_status(capabilities351.last);
    owned351=capabilities351.state==V351_TRIAL&&capabilities351.owned;
    if(op==3){
        if(a>='a'&&a<='z')a-=32;
        if(a&&a<128){
            const char *keys="RMVSUFNPWBTADIK";
            for (;*keys;keys++) if ((unsigned char)*keys==a) {
                page354=D354_SETTINGS;
                playing354=0;
                break;
            }
        }
        if(owned351){
            if(a==13||a==27){
                unsigned rc=display351_call(a==13?R54_VIDEO_CONFIRM351:R54_VIDEO_CANCEL351,capabilities351.token,0);
                status350=display351_status(rc);
                owned351=capabilities351.state==V351_TRIAL&&capabilities351.owned;
            }
        }else if(confirm350){
            if(a==13)display350_save();
            else {confirm350=0;status350="Save cancelled; draft retained";}
        }else if(a=='R')display350_load();
        else if(a=='M')display351_select();
        else if(a=='V'){
            unsigned i=display351_match();
            if(i==V351_MAX)status350="Draft is not a verified driver mode; M selects one";
            else{
                unsigned rc=display351_call(R54_VIDEO_BEGIN351,capabilities351.generation,i);
                status350=display351_status(rc);
                owned351=capabilities351.state==V351_TRIAL&&capabilities351.owned;
            }
        }
        else if(a=='S'){
            if(loaded350&&vs297_valid(&draft350)){confirm350=1;status350="Enter: save preference | other key: cancel";}
            else status350="Save unavailable; reload with R";
        }else if(a=='U'){
            if(undo350){draft350=previous350;monitor350=0;status350="Previous preference restored as draft; S to save";}
            else status350="No previous save in this window";
        }else if(a=='F'){
            draft350=display350_default();monitor350=0;status350="BIOS defaults in draft; S to save";
        }else if(a=='N'||a=='P'){
            monitor350=a=='N'?(monitor350+1)%draft350.count:(monitor350+draft350.count-1)%draft350.count;
        }else if(a=='W'||a=='B'||a=='T'||a=='A'||a=='D'||a=='I'||a=='K'){
            int rc=0;
            if(a=='W')rc=display350_resolution(&draft350,monitor350);
            else if(a=='B')draft350.bpp=draft350.bpp==16?24:draft350.bpp==24?32:16;
            else if(a=='T')rc=vs297_primary(&draft350,monitor350);
            else rc=display350_move(&draft350,monitor350,a=='A'?-100:a=='D'?100:0,a=='I'?-100:a=='K'?100:0);
            status350=rc?"Change refused (primary or limits)":"Draft changed; S to save";
        }
    }
    const vm293_monitor *m=&draft350.monitors[monitor350];
    cp(w->lines[0],48,"Display Settings - graphics preferences");
    cp(w->lines[1],48,"Active: ");
    const video351_catalog *c=&capabilities351.catalog;
    if(v351_catalog_valid(c)){
        const video351_mode *active=&c->modes[c->active];
        add(w->lines[1],48,c->backend==V351_BIOS?"BIOS ":"Driver ");
        d350_num(w->lines[1],48,active->width);add(w->lines[1],48," x ");
        d350_num(w->lines[1],48,active->height);add(w->lines[1],48," / ");
        d350_num(w->lines[1],48,active->bpp);add(w->lines[1],48," bit");
    }else add(w->lines[1],48,"unavailable");
    cp(w->lines[2],48,"PCI displays (bus 0): ");
    d350_num(w->lines[2],48,pci_display350);
    if(pci_display350){
        add(w->lines[2],48," | ");unsigned n=len(w->lines[2]);
        dev295_hex(w->lines[2]+n,pci_ids350&65535,4);w->lines[2][n+4]=':';
        dev295_hex(w->lines[2]+n+5,pci_ids350>>16,4);w->lines[2][n+9]=0;
    }
    if(pci_partial350)add(w->lines[2],48," +?");
    cp(w->lines[3],48,"Draft monitor ");d350_num(w->lines[3],48,monitor350+1);
    add(w->lines[3],48," / ");d350_num(w->lines[3],48,draft350.count);
    if(m->flags)add(w->lines[3],48," (primary)");
    add(w->lines[3],48," A:");
    if(m->adapter==~0u)add(w->lines[3],48,"BIOS?");
    else d350_num(w->lines[3],48,m->adapter);
    cp(w->lines[4],48,"Mode: ");d350_num(w->lines[4],48,m->width);
    add(w->lines[4],48," x ");d350_num(w->lines[4],48,m->height);
    add(w->lines[4],48," / ");d350_num(w->lines[4],48,draft350.bpp);add(w->lines[4],48," bit");
    cp(w->lines[5],48,"Position: ");d350_signed(w->lines[5],48,m->x);
    add(w->lines[5],48,", ");d350_signed(w->lines[5],48,m->y);
    add(w->lines[5],48," O:");d350_num(w->lines[5],48,m->scanout);
    cp(w->lines[6],48,"N/P monitor | W resolution | B depth");
    cp(w->lines[7],48,"T primary | A/D X | I/K Y (+/-100 px)");
    cp(w->lines[8],48,"F BIOS defaults | R reload / discard");
    cp(w->lines[9],48,"U undo last save | S save | M driver mode");
    cp(w->lines[10],48,"Verified modes: ");d350_num(w->lines[10],48,c->count);
    add(w->lines[10],48,c->flags&V351_SWITCH?" | V test":" | fixed scanout");
    if(owned351){
        cp(w->lines[11],48,"Enter keep | Esc revert | ");
        d350_num(w->lines[11],48,(capabilities351.remaining+99)/100);
        add(w->lines[11],48," s");
    }else if(confirm350)cp(w->lines[11],48,"ENTER saves; any other key cancels.");
    else if(capabilities351.state==V351_FAULT)cp(w->lines[11],48,"Switching disabled after recovery failure.");
    else if(capabilities351.state==V351_TRIAL)cp(w->lines[11],48,"Other window owns mode preview.");
    else cp(w->lines[11],48,"V test draft | S only saves preference");
    display354_view(w);
    display_menu_view358(w);
    const char *status = status350 ? status350 : "Ready";
    if (page354 == D354_BACKGROUND) status = "Background preview";
    if (page354 == D354_APPEARANCE) status = "Color scheme preview";
    if (page354 == D354_SAVER) status = "Screen saver preview | idle activation unavailable";
    if (owned351) status = w->lines[11];
    if (confirm350) status = "Save this display preference?";
    cp(w->status,96,status);
}
#endif
