/* Bounded XML stream. Entities are limited to XML's built-ins and numeric
 * escapes. DTDs, external entities and networking are deliberately absent. */
enum { NS_OTHER, NS_W, NS_REL, NS_CT, NS_DRAW, NS_MC };
enum { XML_DEPTH369=128, XML_BINDS369=256, XML_ATTRIBUTES369=128 };
typedef struct { const char *p; unsigned n; } xslice;
typedef struct { xslice name,value; unsigned ns; } xattr;
typedef struct { xslice qname,name; unsigned ns,bindings; } xelem;
typedef struct { xslice prefix; unsigned ns; } xbinding;
typedef struct {
    const char *p,*end;
    xelem stack[XML_DEPTH369];
    xbinding bindings[XML_BINDS369];
    xattr attr[XML_ATTRIBUTES369];
    unsigned depth,nb,na;
} xml369;
typedef struct {
    int (*start)(void *,const xml369 *);
    int (*text)(void *,const xml369 *,xslice,int);
    int (*end)(void *,const xml369 *);
} xhandler;

static int slice_is(xslice s,const char *b) { return s.n==string_len(b)&&equal_bytes(s.p,b,s.n); }
static int slice_eq(xslice a,xslice b) { return a.n==b.n&&equal_bytes(a.p,b.p,a.n); }
static int xml_white(unsigned c) { return c==' ' || c=='\n' || c=='\t' || c=='\r'; }
static int xml_char(unsigned c)
{
    return c==9 || c==10 || c==13 || (c>=32 && c!=0xfffe && c!=0xffff &&
           !(c>=0xd800 && c<=0xdfff) && c<=0x10ffff);
}

static int name_char(unsigned c,int first)
{
    return c>=128 || c==':' || c=='_' || (c>='a'&&c<='z') || (c>='A'&&c<='Z') ||
           (!first && ((c>='0'&&c<='9') || c=='-' || c=='.'));
}
static xslice xml_name(xml369 *x)
{
    const char *p=x->p;
    if (x->p<x->end && name_char((byte)*x->p,1)) {
        ++x->p;
        while (x->p<x->end && name_char((byte)*x->p,0)) ++x->p;
    }
    return (xslice){p,(unsigned)(x->p-p)};
}
static void whitespace(xml369 *x)
{
    while (x->p<x->end && xml_white((byte)*x->p)) ++x->p;
}
static int xml_has(const xml369 *x,const char *s,unsigned n)
{
    return (unsigned)(x->end-x->p)>=n && equal_bytes(x->p,s,n);
}
static int xml_until(xml369 *x,const char *end,unsigned n)
{
    while (x->p<x->end) {
        if (xml_has(x,end,n)) { x->p+=n; return 1; }
        ++x->p;
    }
    return 0;
}
static xslice xml_local(xslice name,xslice *prefix)
{
    *prefix=(xslice){0};
    for (unsigned i=0;i<name.n;++i)
        if (name.p[i]==':') {
            *prefix=(xslice){name.p,i};
            return (xslice){name.p+i+1,name.n-i-1};
        }
    return name;
}
static unsigned known_namespace(xslice uri)
{
    if (slice_is(uri,"http://schemas.openxmlformats.org/wordprocessingml/2006/main") ||
        slice_is(uri,"http://purl.oclc.org/ooxml/wordprocessingml/main")) return NS_W;
    if (slice_is(uri,"http://schemas.openxmlformats.org/package/2006/relationships") ||
        slice_is(uri,"http://purl.oclc.org/ooxml/package/relationships")) return NS_REL;
    if (slice_is(uri,"http://schemas.openxmlformats.org/package/2006/content-types") ||
        slice_is(uri,"http://purl.oclc.org/ooxml/package/content-types")) return NS_CT;
    if (slice_is(uri,"http://schemas.openxmlformats.org/drawingml/2006/main") ||
        slice_is(uri,"http://purl.oclc.org/ooxml/drawingml/main")) return NS_DRAW;
    if (slice_is(uri,"http://schemas.openxmlformats.org/markup-compatibility/2006")) return NS_MC;
    return NS_OTHER;
}
static unsigned namespace_for(const xml369 *x,xslice prefix)
{
    for (unsigned i=x->nb;i;--i) if (slice_eq(x->bindings[i-1].prefix,prefix)) return x->bindings[i-1].ns;
    return NS_OTHER;
}
static xslice attribute(const xml369 *x,unsigned ns,const char *key)
{
    for (unsigned i=0;i<x->na;++i)
        if (x->attr[i].ns==ns && slice_is(x->attr[i].name,key)) return x->attr[i].value;
    return (xslice){0};
}
static int is_elem(const xml369 *x,unsigned depth,unsigned ns,const char *name)
{
    return depth<x->depth && x->stack[depth].ns==ns && slice_is(x->stack[depth].name,name);
}

