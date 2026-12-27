/* [MS-CFB] storage plus the [MS-DOC] Word 97-2003 main document story.
 * This codec uses explicit little-endian offsets. It does not interpret
 * macros, run fields, load external data or instantiate embedded objects. */
#include "wordpad_doc.h"
#include "../shell32/heap.h"
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmisleading-indentation"
#endif
#include "../printing/rich215.h"
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif

typedef unsigned char byte;
enum { SECTOR = 512, MINI = 64, CUTOFF = 4096, DIR_ENTRY = 128 };
#define CFB_END  0xfffffffeu
#define CFB_FREE 0xffffffffu
#define CFB_FAT  0xfffffffdu
#define CFB_DIF  0xfffffffcu
static const byte cfb_signature[] = {0xd0,0xcf,0x11,0xe0,0xa1,0xb1,0x1a,0xe1};

static unsigned rd16(const byte *p) { return p[0] | ((unsigned)p[1] << 8); }
static unsigned rd32(const byte *p) { return rd16(p) | (rd16(p + 2) << 16); }
static void wr16(byte *p, unsigned value) { p[0]=(byte)value; p[1]=(byte)(value >> 8); }
static void wr32(byte *p, unsigned value) { wr16(p,value); wr16(p+2,value >> 16); }

static void copy_bytes(byte *dst, const byte *src, unsigned size)
{
    while (size--) *dst++ = *src++;
}
static int range(unsigned size, unsigned offset, unsigned count)
{
    return offset <= size && count <= size - offset;
}
static unsigned blocks(unsigned n, unsigned unit) { return (n + unit - 1) / unit; }
static unsigned maximum(unsigned a, unsigned b) { return a > b ? a : b; }

unsigned wordpad_utf8_read(const char *text, unsigned size, unsigned *code)
{
    if (!size) return 0;
    unsigned c = (byte)text[0];
    if (c < 0x80) { *code=c; return 1; }
    if (c < 0xc2 || c > 0xf4) return 0;
    unsigned n = c < 0xe0 ? 2 : c < 0xf0 ? 3 : 4;
    if (size < n) return 0;
    c &= 0x7f >> n;
    for (unsigned i=1; i<n; ++i) {
        byte d=(byte)text[i];
        if ((d & 0xc0) != 0x80) return 0;
        c=(c << 6) | (d & 63);
    }
    if ((n==3 && c<0x800) || (n==4 && c<0x10000) || c>0x10ffff ||
        (c>=0xd800 && c<=0xdfff)) return 0;
    *code=c;
    return n;
}
unsigned wordpad_utf8_write(char *text, unsigned code)
{
    unsigned n = code<0x80 ? 1 : code<0x800 ? 2 : code<0x10000 ? 3 : 4;
    for (unsigned i=n; i>1; --i) {
        text[i-1]=(char)(0x80 | (code & 63));
        code >>= 6;
    }
    static const byte lead[]={0,0,0xc0,0xe0,0xf0};
    text[0]=(char)(lead[n] | code);
    return n;
}
static unsigned ansi_char(byte c);

unsigned wordpad_keyboard_char(unsigned b)
{
    return b<=255 ? ansi_char((byte)b) : b;
}
unsigned wordpad_display_char(unsigned c)
{
    if (c<128) return c;
    switch (c) {
    case 0xc4: case 0xd6: case 0xdc: case 0xdf:
    case 0xe4: case 0xf6: case 0xfc: return c;
    case 0xa0: return ' ';
    case 0x2018: case 0x2019: return '\'';
    case 0x201c: case 0x201d: return '"';
    case 0x2013: case 0x2014: return '-';
    default: return '?';
    }
}

typedef struct {
    const byte *file;
    unsigned sector, count, fat_n, mini_n, dir_n;
    unsigned *fat_ids;
    const byte **dirs;
    byte *mini_fat, *mini_data;
    unsigned mini_bytes;
} compound;

static const byte *sector_at(const compound *c, unsigned id)
{
    return id<c->count ? c->file+(id+1)*c->sector : 0;
}
static unsigned next_sector(const compound *c, unsigned id)
{
    unsigned per=c->sector/4;
    if (id>=c->count || id/per>=c->fat_n) return CFB_FREE;
    return rd32(sector_at(c,c->fat_ids[id/per])+4*(id%per));
}

