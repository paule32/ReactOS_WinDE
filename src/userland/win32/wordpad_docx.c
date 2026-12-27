/* Native WordprocessingML main-story conversion. ZIP parts are consumed
 * in memory; relationships never escape the package or access the host. */
#include "wordpad_docx.h"
#include "../shell32/heap.h"

typedef unsigned char byte;
#include "wordpad_zip369.h"
#include "wordpad_xml369.h"

enum { FONT_SET=1, SIZE_SET=2, ALIGN_SET=4, BOLD=1, ITALIC=2,
       UNDER=4, STRIKE=8, SUB=16, SUP=32, COLOR=448,
       DOCX_STYLES=512, PART_CAP=256, STYLE_ID=80 };
static const unsigned palette369[]={0x000000,0xff0000,0x008000,0x0000ff,
                                    0x404040,0x800080,0xff8000,0x008080};

enum { MAIN_PART, STYLE_PART, THEME_PART };
typedef struct { char paths[3][PART_CAP]; const char *from; } relations369;

static int part_name(const char *source,const char *target,char out[PART_CAP])
{
    unsigned at=0;
    if (*target=='/') ++target;
    else {
        unsigned prefix=0;
        for (unsigned i=0;source[i];++i) if (source[i]=='/') prefix=i+1;
        if (prefix>=PART_CAP) return 0;
        copy369(out,source,prefix); at=prefix;
    }
    while (*target) {
        const char *end=target;
        while (*end && *end!='/') {
            if ((unsigned char)*end<32 || *end=='\\' || *end==':' || *end=='?' ||
                *end=='#' || *end=='%') return 0;
            ++end;
        }
        unsigned n=(unsigned)(end-target);
        if (!n) return 0;
        if (n==2 && equal_bytes(target,"..",2)) {
            if (!at) return 0;
            --at;
            while (at && out[at-1]!='/') --at;
        } else if (!(n==1 && *target=='.')) {
            if (n+1>=PART_CAP-at) return 0;
            copy369(out+at,target,n); at+=n;
            if (*end) out[at++]='/';
        }
        target=*end?end+1:end;
    }
    if (!at || out[at-1]=='/') return 0;
    out[at]=0;
    return 1;
}
static int rel_type(xslice type,const char *tail)
{
    static const char *const prefixes[]={
        "http://schemas.openxmlformats.org/officeDocument/2006/relationships/",
        "http://purl.oclc.org/ooxml/officeDocument/relationships/"
    };
    for (unsigned i=0;i<2;++i) {
        unsigned n=string_len(prefixes[i]);
        if (type.n>n && equal_bytes(type.p,prefixes[i],n) &&
            slice_is((xslice){type.p+n,type.n-n},tail)) return 1;
    }
    return 0;
}
static int relationship_start(void *ctx,const xml369 *x)
{
    relations369 *r=ctx;
    if (x->depth==1) return is_elem(x,0,NS_REL,"Relationships");
    if (x->depth!=2 || !is_elem(x,1,NS_REL,"Relationship")) return 1;
    xslice type=attribute(x,NS_OTHER,"Type");
    int kind=rel_type(type,"officeDocument")?MAIN_PART:rel_type(type,"styles")?STYLE_PART:
             rel_type(type,"theme")?THEME_PART:-1;
    if (kind<0 || (kind==MAIN_PART && *r->from) || (kind!=MAIN_PART && !*r->from)) return 1;
    xslice mode=attribute(x,NS_OTHER,"TargetMode");
    if (mode.n && !slice_is(mode,"Internal")) return kind!=MAIN_PART;
    char target[PART_CAP];
    return !r->paths[kind][0] && xml_value(attribute(x,NS_OTHER,"Target"),target,sizeof target) &&
           part_name(r->from,target,r->paths[kind]);
}
typedef struct { const char *target; int found; } content369;
static int content_start(void *ctx,const xml369 *x)
{
    content369 *c=ctx;
    if (x->depth==1) return is_elem(x,0,NS_CT,"Types");
    if (x->depth!=2 || !is_elem(x,1,NS_CT,"Override")) return 1;
    char name[PART_CAP];
    if (!xml_value(attribute(x,NS_OTHER,"PartName"),name,sizeof name)) return 1;
    if (name[0]!='/' || !equal_string(name+1,c->target)) return 1;
    if (c->found) return 0;
    c->found=slice_is(attribute(x,NS_OTHER,"ContentType"),
        "application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml");
    return c->found;
}

