/* Image decoding stays in DISPLAY.EXE. The compositor receives only a
   validated RGB565 snapshot when Apply is pressed. */
static struct {
    file361 file;
    char name[64];
} wallpapers361[28];
static unsigned wallpaper_count361, wallpaper_choice361, wallpaper_mode361;
static unsigned staged_choice361,applied_choice361;
static uint16_t *staged_pixels361,*applied_pixels361;
static unsigned staged_w361,staged_h361,applied_w361,applied_h361,applied_mode361;
static uint16_t tile361[WALL361_PATTERN*WALL361_PATTERN];
static uint16_t applied_tile361[WALL361_PATTERN*WALL361_PATTERN];
static uint8_t pattern361[WALL361_PATTERN*WALL361_PATTERN],edit_pattern361[sizeof pattern361];
static int pattern_ready361,brush_white361,pattern_drag361,wallpaper_changed361;
static const char *wallpaper_note361;
static unsigned picker_mode361;
static const REDE_RECT monitor361={120,61,309,197};
static const REDE_RECT grid361={26,73,219,266};

enum { PICK_NONE361, PICK_IMAGE361, PICK_PATTERN361 };

static void free_pixels361(uint16_t **pixels)
{
    if (*pixels) VirtualFree(*pixels,0,MEM_RELEASE);
    *pixels=0;
}