static int read_fat_ids(compound *c)
{
    unsigned n=0, dif=rd32(c->file+68), dif_n=rd32(c->file+72);
    unsigned per=c->sector/4;
    if (dif_n>c->count) return 0;
    for (; n<c->fat_n && n<109; ++n) {
        unsigned id=rd32(c->file+76+4*n);
        if (!sector_at(c,id)) return 0;
        c->fat_ids[n]=id;
    }
    for (unsigned i=0; i<dif_n; ++i) {
        const byte *page=sector_at(c,dif);
        if (!page || n==c->fat_n) return 0;
        for (unsigned j=0; j<per-1 && n<c->fat_n; ++j) {
            unsigned id=rd32(page+4*j);
            if (!sector_at(c,id)) return 0;
            c->fat_ids[n++]=id;
        }
        dif=rd32(page+c->sector-4);
    }
    if (n!=c->fat_n || (dif_n && dif!=CFB_END)) return 0;
    for (unsigned i=0; i<n; ++i)
        if (next_sector(c,c->fat_ids[i])!=CFB_FAT) return 0;
    return 1;
}

static int read_chain(const compound *c, unsigned id, byte *dst, unsigned size, int mini)
{
    unsigned unit=mini ? MINI : c->sector;
    unsigned fat_entries=c->mini_n*(c->sector/4);
    while (size) {
        const byte *src;
        unsigned n=size<unit ? size : unit;
        if (mini) {
            if (id>=fat_entries || id>=blocks(c->mini_bytes,MINI) ||
                !range(c->mini_bytes,id*MINI,n)) return 0;
            src=c->mini_data+id*MINI;
            id=rd32(c->mini_fat+4*id);
        } else {
            src=sector_at(c,id);
            if (!src) return 0;
            id=next_sector(c,id);
        }
        copy_bytes(dst,src,n);
        dst+=n;
        size-=n;
    }
    return id==CFB_END;
}

static wordpad_doc_result compound_init(compound *c, const byte *file, unsigned size)
{
    if (size<SECTOR) return DOC_INVALID;
    for (unsigned i=0; i<sizeof cfb_signature; ++i)
        if (file[i]!=cfb_signature[i]) return DOC_INVALID;
    unsigned version=rd16(file+26), shift=rd16(file+30);
    if (!((version==3 && shift==9) || (version==4 && shift==12)) ||
        rd16(file+28)!=0xfffe || rd16(file+32)!=6 || rd32(file+56)!=CUTOFF)
        return DOC_INVALID;
    unsigned sector=1u<<shift;
    if (size<2*sector || size%sector) return DOC_INVALID;
    c->file=file;
    c->sector=sector;
    c->count=size/sector-1;
    c->fat_n=rd32(file+44);
    c->mini_n=rd32(file+64);
    if (c->fat_n<blocks(c->count,sector/4) || c->fat_n>c->count || c->mini_n>c->count)
        return DOC_INVALID;
    c->fat_ids=HeapAlloc(GetProcessHeap(),0,c->fat_n*sizeof *c->fat_ids);
    c->dirs=HeapAlloc(GetProcessHeap(),0,c->count*sizeof *c->dirs);
    if (!c->fat_ids || !c->dirs) return DOC_MEMORY;
    if (!read_fat_ids(c)) return DOC_INVALID;
    unsigned id=rd32(file+48);
    while (id!=CFB_END && c->dir_n<c->count) {
        const byte *p=sector_at(c,id);
        if (!p) return DOC_INVALID;
        c->dirs[c->dir_n++]=p;
        id=next_sector(c,id);
    }
    if (id!=CFB_END || !c->dir_n || c->dirs[0][66]!=5) return DOC_INVALID;
    if (version==4 && c->dir_n!=rd32(file+40)) return DOC_INVALID;
    return DOC_OK;
}

static const byte *dir_at(const compound *c, unsigned id)
{
    unsigned per=c->sector/DIR_ENTRY;
    return id/per<c->dir_n ? c->dirs[id/per]+(id%per)*DIR_ENTRY : 0;
}
static unsigned upper(unsigned k) { return k>='a' && k<='z' ? k-32 : k; }