typedef struct {
    unsigned mask,font,size,align,bits,bitmask;
} format369;
typedef struct {
    char id[STYLE_ID],based[STYLE_ID];
    format369 fmt;
    unsigned character;
} style369;
typedef struct {
    xml369 xml;
    zip369 zip;
    relations369 relationships;
    wordpad_rich_document *out;
    format369 defaults;
    style369 styles[DOCX_STYLES];
    unsigned count;
    char normal[STYLE_ID],theme_font[2][WP_FONT_NAME];
    char p_id[STYLE_ID],r_id[STYLE_ID];
    format369 para,mark,run;
    unsigned p_depth,r_depth,t_depth,ppr,rpr,skip,paragraphs,style_depth;
    uint32_t tail;
    uint16_t tail_style;
    wordpad_doc_result error;
} docx_reader;

static unsigned lower369(unsigned c) { return c>='A' && c<='Z' ? c+32 : c; }
static int same_font(const char *a,const char *b)
{
    while (*a && lower369((byte)*a)==lower369((byte)*b)) { ++a; ++b; }
    return lower369((byte)*a)==lower369((byte)*b);
}
static unsigned classify_font(const char *name)
{
    static const char *const mono[]={"Consolas","Courier","Courier New","Liberation Mono","DejaVu Sans Mono"};
    static const char *const serif[]={"Times New Roman","Times","Cambria","Georgia","Liberation Serif","DejaVu Serif"};
    for (unsigned i=0;i<sizeof mono/sizeof *mono;++i) if (same_font(name,mono[i])) return WP_MONO;
    for (unsigned i=0;i<sizeof serif/sizeof *serif;++i) if (same_font(name,serif[i])) return WP_SERIF;
    return WP_SANS;
}
static unsigned add_font(docx_reader *r,const char *name)
{
    wordpad_fonts *f=&r->out->fonts;
    unsigned at=0;
    for (;at<f->count;++at) if (same_font(name,f->entries[at].name)) return at;
    if (at==WP_FONTS) { r->error=DOC_LIMIT; return 0; }
    copy369(f->entries[at].name,name,string_len(name)+1);
    f->entries[at].family=(uint8_t)classify_font(name);
    ++f->count;
    return at;
}
static int theme_start(void *ctx,const xml369 *x)
{
    docx_reader *r=ctx;
    unsigned n=x->depth;
    if (n==1) return is_elem(x,0,NS_DRAW,"theme");
    if (n>=3 && is_elem(x,n-1,NS_DRAW,"latin") && is_elem(x,n-3,NS_DRAW,"fontScheme")) {
        int f=is_elem(x,n-2,NS_DRAW,"majorFont")?0:is_elem(x,n-2,NS_DRAW,"minorFont")?1:-1;
        if (f>=0) return xml_value(attribute(x,NS_OTHER,"typeface"),r->theme_font[f],WP_FONT_NAME);
    }
    return 1;
}
static unsigned integer(xslice value,unsigned max)
{
    unsigned n=0;
    for (unsigned i=0;i<value.n;++i) {
        unsigned c=(byte)value.p[i];
        if (c<'0' || c>'9' || n>max/10) return 0;
        n=n*10+c-'0';
        if (n>max) return 0;
    }
    return n;
}
static unsigned nearest_color(xslice value)
{
    if (value.n!=6) return 0;
    unsigned rgb=0;
    for (unsigned i=0;i<6;++i) {
        unsigned c=lower369((byte)value.p[i]);
        if (c>='0'&&c<='9') c-='0';
        else if (c>='a'&&c<='f') c=c-'a'+10;
        else return 0;
        rgb=(rgb<<4)|c;
    }
    unsigned best=0,dist=0xffffffffu;
    for (unsigned i=0;i<8;++i) {
        unsigned d=0;
        for (unsigned shift=0;shift<24;shift+=8) {
            int diff=(int)((rgb>>shift)&255)-(int)((palette369[i]>>shift)&255);
            d+=(unsigned)(diff*diff);
        }
        if (d<dist) { best=i; dist=d; }
    }
    return best<<6;
}
static void apply_prop(docx_reader *r,format369 *f,const xml369 *x,int paragraph)
{
    const xelem *e=&x->stack[x->depth-1];
    if (e->ns!=NS_W) return;
    xslice name=e->name,value=attribute(x,NS_W,"val");
    if (paragraph) {
        if (slice_is(name,"jc")) {
            f->mask|=ALIGN_SET;
            f->align=slice_is(value,"center")?WP_CENTER:
                     slice_is(value,"right")||slice_is(value,"end")?WP_RIGHT:
                     slice_is(value,"both")||slice_is(value,"distribute")?WP_JUSTIFY:WP_LEFT;
        }
        return;
    }
    if (slice_is(name,"rFonts")) {
        xslice family=attribute(x,NS_W,"ascii"),theme=attribute(x,NS_W,"asciiTheme");
        if (!family.n) family=attribute(x,NS_W,"hAnsi");
        if (!family.n) family=attribute(x,NS_W,"eastAsia");
        if (!family.n) family=attribute(x,NS_W,"cs");
        if (!theme.n) theme=attribute(x,NS_W,"hAnsiTheme");
        if (!theme.n) theme=attribute(x,NS_W,"eastAsiaTheme");
        int kind=theme.n>=5 && equal_bytes(theme.p,"major",5)?0:
                 theme.n>=5 && equal_bytes(theme.p,"minor",5)?1:-1;
        char font[WP_FONT_NAME];
        if (kind>=0 && r->theme_font[kind][0]) {
            f->font=add_font(r,r->theme_font[kind]); f->mask|=FONT_SET;
        } else if (family.n) {
            if (!xml_value(family,font,sizeof font)) { r->error=DOC_LIMIT; return; }
            f->font=add_font(r,font); f->mask|=FONT_SET;
        }
    } else if (slice_is(name,"sz") || (slice_is(name,"szCs") && !(f->mask&SIZE_SET))) {
        unsigned n=integer(value,32767);
        if (n) { f->mask|=SIZE_SET; f->size=n; }
    } else {
        unsigned mask=0,bits=0;
        if (slice_is(name,"b")) mask=BOLD;
        else if (slice_is(name,"i")) mask=ITALIC;
        else if (slice_is(name,"strike") || slice_is(name,"dstrike")) mask=STRIKE;
        else if (slice_is(name,"u")) mask=UNDER;
        if (mask && !slice_is(value,"0") && !slice_is(value,"false") &&
            !slice_is(value,"off") && !slice_is(value,"none")) bits=mask;
        if (slice_is(name,"vertAlign")) {
            mask=SUB|SUP; bits=slice_is(value,"subscript")?SUB:slice_is(value,"superscript")?SUP:0;
        } else if (slice_is(name,"color")) {
            mask=COLOR; bits=nearest_color(value);
        }
        f->bitmask|=mask;
        f->bits=(f->bits&~mask)|bits;
    }
}

