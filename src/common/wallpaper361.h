#ifndef REDE_WALLPAPER361_H
#define REDE_WALLPAPER361_H

enum {
    WALL361_NONE, WALL361_CENTER, WALL361_CROP, WALL361_STRETCH, WALL361_TILE,
    WALL361_MAX_W=1920, WALL361_MAX_H=1080, WALL361_PATTERN=16
};

#define WALL336_KEY "Control Panel\\Desktop"
#define WALL336_VALUE "Pattern"
enum { WALL336_PATTERN_VERSION=1, WALL336_READY=1, WALL336_ACTIVE=2,
       WALL336_REGISTRY_FAILED=1 };

typedef struct {
    unsigned char version, flags, bits[WALL361_PATTERN*WALL361_PATTERN/8];
} wallpaper336_pattern;

static inline int wallpaper336_valid(const wallpaper336_pattern *pattern)
{
    return pattern->version==WALL336_PATTERN_VERSION && pattern->flags<=3 &&
           pattern->flags!=WALL336_ACTIVE;
}

static inline unsigned wallpaper336_pixel(const wallpaper336_pattern *pattern,unsigned index)
{
    return (pattern->bits[index/8]>>(index%8))&1u;
}

typedef struct {
    unsigned mode, width, height, pixels;
    wallpaper336_pattern pattern;
} wallpaper361_request;

typedef struct {
    unsigned left, top, width, height;
} wallpaper361_area;

static inline wallpaper361_area wallpaper361_bounds(unsigned mode, unsigned sw, unsigned sh,
                                                     unsigned dw, unsigned dh)
{
    if (mode!=WALL361_CENTER) return (wallpaper361_area){0,0,dw,dh};
    return (wallpaper361_area){sw<dw?(dw-sw)/2:0,sh<dh?(dh-sh)/2:0,
                               sw<dw?sw:dw,sh<dh?sh:dh};
}

/* One axis of a centered, aspect-preserving cover or independent stretch. */
static inline unsigned wallpaper361_sample(unsigned mode,unsigned p,unsigned source,
                                            unsigned other,unsigned dest,unsigned other_dest)
{
    switch (mode) {
    case WALL361_CENTER: return p+(source>dest?(source-dest)/2:0);
    case WALL361_TILE: return p%source;
    case WALL361_CROP:
        if (source*other_dest>other*dest) {
            unsigned visible=other*dest/other_dest;
            if (!visible) visible=1;
            return (source-visible)/2+p*visible/dest;
        }
    }
    return p*source/dest;
}

#endif