static const byte *find_stream(const compound *c, const char *name, unsigned chars)
{
    /* Follow the root storage's CFB-ordered sibling tree. Nested storages
       may legitimately contain streams with the same names. */
    unsigned id=rd32(c->dirs[0]+76);
    for (unsigned depth=0; depth<64 && id!=CFB_FREE; ++depth) {
        const byte *p=dir_at(c,id);
        if (!p || (p[66]!=1 && p[66]!=2)) return 0;
        unsigned stored=rd16(p+64);
        if (stored<2 || stored>64 || stored%2 || rd16(p+stored-2)) return 0;
        int diff=(int)(2*(chars+1))-(int)stored;
        for (unsigned i=0; !diff && i<chars; ++i)
            diff=(int)upper((byte)name[i])-(int)upper(rd16(p+2*i));
        if (!diff) return p[66]==2 ? p : 0;
        id=rd32(p+(diff<0 ? 68 : 72));
    }
    return 0;
}
static wordpad_doc_result stream_read(compound *c, const byte *dir, byte **out, unsigned *size)
{
    if (!dir || rd32(dir+124)) return DOC_INVALID;
    unsigned n=rd32(dir+120);
    if (!n || n>c->count*c->sector) return DOC_INVALID;
    int mini=n<CUTOFF;
    if (mini && !c->mini_data) {
        const byte *root=c->dirs[0];
        c->mini_bytes=rd32(root+120);
        if (!c->mini_n || !c->mini_bytes || rd32(root+124) ||
            c->mini_bytes>c->count*c->sector) return DOC_INVALID;
        unsigned mf_bytes=c->mini_n*c->sector;
        c->mini_fat=HeapAlloc(GetProcessHeap(),0,mf_bytes);
        c->mini_data=HeapAlloc(GetProcessHeap(),0,c->mini_bytes);
        if (!c->mini_fat || !c->mini_data) return DOC_MEMORY;
        if (!read_chain(c,rd32(c->file+60),c->mini_fat,mf_bytes,0) ||
            !read_chain(c,rd32(root+116),c->mini_data,c->mini_bytes,0))
            return DOC_INVALID;
    }
    *out=HeapAlloc(GetProcessHeap(),0,n);
    if (!*out) return DOC_MEMORY;
    if (!read_chain(c,rd32(dir+116),*out,n,mini)) return DOC_INVALID;
    *size=n;
    return DOC_OK;
}

enum {
    FIB_BYTES=154, FIB_PAIRS=93,
    FIB_STYLE=1, FIB_SECTION=6, FIB_CHP=12, FIB_PAP=13,
    FIB_FONT=15, FIB_DOP=31, FIB_CLX=33,
    SPRM_BOLD=0x0835, SPRM_ITALIC=0x0836, SPRM_STRIKE=0x0837,
    SPRM_UNDERLINE=0x2a3e, SPRM_COLOR_INDEX=0x2a42, SPRM_COLOR=0x6870,
    SPRM_SUB_SUP=0x2a48, SPRM_POSITION=0x4845, SPRM_DOUBLE_STRIKE=0x2a53
};
static const unsigned palette[]={0x000000,0x0000ff,0x008000,0xff0000,
                                 0x404040,0x800080,0x0080ff,0x808000};
static const unsigned word_palette[]={0,0,0xff0000,0xffff00,0x00ff00,0xff00ff,
    0x0000ff,0x00ffff,0xffffff,0x800000,0x808000,0x008000,0x800080,
    0x000080,0x008080,0x808080,0xc0c0c0};

static unsigned nearest_color(unsigned color)
{
    unsigned best=0, distance=0xffffffffu;
    for (unsigned i=0; i<8; ++i) {
        unsigned d=0;
        for (unsigned shift=0; shift<24; shift+=8) {
            int delta=(int)((color>>shift)&255)-(int)((palette[i]>>shift)&255);
            d+=(unsigned)(delta*delta);
        }
        if (d<distance) { best=i; distance=d; }
    }
    return best<<6;
}
static unsigned toggled(unsigned style, unsigned bit, unsigned value)
{
    if (value==0x80) return style;
    if (value==0x81) return style^bit;
    return value==1 ? style|bit : style&~bit;
}
static int read_properties(const byte *p, unsigned n, unsigned *style)
{
    static const byte lengths[]={1,1,2,4,2,2,0,3};
    unsigned st=0;
    while (n>=2) {
        unsigned op=rd16(p);
        p+=2; n-=2;
        unsigned len=lengths[op>>13];
        if (!len) {
            if (!n) return 0;
            len=1+p[0];
            if (op==0xd608 || op==0xd606) {
                if (n<2 || !rd16(p)) return 0;
                len=1+rd16(p);
            }
            if (op==0xc615 && p[0]==255) {
                /* Extended sprmPChgTabs: deletions followed by additions. */
                if (n<3) return 0;
                unsigned add=2+4*p[1];
                if (add>=n) return 0;
                len=add+1+3*p[add];
            }
        }
        if (len>n) return 0;
        switch (op) {
        case SPRM_BOLD: case 0x085c: st=toggled(st,R215_B,p[0]); break;
        case SPRM_ITALIC: case 0x085d: st=toggled(st,R215_I,p[0]); break;
        case SPRM_STRIKE: case SPRM_DOUBLE_STRIKE: st=toggled(st,R215_S,p[0]); break;
        case SPRM_UNDERLINE: st=(st&~R215_U)|(p[0] ? R215_U : 0); break;
        case SPRM_SUB_SUP:
            st=(st&~(R215_SUB|R215_SUP))|(p[0]==1 ? R215_SUP : p[0]==2 ? R215_SUB : 0);
            break;
        case SPRM_POSITION: {
            unsigned v=rd16(p);
            st=(st&~(R215_SUB|R215_SUP))|(v ? (v&0x8000 ? R215_SUB : R215_SUP) : 0);
            break;
        }
        case SPRM_COLOR_INDEX:
            if (p[0]<sizeof word_palette/sizeof *word_palette)
                st=(st&~R215_COLOR)|nearest_color(word_palette[p[0]]);
            break;
        case SPRM_COLOR:
            st=(st&~R215_COLOR)|((rd32(p)>>24) ? 0 : nearest_color(rd32(p)));
            break;
        }
        p+=len; n-=len;
    }
    *style=st;
    return n==0;
}
static const byte *fib_slice(const byte *fib, const byte *table, unsigned table_n,
                             unsigned index, unsigned *size)
{
    unsigned at=FIB_BYTES+8*index, offset=rd32(fib+at);
    *size=rd32(fib+at+4);
    return *size && range(table_n,offset,*size) ? table+offset : 0;
}