static void merge(format369 *d,const format369 *s)
{
    if (s->mask&FONT_SET) d->font=s->font;
    if (s->mask&SIZE_SET) d->size=s->size;
    if (s->mask&ALIGN_SET) d->align=s->align;
    d->mask|=s->mask; d->bitmask|=s->bitmask;
    d->bits=(d->bits&~s->bitmask)|s->bits;
}
static void merge_style(docx_reader *r,format369 *fmt,const char *id,unsigned character)
{
    const style369 *parents[64];
    unsigned depth=0;
    while (*id && depth<sizeof parents/sizeof *parents) {
        const style369 *style=0;
        for (unsigned i=0;i<r->count;++i)
            if (r->styles[i].character==character && equal_string(id,r->styles[i].id)) {
                style=&r->styles[i]; break;
            }
        if (!style || (depth && style==parents[depth-1])) break;
        parents[depth++]=style;
        id=style->based;
    }
    while (depth) merge(fmt,&parents[--depth]->fmt);
}
static int style_start(void *ctx,const xml369 *x)
{
    docx_reader *r=ctx;
    unsigned n=x->depth;
    if (n==1) return is_elem(x,0,NS_W,"styles");
    if (n==2 && is_elem(x,1,NS_W,"style")) {
        xslice type=attribute(x,NS_W,"type");
        if (!slice_is(type,"paragraph") && !slice_is(type,"character")) return 1;
        if (r->count==DOCX_STYLES) { r->error=DOC_LIMIT; return 0; }
        style369 *style=&r->styles[r->count];
        if (!xml_value(attribute(x,NS_W,"styleId"),style->id,sizeof style->id)) {
            r->error=DOC_LIMIT; return 0;
        }
        if (!style->id[0]) return 1;
        style->character=slice_is(type,"character");
        xslice def=attribute(x,NS_W,"default");
        if (!style->character&&(slice_is(def,"1")||slice_is(def,"true"))) {
            copy369(r->normal,style->id,string_len(style->id)+1);
        }
        ++r->count; r->style_depth=n;
    } else if (r->style_depth) {
        style369 *s=&r->styles[r->count-1];
        if (n==3 && is_elem(x,2,NS_W,"basedOn")) {
            if (!xml_value(attribute(x,NS_W,"val"),s->based,sizeof s->based)) {
                r->error=DOC_LIMIT; return 0;
            }
        } else if (n==4 && is_elem(x,2,NS_W,"rPr")) apply_prop(r,&s->fmt,x,0);
        else if (n==4 && is_elem(x,2,NS_W,"pPr")) apply_prop(r,&s->fmt,x,1);
    } else if (n==5 && is_elem(x,1,NS_W,"docDefaults")) {
        if (is_elem(x,2,NS_W,"rPrDefault")&&is_elem(x,3,NS_W,"rPr")) apply_prop(r,&r->defaults,x,0);
        if (is_elem(x,2,NS_W,"pPrDefault")&&is_elem(x,3,NS_W,"pPr")) apply_prop(r,&r->defaults,x,1);
    }
    return r->error==DOC_OK;
}
static int style_end(void *ctx,const xml369 *x)
{
    docx_reader *r=ctx;
    if (x->depth==r->style_depth) r->style_depth=0;
    return 1;
}

