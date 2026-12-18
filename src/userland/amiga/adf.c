#include "adf.h"
#ifdef _WIN32
#include "../shell32/heap.h"
static void *resize298(void *p,unsigned n){return HeapReAlloc(GetProcessHeap(),0,p,n);}
#else
#include <stdlib.h>
static void *resize298(void *p,unsigned n){return realloc(p,n);}
#endif
static int reserve298(void **p,unsigned *cap,unsigned need,unsigned item){
    if(need<=*cap)return 1;
    if(need>ADF_MAX_BLOCKS297)return 0;
    void *q=resize298(*p,need*item);if(!q)return 0;*p=q;*cap=need;return 1;
}
static unsigned get(const unsigned char *b, unsigned i)
{
    b += i * 4;
    return ((unsigned)b[0] << 24) | ((unsigned)b[1] << 16) | ((unsigned)b[2] << 8) | b[3];
}
static void put(unsigned char *b, unsigned i, unsigned v)
{
    b += i * 4;
    b[0] = v >> 24;
    b[1] = v >> 16;
    b[2] = v >> 8;
    b[3] = v;
}
static void zero(unsigned char *b)
{
    for (unsigned i = 0; i < 512; i++)
        b[i] = 0;
}
static unsigned sum(const unsigned char *b)
{
    unsigned s = 0;
    for (unsigned i = 0; i < 128; i++)
        s += get(b, i);
    return s;
}
static void fix(unsigned char *b, unsigned i)
{
    put(b, i, 0);
    put(b, i, 0u - sum(b));
}
static unsigned blocks297(const adf174 *d){return d->blocks?d->blocks:ADF_BLOCKS;}
static unsigned root297(const adf174 *d){return blocks297(d)/2;}
static int geometry297(const adf174 *d){return d&&blocks297(d)>=ADF_BLOCKS&&blocks297(d)<=ADF_MAX_BLOCKS297;}
static int block(const adf174 *d,unsigned n){return n>=2&&n<blocks297(d);}
#define MAP_PAGES297 ((ADF_MAX_BLOCKS297-2+ADF_MAP_BITS297-1)/ADF_MAP_BITS297)
#define MAP_EXT298 ((MAP_PAGES297-25+126)/127)
#define SEEN_BYTES297 ((ADF_MAX_BLOCKS297+7)/8)
typedef struct {
    unsigned count,blocks,cursor,ids[MAP_PAGES297],extensions,ext[MAP_EXT298];
    unsigned char dirty[MAP_PAGES297];
    unsigned char bytes[MAP_PAGES297][512];
} bitmap297;
static void copyblock297(unsigned char *dst,const unsigned char *src){for(unsigned i=0;i<512;i++)dst[i]=src[i];}
static unsigned maps297(const adf174 *d){return (blocks297(d)-2+ADF_MAP_BITS297-1)/ADF_MAP_BITS297;}