static uint16_t *load_pixels361(const file361 *file,unsigned *w,unsigned *h,int bitmap_only)
{
    unsigned size;
    uint8_t *bytes=read_file361(file,&size);
    if (!bytes) return 0;
    int x,y,channels;
    uint16_t *result=0;
    int bmp=size>=2 && bytes[0]=='B' && bytes[1]=='M';
    int png=size>=8 && bytes[0]==137 && bytes[1]=='P' && bytes[2]=='N' && bytes[3]=='G';
    if ((bmp || (!bitmap_only && png)) && stbi_info_from_memory(bytes,(int)size,&x,&y,&channels) &&
        x>0 && x<=WALL361_MAX_W && y>0 && y<=WALL361_MAX_H) {
        stbi_uc *rgba=stbi_load_from_memory(bytes,(int)size,&x,&y,&channels,4);
        if (rgba) {
            unsigned count=(unsigned)x*(unsigned)y;
            result=VirtualAlloc(0,count*sizeof *result,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
            if (result) {
                for (unsigned i=0;i<count;++i) {
                    const stbi_uc *p=rgba+4*i;
                    unsigned a=p[3], r=p[0]*a/255u;
                    unsigned g=(p[1]*a+128u*(255u-a))/255u;
                    unsigned b=(p[2]*a+128u*(255u-a))/255u;
                    result[i]=(uint16_t)(((r&248u)<<8)|((g&252u)<<3)|(b>>3));
                }
                *w=(unsigned)x; *h=(unsigned)y;
            }
            stbi_image_free(rgba);
        }
    }
    VirtualFree(bytes,0,MEM_RELEASE);
    return result;
}

static int choose_image361(const file361 *file,const char *name)
{
    unsigned index=0;
    while (index<wallpaper_count361 &&
           (wallpapers361[index].file.drive!=file->drive ||
            wallpapers361[index].file.generation!=file->generation ||
            !name_match361(wallpapers361[index].file.path,file->path))) ++index;
    if (index==sizeof wallpapers361/sizeof wallpapers361[0]) {
        wallpaper_note361="The wallpaper list is full.";
        return 0;
    }
    unsigned w,h;
    uint16_t *pixels=load_pixels361(file,&w,&h,0);
    if (!pixels) {
        wallpaper_note361="Cannot open BMP or PNG (up to 1920 x 1080).";
        return 0;
    }
    free_pixels361(&staged_pixels361);
    staged_pixels361=pixels; staged_w361=w; staged_h361=h;
    if (index==wallpaper_count361) {
        wallpapers361[index].file=*file;
        wallpapers361[index].name[0]=0;
        append(wallpapers361[index].name,sizeof wallpapers361[index].name,name);
        ++wallpaper_count361;
        if (view==BACKGROUND)
            send_text(control(CHOICE),REDE_LB_ADDSTRING,wallpapers361[index].name);
    }
    wallpaper_choice361=staged_choice361=index+2;
    if (view==BACKGROUND) SendMessageA(control(CHOICE),REDE_LB_SETCURSEL,wallpaper_choice361,0);
    wallpaper_note361="Image loaded. Click Apply to set the wallpaper.";
    return 1;
}

static void wallpaper_load336(void)
{
    void *dll=LoadLibraryA("ADVAPI32.DLL");
    if (!dll) return;
    typedef REDE_LSTATUS (K32_STDCALL218 *open336)(REDE_HKEY,const char *,uint32_t,uint32_t,REDE_HKEY *);
    typedef REDE_LSTATUS (K32_STDCALL218 *query336)(REDE_HKEY,const char *,uint32_t *,uint32_t *,
                                                  uint8_t *,uint32_t *);
    typedef REDE_LSTATUS (K32_STDCALL218 *close336)(REDE_HKEY);
    open336 open_key=(open336)GetProcAddress(dll,"RegOpenKeyExA");
    query336 query=(query336)GetProcAddress(dll,"RegQueryValueExA");
    close336 close_key=(close336)GetProcAddress(dll,"RegCloseKey");
    REDE_HKEY key;
    if (open_key && query && close_key && !open_key(HKEY_CURRENT_USER,WALL336_KEY,0,KEY_QUERY_VALUE,&key)) {
        wallpaper336_pattern pattern;
        uint32_t type,size=sizeof pattern;
        if (!query(key,WALL336_VALUE,0,&type,(uint8_t *)&pattern,&size) &&
            type==REG336_BINARY && size==sizeof pattern && wallpaper336_valid(&pattern)) {
            pattern_ready361=(pattern.flags&WALL336_READY)!=0;
            for (unsigned i=0;i<sizeof pattern361;++i) {
                pattern361[i]=(uint8_t)wallpaper336_pixel(&pattern,i);
                applied_tile361[i]=pattern361[i]?0xffff:0;
            }
            if (pattern.flags&WALL336_ACTIVE) {
                applied_mode361=WALL361_TILE;
                applied_w361=applied_h361=WALL361_PATTERN;
                applied_choice361=wallpaper_choice361=1;
            }
        }
        close_key(key);
    }
    (void)FreeLibrary(dll);
}

static int apply_wallpaper361(void)
{
    unsigned mode=WALL361_NONE, w=0,h=0;
    const uint16_t *pixels=0;
    if (wallpaper_choice361==1 && pattern_ready361) {
        w=h=WALL361_PATTERN; mode=WALL361_TILE;
        for (unsigned i=0;i<sizeof pattern361;++i) tile361[i]=pattern361[i]?0xffff:0;
        pixels=tile361;
    } else if (wallpaper_choice361>=2 && wallpaper_choice361-2<wallpaper_count361) {
        if (!staged_pixels361 && applied_pixels361 && wallpaper_choice361==applied_choice361) {
            pixels=applied_pixels361; w=applied_w361; h=applied_h361;
        } else if (wallpaper_choice361!=staged_choice361 || !staged_pixels361) {
            unsigned index=wallpaper_choice361-2;
            uint16_t *new_pixels=load_pixels361(&wallpapers361[index].file,&w,&h,0);
            if (!new_pixels) {
                wallpaper_note361="Cannot reload the selected image.";
                return 0;
            }
            free_pixels361(&staged_pixels361);
            staged_pixels361=new_pixels; staged_w361=w; staged_h361=h;
            staged_choice361=wallpaper_choice361;
        }
        if (!pixels) { pixels=staged_pixels361; w=staged_w361; h=staged_h361; }
        mode=wallpaper_mode361+WALL361_CENTER;
    }
    static wallpaper361_request data;
    data=(wallpaper361_request){.mode=mode,.width=w,.height=h,
                               .pixels=mode==WALL361_TILE?0:(uint32_t)(uintptr_t)pixels,
                               .pattern={.version=WALL336_PATTERN_VERSION}};
    if (pattern_ready361) {
        data.pattern.flags=WALL336_READY|(mode==WALL361_TILE?WALL336_ACTIVE:0u);
        for (unsigned i=0;i<sizeof pattern361;++i)
            if (pattern361[i]) data.pattern.bits[i/8]|=(uint8_t)(1u<<(i%8));
    }
    rede_request54 r={.version=REDE54_ABI,.op=R54_WALLPAPER361,.length=sizeof data,
                      .buffer=(uint32_t)(uintptr_t)&data};
    uint32_t status=RedeFsCall(&r);
    if (status) {
        wallpaper_note361=status==WALL336_REGISTRY_FAILED?
            "Cannot save the pattern in the registry.":"Cannot apply the desktop background.";
        return 0;
    }
    if (pixels!=applied_pixels361) free_pixels361(&applied_pixels361);
    if (pixels && pixels==staged_pixels361) {
        applied_pixels361=staged_pixels361;
        staged_pixels361=0;
    }
    if (mode==WALL361_TILE)
        for (unsigned i=0;i<sizeof pattern361;++i) applied_tile361[i]=tile361[i];
    applied_choice361=wallpaper_choice361;
    applied_w361=w; applied_h361=h; applied_mode361=mode;
    wallpaper_changed361=1;
    wallpaper_note361="Desktop background applied.";
    InvalidateRect(dialog,&monitor361,1);
    return 1;
}

static int load_pattern361(const file361 *file)
{
    unsigned w,h;
    uint16_t *pixels=load_pixels361(file,&w,&h,1);
    if (!pixels) return 0;
    int valid=w<=WALL361_PATTERN && h<=WALL361_PATTERN;
    for (unsigned i=0;valid && i<w*h;++i)
        valid=pixels[i]==0 || pixels[i]==0xffff;
    if (valid)
        for (unsigned y=0;y<WALL361_PATTERN;++y)
            for (unsigned x=0;x<WALL361_PATTERN;++x)
                edit_pattern361[y*WALL361_PATTERN+x]=pixels[y%h*w+x%w]!=0;
    VirtualFree(pixels,0,MEM_RELEASE);
    return valid;
}

static void save_pattern361(void)
{
    /* Windows BITMAPINFOHEADER, two RGBQUADs, 1 bpp, bottom-up, 4-byte rows. */
    static const uint8_t header[62]={'B','M',126,0,0,0,0,0,0,0,62,0,0,0,
        40,0,0,0,16,0,0,0,16,0,0,0,1,0,1,0,0,0,0,0,64,0,0,0,
        0,0,0,0,0,0,0,0,2,0,0,0,2,0,0,0,0,0,0,0,255,255,255,0};
    static uint8_t bmp[126];
    for (unsigned i=0;i<sizeof bmp;++i) bmp[i]=i<sizeof header?header[i]:0;
    for (unsigned y=0;y<WALL361_PATTERN;++y)
        for (unsigned x=0;x<WALL361_PATTERN;++x)
            if (edit_pattern361[y*WALL361_PATTERN+x])
                bmp[62+(WALL361_PATTERN-1-y)*4+x/8]|=(uint8_t)(128u>>(x&7u));
    const REDE_SAVEFILEA options={.caption="Save Pattern",.filename="PATTERN.BMP",.extension="BMP"};
    wallpaper_note361=RedeSaveFileA(dialog,&options,bmp,sizeof bmp)?
                      "Save File is open.":"Could not open Save File.";
}

static void background_controls361(void)
{
    group(101,"Wallpaper",20,207,388,129);
    REDE_HWND list=child("LISTBOX","",CHOICE,0,29,226,240,100);
    send_text(list,REDE_LB_ADDSTRING,"(None)");
    send_text(list,REDE_LB_ADDSTRING,pattern_ready361?"Custom pattern":"(No pattern)");
    for (unsigned i=0;i<wallpaper_count361;++i)
        send_text(list,REDE_LB_ADDSTRING,wallpapers361[i].name);
    SendMessageA(list,REDE_LB_SETCURSEL,wallpaper_choice361,0);
    button(BROWSE361,"Browse...",282,225,116,22);
    button(PATTERN361,"Pattern...",282,251,116,22);
    label(102,"Display:",282,278,116,17);
    REDE_HWND fit=child("COMBOBOX","",WALL_FIT361,0,282,301,116,22);
    send_text(fit,REDE_CB_ADDSTRING,"Center");
    send_text(fit,REDE_CB_ADDSTRING,"Crop");
    send_text(fit,REDE_CB_ADDSTRING,"Stretch");
    SendMessageA(fit,REDE_CB_SETCURSEL,wallpaper_mode361,0);
    button(CLOSE,"Close",210,344,94,23);
    button(APPLY_WALL361,"Apply",311,344,97,23);
}

static void pattern_controls361(void)
{
    label(101,"Black and white pattern",23,40,385,20);
    button(PAT_BLACK361,"Black",250,76,151,23);
    button(PAT_WHITE361,"White",250,104,151,23);
    button(PAT_INVERT361,"Invert",250,143,151,23);
    button(PAT_CLEAR361,"Clear",250,171,151,23);
    button(PAT_LOAD361,"Load BMP...",250,209,151,23);
    button(PAT_SAVE361,"Save BMP...",250,237,151,23);
    button(PAT_CANCEL361,"Cancel",210,344,94,23);
    button(PAT_USE361,"Use Pattern",311,344,97,23);
}

static void open_picker361(unsigned mode)
{
    REDE_OPENFILEA options={.caption="Browse Wallpaper",.extensions={"BMP","PNG"}};
    if (mode==PICK_PATTERN361)
        options=(REDE_OPENFILEA){.caption="Load Pattern",.extensions={"BMP"}};
    if (RedeOpenFileA(dialog,&options)) {
        picker_mode361=mode;
        wallpaper_note361="Open File is open.";
    } else wallpaper_note361="Could not open Open File.";
}

static void file_dialog_result363(void)
{
    if (!picker_mode361) {
        int saved=RedeSaveFileResult(dialog);
        wallpaper_note361=saved==REDE_SAVE_WRITTEN?"Monochrome BMP saved.":
                          saved==REDE_SAVE_CANCELLED?"Save cancelled.":"Could not open Save File.";
        return;
    }
    file361 target={0};
    int result=RedeOpenFileResult(dialog,&target);
    if (result==REDE_OPEN_WAITING) return;
    unsigned mode=picker_mode361;
    picker_mode361=PICK_NONE361;
    if (result!=REDE_OPEN_SELECTED) {
        wallpaper_note361=result==REDE_OPEN_CANCELLED?"Open cancelled.":"Could not open Open File.";
    } else if (mode==PICK_PATTERN361) {
        if (load_pattern361(&target)) {
            wallpaper_note361="Pattern loaded.";
            InvalidateRect(dialog,&grid361,1);
        } else wallpaper_note361="Open a black and white BMP up to 16 x 16.";
    } else {
        char name[13];
        const char *label=leaf361(target.path);
        if (target.drive!='D') { fat_name361(name,label); label=name; }
        choose_image361(&target,label);
    }
}

static void pattern_command361(unsigned id)
{
    switch (id) {
    case PAT_BLACK361: case PAT_WHITE361:
        brush_white361=id==PAT_WHITE361;
        wallpaper_note361=brush_white361?"Brush: white":"Brush: black";
        break;
    case PAT_INVERT361: case PAT_CLEAR361:
        for (unsigned i=0;i<sizeof edit_pattern361;++i)
            edit_pattern361[i]=id==PAT_CLEAR361?1:!edit_pattern361[i];
        InvalidateRect(dialog,&grid361,1);
        break;
    case PAT_LOAD361: open_picker361(PICK_PATTERN361); break;
    case PAT_SAVE361: save_pattern361(); break;
    case PAT_CANCEL361: wallpaper_modal361=0; break;
    case PAT_USE361:
        for (unsigned i=0;i<sizeof pattern361;++i) pattern361[i]=edit_pattern361[i];
        pattern_ready361=1; wallpaper_choice361=1; wallpaper_modal361=0;
        wallpaper_note361="Pattern selected. Click Apply to fill the desktop.";
        break;
    }
}

static int pattern_pointer361(const panel159_wire *p)
{
    if (view!=PATTERN_VIEW361) return 0;
    int x=(int16_t)p->a-4-grid361.left, y=(int16_t)(p->a>>16)-24-grid361.top;
    int in=x>=0 && x<192 && y>=0 && y<192;
    if (p->op==MDI_DOWN && in) {
        pattern_drag361=p->b!=UINT32_MAX;
        host.captured=pattern_drag361;
    } else if (p->op==MDI_UP && pattern_drag361) {
        pattern_drag361=host.captured=0;
        return 1;
    } else if (p->op!=MDI_MOVE || !pattern_drag361) return 0;
    if (in) {
        unsigned cell=(unsigned)(y/12)*WALL361_PATTERN+(unsigned)(x/12);
        unsigned value=p->op==MDI_DOWN && p->b==UINT32_MAX?1u:(unsigned)brush_white361;
        if (edit_pattern361[cell]!=value) {
            edit_pattern361[cell]=(uint8_t)value;
            int left=grid361.left+x/12*12, top=grid361.top+y/12*12;
            REDE_RECT r={left,top,left+12,top+12};
            InvalidateRect(dialog,&r,1);
        }
    }
    return 1;
}