static int reserve_docx(docx_reader *r,unsigned need)
{
    wordpad_document *d=&r->out->doc;
    if (need<=d->capacity) return 1;
    if (need>WORDPAD_DOC_LIMIT) { r->error=DOC_LIMIT; return 0; }
    unsigned cap=d->capacity?d->capacity*2:4096;
    if (cap<need) cap=need;
    void *heap=GetProcessHeap();
    char *text=HeapReAlloc(heap,0,d->text,cap);
    if (!text) goto oom;
    d->text=text;
    uint16_t *styles=HeapReAlloc(heap,0,d->styles,cap*sizeof *styles);
    if (!styles) goto oom;
    d->styles=styles;
    uint32_t *attrs=HeapReAlloc(heap,0,r->out->attrs,cap*sizeof *attrs);
    if (!attrs) goto oom;
    r->out->attrs=attrs; d->capacity=cap;
    return 1;
oom:
    r->error=DOC_MEMORY;
    return 0;
}

static int append_docx(docx_reader *r,unsigned c,uint32_t attr,unsigned style)
{
    char utf[4];
    unsigned n=wordpad_utf8_write(utf,c);
    wordpad_document *d=&r->out->doc;
    if (!reserve_docx(r,d->length+n+1)) return 0;
    for (unsigned i=0;i<n;++i) {
        unsigned at=d->length++;
        d->text[at]=utf[i];
        d->styles[at]=(uint16_t)style;
        r->out->attrs[at]=attr;
    }
    return 1;
}
static format369 resolved(docx_reader *r,int paragraph_mark)
{
    format369 fmt=r->defaults;
    merge_style(r,&fmt,r->p_id[0]?r->p_id:r->normal,0);
    merge(&fmt,&r->para);
    if (paragraph_mark) merge(&fmt,&r->mark);
    else {
        merge_style(r,&fmt,r->r_id,1);
        merge(&fmt,&r->run);
    }
    return fmt;
}
static unsigned format_attr(format369 f) { return wp_attr(f.font,f.size?f.size:WP_DEFAULT_SIZE,f.align); }
static int ignored_story(const xelem *e)
{
    if (e->ns==NS_MC && slice_is(e->name,"AlternateContent")) return 1;
    if (e->ns!=NS_W) return e->ns==NS_DRAW;
    return slice_is(e->name,"drawing")||slice_is(e->name,"pict")||slice_is(e->name,"object")||
           slice_is(e->name,"del")||slice_is(e->name,"moveFrom")||slice_is(e->name,"txbxContent")||
           slice_is(e->name,"pPrChange")||slice_is(e->name,"rPrChange");
}
static int document_start(void *ctx,const xml369 *x)
{
    docx_reader *r=ctx;
    unsigned n=x->depth;
    const xelem *e=&x->stack[n-1];
    if (n==1) return is_elem(x,0,NS_W,"document");
    if (r->skip) return 1;
    if (!is_elem(x,1,NS_W,"body")) return 1;
    if (ignored_story(e)) { r->skip=n; return 1; }
    if (e->ns!=NS_W) return 1;
    if (!r->p_depth && slice_is(e->name,"p")) {
        if (r->paragraphs++ && !append_docx(r,'\n',r->tail,r->tail_style)) return 0;
        r->p_depth=n; r->p_id[0]=0;
        r->para=(format369){0}; r->mark=(format369){0};
    } else if (r->p_depth) {
        if (n==r->p_depth+1 && slice_is(e->name,"pPr")) r->ppr=n;
        else if (r->ppr) {
            if (n==r->ppr+1 && slice_is(e->name,"pStyle")) {
                if (!xml_value(attribute(x,NS_W,"val"),r->p_id,sizeof r->p_id)) return 0;
            } else if (n==r->ppr+1) apply_prop(r,&r->para,x,1);
            else if (n==r->ppr+2 && is_elem(x,n-2,NS_W,"rPr")) apply_prop(r,&r->mark,x,0);
        } else if (!r->r_depth && slice_is(e->name,"r")) {
            r->r_depth=n; r->r_id[0]=0; r->run=(format369){0};
        } else if (r->r_depth && n==r->r_depth+1) {
            if (slice_is(e->name,"rPr")) r->rpr=n;
            else if (slice_is(e->name,"t")) r->t_depth=n;
            else if (slice_is(e->name,"tab")||slice_is(e->name,"br")||slice_is(e->name,"cr")) {
                format369 fmt=resolved(r,0);
                unsigned c=slice_is(e->name,"tab")?'\t':'\n';
                return append_docx(r,c,format_attr(fmt)|(c=='\n'?WP_SOFT_BREAK:0),fmt.bits);
            } else if (slice_is(e->name,"noBreakHyphen")||slice_is(e->name,"softHyphen")) {
                format369 fmt=resolved(r,0);
                return append_docx(r,slice_is(e->name,"noBreakHyphen")?0x2011:0xad,
                                   format_attr(fmt),fmt.bits);
            }
        } else if (r->rpr && n==r->rpr+1) {
            if (slice_is(e->name,"rStyle")) {
                if (!xml_value(attribute(x,NS_W,"val"),r->r_id,sizeof r->r_id)) return 0;
            } else apply_prop(r,&r->run,x,0);
        }
    }
    return r->error==DOC_OK;
}
static int document_text(void *ctx,const xml369 *x,xslice text,int literal)
{
    docx_reader *r=ctx;
    if (r->skip || !r->t_depth || x->depth!=r->t_depth) return 1;
    format369 fmt=resolved(r,0);
    uint32_t attr=format_attr(fmt);
    while (text.n) {
        unsigned c;
        if (!xml_get(&text,literal,&c)) return 0;
        if (c=='\r' || c=='\n') {
            if (c=='\r' && text.n && *text.p=='\n') { ++text.p; --text.n; }
            c=' ';
        }
        if (!append_docx(r,c,attr,fmt.bits)) return 0;
    }
    return 1;
}
static int document_end(void *ctx,const xml369 *x)
{
    docx_reader *r=ctx;
    unsigned n=x->depth;
    if (r->skip) { if (n==r->skip) r->skip=0; return 1; }
    if (n==r->t_depth) r->t_depth=0;
    if (n==r->rpr) r->rpr=0;
    if (n==r->ppr) r->ppr=0;
    if (n==r->r_depth) r->r_depth=0;
    if (n==r->p_depth) {
        format369 fmt=resolved(r,1);
        r->tail=format_attr(fmt); r->tail_style=(uint16_t)fmt.bits; r->p_depth=0;
    }
    return 1;
}