static unsigned length(const char *s)
{
    unsigned n = 0;
    while (s[n])
        n++;
    return n;
}
static int up(int c)
{
    return c >= 'a' && c <= 'z' ? c - 32 : c;
}
static int name_ok(const char *s)
{
    unsigned n = length(s);
    if (!n || n > 30)
        return 0;
    for (unsigned i = 0; i < n; i++)
        if ((unsigned char)s[i] < 32 || s[i] == ':' || s[i] == '/' || (unsigned char)s[i] >= 127)
            return 0;
    return 1;
}
static void name_put(unsigned char *b, const char *s)
{
    unsigned n = length(s);
    b[432] = n;
    for (unsigned i = 0; i < n; i++)
        b[433 + i] = s[i];
}
static int same(const unsigned char *b, const char *s)
{
    unsigned n = length(s);
    if (n != b[432] || n > 30)
        return 0;
    for (unsigned i = 0; i < n; i++)
        if (up(b[433 + i]) != up((unsigned char)s[i]))
            return 0;
    return 1;
}
static unsigned hash(const char *s)
{
    unsigned h = length(s);
    while (*s)
        h = (h * 13 + up((unsigned char)*s++)) & 2047;
    return h % 72;
}
static void rawbit297(unsigned char *b, unsigned n, int free)
{
    unsigned i = 1 + n / 32, v = get(b, i), mask = 1u << (n % 32);
    put(b, i, free ? v | mask : v & ~mask);
}
static int rawfree297(const unsigned char *b, unsigned n)
{
    return (get(b, 1 + n / 32) >> (n % 32)) & 1;
}
static int freebit(const bitmap297 *m,unsigned n){
    if(n<2||n>=m->blocks)return 0;
    n-=2;return rawfree297(m->bytes[n/ADF_MAP_BITS297],n%ADF_MAP_BITS297);
}
static void bit(bitmap297 *m,unsigned n,int free){
    if(n<2||n>=m->blocks)return;
    n-=2;unsigned i=n/ADF_MAP_BITS297;
    rawbit297(m->bytes[i],n%ADF_MAP_BITS297,free);m->dirty[i]=1;
}
static int header(adf174 *d, unsigned n, unsigned char *b)
{
    return block(d,n) && d->read(d->ctx, n, b) && get(b, 0) == 2 && !sum(b) && b[432] <= 30;
}
int adf_kind297(adf174 *d){
    unsigned char b[512];
    if(!geometry297(d)||!d->read||!d->read(d->ctx,0,b)||b[0]!='D'||b[1]!='O'||b[2]!='S'||b[3]>1||
       (get(b,2)&&get(b,2)!=root297(d)))return -1;
    return b[3];
}
static int root(adf174 *d,unsigned char *b){
    return adf_kind297(d)>=0&&header(d,root297(d),b)&&get(b,127)==1&&get(b,3)==72&&
        get(b,78)==0xffffffffu&&!get(b,126);
}
static int mapreserved297(const bitmap297 *m,unsigned n){
    for(unsigned i=0;i<m->count;i++)if(m->ids[i]==n)return 1;
    for(unsigned i=0;i<m->extensions;i++)if(m->ext[i]==n)return 1;
    return 0;
}
static int mapload297(adf174 *d,const unsigned char *r,bitmap297 *m){
    unsigned char buf[512],ex[512];unsigned expected=maps297(d),next=get(r,104);
    m->count=m->extensions=0;m->blocks=blocks297(d);m->cursor=2;
    for(unsigned i=0;i<MAP_PAGES297;i++)m->dirty[i]=0;
    for(unsigned i=0;i<expected;i++){
        unsigned n;
        if(i<25)n=get(r,79+i);
        else{
            unsigned slot=(i-25)%127;
            if(!slot){
                if(m->extensions>=MAP_EXT298||!block(d,next)||next==root297(d)||mapreserved297(m,next)||!d->read(d->ctx,next,ex))return 0;
                m->ext[m->extensions++]=next;next=get(ex,127);
            }
            n=get(ex,slot);
        }
        if(!block(d,n)||n==root297(d)||mapreserved297(m,n)||!d->read(d->ctx,n,buf)||sum(buf))return 0;
        m->ids[m->count]=n;copyblock297(m->bytes[m->count++],buf);
    }
    if(next)return 0;
    for(unsigned i=expected;i<25;i++)if(get(r,79+i))return 0;
    if(expected>25&&(expected-25)%127)for(unsigned j=(expected-25)%127;j<127;j++)if(get(ex,j))return 0;
    if(freebit(m,root297(d)))return 0;
    for(unsigned i=0;i<m->count;i++)if(freebit(m,m->ids[i]))return 0;
    for(unsigned i=0;i<m->extensions;i++)if(freebit(m,m->ext[i]))return 0;
    return 1;
}
static int mapsave297(adf174 *d,bitmap297 *m){
    unsigned char buf[512];
    for(unsigned i=0;i<m->count;i++)if(m->dirty[i]){
        copyblock297(buf,m->bytes[i]);fix(buf,0);
        if(!d->write(d->ctx,m->ids[i],buf))return 0;
        m->dirty[i]=0;
    }
    return 1;
}
int adf_probe(adf174 *d)
{
    unsigned char r[512];static bitmap297 m;
    return d&&d->read&&root(d,r)&&mapload297(d,r,&m);
}
int adf_format_empty297(adf174 *d,const char *label,unsigned ffs)
{
    if(!geometry297(d)||!d->write||!name_ok(label)||ffs>1)return 0;
    unsigned char b[512];unsigned rt=root297(d),count=maps297(d),ext=count>25?(count-25+126)/127:0;
    if(rt+count+ext>=blocks297(d))return 0;
    zero(b);b[0]='D';b[1]='O';b[2]='S';b[3]=(unsigned char)ffs;put(b,2,rt);put(b,1,~(get(b,0)+rt));
    if(!d->write(d->ctx,0,b))return 0;
    zero(b);if(!d->write(d->ctx,1,b))return 0;
    for(unsigned i=0;i<count;i++){
        zero(b);unsigned start=2+i*ADF_MAP_BITS297;
        for(unsigned j=0;j<ADF_MAP_BITS297&&start+j<blocks297(d);j++){
            unsigned n=start+j;rawbit297(b,j,n<rt||n>rt+count+ext);
        }
        fix(b,0);if(!d->write(d->ctx,rt+1+ext+i,b))return 0;
    }
    for(unsigned j=0;j<ext;j++){
        zero(b);for(unsigned i=0;i<127&&25+j*127+i<count;i++)put(b,i,rt+1+ext+25+j*127+i);
        put(b,127,j+1<ext?rt+2+j:0);if(!d->write(d->ctx,rt+1+j,b))return 0;
    }
    zero(b);put(b,0,2);put(b,3,72);put(b,78,0xffffffffu);
    for(unsigned i=0;i<count&&i<25;i++)put(b,79+i,rt+1+ext+i);
    if(ext)put(b,104,rt+1);
    put(b,127,1);name_put(b,label);fix(b,5);return d->write(d->ctx,rt,b);
}
int adf_format_empty179(adf174 *d,const char *label){return adf_format_empty297(d,label,0);}
int adf_format(adf174 *d, const char *label)
{
    if(!geometry297(d)||!d->write||!name_ok(label))return 0;
    unsigned char b[512];zero(b);
    for(unsigned n=0;n<blocks297(d);n++)if(!d->write(d->ctx,n,b))return 0;
    return adf_format_empty179(d,label);
}
/* Return 0=absent, -1=invalid chain, otherwise block number. */
static int lookup(adf174 *d, unsigned parent, const unsigned char *b, const char *s)
{
    unsigned n = get(b, 6 + hash(s));
    unsigned char h[512];
    for (unsigned k = 0; n && k < blocks297(d); k++)
    {
        if (!header(d, n, h) || get(h, 1) != n || get(h, 125) != parent)
            return -1;
        if (same(h, s))
            return (int)n;
        n = get(h, 124);
    }
    return n ? -1 : 0;
}
static int resolve(adf174 *d, const char *p, unsigned *id, unsigned char *b)
{
    *id = root297(d);
    if (!root(d, b))
        return 0;
    while (*p)
    {
        char s[31];
        unsigned n = 0;
        while (*p && *p != '/')
        {
            if (n == 30)
                return 0;
            s[n++] = *p++;
        }
        s[n] = 0;
        if (*p)
            p++;
        if (!name_ok(s))
            return 0;
        int q = lookup(d, *id, b, s);
        if (q <= 0 || !header(d, (unsigned)q, b) || get(b, 127) != 2)
            return 0;
        *id = (unsigned)q;
    }
    return 1;
}
int adf_isdir(adf174 *d, const char *p)
{
    unsigned char b[512];
    unsigned id;
    return adf_probe(d) && resolve(d, p, &id, b);
}
int adf_dir(adf174 *d, const char *p, int (*visit)(void *, const char *, int, unsigned), void *ctx)
{
    unsigned char b[512], h[512], seen[SEEN_BYTES297] = {0};
    unsigned parent;
    if (!adf_probe(d) || !resolve(d, p, &parent, b))
        return 0;
    for (unsigned i = 0; i < 72; i++)
    {
        unsigned n = get(b, i + 6);
        while (n)
        {
            if (!block(d,n) || seen[n / 8] & (1u << (n % 8)) || !header(d, n, h) || get(h, 1) != n ||
                get(h, 125) != parent)
                return 0;
            seen[n / 8] |= 1u << (n % 8);
            unsigned t = get(h, 127);
            if (t != 2 && t != 0xfffffffdu)
                return 0;
            char s[31];
            for (unsigned j = 0; j < h[432]; j++)
                s[j] = h[433 + j];
            s[h[432]] = 0;
            if (!visit(ctx, s, t == 2, get(h, 81)))
                return 2;
            n = get(h, 124);
        }
    }
    return 1;
}
int adf_mkdir(adf174 *d, const char *p)
{
    char parentpath[128];
    unsigned len = length(p), split = 0;
    if (!len || len >= sizeof parentpath)
        return 0;
    for (unsigned i = 0; i < len; i++)
        if (p[i] == '/')
            split = i + 1;
    for (unsigned i = 0; i < split; i++)
        parentpath[i] = p[i];
    parentpath[split] = 0;
    const char *s = p + split;
    if (!name_ok(s))
        return 0;
    unsigned char r[512], b[512], h[512];static bitmap297 map;
    unsigned parent;
    if (!d || !d->write || !adf_probe(d) || !root(d, r) || !resolve(d, parentpath, &parent, b) ||
        lookup(d, parent, b, s) != 0)
        return 0;
    if (!mapload297(d,r,&map) || freebit(&map,parent) || mapreserved297(&map,parent))
        return 0;
    unsigned n;
    for (n = 2; n < blocks297(d); n++)
        if (freebit(&map, n))
            break;
    if (n == blocks297(d))
        return 0;
    /* Mark bitmap invalid before writes. An interrupted update is detectable. */
    put(r, 78, 0);
    fix(r, 5);
    if (!d->write(d->ctx, root297(d), r))
        return 0;
    zero(h);
    put(h, 0, 2);
    put(h, 1, n);
    put(h, 124, get(b, 6 + hash(s)));
    put(h, 125, parent);
    put(h, 127, 2);
    name_put(h, s);
    fix(h, 5);
    if (!d->write(d->ctx, n, h))
        return 0;
    bit(&map,n,0);
    if (!mapsave297(d,&map))
        return 0;
    put(b, 6 + hash(s), n);
    if (parent == root297(d))
    {
        put(b, 78, 0xffffffffu);
        fix(b, 5);
        return d->write(d->ctx, parent, b);
    }
    fix(b, 5);
    if (!d->write(d->ctx, parent, b))
        return 0;
    put(r, 78, 0xffffffffu);
    fix(r, 5);
    return d->write(d->ctx, root297(d), r);
}

