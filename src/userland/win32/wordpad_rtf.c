/* RTF 1.x main story, font and color tables, and basic style inheritance.
 * Destinations with embedded data are skipped, including exact \bin spans. */
#include "wordpad_rtf.h"
#include "../shell32/heap.h"

enum { BOLD=1, ITALIC=2, UNDER=4, STRIKE=8, SUB=16, SUP=32, COLOR=448 };
enum { RTF_DEPTH=128, RTF_STYLES=160, RTF_COLORS=256 };
typedef unsigned char byte;

static void str_copy(char *out,const char *in)
{
    while ((*out++=*in++)) {}
}
static unsigned lower(unsigned c) { return c>='A' && c<='Z' ? c+32 : c; }
static int same_name(const char *a,const char *b)
{
    while (*a && lower((byte)*a)==lower((byte)*b)) { ++a; ++b; }
    return lower((byte)*a)==lower((byte)*b);
}
static unsigned family_name(const char *name,unsigned fallback)
{
    static const char *const mono[]={"Courier","Courier New","Consolas","Liberation Mono","DejaVu Sans Mono"};
    static const char *const serif[]={"Times","Times New Roman","Georgia","Liberation Serif","DejaVu Serif"};
    static const char *const sans[]={"Arial","Calibri","Tahoma","Verdana","Liberation Sans","DejaVu Sans"};
    for (unsigned i=0;i<5;++i) {
        if (same_name(name,mono[i])) return WP_MONO;
        if (same_name(name,serif[i])) return WP_SERIF;
    }
    for (unsigned i=0;i<6;++i) if (same_name(name,sans[i])) return WP_SANS;
    return fallback;
}
void wordpad_fonts_init(wordpad_fonts *fonts)
{
    fonts->count=3;
    str_copy(fonts->entries[0].name,"Times New Roman");
    str_copy(fonts->entries[1].name,"Arial");
    str_copy(fonts->entries[2].name,"Courier New");
    for (unsigned i=0;i<3;++i) fonts->entries[i].family=(uint8_t)i;
}
unsigned wordpad_rtf_display(unsigned code)
{
    if (code=='\t') return ' ';
    if (code>=32 && code<127) return code;
    for (unsigned i=128;i<=255;++i)
        if (wordpad_keyboard_char(i)==code) return i;
    return '?';
}

typedef struct {
    char word[33];
    int value, has_value;
    unsigned ch;
} token;
enum { TK_TEXT, TK_WORD, TK_OPEN, TK_CLOSE, TK_IGNORE, TK_END, TK_ERROR };
static int letter(unsigned ch) { return (ch>='a' && ch<='z') || (ch>='A' && ch<='Z'); }
static int digit(unsigned ch) { return ch>='0' && ch<='9'; }
static int hex(unsigned ch)
{
    if (digit(ch)) return (int)(ch-'0');
    ch=lower(ch);
    return ch>='a' && ch<='f' ? (int)(ch-'a'+10) : -1;
}
static int next_token(const byte **position,const byte *end,token *t)
{
    const byte *p=*position;
    if (p==end) return TK_END;
    unsigned c=*p++;
    *position=p;
    t->ch=c;
    if (c=='{') return TK_OPEN;
    if (c=='}') return TK_CLOSE;
    if (c=='\r' || c=='\n') return TK_IGNORE;
    if (c!='\\') return TK_TEXT;
    if (p==end) return TK_ERROR;
    c=*p++;
    *position=p;
    if (c=='\'') {
        if (end-p<2 || hex(p[0])<0 || hex(p[1])<0) return TK_ERROR;
        t->ch=(unsigned)(hex(p[0])*16+hex(p[1]));
        *position=p+2;
        return TK_TEXT;
    }
    if (!letter(c)) {
        t->word[0]=(char)c; t->word[1]=0; t->has_value=0;
        return TK_WORD;
    }
    unsigned n=0;
    do {
        if (n<sizeof t->word-1) t->word[n++]=(char)c;
        if (p==end || !letter(*p)) break;
        c=*p++;
    } while (1);
    t->word[n]=0;
    int sign=1;
    if (p<end && *p=='-' && p+1<end && digit(p[1])) { sign=-1; ++p; }
    t->has_value=p<end && digit(*p);
    unsigned value=0;
    while (p<end && digit(*p)) {
        if (value>100000000u) return TK_ERROR;
        value=value*10+(*p++-'0');
    }
    t->value=(int)value*sign;
    if (p<end && *p==' ') ++p;
    *position=p;
    return TK_WORD;
}
static int is(const token *t,const char *s)
{
    const char *p=t->word;
    while (*s && *s==*p) { ++s; ++p; }
    return *s==*p;
}