typedef struct {
    const byte *word, *plc, *page;
    unsigned word_n, pages, runs, style, first, end;
} character_runs;

static unsigned preceding(const byte *keys, unsigned count, unsigned key)
{
    unsigned a=0, b=count;
    while (a+1<b) {
        unsigned k=a+(b-a)/2;
        if (rd32(keys+4*k)<=key) a=k;
        else b=k;
    }
    return a;
}
static int style_at(character_runs *r, unsigned fc, unsigned *style)
{
    *style=0;
    if (!r->pages || fc<rd32(r->plc) || fc>=rd32(r->plc+4*r->pages)) return 1;
    if (fc>=r->first && fc<r->end) { *style=r->style; return 1; }
    unsigned p=preceding(r->plc,r->pages,fc);
    if (rd32(r->plc+4*p)>fc || rd32(r->plc+4*(p+1))<=fc) return 0;
    unsigned pn=rd32(r->plc+4*(r->pages+1+p));
    if (pn>=r->word_n/SECTOR) return 0;
    const byte *page=r->word+pn*SECTOR;
    if (r->page!=page) {
        r->runs=page[511];
        if (!r->runs || r->runs>101 || rd32(page)!=rd32(r->plc+4*p) ||
            rd32(page+4*r->runs)!=rd32(r->plc+4*(p+1))) return 0;
        for (unsigned i=0; i<r->runs; ++i)
            if (rd32(page+4*i)>=rd32(page+4*(i+1))) return 0;
        r->page=page;
    }
    unsigned k=preceding(page,r->runs,fc);
    unsigned payload=2*page[4*(r->runs+1)+k];
    unsigned st=0;
    if (payload && (payload<5*r->runs+4 || payload>=511 ||
        !range(511,payload+1,page[payload]) ||
        !read_properties(page+payload+1,page[payload],&st))) return 0;
    r->first=rd32(page+4*k); r->end=rd32(page+4*(k+1));
    r->style=*style=st;
    return 1;
}

static unsigned ansi_char(byte c)
{
    static const uint16_t ansi[] = {
        0x20ac,0x0081,0x201a,0x0192,0x201e,0x2026,0x2020,0x2021,
        0x02c6,0x2030,0x0160,0x2039,0x0152,0x008d,0x017d,0x008f,
        0x0090,0x2018,0x2019,0x201c,0x201d,0x2022,0x2013,0x2014,
        0x02dc,0x2122,0x0161,0x203a,0x0153,0x009d,0x017e,0x0178
    };
    return c>=0x80 && c<0xa0 ? ansi[c-0x80] : c;
}

typedef struct {
    wordpad_document doc;
    unsigned surrogate, surrogate_style, field_depth, hidden;
    byte fields[64];
} story;
static int append_code(story *s, unsigned c, unsigned style)
{
    char utf8[4];
    unsigned n=wordpad_utf8_write(utf8,c);
    if (!range(s->doc.capacity-1,s->doc.length,n)) return 0;
    for (unsigned i=0; i<n; ++i) {
        s->doc.styles[s->doc.length]=(uint16_t)style;
        s->doc.text[s->doc.length++]=utf8[i];
    }
    return 1;
}