static int parse_xml369(xml369 *x,const byte *data,unsigned size,const xhandler *h,void *ctx)
{
    x->p=(const char *)data; x->end=x->p+size;
    x->depth=x->nb=x->na=0;
    if (xml_has(x,"\xef\xbb\xbf",3)) x->p+=3;
    int seen=0;
    while (x->p<x->end) {
        if (*x->p!='<') {
            const char *p=x->p;
            while (x->p<x->end && *x->p!='<') ++x->p;
            if (x->depth) {
                if (h->text && !h->text(ctx,x,(xslice){p,(unsigned)(x->p-p)},0)) return 0;
            } else for (;p<x->p;++p) if (!xml_white((byte)*p)) return 0;
            continue;
        }
        if (xml_has(x,"<!--",4)) { x->p+=4; if (!xml_until(x,"-->",3)) return 0; continue; }
        if (xml_has(x,"<?",2)) { x->p+=2; if (!xml_until(x,"?>",2)) return 0; continue; }
        if (xml_has(x,"<![CDATA[",9)) {
            if (!x->depth) return 0;
            x->p+=9;
            const char *p=x->p;
            if (!xml_until(x,"]]>",3) ||
                (h->text && !h->text(ctx,x,(xslice){p,(unsigned)(x->p-p-3)},1))) return 0;
            continue;
        }
        ++x->p;
        if (x->p==x->end || *x->p=='!') return 0;
        if (*x->p=='/') {
            ++x->p;
            xslice name=xml_name(x);
            whitespace(x);
            if (!x->depth || !slice_eq(name,x->stack[x->depth-1].qname) ||
                x->p==x->end || *x->p++!='>') return 0;
            if (h->end && !h->end(ctx,x)) return 0;
            x->nb=x->stack[--x->depth].bindings;
            continue;
        }
        if (x->depth==XML_DEPTH369 || (!x->depth && seen++)) return 0;
        unsigned previous=x->nb;
        xslice tag=xml_name(x), prefix;
        if (!tag.n) return 0;
        x->na=0;
        int empty=0;
        for (;;) {
            whitespace(x);
            if (xml_has(x,"/>",2)) { x->p+=2; empty=1; break; }
            if (xml_has(x,">",1)) { ++x->p; break; }
            xslice q=xml_name(x);
            whitespace(x);
            if (!q.n || x->p==x->end || *x->p++!='=') return 0;
            whitespace(x);
            if (x->p==x->end || (*x->p!='"' && *x->p!='\'')) return 0;
            char quote=*x->p++;
            const char *p=x->p;
            while (x->p<x->end && *x->p!=quote && *x->p!='<') ++x->p;
            if (x->p==x->end || *x->p!=quote) return 0;
            xslice value={p,(unsigned)(x->p++-p)};
            if (slice_is(q,"xmlns") || (q.n>6 && equal_bytes(q.p,"xmlns:",6))) {
                if (x->nb==XML_BINDS369) return 0;
                prefix=q.n==5?(xslice){0}:(xslice){q.p+6,q.n-6};
                x->bindings[x->nb++]=(xbinding){prefix,known_namespace(value)};
            } else {
                if (x->na==XML_ATTRIBUTES369) return 0;
                x->attr[x->na++]=(xattr){q,value,NS_OTHER};
            }
        }
        for (unsigned i=0;i<x->na;++i) {
            x->attr[i].name=xml_local(x->attr[i].name,&prefix);
            x->attr[i].ns=prefix.n?namespace_for(x,prefix):NS_OTHER;
        }
        xslice name=xml_local(tag,&prefix);
        x->stack[x->depth++]=(xelem){tag,name,namespace_for(x,prefix),previous};
        if (h->start && !h->start(ctx,x)) return 0;
        if (empty) {
            if (h->end && !h->end(ctx,x)) return 0;
            x->nb=x->stack[--x->depth].bindings;
        }
    }
    return seen==1 && !x->depth;
}