enum { TEXT, SKIP, FONT_TABLE, COLOR_TABLE, STYLE_TABLE, FIELD };
enum { SET_FONT=1, SET_SIZE=2, SET_ALIGN=4 };
typedef struct {
    int id, based;
    unsigned font, size, align, mask, style, style_mask;
    int character;
} rtf_style;
typedef struct {
    unsigned dest, font, size, align, style, style_mask, mask, uc, codepage;
    unsigned starred;
    int style_id, based, character;
} group;

typedef struct {
    group stack[RTF_DEPTH];
    unsigned depth, default_font, skip, high;
    int font_ids[WP_FONTS], font_pending;
    unsigned font_bytes, font_family;
    char font_name[WP_FONT_NAME];
    unsigned palette[RTF_COLORS], palette_count, rgb;
    rtf_style styles[RTF_STYLES];
    unsigned style_count, para_start, alignment;
    wordpad_doc_result result;
    wordpad_rtf_document *output;
} reader;

static const unsigned rgb_palette[]={0x000000,0xff0000,0x008000,0x0000ff,
                                      0x404040,0x800080,0xff8000,0x008080};
static unsigned nearest(unsigned rgb)
{
    unsigned best=0, min=0xffffffffu;
    for (unsigned i=0;i<8;++i) {
        unsigned d=0;
        for (unsigned shift=0;shift<24;shift+=8) {
            int diff=(int)((rgb>>shift)&255)-(int)((rgb_palette[i]>>shift)&255);
            d+=(unsigned)(diff*diff);
        }
        if (d<min) { best=i; min=d; }
    }
    return best;
}
static unsigned font_slot(reader *r,unsigned id)
{
    for (unsigned i=0;i<r->output->fonts.count;++i)
        if (r->font_ids[i]==(int)id) return i;
    return 0;
}
static void finish_font(reader *r)
{
    if (r->font_pending<0 || !r->font_bytes) return;
    unsigned n=r->font_bytes;
    while (n && r->font_name[n-1]==' ') --n;
    r->font_name[n]=0;
    wordpad_fonts *fonts=&r->output->fonts;
    unsigned i=0;
    for (;i<fonts->count;++i)
        if (r->font_ids[i]==r->font_pending || (r->font_ids[i]<0 &&
            same_name(fonts->entries[i].name,r->font_name))) break;
    if (i==WP_FONTS) { r->result=DOC_LIMIT; return; }
    if (n) {
        if (i==fonts->count) ++fonts->count;
        r->font_ids[i]=r->font_pending;
        str_copy(fonts->entries[i].name,r->font_name);
        fonts->entries[i].family=(uint8_t)family_name(r->font_name,r->font_family);
    }
    r->font_pending=-1; r->font_bytes=0;
}
static void finish_style(reader *r,const group *g)
{
    if (g->style_id<0) return;
    unsigned i=0;
    for (;i<r->style_count;++i)
        if (r->styles[i].id==g->style_id && r->styles[i].character==g->character) break;
    if (i==RTF_STYLES) { r->result=DOC_LIMIT; return; }
    if (i==r->style_count) ++r->style_count;
    r->styles[i]=(rtf_style){g->style_id,g->based,g->font,g->size,g->align,g->mask,
                            g->style,g->style_mask,g->character};
}
static void apply_style(reader *r,group *g,int id,int character)
{
    const rtf_style *chain[32];
    unsigned n=0;
    while (id>=0 && n<sizeof chain/sizeof *chain) {
        const rtf_style *s=0;
        for (unsigned i=0;i<r->style_count;++i)
            if (r->styles[i].id==id && r->styles[i].character==character) { s=&r->styles[i]; break; }
        if (!s || (n && chain[n-1]==s)) break;
        chain[n++]=s; id=s->based;
    }
    while (n) {
        const rtf_style *s=chain[--n];
        if (s->mask&SET_FONT) g->font=s->font;
        if (s->mask&SET_SIZE) g->size=s->size;
        if (s->mask&SET_ALIGN) r->alignment=g->align=s->align;
        g->style=(g->style&~s->style_mask)|(s->style&s->style_mask);
    }
}
static int reserve_text(reader *r,unsigned need)
{
    wordpad_document *d=&r->output->doc;
    if (need<=d->capacity) return 1;
    if (need>WORDPAD_DOC_LIMIT) { r->result=DOC_LIMIT; return 0; }
    unsigned cap=d->capacity ? d->capacity*2 : 4096;
    if (cap<need) cap=need;
    void *heap=GetProcessHeap();
    char *text=HeapReAlloc(heap,0,d->text,cap);
    if (!text) goto oom;
    d->text=text;
    uint16_t *styles=HeapReAlloc(heap,0,d->styles,cap*sizeof *styles);
    if (!styles) goto oom;
    d->styles=styles;
    uint32_t *attrs=HeapReAlloc(heap,0,r->output->attrs,cap*sizeof *attrs);
    if (!attrs) goto oom;
    r->output->attrs=attrs;
    d->capacity=cap;
    return 1;
oom:
    r->result=DOC_MEMORY;
    return 0;
}
static void paragraph_end(reader *r)
{
    unsigned n=r->output->doc.length;
    for (unsigned i=r->para_start;i<n;++i)
        r->output->attrs[i]=(r->output->attrs[i]&~WP_ALIGN_MASK)|(r->alignment<<24);
    r->para_start=n;
}
static void append_char(reader *r,const group *g,unsigned code,unsigned soft)
{
    if (g->dest==FONT_TABLE) {
        if (r->font_pending<0 || code<32) return;
        char utf[4];
        unsigned n=wordpad_utf8_write(utf,code);
        if (n>=WP_FONT_NAME-r->font_bytes) { r->result=DOC_LIMIT; return; }
        for (unsigned i=0;i<n;++i) r->font_name[r->font_bytes++]=utf[i];
        return;
    }
    if (g->dest!=TEXT || (!code || (code<32 && code!='\n' && code!='\t'))) return;
    char utf[4];
    unsigned n=wordpad_utf8_write(utf,code);
    wordpad_document *d=&r->output->doc;
    if (!reserve_text(r,d->length+n+1)) return;
    unsigned font=g->font==0xffffffffu?r->default_font:g->font;
    uint32_t attr=wp_attr(font_slot(r,font),g->size,r->alignment)|soft;
    for (unsigned i=0;i<n;++i) {
        unsigned at=d->length++;
        d->text[at]=utf[i]; d->styles[at]=(uint16_t)g->style;
        r->output->attrs[at]=attr;
    }
    if (code=='\n' && !soft) paragraph_end(r);
}
static void emit(reader *r,const group *g,unsigned c,unsigned soft)
{
    if (r->high) {
        unsigned high=r->high;
        r->high=0;
        if (c>=0xdc00 && c<=0xdfff) {
            append_char(r,g,0x10000+((high-0xd800)<<10)+c-0xdc00,soft);
            return;
        }
        append_char(r,g,0xfffd,0);
    }
    if (c>=0xd800 && c<=0xdbff) r->high=c;
    else append_char(r,g,c>=0xdc00 && c<=0xdfff?0xfffd:c,soft);
}
static int ignored_destination(const token *t)
{
    static const char *const names[]={
        "info","pict","object","objdata","header","headerl","headerr","headerf",
        "footer","footerl","footerr","footerf","footnote","annotation","shp","shppict",
        "nonshppict","listtable","listoverridetable","listtext","pntext","filetbl","revtbl",
        "generator","xmlnstbl","datastore","themedata","colorschememapping","latentstyles",
        "mmath","fldinst","datafield","falt","fontemb","fontfile","shptxt","private","do"
    };
    for (unsigned i=0;i<sizeof names/sizeof *names;++i) if (is(t,names[i])) return 1;
    return 0;
}
static void char_properties(reader *r,group *g,const token *t,unsigned value)
{
    unsigned bit=is(t,"b")?BOLD:is(t,"i")?ITALIC:is(t,"ul")?UNDER:is(t,"strike")?STRIKE:0;
    if (bit) {
        g->style_mask|=bit;
        g->style=(g->style&~bit)|(value?bit:0);
    } else if (is(t,"ulnone")) {
        g->style_mask|=UNDER; g->style&=~UNDER;
    } else if (is(t,"super") || is(t,"sub") || is(t,"nosupersub")) {
        g->style_mask|=SUB|SUP;
        g->style=(g->style&~(SUB|SUP))|(is(t,"super")?SUP:is(t,"sub")?SUB:0);
    } else if (is(t,"cf") && value<r->palette_count) {
        g->style_mask|=COLOR;
        g->style=(g->style&~COLOR)|(r->palette[value]<<6);
    }
}
static void control(reader *r,group *g,const token *t)
{
    unsigned value=t->has_value?(unsigned)t->value:1;
    if (is(t,"*")) { g->starred=1; return; }
    if (g->dest==SKIP) return;
    if ((g->starred && !(g->dest==FIELD && is(t,"fldrslt")) &&
          !(g->dest==STYLE_TABLE && is(t,"cs"))) || ignored_destination(t)) {
        g->dest=SKIP; return;
    }
    g->starred=0;
    if (g->dest==FIELD) {
        if (is(t,"fldrslt")) g->dest=TEXT;
        return;
    }
    if (is(t,"uc") && value<=255) g->uc=value;
    else if (is(t,"u") && t->has_value && t->value>=-32768 && t->value<=65535 &&
             (g->dest==TEXT || g->dest==FONT_TABLE)) {
        emit(r,g,(unsigned)(uint16_t)t->value,0);
        r->skip=g->uc;
    } else if (is(t,"ansicpg")) {
        if (value) g->codepage=value;
    } else if (is(t,"mac")) g->codepage=10000;
    else if (is(t,"pc")) g->codepage=437;
    else if (is(t,"pca")) g->codepage=850;
    else if (is(t,"fonttbl")) g->dest=FONT_TABLE;
    else if (is(t,"colortbl")) g->dest=COLOR_TABLE;
    else if (is(t,"stylesheet")) g->dest=STYLE_TABLE;
    else if (is(t,"field")) g->dest=FIELD;
    else if (g->dest==FONT_TABLE) {
        if (is(t,"f") && t->has_value && t->value>=0) {
            finish_font(r);
            r->font_pending=t->value; r->font_family=WP_SANS;
        } else if (is(t,"froman")) r->font_family=WP_SERIF;
        else if (is(t,"fmodern")) r->font_family=WP_MONO;
        else if (is(t,"fswiss")) r->font_family=WP_SANS;
    } else if (g->dest==COLOR_TABLE) {
        if (value<=255) {
            if (is(t,"red")) r->rgb=(r->rgb&0x00ffff)|(value<<16);
            else if (is(t,"green")) r->rgb=(r->rgb&0xff00ff)|(value<<8);
            else if (is(t,"blue")) r->rgb=(r->rgb&0xffff00)|value;
        }
    } else if (g->dest==TEXT || g->dest==STYLE_TABLE) {
        if (is(t,"deff") && t->has_value && t->value>=0) r->default_font=value;
        else if (is(t,"f") && t->has_value && t->value>=0) { g->font=value; g->mask|=SET_FONT; }
        else if (is(t,"fs") && t->has_value && value && value<=32767) { g->size=value; g->mask|=SET_SIZE; }
        else if (is(t,"ql") || is(t,"qc") || is(t,"qr") || is(t,"qj") || is(t,"pard")) {
            g->align=is(t,"qc")?WP_CENTER:is(t,"qr")?WP_RIGHT:is(t,"qj")?WP_JUSTIFY:WP_LEFT;
            g->mask|=SET_ALIGN;
            if (g->dest==TEXT) r->alignment=g->align;
        } else if (is(t,"plain")) {
            g->font=0xffffffffu; g->size=WP_DEFAULT_SIZE; g->style=0;
            g->mask|=SET_FONT|SET_SIZE; g->style_mask=511;
        } else if (is(t,"s") || is(t,"cs")) {
            if (g->dest==STYLE_TABLE) { g->style_id=t->value; g->character=is(t,"cs"); }
            else if (t->has_value) apply_style(r,g,t->value,is(t,"cs"));
        } else if (is(t,"sbasedon") && g->dest==STYLE_TABLE) g->based=t->value;
        else if (is(t,"par") || is(t,"sect") || is(t,"row")) emit(r,g,'\n',0);
        else if (is(t,"line")) emit(r,g,'\n',WP_SOFT_BREAK);
        else if (is(t,"tab") || is(t,"cell")) emit(r,g,'\t',0);
        else if (is(t,"~")) emit(r,g,0xa0,0);
        else if (is(t,"_")) emit(r,g,0x2011,0);
        else if (is(t,"-")) emit(r,g,0xad,0);
        else if (is(t,"emdash")) emit(r,g,0x2014,0);
        else if (is(t,"endash")) emit(r,g,0x2013,0);
        else if (is(t,"bullet")) emit(r,g,0x2022,0);
        else if (is(t,"lquote") || is(t,"rquote")) emit(r,g,is(t,"lquote")?0x2018:0x2019,0);
        else if (is(t,"ldblquote") || is(t,"rdblquote")) emit(r,g,is(t,"ldblquote")?0x201c:0x201d,0);
        else if (is(t,"\\") || is(t,"{") || is(t,"}")) emit(r,g,(byte)t->word[0],0);
        else char_properties(r,g,t,value);
    }
}
static void raw_text(reader *r,const group *g,unsigned ch)
{
    if (g->dest==FONT_TABLE && ch==';') { finish_font(r); return; }
    if (g->dest==COLOR_TABLE && ch==';') {
        if (r->palette_count<RTF_COLORS) r->palette[r->palette_count++]=nearest(r->rgb);
        r->rgb=0; return;
    }
    if (g->dest!=TEXT && g->dest!=FONT_TABLE) return;
    if (ch>=128 && g->codepage!=1252) { r->result=DOC_VERSION; return; }
    emit(r,g,wordpad_keyboard_char(ch),0);
}