/* DOS1 FFS stores raw 512-byte data blocks in reverse-order pointer
 * arrays; the extension blocks carry further arrays (ADFlib format FAQ). */
typedef int (*block_visit297)(void *,unsigned,int);
static int ffswalk297(adf174 *d,const unsigned char *h,unsigned id,block_visit297 visit,void *ctx){
    unsigned char b[512];copyblock297(b,h);
    unsigned size=get(b,81),left=(size+511u)/512u;
    if(size>blocks297(d)*512u)return 0;
    for(;;){
        unsigned n=left>72?72:left;
        if(get(b,2)!=n)return 0;
        for(unsigned j=0;j<n;j++){unsigned q=get(b,77-j);if(!block(d,q)||!visit(ctx,q,0))return 0;}
        left-=n;unsigned ext=get(b,126);
        if(!left)return ext==0;
        if(!block(d,ext)||!visit(ctx,ext,1)||!d->read(d->ctx,ext,b)||sum(b)||get(b,0)!=16||
           get(b,1)!=ext||get(b,125)!=id||get(b,127)!=0xfffffffdu)return 0;
    }
}
static unsigned *source_ids297,source_cap298;
typedef struct{adf174 *d;bitmap297 *map;unsigned count;unsigned char seen[SEEN_BYTES297];} file_scan297;
static int scan_ff297(void *ctx,unsigned n,int extension){
    file_scan297 *s=ctx;
    if(n==root297(s->d)||mapreserved297(s->map,n)||freebit(s->map,n)||(s->seen[n/8]&(1u<<(n%8))))return 0;
    s->seen[n/8]|=1u<<(n%8);
    if(!extension){if(s->count>=source_cap298)return 0;source_ids297[s->count++]=n;}
    return 1;
}
/* OFS data blocks: type 8, header key, sequence, payload size, next, checksum. */
int adf_read_file(adf174 *d, const char *p, int (*visit)(void *, const unsigned char *, unsigned),
                  void *ctx)
{
    char parentpath[128];
    unsigned len = length(p), split = 0;
    if (!visit || !len || len >= sizeof parentpath || !adf_probe(d))
        return 0;
    for (unsigned i = 0; i < len; i++)
        if (p[i] == '/')
            split = i + 1;
    for (unsigned i = 0; i < split; i++)
        parentpath[i] = p[i];
    parentpath[split] = 0;
    if (!name_ok(p + split))
        return 0;
    unsigned char h[512];
    unsigned parent;
    if (!resolve(d, parentpath, &parent, h))
        return 0;
    int id = lookup(d, parent, h, p + split);
    if (id <= 0 || !header(d, (unsigned)id, h) || get(h, 127) != 0xfffffffdu)
        return 0;
    unsigned remaining = get(h, 81), n = get(h, 4), seq = 1;
    if(adf_kind297(d)==1){
        unsigned char r[512];static bitmap297 map;static file_scan297 sc;
        sc.d=d;sc.map=&map;sc.count=0;for(unsigned i=0;i<sizeof sc.seen;i++)sc.seen[i]=0;
        if(remaining>blocks297(d)*512u||!reserve298((void **)&source_ids297,&source_cap298,(remaining+511u)/512u,sizeof *source_ids297))return 0;
        if(!root(d,r)||!mapload297(d,r,&map)||freebit(&map,(unsigned)id))return 0;
        sc.seen[(unsigned)id/8]|=1u<<((unsigned)id%8);
        if(!ffswalk297(d,h,(unsigned)id,scan_ff297,&sc))return 0;
        for(unsigned i=0;i<sc.count;i++){
            unsigned bytes=remaining<512?remaining:512;
            if(!d->read(d->ctx,source_ids297[i],h)||!visit(ctx,h,bytes))return 0;
            remaining-=bytes;
        }
        return !remaining;
    }
    if (remaining > blocks297(d) * 488u)
        return 0;
    while (remaining)
    {
        if (!block(d,n) || seq >= blocks297(d) || !d->read(d->ctx, n, h) || sum(h) || get(h, 0) != 8 ||
            get(h, 1) != (unsigned)id || get(h, 2) != seq++)
            return 0;
        unsigned bytes = get(h, 3);
        if (!bytes || bytes > 488 || bytes > remaining)
            return 0;
        n = get(h, 4);
        remaining -= bytes;
        if ((remaining && !n) || (!remaining && n) || !visit(ctx, h + 24, bytes))
            return 0;
    }
    return n == 0;
}