static wordpad_doc_result read_part(docx_reader *r,const char *path,int required,
                                    const xhandler *handler,void *context)
{
    byte *data=0;
    unsigned size;
    wordpad_doc_result result=zip_read369(&r->zip,path,&data,&size,required);
    if (result==DOC_OK && data) {
        result=xml_utf16(&data,&size);
        if (result==DOC_OK && !parse_xml369(&r->xml,data,size,handler,context))
            result=r->error==DOC_OK?DOC_INVALID:r->error;
    }
    if (data) HeapFree(GetProcessHeap(),0,data);
    return result;
}

wordpad_doc_result wordpad_docx_read(const void *file,unsigned size,wordpad_rich_document *out)
{
    *out=(wordpad_rich_document){0};
    if (size>WORDPAD_DOC_LIMIT) return DOC_LIMIT;
    docx_reader *r=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof *r);
    if (!r) return DOC_MEMORY;
    r->out=out; r->defaults.size=WP_DEFAULT_SIZE; r->tail=WP_DEFAULT_ATTR;
    wordpad_fonts_init(&out->fonts);
    wordpad_doc_result result=zip_open369(&r->zip,file,size);
    if (result!=DOC_OK) goto finish;
    static const xhandler rels={relationship_start,0,0}, ct={content_start,0,0};
    static const xhandler theme={theme_start,0,0}, styles={style_start,0,style_end};
    static const xhandler document={document_start,document_text,document_end};
    r->relationships.from="";
    result=read_part(r,"_rels/.rels",1,&rels,&r->relationships);
    if (result!=DOC_OK) goto finish;
    const char *main=r->relationships.paths[MAIN_PART];
    if (!*main) { result=DOC_VERSION; goto finish; }
    content369 c={main,0};
    result=read_part(r,"[Content_Types].xml",1,&ct,&c);
    if (result!=DOC_OK) goto finish;
    if (!c.found) { result=DOC_VERSION; goto finish; }

    char relpath[PART_CAP];
    unsigned at=0,len=string_len(main);
    for (unsigned i=0;i<len;++i) if (main[i]=='/') at=i+1;
    if (len+11>=sizeof relpath) { result=DOC_LIMIT; goto finish; }
    copy369(relpath,main,at);
    copy369(relpath+at,"_rels/",6);
    copy369(relpath+at+6,main+at,len-at);
    copy369(relpath+len+6,".rels",6);
    r->relationships.from=main;
    result=read_part(r,relpath,0,&rels,&r->relationships);
    if (result!=DOC_OK) goto finish;
    if (r->relationships.paths[THEME_PART][0]) {
        result=read_part(r,r->relationships.paths[THEME_PART],0,&theme,r);
        if (result!=DOC_OK) goto finish;
    }
    if (r->relationships.paths[STYLE_PART][0]) {
        result=read_part(r,r->relationships.paths[STYLE_PART],0,&styles,r);
        if (result!=DOC_OK) goto finish;
    }
    result=read_part(r,main,1,&document,r);
    if (result==DOC_OK) {
        unsigned n=out->doc.length;
        if (!reserve_docx(r,n+1)) { result=r->error; goto finish; }
        out->doc.text[n]=0; out->doc.styles[n]=r->tail_style; out->attrs[n]=r->tail;
    }