static int emit_unit(story *s, unsigned c, unsigned st, int last)
{
    /* Preserve displayed field results, skipping field instructions. */
    if (c==0x13 && s->field_depth<sizeof s->fields) {
        s->fields[s->field_depth++]=1; ++s->hidden; return 1;
    }
    if ((c==0x14 || c==0x15) && s->field_depth) {
        byte *field=&s->fields[s->field_depth-1];
        s->hidden-=*field;
        *field=0;
        if (c==0x15) --s->field_depth;
        return 1;
    }
    if (s->hidden) return 1;
    if (s->surrogate) {
        unsigned high=s->surrogate;
        s->surrogate=0;
        if (c>=0xdc00 && c<=0xdfff)
            return append_code(s,0x10000+((high-0xd800)<<10)+c-0xdc00,s->surrogate_style);
        if (!append_code(s,0xfffd,s->surrogate_style)) return 0;
    }
    if (c==13 && last) return 1; /* Mandatory last paragraph mark. */
    if (c>=0xd800 && c<=0xdbff) { s->surrogate=c; s->surrogate_style=st; return 1; }
    if (c>=0xdc00 && c<=0xdfff) c=0xfffd;
    if (c==7 || c==11 || c==12 || c==13) c='\n';
    if (c<32 && c!='\n' && c!='\t') return 1;
    return append_code(s,c,st);
}

static wordpad_doc_result read_story(const byte *word, unsigned word_n, const byte *table,
                                     unsigned table_n, story *s)
{
    unsigned units=rd32(word+76), clx_n, chp_n;
    if (units>WORDPAD_DOC_LIMIT-1) return DOC_LIMIT;
    const byte *clx=fib_slice(word,table,table_n,FIB_CLX,&clx_n);
    if (!clx) return DOC_INVALID;
    while (clx_n && *clx==1) {
        if (clx_n<3 || rd16(clx+1)>clx_n-3) return DOC_INVALID;
        unsigned n=3+rd16(clx+1);
        clx+=n; clx_n-=n;
    }
    if (clx_n<21 || *clx!=2 || rd32(clx+1)!=clx_n-5 || (clx_n-9)%12)
        return DOC_INVALID;
    const byte *pcs=clx+5;
    unsigned pieces=(clx_n-9)/12;
    if (rd32(pcs) || rd32(pcs+4*pieces)<units) return DOC_INVALID;

    character_runs r={.word=word,.word_n=word_n};
    r.plc=fib_slice(word,table,table_n,FIB_CHP,&chp_n);
    if (chp_n) {
        if (!r.plc || chp_n<12 || (chp_n-4)%8) return DOC_INVALID;
        r.pages=(chp_n-4)/8;
        for (unsigned i=0; i<r.pages; ++i)
            if (rd32(r.plc+4*i)>=rd32(r.plc+4*(i+1))) return DOC_INVALID;
    }
    unsigned cap=units*3+1;
    if (cap>WORDPAD_DOC_LIMIT) cap=WORDPAD_DOC_LIMIT;
    s->doc.capacity=cap;
    s->doc.text=HeapAlloc(GetProcessHeap(),0,cap);
    s->doc.styles=HeapAlloc(GetProcessHeap(),0,cap*sizeof *s->doc.styles);
    if (!s->doc.text || !s->doc.styles) return DOC_MEMORY;
    const byte *info=pcs+4*(pieces+1);
    for (unsigned i=0; i<pieces; ++i) {
        unsigned cp=rd32(pcs+4*i), end=rd32(pcs+4*(i+1));
        if (cp>=units) break;
        if (end<=cp) return DOC_INVALID;
        if (end>units) end=units;
        unsigned fc=rd32(info+8*i+2);
        if (fc&0x80000000u) return DOC_INVALID;
        int compressed=(fc&0x40000000u)!=0;
        unsigned stride=compressed ? 1 : 2;
        fc&=0x3fffffffu;
        if (compressed) fc/=2;
        if (!range(word_n,fc,(end-cp)*stride)) return DOC_INVALID;
        for (; cp<end; ++cp,fc+=stride) {
            unsigned st, c=compressed ? ansi_char(word[fc]) : rd16(word+fc);
            if (!style_at(&r,fc,&st)) return DOC_INVALID;
            if (!emit_unit(s,c,st,cp+1==units)) return DOC_LIMIT;
        }
    }
    if (s->surrogate && !append_code(s,0xfffd,s->surrogate_style)) return DOC_LIMIT;
    s->doc.text[s->doc.length]=0;
    return DOC_OK;
}