/* The preflight freezes the original tree as block identities, not paths.
 * A destination inside the source therefore never enters the traversal. */
typedef struct
{
    unsigned old, parent, new_id;
} node177;
typedef struct
{
    node177 *node;
    unsigned count, required, capacity;
    unsigned char seen[SEEN_BYTES297];
    bitmap297 map;
} tree177;
static int split177(adf174 *d, const char *p, unsigned *parent, unsigned *id, unsigned char *h)
{
    char path[128];
    unsigned n = length(p), split = 0;
    if (!n || n >= sizeof path)
        return 0;
    for (unsigned i = 0; i < n; i++)
        if (p[i] == '/')
            split = i + 1;
    for (unsigned i = 0; i < split; i++)
        path[i] = p[i];
    path[split] = 0;
    if (!name_ok(p + split) || !resolve(d, path, parent, h))
        return 0;
    int i = lookup(d, *parent, h, p + split);
    if (i <= 0 || !header(d, (unsigned)i, h))
        return 0;
    *id = (unsigned)i;
    return 1;
}
static int mark177(adf174 *d,tree177 *t, unsigned n)
{
    if (!block(d,n) || n == root297(d) || mapreserved297(&t->map,n) || freebit(&t->map,n) ||
        (t->seen[n / 8] & (1u << (n % 8))))
        return 0;
    t->seen[n / 8] |= 1u << (n % 8);
    return 1;
}
static void name_get177(const unsigned char *b, char *s)
{
    unsigned n = b[432];
    for (unsigned i = 0; i < n; i++)
        s[i] = b[433 + i];
    s[n] = 0;
}
typedef struct{adf174 *d;tree177 *t;} mark_ctx297;
static int mark_ff297(void *ctx,unsigned n,int extension){(void)extension;mark_ctx297 *m=ctx;return mark177(m->d,m->t,n);}
static int collect177(adf174 *d,const char *p,tree177 *t,unsigned *parent,int deleting,unsigned target_payload)
{
    unsigned char h[512], b[512];
    unsigned id;
    int ffs=adf_kind297(d);
    if(ffs<0||!root(d,h))return 0;
    if (!mapload297(d,h,&t->map) || !split177(d, p, parent, &id, h))
        return 0;
    if(!reserve298((void **)&t->node,&t->capacity,1,sizeof *t->node))return 0;
    t->count = 1;
    t->required = 0;
    for (unsigned i = 0; i < sizeof t->seen; i++)
        t->seen[i] = 0;
    if (!mark177(d,t, id))
        return 0;
    t->node[0] = (node177){id, 0, 0};
    for (unsigned i = 0; i < t->count; i++)
    {
        unsigned n = t->node[i].old;
        if (!header(d, n, h) || get(h, 1) != n || get(h, 117) || get(h, 118) ||
            (deleting && (get(h, 80) & 1u)))
            return 0;
        char name[31];
        name_get177(h, name);
        if (!name_ok(name))
            return 0;
        t->required++;
        unsigned type = get(h, 127);
        if (type == 2)
        {
            for (unsigned k = 6; k < 78; k++)
            {
                unsigned q = get(h, k);
                while (q)
                {
                    if (t->count == blocks297(d) || !mark177(d,t, q) || !header(d, q, b) ||
                        get(b, 1) != q || get(b, 125) != n)
                        return 0;
                    char child[31];
                    name_get177(b, child);
                    if (!name_ok(child) || hash(child) != k - 6 || lookup(d, n, h, child) != (int)q)
                        return 0;
                    if(t->count==t->capacity&&!reserve298((void **)&t->node,&t->capacity,t->capacity*2,sizeof *t->node))return 0;
                    t->node[t->count++] = (node177){q, i, 0};
                    q = get(b, 124);
                }
            }
        }
        else if (type == 0xfffffffdu)
        {
            unsigned size=get(h,81),payload=ffs?512:488;
            if(size>blocks297(d)*payload)return 0;
            unsigned need=(size+target_payload-1)/target_payload;
            t->required+=need+(need?(need-1)/72:0);
            if(ffs){mark_ctx297 m={d,t};if(!ffswalk297(d,h,n,mark_ff297,&m))return 0;}
            else{
                unsigned q=get(h,4),remaining=size,seq=0;
                while(remaining){
                    if(!mark177(d,t,q)||!d->read(d->ctx,q,b)||sum(b)||get(b,0)!=8||get(b,1)!=n||get(b,2)!=++seq)return 0;
                    unsigned k=get(b,3);if(!k||k>488||k>remaining)return 0;
                    remaining-=k;q=get(b,4);
                }
                if(q)return 0;
                q=get(h,126);
                while(q){
                    if(!mark177(d,t,q)||!d->read(d->ctx,q,b)||sum(b)||get(b,0)!=16||get(b,1)!=q||get(b,125)!=n||get(b,127)!=0xfffffffdu)return 0;
                    q=get(b,126);
                }
            }
        }
        else
            return 0;
    }
    return 1;
}
static unsigned allocate177(bitmap297 *map)
{
    for(unsigned n=map->cursor;n<map->blocks;n++)if(freebit(map,n)){
        bit(map,n,0);map->cursor=n+1;return n;
    }
    return 0;
}
static int write177(adf174 *d, unsigned n, unsigned char *b)
{
    fix(b, 5);
    return d->write(d->ctx, n, b);
}
static int unique177(adf174 *d, unsigned parent, unsigned char *b, char *name)
{
    int q = lookup(d, parent, b, name);
    if (q == 0)
        return 1;
    if (q < 0)
        return 0;
    char base[31];
    unsigned l = length(name);
    for (unsigned i = 0; i <= l; i++)
        base[i] = name[i];
    for (unsigned k = 1; k < blocks297(d); k++)
    {
        char digits[6];
        unsigned m = 0, v = k;
        do
        {
            digits[m++] = (char)('0' + v % 10);
            v /= 10;
        } while (v);
        unsigned prefix = l;
        if (prefix + m + 1 > 30)
            prefix = 30 - m - 1;
        for (unsigned j = 0; j < prefix; j++)
            name[j] = base[j];
        name[prefix++] = '.';
        while (m)
            name[prefix++] = digits[--m];
        name[prefix] = 0;
        q = lookup(d, parent, b, name);
        if (!q)
            return 1;
        if (q < 0)
            return 0;
    }
    return 0;
}
/* Private PE data, not the 64 KiB user stack. Amiga tool calls are serialized. */
static unsigned *ids297,*ext297,ids_cap298,ext_cap298;
static tree177 tree297;
typedef struct{unsigned count;} ids_ctx297;
static int add_id297(void *ctx,unsigned n,int extension){ids_ctx297 *s=ctx;if(!extension){if(s->count>=source_cap298)return 0;source_ids297[s->count++]=n;}return 1;}
static int allocate_file297(bitmap297 *map,unsigned n,unsigned e){
    if(!reserve298((void **)&ids297,&ids_cap298,n,sizeof *ids297)||!reserve298((void **)&ext297,&ext_cap298,e,sizeof *ext297))return 0;
    for(unsigned i=0;i<n;i++){unsigned k=allocate177(map);if(!k)return 0;ids297[i]=k;}
    for(unsigned i=0;i<e;i++){unsigned k=allocate177(map);if(!k)return 0;ext297[i]=k;}
    return 1;
}
static int file_pointers297(adf174 *d,unsigned id,unsigned char *h,unsigned n,unsigned e){
    unsigned char b[512];put(h,2,n<72?n:72);put(h,4,n?ids297[0]:0);put(h,126,e?ext297[0]:0);
    for(unsigned j=0;j<72;j++)put(h,77-j,j<n?ids297[j]:0);
    for(unsigned j=0;j<e;j++){
        zero(b);unsigned start=72*(j+1),count=n-start;if(count>72)count=72;
        put(b,0,16);put(b,1,ext297[j]);put(b,2,count);
        for(unsigned k=0;k<count;k++)put(b,77-k,ids297[start+k]);
        put(b,125,id);put(b,126,j+1<e?ext297[j+1]:0);put(b,127,0xfffffffdu);
        if(!write177(d,ext297[j],b))return 0;
    }
    return 1;
}
/* Stage all new blocks in free space. A cancelled job has not changed the
 * destination namespace or allocation map. Commit is intentionally synchronous. */