wordpad_doc_result wordpad_rtf_read(const void *file,unsigned size,wordpad_rtf_document *out)
{
    *out=(wordpad_rtf_document){0};
    if (size>WORDPAD_DOC_LIMIT) return DOC_LIMIT;
    const byte *p=file,*end=p+size;
    while (p<end && (*p==' ' || *p=='\r' || *p=='\n' || *p=='\t')) ++p;
    token t;
    if (next_token(&p,end,&t)!=TK_OPEN || next_token(&p,end,&t)!=TK_WORD ||
        !is(&t,"rtf") || !t.has_value || t.value!=1) return DOC_INVALID;
    reader *r=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof *r);
    if (!r) return DOC_MEMORY;
    r->output=out; r->depth=1; r->font_pending=-1;
    r->stack[0]=(group){.font=0xffffffffu,.size=WP_DEFAULT_SIZE,.uc=1,.codepage=1252,
                         .style_id=-1,.based=-1};
    for (unsigned i=0;i<WP_FONTS;++i) r->font_ids[i]=-1;
    wordpad_fonts_init(&out->fonts);
    wordpad_doc_result result=DOC_INVALID;
    while (p<end && r->result==DOC_OK) {
        group *g=&r->stack[r->depth-1];
        int type=next_token(&p,end,&t);
        if (type==TK_ERROR || type==TK_END) break;
        if (type==TK_IGNORE) continue;
        if (type==TK_WORD && is(&t,"bin")) {
            if (!t.has_value || t.value<0 || (unsigned)t.value>(unsigned)(end-p)) break;
            p+=t.value;
            if (r->skip) --r->skip;
            continue;
        }
        if (type==TK_OPEN || type==TK_CLOSE) r->skip=0;
        else if (r->skip) { --r->skip; continue; }

        if (type==TK_OPEN) {
            if (r->depth==RTF_DEPTH) { r->result=DOC_LIMIT; break; }
            r->stack[r->depth++]=*g;
        } else if (type==TK_CLOSE) {
            if (g->dest==FONT_TABLE) finish_font(r);
            if (g->dest==STYLE_TABLE) finish_style(r,g);
            if (--r->depth==0) {
                if (r->high) emit(r,g,0,0);
                paragraph_end(r);
                if (reserve_text(r,out->doc.length+1)) {
                    unsigned n=out->doc.length;
                    out->doc.text[n]=0; out->doc.styles[n]=(uint16_t)g->style;
                    out->attrs[n]=wp_attr(font_slot(r,g->font==0xffffffffu?r->default_font:g->font),
                                          g->size,r->alignment);
                    while (p<end && (*p==' ' || *p=='\r' || *p=='\n' || *p=='\t' || !*p)) ++p;
                    if (p==end) result=DOC_OK;
                }
                break;
            }
        } else if (type==TK_WORD) control(r,g,&t);
        else if (type==TK_TEXT) raw_text(r,g,t.ch);
    }
    if (r->result!=DOC_OK) result=r->result;
    HeapFree(GetProcessHeap(),0,r);
    if (result!=DOC_OK) {
        if (out->doc.text) HeapFree(GetProcessHeap(),0,out->doc.text);
        if (out->doc.styles) HeapFree(GetProcessHeap(),0,out->doc.styles);
        if (out->attrs) HeapFree(GetProcessHeap(),0,out->attrs);
        *out=(wordpad_rtf_document){0};
    }
    return result;
}