finish:
    HeapFree(GetProcessHeap(),0,r);
    if (result!=DOC_OK) {
        if (out->doc.text) HeapFree(GetProcessHeap(),0,out->doc.text);
        if (out->doc.styles) HeapFree(GetProcessHeap(),0,out->doc.styles);
        if (out->attrs) HeapFree(GetProcessHeap(),0,out->attrs);
        *out=(wordpad_rich_document){0};
    }
    return result;
}

typedef struct { char *out; unsigned at; wordpad_doc_result error; } xml_output;
static void xml_emit(xml_output *x,const char *s,unsigned n)
{
    if (!in_range(WORDPAD_DOC_LIMIT,x->at,n)) { x->error=DOC_LIMIT; return; }
    if (x->out) copy369(x->out+x->at,s,n);
    x->at+=n;
}
static void xml_string(xml_output *x,const char *s) { xml_emit(x,s,string_len(s)); }
static void xml_integer(xml_output *x,unsigned n)
{
    char out[10];
    unsigned at=sizeof out;
    do { out[--at]=(char)('0'+n%10); n/=10; } while (n);
    xml_emit(x,out+at,sizeof out-at);
}
static void xml_escape(xml_output *x,unsigned c)
{
    switch (c) {
    case '&': xml_string(x,"&amp;"); break;
    case '<': xml_string(x,"&lt;"); break;
    case '>': xml_string(x,"&gt;"); break;
    case '"': xml_string(x,"&quot;"); break;
    case '\'': xml_string(x,"&apos;"); break;
    default: {
        if (!xml_char(c)) { x->error=DOC_INVALID; return; }
        char buf[4]; unsigned n=wordpad_utf8_write(buf,c);
        xml_emit(x,buf,n);
        break;
    }
    }
}
static void emit_text(xml_output *x,const char *s,unsigned n)
{
    while (n && x->error==DOC_OK) {
        unsigned c,bytes=wordpad_utf8_read(s,n,&c);
        if (!bytes) { x->error=DOC_INVALID; return; }
        xml_escape(x,c); s+=bytes; n-=bytes;
    }
}