static int xml_get(xslice *s,int literal,unsigned *code)
{
    if (!literal && *s->p=='&') {
        unsigned i=1;
        while (i<s->n && i<=12 && s->p[i]!=';') ++i;
        if (i>=s->n || s->p[i]!=';') return 0;
        xslice entity={s->p+1,i-1};
        if (slice_is(entity,"amp")) *code='&';
        else if (slice_is(entity,"lt")) *code='<';
        else if (slice_is(entity,"gt")) *code='>';
        else if (slice_is(entity,"quot")) *code='"';
        else if (slice_is(entity,"apos")) *code='\'';
        else if (entity.n>=2 && entity.p[0]=='#') {
            unsigned base=10,k=1,c=0;
            if (entity.p[k]=='x') { base=16; ++k; }
            if (k==entity.n) return 0;
            for (;k<entity.n;++k) {
                unsigned a=(byte)entity.p[k],val=a>='0'&&a<='9'?a-'0':
                    a>='A'&&a<='F'?a-'A'+10:a>='a'&&a<='f'?a-'a'+10:99;
                if (val>=base || c>0x10ffff/base) return 0;
                c=c*base+val;
            }
            *code=c;
        } else return 0;
        s->p+=i+1; s->n-=i+1;
    } else {
        unsigned n=wordpad_utf8_read(s->p,s->n,code);
        if (!n) return 0;
        s->p+=n; s->n-=n;
    }
    return xml_char(*code);
}
static int xml_value(xslice s,char *out,unsigned capacity)
{
    unsigned at=0;
    while (s.n) {
        unsigned c;
        char utf[4];
        if (!xml_get(&s,0,&c)) return 0;
        unsigned len=wordpad_utf8_write(utf,c);
        if (len>=capacity-at) return 0;
        copy369(out+at,utf,len);
        at+=len;
    }
    out[at]=0;
    return 1;
}

/* Word ordinarily writes UTF-8. Also accept XML parts marked UTF-16 LE/BE. */
static wordpad_doc_result xml_utf16(byte **input,unsigned *size)
{
    const byte *data=*input;
    unsigned n=*size;
    if (n<2 || !((data[0]==0xff&&data[1]==0xfe)||(data[0]==0xfe&&data[1]==0xff)))
        return DOC_OK;
    if (n&1) return DOC_INVALID;
    unsigned be=data[0]==0xfe,units=(n-2)/2,capacity=3*units;
    if (capacity>XML_MAX369) capacity=XML_MAX369;
    byte *text=HeapAlloc(GetProcessHeap(),0,capacity?capacity:1);
    if (!text) return DOC_MEMORY;
    unsigned at=0;
    wordpad_doc_result result=DOC_OK;
    for (unsigned i=2;i<n;i+=2) {
        unsigned c=be?((unsigned)data[i]<<8)|data[i+1]:read16(data+i);
        if (c>=0xd800 && c<=0xdbff) {
            i+=2;
            if (i>=n) { result=DOC_INVALID; break; }
            unsigned low=be?((unsigned)data[i]<<8)|data[i+1]:read16(data+i);
            if (low<0xdc00 || low>0xdfff) { result=DOC_INVALID; break; }
            c=0x10000+((c-0xd800)<<10)+low-0xdc00;
        }
        if (!xml_char(c)) { result=DOC_INVALID; break; }
        char utf[4];
        unsigned count=wordpad_utf8_write(utf,c);
        if (!in_range(capacity,at,count)) { result=DOC_LIMIT; break; }
        copy369(text+at,utf,count); at+=count;
    }
    if (result==DOC_OK) {
        HeapFree(GetProcessHeap(),0,*input);
        *input=text; *size=at;
    } else HeapFree(GetProcessHeap(),0,text);
    return result;
}
