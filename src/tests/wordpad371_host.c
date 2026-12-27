/* Real TrueType faces behind simulated guest C: and D: file APIs. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../userland/win32/wordpad_kern373.h"
#include "../userland/win32/wordpad_ttf371.h"
#include "../userland/shell32/fsproxy.h"
#include "../userland/shell32/heap.h"
#include "../userland/win32/editor159.c"

typedef struct { u8 *bytes; u32 size; } fixture;
static fixture serif, bold, sans;
static unsigned opened_c, opened_d, metadata_reads;
static editor159_wire view;
static wordpad_draw draws[8];
static _Alignas(16) u8 heap[8 * 1024 * 1024];
static unsigned used;
_Static_assert(sizeof(editor159_wire) < 32768, "Editor wire stays below half the PE stack");

static int memory_read(void *ctx, u32 offset, void *target, u32 len)
{
    fixture *f = ctx;
    if (offset > f->size || len > f->size - offset)
        return -1;
    memcpy(target, f->bytes + offset, len);
    return 0;
}
static fixture read_fixture(const char *path)
{
    FILE *f = fopen(path, "rb");
    assert(f && !fseek(f, 0, SEEK_END));
    long len = ftell(f);
    assert(len > 0 && len < 2 * 1024 * 1024 && !fseek(f, 0, SEEK_SET));
    u8 *data = malloc((size_t)len);
    assert(data && fread(data, 1, (size_t)len, f) == (size_t)len);
    fclose(f);
    return (fixture){data, (u32)len};
}
void *GetProcessHeap(void) { return heap; }
void *HeapAlloc(void *handle, uint32_t flags, uint32_t size)
{
    (void)handle;
    (void)flags;
    unsigned aligned = (size + 15) & ~15u;
    assert(used + 16 + aligned <= sizeof heap);
    unsigned *header = (unsigned *)(heap + used);
    header[0] = size;
    used += 16 + aligned;
    return header + 4;
}
void *HeapReAlloc(void *handle, uint32_t flags, void *ptr, uint32_t size)
{
    void *result = HeapAlloc(handle, flags, size);
    if (ptr)
    {
        unsigned old = ((unsigned *)ptr)[-4];
        memcpy(result, ptr, old < size ? old : size);
    }
    return result;
}
int HeapFree(void *handle, uint32_t flags, void *ptr)
{
    (void)handle;
    (void)flags;
    (void)ptr;
    return 1;
}
int shell_mount54(fat32 *fs, u32 *capacity)
{
    *fs = (fat32){0};
    *capacity = 100;
    return 0;
}
int fat_dos_list(fat32 *f, const char *path, fat_dos_visit visit, void *ctx)
{
    (void)f;
    assert(!strcmp(path,"FONTS      "));
    visit(ctx,"SAMPLE  TTF", 0, 0, serif.size);
    visit(ctx,"BOLD    TTF", 0, 0, bold.size);
    return 0;
}
int fat_open(fat32 *fs, const char *path, fatfile *f)
{
    fixture *source = !strcmp(path,"FONTS      /SAMPLE  TTF") ? &serif :
                       !strcmp(path,"FONTS      /BOLD    TTF") ? &bold : 0;
    if (!source)
        return -1;
    *f = (fatfile){.fs = fs, .size = source->size, .first = source == &bold};
    opened_c++;
    return 0;
}
int fat_seek(fatfile *f, u32 p)
{
    if (p > f->size)
        return -1;
    f->pos = p;
    return 0;
}
int fat_read(fatfile *f, void *out, u32 len, u32 *got)
{
    if (memory_read(f->first ? &bold : &serif, f->pos, out, len))
        return -1;
    *got = len;
    metadata_reads++;
    f->pos += len;
    return 0;
}
uint32_t RedeCdNext(rede_cd56 *r)
{
    assert(!strcmp(r->path,"D:/WIN32/FONTS"));
    r->result = r->offset++ == 0;
    r->size = sans.size;
    strcpy(r->name,"Other.ttf");
    return 0;
}
uint32_t RedeCdStat(rede_cd56 *r)
{
    if (strcmp(r->path,"D:/WIN32/FONTS/Other.ttf"))
        return REDE54_ERR;
    r->size = sans.size;
    opened_d++;
    return 0;
}
uint32_t RedeCdRead(rede_cd56 *r)
{
    if (memory_read(&sans,r->offset,(void *)(uintptr_t)r->buffer,r->length))
        return REDE54_ERR;
    r->result = r->length;
    return 0;
}
static int nonempty(const u8 *image, unsigned n)
{
    while (n--)
        if (*image++ != 0)
            return 1;
    return 0;
}
u32 RedeFsCall(rede_request54 *r) { (void)r; return REDE54_ERR; }
u32 shell_mount_error115(void) { return D115_PROBE; }
int shell_mount_drive69(fat32 *f, u32 *cap, char drive)
{ (void)f; (void)cap; (void)drive; return -1; }
u32 RedeClipboardSize(void) { return 0; }
int RedeClipboardSet(const void *p, u32 n) { (void)p; (void)n; return 0; }
int RedeClipboardGet(void *p, u32 n) { (void)p; (void)n; return 0; }
int fat_create(fat32 *f, const char *path, fatfile *file)
{ (void)f; (void)path; (void)file; return -1; }
int fat_truncate(fatfile *f, u32 size) { (void)f; (void)size; return -1; }
int fat_write_extend(fatfile *f, const void *b, u32 n, u32 *got)
{ (void)f; (void)b; (void)n; (void)got; return -1; }
int fat_dos_attr(fat32 *fs, const char *path, u8 set, u8 clear, u8 *out)
{ (void)fs; (void)path; (void)set; (void)clear; (void)out; return -1; }
static void editor_event(unsigned op, unsigned a, unsigned b)
{
    view.version=ED159_ABI;
    view.op=op;
    view.a=a;
    view.b=b;
    assert(!wordpad_entry(&view));
}
static void proportional_viewport(const char *family)
{
    editor_event(0,0,0);
    strcpy(document.fonts.entries[0].name,family);
    static const char text[]="iWiWiWiWiWiWiWiWiWiWiWiWiWiWiWiW\nii";
    assert(replace161(&document,0,0,text,sizeof text-1));

    /* Confirm on the actual editor entry that a narrow client scrolls in
       pixels and that the only row split is the inserted newline. */
    editor_event(5,(38u<<16)|52u,(6u<<16)|7u);
    assert(document.nowrap && !(view.flags&1) && (view.flags&32));
    assert(view.total_rows==2 && document.index_count==2);
    editor_event(9,0,1);
    const wordpad_draw *draw=(const wordpad_draw *)(uintptr_t)view.wordpad_draw_va;
    assert(draw && view.wordpad_rows[0].count>=3 && view.wordpad_rows[1].count==2);
    unsigned i_width=draw[1].x-draw[0].x;
    unsigned w_width=draw[2].x-draw[1].x;
    assert(draw[0].x==0 && i_width && w_width>i_width*2);
    editor_event(8,0,i_width);
    assert(document.cursor==1 && view.view.col==i_width);
    editor_event(8,1u<<16,i_width+w_width);
    assert(document.cursor==2 && view.wordpad_rows[0].select_lo==i_width &&
           view.wordpad_rows[0].select_hi==i_width+w_width);
    editor_event(9,i_width+2,1);
    draw=(const wordpad_draw *)(uintptr_t)view.wordpad_draw_va;
    assert(view.left==i_width+2 && view.total_rows==2 && draw[0].x<0);

    editor_event(9,0,1);
    editor_event(8,0,i_width);
    editor_event(2,0,0x50); /* cursor down using the same real pixel advance */
    assert(view.view.row==1 && view.view.col==i_width);
    editor_event(3,12,0); /* Stale Word Wrap command cannot reenable wrapping. */
    assert(document.nowrap && view.total_rows==2);
    editor_event(0,0,0);
}
static void check_pairs(ttf *font, int av, int to, int has_legacy)
{
    wp_kerning plan;
    unsigned a, v, t, o, i;
    assert(!ttf_glyph(font,'A',&a) && !ttf_glyph(font,'V',&v));
    assert(!ttf_glyph(font,'T',&t) && !ttf_glyph(font,'o',&o));
    assert(!ttf_glyph(font,'i',&i));
    wp_kerning_init(&plan,font);
    assert(plan.count && !!plan.kern_size == has_legacy);
    assert(wp_kerning_pair(&plan,font,a,v)==av);
    assert(wp_kerning_pair(&plan,font,t,o)==to);
    assert(!wp_kerning_pair(&plan,font,i,i));
    assert(!wp_kerning_pair(&plan,font,a,0));
    if (has_legacy)
    {
        plan.count=0;
        assert(wp_kerning_pair(&plan,font,a,v)==av);
        assert(wp_kerning_pair(&plan,font,t,o)==to);
    }
}
static void kerning_viewport(const char *family)
{
    editor_event(0,0,0);
    strcpy(document.fonts.entries[0].name,family);
    document.typing_extra=wp_attr(0,54,0); /* 27 pt = 36 pixels. */
    static const char text[]="AV iiiiiiiiiiii\nTo\nA\nV\nA\tV";
    assert(replace161(&document,0,0,text,sizeof text-1));
    unsigned a=wp_ttf_advance(&document.fonts,'A',0,36,0);
    unsigned v=wp_ttf_advance(&document.fonts,'V',0,36,0);
    unsigned t=wp_ttf_advance(&document.fonts,'T',0,36,0);
    unsigned o=wp_ttf_advance(&document.fonts,'o',0,36,0);
    unsigned tail=wp_ttf_advance(&document.fonts,' ',0,36,0)+
                  12*wp_ttf_advance(&document.fonts,'i',0,36,0);
    assert(a==26 && v==26 && t==24 && o==22);
    unsigned kerned_a=24, kerned_t=21;
    editor_event(5,(68u<<16)|74u,(4u<<16)|5u);
    assert(document.nowrap && view.total_rows==5 && (view.flags&32));
    assert(view.total_cols==kerned_a+v+tail+1); /* Extra pixel for the final caret. */
    assert(wordpad_line_width(&document,1)==kerned_t+o);
    assert(wordpad_line_width(&document,2)==a); /* Manual newline follows A. */
    assert(wordpad_line_width(&document,3)==v);
    u32 tab=document.index[4].start;
    assert(wordpad_advance(&document,tab)==a);
    assert(wordpad_advance(&document,tab+1)==wp_ttf_advance(&document.fonts,'\t',0,36,0));

    editor_event(9,0,0);
    editor_event(9,0,1);
    const wordpad_draw *draw=(const wordpad_draw *)(uintptr_t)view.wordpad_draw_va;
    assert(draw && draw[0].x==0 && draw[1].x==(int)kerned_a);
    unsigned row1=view.wordpad_rows[1].start;
    assert(view.wordpad_rows[1].count==2 && draw[row1+1].x==(int)kerned_t);
    editor_event(8,0,kerned_a);
    assert(document.cursor==1 && view.view.col==kerned_a);
    editor_event(8,1u<<16,kerned_a+v);
    assert(document.cursor==2 && view.wordpad_rows[0].select_lo==kerned_a &&
           view.wordpad_rows[0].select_hi==kerned_a+v);

    /* Formatting only V tests that the preceding width is invalidated too. */
    editor_event(3,15,0); /* Underline keeps kerning. */
    assert(wordpad_advance(&document,0)==kerned_a);
    editor_event(3,13,0); /* Bold face changes the pair at the style boundary. */
    assert(wordpad_advance(&document,0)==a);
    assert(view.total_cols==a+wp_ttf_advance(&document.fonts,'V',0,36,1)+tail+1);
    editor_event(3,13,0);
    assert(wordpad_advance(&document,0)==kerned_a);

    editor_event(9,kerned_a+2,1);
    draw=(const wordpad_draw *)(uintptr_t)view.wordpad_draw_va;
    assert(view.left==kerned_a+2 && view.total_rows==5 && draw[1].x==-2);
    editor_event(3,12,0);
    assert(document.nowrap && view.total_rows==5);
    editor_event(0,0,0);
}
static const u8 *mask_at(unsigned cell)
{
    unsigned id = draws[cell].mask;
    assert(id && id <= view.wordpad_masks);
    return (const u8 *)(uintptr_t)view.wordpad_mask_va + (id-1)*view.wordpad_cell*view.wordpad_line;
}