static void write_properties(xml_output *x,uint32_t attrs,unsigned style,const wordpad_fonts *fonts)
{
    xml_string(x,"<w:rPr><w:rFonts w:ascii=\"");
    unsigned font=wp_font(attrs);
    const char *name=font<fonts->count?fonts->entries[font].name:"Times New Roman";
    unsigned n=0;
    while (n<WP_FONT_NAME && name[n]) ++n;
    if (n==WP_FONT_NAME) { x->error=DOC_INVALID; return; }
    emit_text(x,name,n);
    xml_string(x,"\" w:hAnsi=\"");
    emit_text(x,name,n);
    xml_string(x,"\" w:eastAsia=\"");
    emit_text(x,name,n);
    xml_string(x,"\" w:cs=\"");
    emit_text(x,name,n);
    xml_string(x,"\"/>");
    if (style&BOLD) xml_string(x,"<w:b/>");
    if (style&ITALIC) xml_string(x,"<w:i/>");
    if (style&STRIKE) xml_string(x,"<w:strike/>");
    if (style&COLOR) {
        xml_string(x,"<w:color w:val=\"");
        static const char hex[]="0123456789ABCDEF";
        unsigned color=palette369[(style&COLOR)>>6];
        for (int shift=20;shift>=0;shift-=4) xml_emit(x,hex+((color>>shift)&15),1);
        xml_string(x,"\"/>");
    }
    unsigned half=wp_size(attrs);
    if (!half) half=WP_DEFAULT_SIZE;
    xml_string(x,"<w:sz w:val=\""); xml_integer(x,half);
    xml_string(x,"\"/><w:szCs w:val=\""); xml_integer(x,half); xml_string(x,"\"/>");
    if (style&UNDER) xml_string(x,"<w:u w:val=\"single\"/>");
    if (style&(SUP|SUB)) xml_string(x,style&SUP?
        "<w:vertAlign w:val=\"superscript\"/>":"<w:vertAlign w:val=\"subscript\"/>");
    xml_string(x,"</w:rPr>");
}

static void emit_document(xml_output *x,const char *text,const uint16_t *styles,
                          const uint32_t *attrs,unsigned n,const wordpad_fonts *fonts)
{
    static const char *const alignment[]={"left","center","right","both"};
    xml_string(x,"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>"
                 "<w:document xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\"><w:body>");
    for (unsigned start=0;;) {
        unsigned end=start;
        while (end<n && (text[end]!='\n' || (attrs && (attrs[end]&WP_SOFT_BREAK)))) ++end;
        uint32_t mark=attrs?attrs[end]:WP_DEFAULT_ATTR;
        unsigned style=styles && end<n?styles[end]:0;
        xml_string(x,"<w:p><w:pPr><w:jc w:val=\"");
        xml_string(x,alignment[wp_align(attrs?attrs[start]:mark)]);
        xml_string(x,"\"/>");
        write_properties(x,mark,style,fonts);
        xml_string(x,"</w:pPr>");
        for (unsigned i=start;i<end && x->error==DOC_OK;) {
            uint32_t a=attrs?attrs[i]:WP_DEFAULT_ATTR;
            unsigned st=styles?styles[i]:0;
            xml_string(x,"<w:r>");
            write_properties(x,a,st,fonts);
            int open=0;
            while (i<end && (!attrs || (a&~WP_SOFT_BREAK)==(attrs[i]&~WP_SOFT_BREAK)) &&
                   (!styles || st==styles[i]) && x->error==DOC_OK) {
                unsigned c,k=wordpad_utf8_read(text+i,end-i,&c);
                if (!k || (c<32 && c!='\n' && c!='\t')) { x->error=DOC_INVALID; break; }
                if (c=='\t' || c=='\n') {
                    if (open) { xml_string(x,"</w:t>"); open=0; }
                    xml_string(x,c=='\t'?"<w:tab/>":"<w:br/>");
                } else {
                    if (!open) { xml_string(x,"<w:t xml:space=\"preserve\">"); open=1; }
                    xml_escape(x,c);
                }
                i+=k;
            }
            if (open) xml_string(x,"</w:t>");
            xml_string(x,"</w:r>");
        }
        xml_string(x,"</w:p>");
        if (end==n || x->error!=DOC_OK) break;
        start=end+1;
    }
    xml_string(x,"<w:sectPr/></w:body></w:document>");
}

