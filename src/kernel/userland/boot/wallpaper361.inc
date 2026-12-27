#include "../../../common/wallpaper361.h"

/* Process-independent desktop backdrop. Publish a new image only after the
 * entire guest buffer is copied to supervisor-owned pages. */
static struct {
    ul16 *pixels;
    unsigned width,height,mode;
} wallpaper361;

static void wallpaper_drop361(shell_state54 *s)
{
    if (wallpaper361.pixels) release(s->env,wallpaper361.pixels);
    wallpaper361.pixels=0;
}

static ul32 wallpaper_set361(shell_state54 *s,ul_platform43 *p,ul32 space,ul32 address)
{
    wallpaper361_request r;
    if (!ul_user_range(p,space,address,sizeof r,0) ||
        !ul_copy46(p,space,address,&r,sizeof r,0) || r.mode>WALL361_TILE)
        return REDE54_ERR;
    if (r.mode==WALL361_NONE) {
        if (r.width || r.height || r.pixels) return REDE54_ERR;
        wallpaper_drop361(s);
        return 0;
    }
    if (!r.width || r.width>WALL361_MAX_W || !r.height || r.height>WALL361_MAX_H ||
        (r.mode==WALL361_TILE && (r.width!=WALL361_PATTERN || r.height!=WALL361_PATTERN)))
        return REDE54_ERR;
    unsigned bytes=r.width*r.height*sizeof(ul16);
    if (!ul_user_range(p,space,r.pixels,bytes,0)) return REDE54_ERR;
    ul16 *pixels=allocate(s->env,bytes);
    if (!pixels) return REDE54_ERR;
    if (!ul_copy46(p,space,r.pixels,pixels,bytes,0)) {
        release(s->env,pixels);
        return REDE54_ERR;
    }
    wallpaper_drop361(s);
    wallpaper361.pixels=pixels;
    wallpaper361.width=r.width;
    wallpaper361.height=r.height;
    wallpaper361.mode=r.mode;
    return 0;
}

/* Called by the compositor on a full desktop paint, behind icons and
 * windows. Caches no dirty state; the compositor owns incremental updates. */
static void wallpaper_paint361(ul16 *dst,unsigned w,unsigned h,unsigned stride)
{
    if (!wallpaper361.pixels || !w || w>WALL361_MAX_W || !h || h>WALL361_MAX_H || stride<w)
        return;
    unsigned mode=wallpaper361.mode, sw=wallpaper361.width, sh=wallpaper361.height;
    wallpaper361_area a=wallpaper361_bounds(mode,sw,sh,w,h);
    ul16 columns[WALL361_MAX_W];
    for (unsigned x=0;x<a.width;++x)
        columns[x]=(ul16)wallpaper361_sample(mode,x,sw,sh,w,h);
    for (unsigned y=0;y<a.height;++y) {
        unsigned row=wallpaper361_sample(mode,y,sh,sw,h,w);
        ul16 *out=dst+(y+a.top)*stride+a.left;
        const ul16 *src=wallpaper361.pixels+row*sw;
        for (unsigned x=0;x<a.width;++x)
            out[x]=src[columns[x]];
    }
}
