/* Included by the existing editor PE only for WordPad. */
enum { WP_FONT_COMMAND=29, WP_SIZE_COMMAND=32, WP_ALIGN_COMMAND=40, WP_TTF_COMMAND=44 };
static const uint16_t wp_sizes[]={16,20,24,28,32,36,48,72};

static int extra_reserve(document159 *e,u32 need)
{
    if (need<=e->extra_capacity) return 1;
    unsigned cap=e->capacity>need?e->capacity:need;
    if (cap>WORDPAD_DOC_LIMIT) cap=need;
    if (cap>WORDPAD_DOC_LIMIT) return 0;
    uint32_t *p=HeapReAlloc(GetProcessHeap(),0,e->extra,cap*sizeof *p);
    if (!p) return 0;
    for (unsigned i=e->extra_capacity;i<cap;++i) p[i]=0;
    e->extra=p; e->extra_capacity=cap;
    return 1;
}

static uint32_t extra_at(const document159 *e,u32 at)
{
    uint32_t a=e->extra && at<=e->len ? e->extra[at] : 0;
    return a ? a : WP_DEFAULT_ATTR;
}

static int hard_break(const document159 *e,u32 at)
{
    return e->data[at]=='\n' && !(extra_at(e,at)&WP_SOFT_BREAK);
}

static u32 paragraph_start(const document159 *e,u32 at)
{
    while (at && !hard_break(e,at-1)) --at;
    return at;
}

static void typing_at_cursor(document159 *e)
{
    u32 at=e->cursor;
    if (at && (at==e->len || hard_break(e,at)) && !hard_break(e,at-1)) --at;
    e->typing_extra=extra_at(e,at)&~WP_SOFT_BREAK;
    if (e->styles215 && at<e->len) e->typing215=e->styles215[at];
}

static uint32_t edit_extra(const change161 *c,u32 i)
{
    const u8 *p=(const u8 *)c->bytes+3*(c->oldn+c->newn)+4*i;
    return p[0]|((u32)p[1]<<8)|((u32)p[2]<<16)|((u32)p[3]<<24);
}
static void set_edit_extra(change161 *c,u32 i,uint32_t a)
{
    u8 *p=(u8 *)c->bytes+3*(c->oldn+c->newn)+4*i;
    for (unsigned j=0;j<4;++j) p[j]=(u8)(a>>(8*j));
}