typedef struct {
    const char *name,*literal;
    unsigned length,offset,crc;
} zip_part369;

wordpad_doc_result wordpad_docx_write(const char *text,const uint16_t *styles,const uint32_t *attrs,
                                     unsigned length,const wordpad_fonts *fonts,void **file,unsigned *size)
{
    *file=0; *size=0;
    if (length>=WORDPAD_DOC_LIMIT || fonts->count>WP_FONTS) return DOC_LIMIT;
    xml_output measured={0};
    emit_document(&measured,text,styles,attrs,length,fonts);
    if (measured.error!=DOC_OK) return measured.error;
    zip_part369 parts[]={
        {"[Content_Types].xml",
         "<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
         "<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\">"
         "<Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/>"
         "<Default Extension=\"xml\" ContentType=\"application/xml\"/>"
         "<Override PartName=\"/word/document.xml\" "
         "ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml\"/>"
         "</Types>",0,0,0},
        {"_rels/.rels",
         "<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
         "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
         "<Relationship Id=\"rId1\" "
         "Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument\" "
         "Target=\"word/document.xml\"/></Relationships>",0,0,0},
        {"word/document.xml",0,measured.at,0,0},
    };
    unsigned total=ZIP_END369,count=sizeof parts/sizeof *parts;
    for (unsigned i=0;i<count;++i) {
        zip_part369 *p=&parts[i];
        if (p->literal) p->length=string_len(p->literal);
        total+=ZIP_LOCAL369+ZIP_CENTRAL369+2*string_len(p->name)+p->length;
    }
    if (total>WORDPAD_DOC_LIMIT) return DOC_LIMIT;
    byte *data=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,total);
    if (!data) return DOC_MEMORY;
    uint32_t crc[256];
    crc_table(crc);
    unsigned at=0;
    for (unsigned i=0;i<count;++i) {
        zip_part369 *p=&parts[i];
        unsigned name=string_len(p->name);
        byte *l=data+at,*payload=l+ZIP_LOCAL369+name;
        p->offset=at;
        write32(l,0x04034b50); write16(l+4,20); write16(l+12,0x21);
        if (p->literal) copy369(payload,p->literal,p->length);
        else {
            xml_output output={.out=(char *)payload};
            emit_document(&output,text,styles,attrs,length,fonts);
        }
        p->crc=crc_bytes(crc,payload,p->length);
        write32(l+14,p->crc); write32(l+18,p->length); write32(l+22,p->length);
        write16(l+26,name);
        copy369(l+ZIP_LOCAL369,p->name,name);
        at+=ZIP_LOCAL369+name+p->length;
    }
    unsigned central=at;
    for (unsigned i=0;i<count;++i) {
        zip_part369 *p=&parts[i];
        unsigned name=string_len(p->name);
        byte *e=data+at;
        write32(e,0x02014b50); write16(e+4,20); write16(e+6,20); write16(e+14,0x21);
        write32(e+16,p->crc); write32(e+20,p->length); write32(e+24,p->length);
        write16(e+28,name); write32(e+42,p->offset);
        copy369(e+ZIP_CENTRAL369,p->name,name);
        at+=ZIP_CENTRAL369+name;
    }
    byte *end=data+at;
    write32(end,0x06054b50); write16(end+8,count); write16(end+10,count);
    write32(end+12,at-central); write32(end+16,central);
    *file=data; *size=total;
    return DOC_OK;
}
