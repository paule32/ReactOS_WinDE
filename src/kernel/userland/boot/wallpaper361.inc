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

static void wallpaper_tiles336(ul16 *pixels,const wallpaper336_pattern *pattern)
{
    for (unsigned i=0;i<WALL361_PATTERN*WALL361_PATTERN;++i)
        pixels[i]=wallpaper336_pixel(pattern,i)?0xffff:0;
}

static unsigned wallpaper_registry336(shell_state54 *s,wallpaper336_pattern *pattern,int save)
{
    rede_registry336 r={.version=REDE_REGISTRY_ABI336,.operation=REG336_OPEN,
                        .key=REDE_HKCU336,.path=WALL336_KEY};
    unsigned status=ul_registry_api336(&s->service,&r,0);
    if (!status) {
        r.path[0]=0;
        r.operation=REG336_QUERY;
        const char name[]=WALL336_VALUE;
        for (unsigned i=0;i<sizeof name;++i) r.name[i]=name[i];
        status=ul_registry_api336(&s->service,&r,0);
        if (!status && r.type==REG336_BINARY && r.size==sizeof *pattern) {
            wallpaper336_pattern stored;
            for (unsigned i=0;i<sizeof stored;++i) ((ul8 *)&stored)[i]=r.data[i];
            if (wallpaper336_valid(&stored)) {
                if (!save) { *pattern=stored; return REG336_OK; }
                unsigned i=0;
                while (i<sizeof stored && ((ul8 *)&stored)[i]==((const ul8 *)pattern)[i]) ++i;
                if (i==sizeof stored) return REG336_OK;
            }
        }
        if (!save) return status?status:REG336_INVALID_DATA;
    }
    if (!save) return status;
    if (status==REG336_NOT_FOUND && !pattern->flags) return REG336_OK;
    r=(rede_registry336){.version=REDE_REGISTRY_ABI336,.operation=REG336_SET,
                         .key=REDE_HKCU336,.type=REG336_BINARY,.size=sizeof *pattern,
                         .path=WALL336_KEY,.name=WALL336_VALUE};
    for (unsigned i=0;i<sizeof *pattern;++i) r.data[i]=((const ul8 *)pattern)[i];
    return ul_registry_api336(&s->service,&r,1);
}

static void wallpaper_restore336(shell_state54 *s)
{
    wallpaper336_pattern pattern;
    if (wallpaper_registry336(s,&pattern,0) || !(pattern.flags&WALL336_ACTIVE)) return;
    ul16 *pixels=allocate(s->env,WALL361_PATTERN*WALL361_PATTERN*sizeof(ul16));
    if (!pixels) return;
    wallpaper_tiles336(pixels,&pattern);
    wallpaper_drop361(s);
    wallpaper361.pixels=pixels;
    wallpaper361.width=wallpaper361.height=WALL361_PATTERN;
    wallpaper361.mode=WALL361_TILE;
}

static ul32 wallpaper_set361(shell_state54 *s,ul_platform43 *p,ul32 space,ul32 address)
{
    wallpaper361_request r;
    if (!ul_user_range(p,space,address,sizeof r,0) ||
        !ul_copy46(p,space,address,&r,sizeof r,0) || r.mode>WALL361_TILE ||
        !wallpaper336_valid(&r.pattern) ||
        ((r.mode==WALL361_TILE)!=!!(r.pattern.flags&WALL336_ACTIVE))) return REDE54_ERR;
    ul16 *pixels=0;
    if (r.mode==WALL361_NONE) {
        if (r.width || r.height || r.pixels) return REDE54_ERR;
    } else {
        if (!r.width || r.width>WALL361_MAX_W || !r.height || r.height>WALL361_MAX_H ||
            (r.mode==WALL361_TILE && (r.pixels || r.width!=WALL361_PATTERN || r.height!=WALL361_PATTERN)))
            return REDE54_ERR;
        unsigned bytes=r.width*r.height*sizeof(ul16);
        pixels=allocate(s->env,bytes);
        if (!pixels) return REDE54_ERR;
        if (r.mode==WALL361_TILE) wallpaper_tiles336(pixels,&r.pattern);
        else if (!ul_user_range(p,space,r.pixels,bytes,0) || !ul_copy46(p,space,r.pixels,pixels,bytes,0)) {
            release(s->env,pixels);
            return REDE54_ERR;
        }
    }
    if (wallpaper_registry336(s,&r.pattern,1)) {
        if (pixels) release(s->env,pixels);
        return WALL336_REGISTRY_FAILED;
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