int main(int argc, char **argv)
{
    assert(argc == 5 || argc == 6);
    serif = read_fixture(argv[1]);
    bold = read_fixture(argv[2]);
    sans = read_fixture(argv[3]);

    ttf regular, heavy, other;
    assert(!ttf_open(&regular,&serif,memory_read,serif.size));
    assert(!ttf_open(&heavy,&bold,memory_read,bold.size));
    assert(!ttf_open(&other,&sans,memory_read,sans.size));
    check_pairs(&regular,-102,-159,1); /* DejaVu Serif uses GPOS classes. */
    fixture gpos_only=read_fixture(argv[4]);
    ttf gpos_font;
    assert(!ttf_open(&gpos_font,&gpos_only,memory_read,gpos_only.size));
    check_pairs(&gpos_font,-102,-159,0);
    free(gpos_only.bytes);
    if (argc == 6)
    {
        fixture liberation=read_fixture(argv[5]);
        ttf font;
        assert(!ttf_open(&font,&liberation,memory_read,liberation.size));
        check_pairs(&font,-264,-143,1); /* Liberation uses GPOS pair sets. */
        free(liberation.bytes);
    }
    char name[WP_FONT_NAME], bold_name[WP_FONT_NAME];
    unsigned style;
    assert(wp_ttf_name(&regular,name,&style) && !style);
    assert(wp_ttf_name(&heavy,bold_name,&style) && style == 1 && !strcmp(name,bold_name));

    wordpad_fonts fonts;
    wordpad_fonts_init(&fonts);
    strcpy(fonts.entries[0].name,name);
    view.wordpad_cell = 64;
    view.wordpad_line = 28;
    enum { PIXELS = 64 * 28 };
    u8 plain[PIXELS], expected[PIXELS];
    wp_ttf_begin(&view);
    wp_ttf_cell(&view,&draws[2],&fonts,'A',0,24,0);
    wp_ttf_cell(&view,&draws[3],&fonts,'A',0,24,0);
    wp_ttf_cell(&view,&draws[4],&fonts,'A',0,24,1);
    wp_ttf_cell(&view,&draws[5],&fonts,0x00c4,0,24,0);
    wp_ttf_end(&view);
    assert(view.wordpad_masks == 3 && draws[2].mask == draws[3].mask);
    memcpy(plain,mask_at(2),PIXELS);
    assert(nonempty(plain,PIXELS) && memcmp(plain,mask_at(4),PIXELS));
    assert(wp_ttf_mask(&heavy,'A',24,1,0,expected,64,28) && !memcmp(expected,mask_at(4),PIXELS));
    assert(nonempty(mask_at(5),PIXELS) && memcmp(plain,mask_at(5),PIXELS));

    unsigned reads = metadata_reads, opens = opened_c;
    wp_ttf_begin(&view);
    wp_ttf_cell(&view,&draws[2],&fonts,'A',0,24,0);
    wp_ttf_end(&view);
    assert(opened_c == opens && metadata_reads == reads && !memcmp(plain,mask_at(2),PIXELS));

    REDE_OPENFILE_RESULTA picked = {.drive = 'D', .path = "D:/WIN32/FONTS/Other.ttf"};
    int slot = wp_ttf_choose(&picked,&fonts);
    assert(slot >= 3 && opened_d);
    wp_ttf_begin(&view);
    wp_ttf_cell(&view,&draws[0],&fonts,'A',(unsigned)slot,24,0);
    wp_ttf_cell(&view,&draws[1],&fonts,0x10ffff,(unsigned)slot,24,0);
    wp_ttf_end(&view);
    assert(wp_ttf_mask(&other,'A',24,0,0,expected,64,28) && !memcmp(expected,mask_at(0),PIXELS));
    assert(memcmp(plain,mask_at(0),PIXELS) && !draws[1].mask);
    assert(wp_ttf_choose(&picked,&fonts) == slot);
    strcpy(picked.path,"D:/MISSING.TTF");
    assert(wp_ttf_choose(&picked,&fonts) < 0);

    uint32_t attrs[2] = {wp_attr((unsigned)slot,24,0), WP_DEFAULT_ATTR};
    void *rtf;
    unsigned size;
    uint16_t styles[1] = {0};
    assert(wordpad_rtf_write("A",styles,attrs,1,&fonts,&rtf,&size) == DOC_OK);
    wordpad_rtf_document parsed;
    assert(wordpad_rtf_read(rtf,size,&parsed) == DOC_OK);
    assert(!strcmp(parsed.fonts.entries[wp_font(parsed.attrs[0])].name,fonts.entries[slot].name));

    wp_ttf_reset();
    proportional_viewport(name);
    kerning_viewport(name);
    free(serif.bytes);
    free(bold.bytes);
    free(sans.bytes);
    puts("WordPad TTF: proportional advances, kern/GPOS pairs, caret, selection, pixel scrolling and no automatic wrap");
}