wordpad_doc_result wordpad_doc_read(const void *file, unsigned size, wordpad_document *out)
{
    *out=(wordpad_document){0};
    if (size>WORDPAD_DOC_LIMIT) return DOC_LIMIT;
    compound c={0};
    story s={0};
    byte *word=0, *table=0;
    unsigned wsize=0, tsize=0;
    wordpad_doc_result result=compound_init(&c,file,size);
    if (result!=DOC_OK) goto done;
    result=stream_read(&c,find_stream(&c,"WordDocument",12),&word,&wsize);
    if (result!=DOC_OK) goto done;
    result=DOC_INVALID;
    if (wsize<32 || rd16(word)!=0xa5ec) goto done;
    unsigned version=rd16(word+2), flags=rd16(word+10);
    if (flags&0x8100) { result=DOC_PASSWORD; goto done; }
    if (version<0xc1 || version>0x112) { result=DOC_VERSION; goto done; }
    if (wsize<FIB_BYTES+8*FIB_PAIRS+2 || rd16(word+32)!=14 ||
        rd16(word+62)!=22 || rd16(word+152)<FIB_PAIRS ||
        !range(wsize,FIB_BYTES,8*rd16(word+152)+2)) goto done;
    result=stream_read(&c,find_stream(&c,(flags&0x200) ? "1Table" : "0Table",6),&table,&tsize);
    if (result==DOC_OK) result=read_story(word,wsize,table,tsize,&s);
done:
    if (result==DOC_OK) *out=s.doc;
    else {
        if (s.doc.text) HeapFree(GetProcessHeap(),0,s.doc.text);
        if (s.doc.styles) HeapFree(GetProcessHeap(),0,s.doc.styles);
    }
    if (word) HeapFree(GetProcessHeap(),0,word);
    if (table) HeapFree(GetProcessHeap(),0,table);
    if (c.fat_ids) HeapFree(GetProcessHeap(),0,c.fat_ids);
    if (c.dirs) HeapFree(GetProcessHeap(),0,c.dirs);
    if (c.mini_fat) HeapFree(GetProcessHeap(),0,c.mini_fat);
    if (c.mini_data) HeapFree(GetProcessHeap(),0,c.mini_data);
    return result;
}

enum {
    DOC_TEXT_FC=1024, CHARS_PER_FKP=16, PARAS_PER_FKP=28,
    CHPX_SLOT=26, PAPX_OFFSET=506, STYLE_SIZE=86,
    FONT_SIZE=76, DOP_SIZE=500, SEPX_SIZE=26,
    SED_SIZE=20, CLX_SIZE=21
};

static void directory_entry(byte *p, const char *name, unsigned type, unsigned color,
                            unsigned left, unsigned child, unsigned start, unsigned size)
{
    unsigned n=0;
    for (; name[n]; ++n) wr16(p+2*n,(byte)name[n]);
    wr16(p+64,2*(n+1));
    p[66]=(byte)type; p[67]=(byte)color;
    wr32(p+68,left); wr32(p+72,CFB_FREE); wr32(p+76,child);
    wr32(p+116,start); wr32(p+120,size);
}

/* Both user streams are padded to the regular-stream cutoff. The size of
   every meaningful Word structure is still specified by the FIB. */
static byte *create_container(unsigned word_size, unsigned table_size, unsigned *size)
{
    unsigned word_n=blocks(word_size,SECTOR), table_n=blocks(table_size,SECTOR);
    unsigned dir_id=word_n+table_n, first_fat=dir_id+1, fat_n=1, dif_n=0;
    for (;;) {
        unsigned needed=blocks(first_fat+fat_n+dif_n,128);
        if (needed==fat_n) break;
        fat_n=needed;
        dif_n=needed>109 ? blocks(needed-109,127) : 0;
    }
    unsigned total=(1+first_fat+fat_n+dif_n)*SECTOR;
    if (total>WORDPAD_DOC_LIMIT) { *size=0; return 0; }
    *size=total;
    byte *file=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,total);
    if (!file) return 0;
    copy_bytes(file,cfb_signature,sizeof cfb_signature);
    wr16(file+24,0x3e); wr16(file+26,3); wr16(file+28,0xfffe);
    wr16(file+30,9); wr16(file+32,6);
    wr32(file+44,fat_n); wr32(file+48,dir_id);
    wr32(file+56,CUTOFF); wr32(file+60,CFB_END);
    wr32(file+68,dif_n ? first_fat+fat_n : CFB_END); wr32(file+72,dif_n);
    for (unsigned i=0; i<109; ++i) wr32(file+76+4*i,i<fat_n ? first_fat+i : CFB_FREE);
    for (unsigned i=0; i<dif_n; ++i) {
        unsigned id=first_fat+fat_n+i;
        byte *dif=file+(id+1)*SECTOR;
        for (unsigned j=0; j<127; ++j) {
            unsigned k=109+127*i+j;
            wr32(dif+4*j,k<fat_n ? first_fat+k : CFB_FREE);
        }
        wr32(dif+508,i+1<dif_n ? id+1 : CFB_END);
    }

    byte *dir=file+(dir_id+1)*SECTOR;
    directory_entry(dir,"Root Entry",5,1,CFB_FREE,1,CFB_END,0);
    /* Word.Document.8 class for the root storage. */
    wr32(dir+80,0x00020906); dir[88]=0xc0; dir[95]=0x46;
    directory_entry(dir+128,"WordDocument",2,1,2,CFB_FREE,0,word_size);
    directory_entry(dir+256,"0Table",2,0,CFB_FREE,CFB_FREE,word_n,table_size);

    byte *fat=file+(first_fat+1)*SECTOR;
    for (unsigned i=0; i<fat_n*128; ++i) {
        unsigned next;
        if (i==word_n-1 || i==dir_id-1 || i==dir_id) next=CFB_END;
        else if (i<dir_id) next=i+1;
        else if (i<first_fat+fat_n) next=CFB_FAT;
        else if (i<first_fat+fat_n+dif_n) next=CFB_DIF;
        else next=CFB_FREE;
        wr32(fat+4*i,next);
    }
    return file;
}
static void fib_pair(byte *word, unsigned i, unsigned offset, unsigned size)
{
    wr32(word+FIB_BYTES+8*i,offset); wr32(word+FIB_BYTES+8*i+4,size);
}
static void wide_name(byte *p, const char *name)
{
    for (; *name; p+=2) wr16(p,(byte)*name++);
}