#include "../shell32/transfer298.h"
typedef struct {
    adf174 src,dst; bitmap297 map; unsigned active,parent,index,old,id,n,e,j,si,at,have,left,count;
    int sf,df,infile; unsigned total; tm_progress298 progress;
    unsigned char h[512],source[512]; char top[31];
} clone298;
static clone298 job298;
static int clone_begin_file298(clone298 *c){
    unsigned size=get(c->h,81),payload=c->df?512:488,sp=c->sf?512:488;
    ids_ctx297 list={0};unsigned char b[512];
    if(size>blocks297(&c->src)*512u||!reserve298((void **)&source_ids297,&source_cap298,(size+sp-1)/sp,sizeof *source_ids297))return 0;
    if(c->sf){if(!ffswalk297(&c->src,c->h,c->old,add_id297,&list))return 0;}
    else{unsigned q=get(c->h,4);while(q){if(!block(&c->src,q)||!c->src.read(c->src.ctx,q,b)||!add_id297(&list,q,0))return 0;q=get(b,4);}}
    c->count=list.count;c->n=(size+payload-1)/payload;c->e=c->n?(c->n-1)/72:0;
    if(!allocate_file297(&c->map,c->n,c->e))return 0;
    c->j=c->si=c->at=c->have=0;c->left=size;c->infile=1;return 1;
}
static int clone_chunk298(clone298 *c){
    unsigned char b[512],check[512];unsigned payload=c->df?512:488;
    for(unsigned step=0;step<64&&c->j<c->n;step++,c->j++){
        unsigned amount=c->left<payload?c->left:payload,done=0;zero(b);
        while(done<amount){
            if(c->at==c->have){
                if(c->si>=c->count||!c->src.read(c->src.ctx,source_ids297[c->si++],c->source))return 0;
                c->have=c->sf?512:get(c->source,3);c->at=0;
                if(!c->have||c->have>(c->sf?512u:488u)||(!c->sf&&(get(c->source,1)!=c->old||sum(c->source))))return 0;
            }
            unsigned k=c->have-c->at;if(k>amount-done)k=amount-done;
            for(unsigned x=0;x<k;x++)b[(c->df?0:24)+done+x]=c->source[(c->sf?0:24)+c->at+x];
            c->at+=k;done+=k;
        }
        if(c->df){if(!c->dst.write(c->dst.ctx,ids297[c->j],b))return 0;}
        else{put(b,0,8);put(b,1,c->id);put(b,2,c->j+1);put(b,3,amount);put(b,4,c->j+1<c->n?ids297[c->j+1]:0);if(!write177(&c->dst,ids297[c->j],b))return 0;}
        if(!c->dst.read(c->dst.ctx,ids297[c->j],check))return 0;
        for(unsigned x=0;x<512;x++)if(b[x]!=check[x])return 0;
        c->left-=amount;tm_account298(&c->progress,amount);
    }
    if(c->j<c->n)return 2;
    if(c->left||!file_pointers297(&c->dst,c->id,c->h,c->n,c->e))return 0;
    c->infile=0;return 1;
}
int adf_clone_begin298(adf174 *src,const char *path,adf174 *dst,const char *target){
    clone298 *c=&job298;tree177 *t=&tree297;unsigned ignored;unsigned char r[512],b[512];
    if(c->active||!src||!dst)return 0;
    c->sf=adf_kind297(src);c->df=adf_kind297(dst);
    if(c->sf<0||c->df<0||!dst->write||!collect177(src,path,t,&ignored,0,c->df?512:488)||!adf_probe(dst)||!root(dst,r)||!resolve(dst,target,&c->parent,b))return 0;
    if(!mapload297(dst,r,&c->map)||freebit(&c->map,c->parent)||mapreserved297(&c->map,c->parent))return 0;
    unsigned available=0;for(unsigned n=2;n<blocks297(dst);n++)available+=freebit(&c->map,n);
    if(available<t->required||!header(src,t->node[0].old,c->h))return 0;
    name_get177(c->h,c->top);if(!unique177(dst,c->parent,b,c->top))return 0;
    c->total=0;
    for(unsigned i=0;i<t->count;i++){
        unsigned n=allocate177(&c->map);if(!n||!header(src,t->node[i].old,c->h))return 0;t->node[i].new_id=n;
        if(get(c->h,127)==0xfffffffdu){unsigned size=get(c->h,81);if(size>ADF_MAX_BYTES297-c->total)return 0;c->total+=size;}
    }
    c->src=*src;c->dst=*dst;c->index=c->infile=0;c->progress=(tm_progress298){0};c->active=1;return 1;
}
static int clone_step298(clone298 *c){
    tree177 *t=&tree297;unsigned char b[512],r[512];
    if(c->index<t->count){
        unsigned i=c->index,p=i?t->node[t->node[i].parent].new_id:c->parent;
        if(!c->infile){
            c->old=t->node[i].old;c->id=t->node[i].new_id;
            if(!header(&c->src,c->old,c->h)||!header(&c->dst,p,b))return 0;
            char name[31];if(i)name_get177(c->h,name);else{unsigned j=0;do{name[j]=c->top[j];}while(c->top[j++]);}
            if(lookup(&c->dst,p,b,name)!=0)return 0;
            put(c->h,1,c->id);put(c->h,124,get(b,6+hash(name)));put(c->h,125,p);
            for(unsigned j=432;j<464;j++)c->h[j]=0;
            name_put(c->h,name);
            if(get(c->h,127)==2){for(unsigned j=6;j<78;j++)put(c->h,j,0);}
            else if(!clone_begin_file298(c))return 0;
        }
        if(c->infile){int rc=clone_chunk298(c);if(rc!=1)return rc;}
        if(!write177(&c->dst,c->id,c->h))return 0;
        if(i){char name[31];name_get177(c->h,name);if(!header(&c->dst,p,b))return 0;put(b,6+hash(name),c->id);if(!write177(&c->dst,p,b))return 0;}
        if(get(c->h,127)==2)c->progress.dirs++;else c->progress.files++;
        c->index++;return 2;
    }
    /* The only publication point. No other writer may modify this image
       between begin and commit; the Workbench serializes its operations. */
    if(!root(&c->dst,r)||!header(&c->dst,c->parent,b)||lookup(&c->dst,c->parent,b,c->top)!=0||!header(&c->dst,t->node[0].new_id,c->h))return 0;
    put(c->h,124,get(b,6+hash(c->top)));if(!write177(&c->dst,t->node[0].new_id,c->h))return 0;
    put(r,78,0);if(!write177(&c->dst,root297(&c->dst),r)||!mapsave297(&c->dst,&c->map))return 0;
    if(c->parent==root297(&c->dst))put(b,78,0);
    put(b,6+hash(c->top),t->node[0].new_id);if(!write177(&c->dst,c->parent,b)||!header(&c->dst,root297(&c->dst),r))return 0;
    put(r,78,0xffffffffu);return write177(&c->dst,root297(&c->dst),r);
}
int adf_clone_step298(adf_transfer298 *info){
    clone298 *c=&job298;if(!c->active)return 0;int rc=clone_step298(c);
    if(info)*info=(adf_transfer298){(unsigned)c->progress.bytes,c->total,c->progress.files,c->progress.dirs};
    if(rc!=2)c->active=0;
    return rc;
}
void adf_clone_cancel298(void){job298.active=0;}
int adf_clone(adf174 *src,const char *path,adf174 *dst,const char *target){
    if(!adf_clone_begin298(src,path,dst,target))return 0;
    int rc;do{rc=adf_clone_step298(0);}while(rc==2);return rc;
}
int adf_inside(adf174 *d, const char *path, const char *target)
{
    unsigned p, id, n;
    unsigned char h[512];
    if (!split177(d, path, &p, &id, h) || !resolve(d, target, &n, h))
        return -1;
    for (unsigned i = 0; i < blocks297(d); i++)
    {
        if (n == id)
            return 1;
        if (n == root297(d))
            return 0;
        n = get(h, 125);
        if (!header(d, n, h))
            return -1;
    }
    return -1;
}
int adf_remove(adf174 *d, const char *path)
{
    tree177 *t=&tree297;
    unsigned parent;
    unsigned char r[512], b[512], h[512];
    if (!d || !d->write || !collect177(d,path,t,&parent,1,512) || !root(d, r) ||
        !header(d, parent, b) || !header(d, t->node[0].old, h))
        return 0;
    char name[31];
    name_get177(h, name);
    unsigned n = get(b, 6 + hash(name)), prev = 0, id = t->node[0].old, next = get(h, 124);
    for (unsigned i = 0; n && n != id && i < blocks297(d); i++)
    {
        if (!header(d, n, h) || get(h, 125) != parent)
            return 0;
        prev = n;
        n = get(h, 124);
    }
    if (n != id)
        return 0;
    put(r, 78, 0);
    if (!write177(d, root297(d), r))
        return 0;
    if (prev)
    {
        if (!header(d, prev, b))
            return 0;
        put(b, 124, next);
        if (!write177(d, prev, b))
            return 0;
    }
    else
    {
        if (parent == root297(d))
            put(b, 78, 0);
        put(b, 6 + hash(name), next);
        if (!write177(d, parent, b))
            return 0;
    }
    for (unsigned k = 2; k < blocks297(d); k++)
        if (t->seen[k / 8] & (1u << (k % 8)))
            bit(&t->map, k, 1);
    if (!mapsave297(d,&t->map) || !header(d, root297(d), r))
        return 0;
    put(r, 78, 0xffffffffu);
    return write177(d, root297(d), r);
}

