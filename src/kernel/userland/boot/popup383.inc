/* Copy Ring-3 menu rasters into supervisor ownership. The compositor blends
 * these opaque panels over the clean desktop; window caches never see them. */
static rede_popup_scene383 popup_scene383;
static unsigned popup_owner383;
static void *popup_pixels383[REDE_POPUP_PANEL_LIMIT];
static unsigned popup_capacity383[REDE_POPUP_PANEL_LIMIT];
typedef struct { uint32_t scene,from,to; } popup_present383;
_Static_assert(offsetof(panel159_wire,lines)==228,"Popup compositor reply offset");

static void popup_trim383(shell_state54 *s,unsigned keep)
{
    for (unsigned i=keep;i<REDE_POPUP_PANEL_LIMIT;++i) {
        if (popup_pixels383[i]) release(s->env,popup_pixels383[i]);
        popup_pixels383[i]=0; popup_capacity383[i]=0;
    }
}

static void popup_drop383(shell_state54 *s,unsigned slot)
{
    if (popup_owner383!=slot) return;
    popup_scene383.count=0; popup_owner383=0;
    popup_trim383(s,0);
}

static void popup_damage383(popup_present383 *present,const rede_popup_panel383 *p,
                            unsigned first,unsigned end)
{
    if (first==end) return;
    unsigned x=p->x, y=p->y+first, r=p->x+p->width, b=p->y+end;
    if (present->to) {
        unsigned l0=present->from&65535u,t0=present->from>>16;
        unsigned r0=present->to&65535u,b0=present->to>>16;
        if (l0<x) x=l0;
        if (t0<y) y=t0;
        if (r0>r) r=r0;
        if (b0>b) b=b0;
    }
    present->from=x|(y<<16); present->to=r|(b<<16);
}

static int popup_same383(const rede_popup_panel383 *a,const rede_popup_panel383 *b)
{
    return a->x==b->x && a->y==b->y && a->width==b->width && a->height==b->height;
}

static int popup_bitmap383(shell_state54 *s,ul32 space,unsigned i,rede_popup_panel383 *p)
{
    unsigned pitch=p->width*2u, bytes=pitch*p->height;
    if (popup_capacity383[i]<bytes) {
        void *copy=allocate(s->env,bytes);
        if (!copy) return 0;
        if (popup_pixels383[i]) release(s->env,popup_pixels383[i]);
        popup_pixels383[i]=copy; popup_capacity383[i]=bytes;
    }
    unsigned offset=p->first*pitch;
    if (p->first!=p->end && !ul_copy46(&s->shared.platform,space,p->pixels+offset,
            (u8 *)popup_pixels383[i]+offset,(p->end-p->first)*pitch,0)) return 0;
    p->pixels=(uint32_t)(uintptr_t)popup_pixels383[i];
    p->first=p->end=0;
    return 1;
}

static void popup_reply383(panel159_wire *w,const popup_present383 *output)
{
    const char *bytes=(const char *)output;
    for (unsigned i=0;i<sizeof *output;++i) w->lines[0][i]=bytes[i];
}

static int popup_update383(shell_state54 *s,panel159_wire *w,ul32 space,ul32 address,ul32 desktop)
{
    rede_popup_scene383 next={0};
    popup_present383 output={0};
    unsigned slot=w->slot,width=desktop&65535u,height=desktop>>16;
    if (!ul_copy46(&s->shared.platform,space,address,&next,sizeof next,0) ||
        next.count>REDE_POPUP_PANEL_LIMIT || width>REDE_POPUP_MAX_WIDTH || height>REDE_POPUP_MAX_HEIGHT)
        return 0;
    if (!next.count && popup_owner383!=slot) {
        popup_reply383(w,&output);
        return 1;
    }
    unsigned before=popup_scene383.count,total=0;
    for (unsigned i=0;i<next.count;++i) {
        rede_popup_panel383 *p=&next.panels[i];
        if (!p->width || !p->height || p->x>=width || p->y>=height ||
            p->width>width-p->x || p->height>height-p->y || !p->pixels ||
            p->pixels>UINT32_MAX-2u*p->width*p->height || p->first>p->end || p->end>p->height) return 0;
        total+=2u*p->width*p->height;
        if (total>8u*1024u*1024u) return 0;
        int same=popup_owner383==slot && i<before && popup_same383(p,&popup_scene383.panels[i]);
        if (!same && (p->first || p->end!=p->height)) return 0;
    }
    for (unsigned i=0;i<before;++i) {
        const rede_popup_panel383 *old=&popup_scene383.panels[i];
        if (popup_owner383!=slot || i>=next.count || !popup_same383(old,&next.panels[i]))
            popup_damage383(&output,old,0,old->height);
    }
    for (unsigned i=0;i<next.count;++i) {
        rede_popup_panel383 *p=&next.panels[i];
        popup_damage383(&output,p,p->first,p->end);
        if (!popup_bitmap383(s,space,i,p)) {
            popup_drop383(s,popup_owner383);
            return 0;
        }
    }
    popup_trim383(s,next.count);
    popup_scene383=next;
    popup_owner383=next.count?slot:0;
    if (next.count) output.scene=(uint32_t)(uintptr_t)&popup_scene383;
    popup_reply383(w,&output);
    return 1;
}