static void write_defaults(byte *word, byte *table, unsigned cp, unsigned para, unsigned sepx)
{
    /* STSHI, one Normal paragraph STD and fourteen unused fixed slots. */
    wr16(table,18); wr16(table+2,15); wr16(table+4,10);
    wr16(table+6,1); wr16(table+8,1); wr16(table+10,15);
    byte *style=table+20;
    wr16(style,36); wr16(style+2,0x1000); wr16(style+4,0xfff1);
    wr16(style+6,2); wr16(style+8,36); wr16(style+12,6);
    wide_name(style+14,"Normal");
    wr16(style+28,2); /* paragraph UPX with istd=0 */
    wr16(style+32,4); wr16(style+34,0x4a43); wr16(style+36,24);
    fib_pair(word,FIB_STYLE,0,STYLE_SIZE);

    byte *font=table+STYLE_SIZE;
    wr16(font,1); /* font count */
    font[4]=FONT_SIZE-5;
    font[5]=0x16; wr16(font+6,400);
    wide_name(font+44,"Times New Roman");
    fib_pair(word,FIB_FONT,STYLE_SIZE,FONT_SIZE);

    unsigned offset=STYLE_SIZE+FONT_SIZE;
    byte *dop=table+offset;
    wr16(dop+2,4); wr16(dop+10,720);
    wr32(dop+44,cp-1); wr16(dop+48,1); wr32(dop+50,para);
    wr16(dop+80,0x1027);
    fib_pair(word,FIB_DOP,offset,DOP_SIZE);
    offset+=DOP_SIZE;
    byte *sed=table+offset;
    wr32(sed+4,cp); wr32(sed+10,sepx); wr32(sed+16,CFB_FREE);
    fib_pair(word,FIB_SECTION,offset,SED_SIZE);
    offset+=SED_SIZE;
    byte *clx=table+offset;
    clx[0]=2; wr32(clx+1,16); wr32(clx+9,cp); wr32(clx+15,DOC_TEXT_FC);
    fib_pair(word,FIB_CLX,offset,CLX_SIZE);

    /* SEPX: A4, with one-inch margins. */
    wr16(word+sepx,SEPX_SIZE-2);
    static const uint16_t values[]={0xb01f,11906, 0xb020,16838, 0xb021,1440,
                                    0xb022,1440,  0x9023,1440, 0x9024,1440};
    for (unsigned i=0; i<sizeof values/sizeof *values; ++i)
        wr16(word+sepx+2+2*i,values[i]);
}

static byte *operand8(byte *p, unsigned sprm, unsigned val)
{
    wr16(p,sprm); p[2]=(byte)val; return p+3;
}
static unsigned write_properties(byte *p, unsigned style)
{
    byte *out=p;
    if (style&R215_B) p=operand8(p,SPRM_BOLD,1);
    if (style&R215_I) p=operand8(p,SPRM_ITALIC,1);
    if (style&R215_S) p=operand8(p,SPRM_STRIKE,1);
    if (style&R215_U) p=operand8(p,SPRM_UNDERLINE,1);
    if (style&(R215_SUB|R215_SUP))
        p=operand8(p,SPRM_SUB_SUP,style&R215_SUP ? 1 : 2);
    if (style&R215_COLOR) {
        static const byte colors[]={1,6,11,2,16,12,6,10};
        unsigned index=(style&R215_COLOR)>>6;
        p=operand8(p,SPRM_COLOR_INDEX,colors[index]);
        wr16(p,SPRM_COLOR); wr32(p+2,palette[index]); p+=6;
    }
    return (unsigned)(p-out);
}

typedef struct {
    byte *word, *plc;
    unsigned first_page, entries, run_count, limit, stride;
} doc_fkp;