typedef struct { char *data; unsigned size; wordpad_doc_result result; } writer;
static void put(writer *w,unsigned c)
{
    if (w->size==WORDPAD_DOC_LIMIT) { w->result=DOC_LIMIT; return; }
    if (w->data) w->data[w->size]=(char)c;
    ++w->size;
}
static void string(writer *w,const char *s) { while (*s) put(w,(byte)*s++); }
static void decimal(writer *w,int n)
{
    char digits[12];
    unsigned i=0;
    if (n<0) { put(w,'-'); n=-n; }
    do { digits[i++]=(char)('0'+n%10); n/=10; } while (n);
    while (i) put(w,(byte)digits[--i]);
}
static void parameter(writer *w,const char *s,int value)
{
    string(w,s); decimal(w,value);
}
static void unicode_unit(writer *w,unsigned value)
{
    parameter(w,"\\u",value<32768?(int)value:(int)value-65536);
    put(w,'?');
}
static void character(writer *w,unsigned c,int name)
{
    if (c=='\\' || c=='{' || c=='}') { put(w,'\\'); put(w,c); }
    else if (c>=32 && c<127 && !(name && c==';')) put(w,c);
    else if (c=='\t' && !name) string(w,"\\tab ");
    else if (c>=0x10000) {
        unicode_unit(w,0xd800+((c-0x10000)>>10));
        unicode_unit(w,0xdc00+((c-0x10000)&1023));
    } else unicode_unit(w,c);
}
static void write_rtf(writer *w,const char *text,const uint16_t *styles,const uint32_t *attrs,
                      unsigned len,const wordpad_fonts *fonts)
{
    string(w,"{\\rtf1\\ansi\\ansicpg1252\\deff0\\uc1\r\n{\\fonttbl");
    static const char *const families[]={"\\froman","\\fswiss","\\fmodern"};
    for (unsigned i=0;i<fonts->count;++i) {
        const wordpad_font *f=&fonts->entries[i];
        parameter(w,"{\\f",(int)i);
        string(w,families[f->family<=WP_MONO?f->family:WP_SANS]);
        string(w,"\\fcharset0 ");
        unsigned n=0;
        while (n<WP_FONT_NAME && f->name[n]) ++n;
        if (n==WP_FONT_NAME) { w->result=DOC_INVALID; return; }
        for (unsigned at=0;at<n;) {
            unsigned c, size=wordpad_utf8_read(f->name+at,n-at,&c);
            if (!size) { w->result=DOC_INVALID; return; }
            character(w,c,1); at+=size;
        }
        string(w,";}");
    }
    string(w,"}\r\n{\\colortbl;");
    for (unsigned i=0;i<8;++i) {
        unsigned rgb=rgb_palette[i];
        parameter(w,"\\red",(rgb>>16)&255); parameter(w,"\\green",(rgb>>8)&255);
        parameter(w,"\\blue",rgb&255); put(w,';');
    }
    string(w,"}\r\n");
    static const char *const align[]={"\\ql ","\\qc ","\\qr ","\\qj "};
    static const char *const on[]={"\\b","\\i","\\ul","\\strike"};
    unsigned font=0xffffffffu, size=0, style=0, new_para=1;
    for (unsigned i=0;i<=len && w->result==DOC_OK;) {
        uint32_t a=attrs?attrs[i]:WP_DEFAULT_ATTR;
        if (new_para) { string(w,"\\pard"); string(w,align[wp_align(a)]); new_para=0; }
        if (i==len) {
            if (!len || (i && text[i-1]=='\n')) {
                parameter(w,"\\f",wp_font(a)<fonts->count?wp_font(a):0);
                parameter(w,"\\fs",wp_size(a)?wp_size(a):WP_DEFAULT_SIZE);
            }
            break;
        }
        unsigned c,n=wordpad_utf8_read(text+i,len-i,&c);
        if (!n || (c<32 && c!='\n' && c!='\t')) { w->result=DOC_INVALID; return; }
        unsigned f=wp_font(a)<fonts->count?wp_font(a):0, s=wp_size(a)?wp_size(a):WP_DEFAULT_SIZE;
        unsigned st=styles?styles[i]&511u:0;
        int delimiter=0;
        if (font!=f) { parameter(w,"\\f",f); font=f; delimiter=1; }
        if (size!=s) { parameter(w,"\\fs",s); size=s; delimiter=1; }
        if (style!=st) {
            for (unsigned b=0;b<4;++b) {
                if (!((st^style)&(1u<<b))) continue;
                string(w,on[b]); if (!(st&(1u<<b))) put(w,'0');
            }
            if ((st^style)&(SUB|SUP)) string(w,(st&SUP)?"\\super":(st&SUB)?"\\sub":"\\nosupersub");
            if ((st^style)&COLOR) parameter(w,"\\cf",1+((st&COLOR)>>6));
            style=st; delimiter=1;
        }
        if (delimiter) put(w,' ');
        if (c=='\n') {
            new_para=!(a&WP_SOFT_BREAK);
            string(w,new_para?"\\par\r\n":"\\line ");
        } else character(w,c,0);
        i+=n;
    }
    put(w,'}');
}
wordpad_doc_result wordpad_rtf_write(const char *text,const uint16_t *styles,const uint32_t *attrs,
                                    unsigned length,const wordpad_fonts *fonts,void **file,unsigned *size)
{
    *file=0; *size=0;
    if (length>=WORDPAD_DOC_LIMIT || fonts->count>WP_FONTS) return DOC_LIMIT;
    writer measured={0};
    write_rtf(&measured,text,styles,attrs,length,fonts);
    if (measured.result!=DOC_OK) return measured.result;
    char *data=HeapAlloc(GetProcessHeap(),0,measured.size);
    if (!data) return DOC_MEMORY;
    writer written={.data=data};
    write_rtf(&written,text,styles,attrs,length,fonts);
    *file=data; *size=written.size;
    return DOC_OK;
}