int adf_space(adf174 *d, unsigned *free_blocks, unsigned *total_blocks)
{
    unsigned char r[512];static bitmap297 map;
    if(!free_blocks||!total_blocks||!d||!root(d,r)||!mapload297(d,r,&map))return 0;
    unsigned n=0;for(unsigned i=2;i<blocks297(d);i++)n+=freebit(&map,i);
    *free_blocks=n;*total_blocks=blocks297(d)-3-map.count-map.extensions;return 1;
}
/* New-file writer: OFS payload and extension headers, no replace. Data is
 * written only to free blocks, then the invalid bitmap flag brackets the
 * publication of the new directory entry and allocation bitmap. */
int adf_write_file297(adf174 *d,const char *path,unsigned size,
                      int (*reader)(void *,unsigned char *,unsigned),void *ctx){
    char parentpath[128];unsigned len=length(path),split=0,parent;
    unsigned char r[512],h[512],b[512],p[512];static bitmap297 map;
    if(!d||!d->write||(!reader&&size)||!len||len>=sizeof parentpath||!root(d,r)||!mapload297(d,r,&map))return 0;
    int ffs=adf_kind297(d);if(ffs<0)return 0;
    unsigned payload=ffs?512:488;if(size>blocks297(d)*payload)return 0;
    for(unsigned i=0;i<len;i++)if(path[i]=='/')split=i+1;
    for(unsigned i=0;i<split;i++)parentpath[i]=path[i];
    parentpath[split]=0;
    const char *name=path+split;
    if(!name_ok(name)||!resolve(d,parentpath,&parent,p)||lookup(d,parent,p,name)!=0||freebit(&map,parent)||mapreserved297(&map,parent))return 0;
    unsigned id=allocate177(&map),n=(size+payload-1)/payload,e=n?(n-1)/72:0;
    if(!id||!allocate_file297(&map,n,e))return 0;
    unsigned left=size;
    for(unsigned i=0;i<n;i++){
        unsigned k=left<payload?left:payload;zero(b);
        if(!reader(ctx,b+(ffs?0:24),k))return 0;
        if(ffs){if(!d->write(d->ctx,ids297[i],b))return 0;}
        else{put(b,0,8);put(b,1,id);put(b,2,i+1);put(b,3,k);put(b,4,i+1<n?ids297[i+1]:0);if(!write177(d,ids297[i],b))return 0;}
        left-=k;
    }
    zero(h);put(h,0,2);put(h,1,id);put(h,81,size);
    put(h,124,get(p,6+hash(name)));put(h,125,parent);put(h,127,0xfffffffdu);name_put(h,name);
    if(!file_pointers297(d,id,h,n,e))return 0;
    if(!write177(d,id,h))return 0;
    put(r,78,0);if(!write177(d,root297(d),r))return 0;
    if(parent==root297(d))put(p,78,0);
    put(p,6+hash(name),id);
    if(!mapsave297(d,&map)||!write177(d,parent,p)||!header(d,root297(d),r))return 0;
    put(r,78,0xffffffffu);return write177(d,root297(d),r);
}