static void put_run(doc_fkp *f, unsigned start, unsigned end, unsigned style)
{
    unsigned page_id=f->run_count/f->limit, i=f->run_count%f->limit;
    byte *page=f->word+(f->first_page+page_id)*SECTOR;
    unsigned count=f->entries-page_id*f->limit;
    if (count>f->limit) count=f->limit;
    unsigned offset=4*(count+1)+f->stride*i;
    if (!i) {
        unsigned pages=blocks(f->entries,f->limit);
        wr32(f->plc+4*page_id,start);
        wr32(f->plc+4*(pages+1+page_id),f->first_page+page_id);
        page[511]=(byte)count;
        if (f->stride==13) page[PAPX_OFFSET+1]=1; /* cb'=1, istd=0 */
    }
    if (f->stride==13)
        page[offset]=PAPX_OFFSET/2;
    else if (style) {
        unsigned pos=510-CHPX_SLOT*(i+1);
        page[offset]=(byte)(pos/2);
        page[pos]=(byte)write_properties(page+pos+1,style);
    }
    wr32(page+4*i,start);
    wr32(page+4*(i+1),end);
    if (++f->run_count==f->entries)
        wr32(f->plc+4*blocks(f->entries,f->limit),end);
}

wordpad_doc_result wordpad_doc_write(const char *text, const uint16_t *styles, unsigned length,
                                      void **file, unsigned *size)
{
    *file=0; *size=0;
    if (length>=WORDPAD_DOC_LIMIT) return DOC_LIMIT;
    unsigned units=1, paras=1, runs=0, last=0;
    for (unsigned i=0; i<length;) {
        unsigned c, n=wordpad_utf8_read(text+i,length-i,&c);
        if (!n || (c<32 && c!='\n' && c!='\t')) return DOC_INVALID;
        unsigned style=styles ? styles[i]&511u : 0;
        if (!i || style!=last) ++runs;
        units+=c>=0x10000 ? 2 : 1;
        if (c=='\n') ++paras;
        last=style; i+=n;
    }
    if (!runs || last) ++runs; /* An unstyled final paragraph mark. */
    unsigned text_end=DOC_TEXT_FC+2*units, sepx=text_end;
    unsigned chp_page=blocks(sepx+SEPX_SIZE,SECTOR);
    unsigned chp_pages=blocks(runs,CHARS_PER_FKP), pap_pages=blocks(paras,PARAS_PER_FKP);
    unsigned pap_page=chp_page+chp_pages;
    unsigned word_size=maximum(CUTOFF,(pap_page+pap_pages)*SECTOR);
    unsigned chp_at=STYLE_SIZE+FONT_SIZE+DOP_SIZE+SED_SIZE+CLX_SIZE;
    unsigned pap_at=chp_at+4+8*chp_pages, table_size=maximum(CUTOFF,pap_at+4+8*pap_pages);
    byte *data=create_container(word_size,table_size,size);
    if (!data) return *size ? DOC_MEMORY : DOC_LIMIT;
    byte *word=data+SECTOR, *table=word+word_size;
    wr16(word,0xa5ec); wr16(word+2,0xc1); wr16(word+6,0x409);
    wr16(word+10,0x1000); wr16(word+12,0xbf);
    wr32(word+24,DOC_TEXT_FC); wr32(word+28,text_end);
    wr16(word+32,14); wr16(word+62,22); wr32(word+64,word_size);
    wr32(word+76,units);
    wr16(word+152,FIB_PAIRS);
    fib_pair(word,FIB_CHP,chp_at,4+8*chp_pages);
    fib_pair(word,FIB_PAP,pap_at,4+8*pap_pages);
    write_defaults(word,table,units,paras,sepx);

    doc_fkp chp={word,table+chp_at,chp_page,runs,0,CHARS_PER_FKP,1};
    doc_fkp pap={word,table+pap_at,pap_page,paras,0,PARAS_PER_FKP,13};
    unsigned fc=DOC_TEXT_FC, run_start=fc, paragraph=fc, style=styles && length ? styles[0]&511u : 0;
    for (unsigned i=0;;) {
        unsigned c=13, n=0, next_style=0;
        if (i<length) {
            n=wordpad_utf8_read(text+i,length-i,&c);
            if (c=='\n') c=13;
            next_style=styles ? styles[i]&511u : 0;
        }
        if (next_style!=style) {
            put_run(&chp,run_start,fc,style);
            style=next_style; run_start=fc;
        }
        if (c>=0x10000) {
            wr16(word+fc,0xd800+((c-0x10000)>>10));
            c=0xdc00+((c-0x10000)&1023);
            fc+=2;
        }
        wr16(word+fc,c);
        fc+=2;
        if (c==13) {
            put_run(&pap,paragraph,fc,0);
            paragraph=fc;
        }
        if (!n) break;
        i+=n;
    }
    put_run(&chp,run_start,fc,style);
    *file=data;
    return DOC_OK;
}
