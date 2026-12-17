/* Native 800x600 RGB565 server. All state belongs to one session process.
 * Slow-path Orders Update: optional screen copy, remaining bitmap stripes,
 * then cache definitions and exact replacements for the masked regions. */
enum { TILES283=96, LABELS283=192, MASKS283=288, HEADER283=41 };
typedef struct {
    unsigned scr,tiles,tileId,tileRev,glyphs,glyphId,glyphRev;
} capabilities283;
static capabilities283 caps283;
static int negotiate283(const byte *p,unsigned n)
{
    /* Confirm Active includes originatorID before the source descriptor. */
    unsigned pos=16+get16(p+12),size=get16(p+14);
    if(pos>n || size<4 || size!=n-pos)return 0;
    unsigned count=get16(p+pos),mem=0,glyph=0;
    capabilities283 c={0};
    pos+=4;
    while(count--){
        if(n-pos<4)return 0;
        const byte *q=p+pos;
        unsigned type=get16(q),len=get16(q+2);
        if(len<4 || len>n-pos)return 0;
        if(type==3 && len>=88 && (get16(q+34)&2)){
            c.scr=q[36+2]==1;
            mem=q[36+3]==1;
            glyph=q[36+27]==1;
        }else if(type==4 && len>=40 && !c.tileRev){
            for(unsigned k=0;k<3;k++){
                unsigned slots=get16(q+28+4*k);
                if(get16(q+30+4*k)>=1024 && slots>c.tiles){
                    c.tileId=k;c.tiles=slots;c.tileRev=1;
                }
            }
        }else if(type==19 && len>=40 && q[7]>=2 && q[7]<=5){
            unsigned slots=get16(q+12)|((unsigned)(get16(q+14)&32767)<<16);
            c.tileId=1;c.tiles=slots>1?slots-1:0;c.tileRev=2;
        }else if(type==16 && len>=52){
            unsigned level=get16(q+48);
            if(level>=1 && level<=3){
                for(unsigned k=0;k<10;k++){
                    unsigned slots=get16(q+4+4*k);
                    if(get16(q+6+4*k)>=16 && slots>c.glyphs){
                        c.glyphs=slots;c.glyphId=k;c.glyphRev=level==3?2:1;
                    }
                }
            }
        }
        pos+=len;
    }
    if(pos!=n)return 0;
    if(!mem)c.tiles=0;
    if(!glyph)c.glyphs=0;
    if(c.tiles>TILES283)c.tiles=TILES283;
    if(c.glyphs>254)c.glyphs=254;
    caps283=c;
    return 1;
}

typedef struct { uint16_t x,y,w,h; pixel bg; } mask283;
typedef struct { uint16_t x,y,off; byte n,bold; pixel ink; unsigned hash; } text283;
typedef struct { unsigned key; uint16_t x,y; } anchor283;
typedef struct { unsigned hash,age; pixel data[32*16]; } tile283;
typedef struct {
    pixel previous[800*600];
    tile283 tile[TILES283];
    anchor283 anchor[256];
    uint16_t glyphKey[254];
    unsigned clock,slots;
} state283;
static state283 *view283;
static text283 labels283[LABELS283];
static mask283 masks283[MASKS283];
static byte words283[8192],orders283[12000];
static unsigned orderBytes283,orderCount283,labelCount283,chars283,maskCount283;
static unsigned drawing283,before283;
static void label283(unsigned x,unsigned y,unsigned w,const char *s,pixel ink,int bold)
{
    if(!view283||labelCount283==LABELS283)return;
    unsigned n=0,key=2166136261u;
    while(s[n] && n<100 && 8*n+8<=w && x+8*n+8<=800){
        key=(key^(byte)s[n])*16777619u;
        ++n;
    }
    if(!n || n>sizeof words283-chars283)return;
    labels283[labelCount283++]=(text283){x,y,chars283,n,!!bold,ink,key};
    memcpy(words283+chars283,s,n);
    chars283+=n;
}
static void finish283(byte *b,unsigned n,unsigned count)
{
    static const byte header[HEADER283]={3,0,0,0,2,240,128,104,0,1,3,235,112,0,0,
       0,0,23,0,234,3,234,3,1,0,0,1,0,0,2};
    memcpy(b,header,sizeof header);
    big(b+2,n);big(b+13,32768+n-15);
    put(b+15,n-15);put(b+27,n-15);
    put(b+37,count);
}
static byte *secondary283(byte *p,unsigned type,unsigned flags,unsigned payload)
{
    p[0]=3;put(p+1,payload-7);put(p+3,flags);p[5]=(byte)type;
    ++orderCount283;
    return p+6;
}
static byte *blt283(byte *p,unsigned x,unsigned y,unsigned w,unsigned h,unsigned sx,unsigned sy)
{
    put(p,x);put(p+2,y);put(p+4,w);put(p+6,h);p[8]=0xcc;
    put(p+9,sx);put(p+11,sy);
    return p+13;
}
static int same283(const pixel *a,const pixel *b,unsigned w,unsigned h)
{
    for(unsigned j=0;j<h;j++)
        if(memcmp(a+j*800,b+j*800,2*w))return 0;
    return 1;
}
/* Each covered pixel will be reconstructed by a subsequent primary order.
 * Mark it clean before measuring the residual stripes. The final pixels
 * remain available for other orders, including overlapping labels. */
static void cover283(unsigned x,unsigned y,unsigned w,unsigned h,pixel bg)
{
    masks283[maskCount283++]=(mask283){x,y,w,h,bg};
    for(unsigned j=0;j<h;j++){
        unsigned off=(y+j)*800+x;
        memcpy(view283->previous+off,screen+off,2*w);
    }
}
static byte bits283(unsigned key,unsigned y)
{
    unsigned v=latin278[key&255][y];
    return (byte)(key&256?v|(v>>1):v);
}
static void textOrder283(const text283 *t)
{
    unsigned x=t->x,y=t->y,n=t->n,w=n*8,at=y*800+x;
    if(!caps283.glyphs || maskCount283>=MASKS283 ||
       orderBytes283+48+n*35>sizeof orders283)return;
    if(!full && same283(screen+at,view283->previous+at,w,16))return;
    /* Only use cached glyphs when the final composite really consists of
     * those glyphs on one solid background. Occluded text stays raster. */
    unsigned bg=65536,visible=0;
    const byte *str=words283+t->off;
    for(unsigned j=0;j<16;j++)for(unsigned i=0;i<n;i++){
        byte bits=bits283(str[i]+256u*t->bold,j);
        const pixel *src=screen+at+j*800+i*8;
        for(unsigned k=0;k<8;k++){
            if(bits&(128u>>k)){
                if(src[k]!=t->ink)return;
                visible=1;
            }else if(bg==65536)bg=src[k];
            else if(bg!=src[k])return;
        }
    }
    if(!visible || bg==65536 || bg==t->ink)return;
    /* Use lossless opaque brush colours. Some 16-bit clients round
     * the green channel of grey brushes. Other colours stay bitmap data. */
    if((bg!=0 && bg!=65535 && bg!=16) ||
       (t->ink && t->ink!=65535 && t->ink!=16))return;
    byte indices[100];
    byte *p=orders283+orderBytes283;
    unsigned saved=orderCount283,slots=view283->slots;
    for(unsigned i=0;i<n;i++){
        unsigned key=str[i]+256u*t->bold,k=0;
        while(k<view283->slots && view283->glyphKey[k]!=key)++k;
        if(k==view283->slots){
            if(k>=caps283.glyphs){
                view283->slots=slots;orderCount283=saved;return;
            }
            view283->glyphKey[view283->slots++]=(uint16_t)key;
            if(caps283.glyphRev==2){
                p=secondary283(p,3,256+caps283.glyphId,21);
                *p++=(byte)k;*p++=0;*p++=0;*p++=8;*p++=16;
            }else{
                p=secondary283(p,3,0,28);
                *p++=(byte)caps283.glyphId;*p++=1;
                put(p,k);put(p+2,0);put(p+4,0);put(p+6,8);put(p+8,16);p+=10;
            }
            for(unsigned row=0;row<16;row++)*p++=bits283(key,row);
        }
        indices[i]=(byte)k;
    }
    *p++=9;*p++=27;*p++=255;*p++=63;*p++=56; /* fields 1..14,20..22 */
    *p++=(byte)caps283.glyphId;*p++=0x33;*p++=8;*p++=0;
    put(p,t->ink);p[2]=0;put(p+3,bg);p[5]=0;p+=6;
    put(p,x);put(p+2,y);put(p+4,x+w-1);put(p+6,y+15);p+=8;
    memcpy(p,p-8,8);
    p+=8;
    put(p,x);put(p+2,y);p+=4;
    *p++=(byte)n;memcpy(p,indices,n);p+=n;
    ++orderCount283;
    orderBytes283=(unsigned)(p-orders283);
    cover283(x,y,w,16,(pixel)bg);
}
/* Bitmap cells are 32 x 16 RGB565. A hash is only a lookup hint.
 * Keep exact bottom-up pixels, with a session-local LRU replacement policy. */
static void tiles283(void)
{
    if(!caps283.tiles)return;
    unsigned uploads=0,texts=maskCount283;
    byte encoded[1024];
    for(unsigned y=0;y+16<=600;y+=16)for(unsigned x=0;x<800;x+=32){
        if(maskCount283>=MASKS283 || orderBytes283+42>sizeof orders283)return;
        unsigned at=y*800+x;
        if(!full && same283(screen+at,view283->previous+at,32,16))continue;
        /* Do not upload text twice or mask glyph backgrounds. */
        unsigned overlap=0;
        for(unsigned i=0;i<texts;i++){
            const mask283 *m=masks283+i;
            if(m->x<x+32 && m->x+m->w>x && m->y<y+16 && m->y+m->h>y){overlap=1;break;}
        }
        if(overlap)continue;
        /* Ignore flat background cells. */
        pixel first=screen[at];
        unsigned j=0;
        for(;j<16;j++){
            const pixel *line=screen+at+j*800;
            if(line[0]!=first || line[8]!=first || line[16]!=first || line[24]!=first)break;
        }
        if(j==16)continue;
        unsigned hash=2166136261u;
        for(j=0;j<16;j++){
            const pixel *src=screen+at+(15-j)*800;
            memcpy(stripe282+j*32,src,64);
            for(unsigned i=0;i<32;i+=4)hash=(hash^src[i])*16777619u;
        }
        unsigned k=0,victim=0;
        for(;k<caps283.tiles;k++){
            const tile283 *q=view283->tile+k;
            if(q->age && q->hash==hash && !memcmp(q->data,stripe282,1024))break;
            if(q->age<view283->tile[victim].age)victim=k;
        }
        byte *p=orders283+orderBytes283;
        if(k==caps283.tiles){
            if(uploads>=8)continue;
            unsigned size=encode283(encoded,32,16);
            if(!size || size<55 || size>sizeof orders283-orderBytes283-42)continue;
            k=victim;
            if(caps283.tileRev==2){
                unsigned bytes=size<64?1:2;
                p=secondary283(p,5,0x420|caps283.tileId,size+3+bytes);
                *p++=32;*p++=16;
                if(bytes==2)*p++=(byte)(64+(size>>8));
                *p++=(byte)size;*p++=(byte)k;
            }else{
                p=secondary283(p,2,0x400,size+9);
                *p++=(byte)caps283.tileId;*p++=0;
                *p++=32;*p++=16;*p++=16;
                put(p,size);put(p+2,k);p+=4;
            }
            payload284(1024,size);
            memcpy(p,encoded,size);p+=size;
            memcpy(view283->tile[k].data,stripe282,1024);
            view283->tile[k].hash=hash;
            ++uploads;
        }
        view283->tile[k].age=++view283->clock;
        *p++=9;*p++=13;*p++=255;*p++=1;
        put(p,caps283.tileId);p+=2;
        p=blt283(p,x,y,32,16,0,0);
        put(p,k);p+=2;
        ++orderCount283;
        orderBytes283=(unsigned)(p-orders283);
        cover283(x,y,32,16,first);
    }
}
/* Find a translation from matching labels. Only actual pixel matches are
 * copied. A hash collision or obscured window can never authorize a copy. */
static void scroll283(void)
{
    if(!caps283.scr)return;
    struct vote { int dx,dy; unsigned count; } votes[16]={0};
    unsigned best=0;
    for(unsigned i=0;i<labelCount283;i++){
        const text283 *t=labels283+i;
        const anchor283 *a=view283->anchor+(t->hash&255);
        if(t->n<3 || !a->key || a->key!=t->hash)continue;
        int dx=(int)t->x-a->x,dy=(int)t->y-a->y;
        if(!dx&&!dy)continue;
        for(unsigned j=0;j<16;j++){
            if(!votes[j].count || (votes[j].dx==dx&&votes[j].dy==dy)){
                votes[j].dx=dx;votes[j].dy=dy;
                votes[j].count+=t->n;
                if(votes[j].count>votes[best].count)best=j;
                break;
            }
        }
    }
    memset(view283->anchor,0,sizeof view283->anchor);
    for(unsigned i=0;i<labelCount283;i++){
        const text283 *t=labels283+i;
        if(t->n>=3)view283->anchor[t->hash&255]=(anchor283){t->hash,t->x,t->y};
    }
    if(full || !votes[best].count)return;
    int dx=votes[best].dx,dy=votes[best].dy;
    /* Largest rectangle of exactly matching 16 x 8 tiles, weighted by
     * cells that would actually require a redraw. */
    unsigned heights[50]={0},x0=0,y0=0,w=0,h=0,score=0;
    static uint16_t sums[76][51];
    for(int row=0;row<75;row++){
        unsigned sum=0;
        for(int col=0;col<50;col++){
            int sx=col*16-dx,sy=row*8-dy,at=row*6400+col*16;
            int match=sx>=0 && sy>=0 && sx<=784 && sy<=592 &&
                same283(screen+at,view283->previous+sy*800+sx,16,8);
            heights[col]=match?heights[col]+1:0;
            if(match && !same283(screen+at,view283->previous+at,16,8))++sum;
            sums[row+1][col+1]=(uint16_t)(sums[row][col+1]+sum);
        }
        unsigned stack[50],top=0;
        for(unsigned col=0;col<=50;col++){
            unsigned height=col==50?0:heights[col];
            while(top && heights[stack[top-1]]>height){
                unsigned rows=heights[stack[--top]],left=top?stack[top-1]+1:0;
                unsigned bottom=row+1,start=bottom-rows;
                unsigned weight=sums[bottom][col]-sums[bottom][left]
                              -sums[start][col]+sums[start][left];
                if(weight>score){
                    score=weight;x0=left*16;y0=start*8;w=(col-left)*16;h=rows*8;
                }
            }
            if(col<50)stack[top++]=col;
        }
    }
    if(score<4)return;
    byte *p=tx+HEADER283;
    *p++=9;*p++=2;*p++=127;
    p=blt283(p,x0,y0,w,h,x0-dx,y0-dy);
    before283=(unsigned)(p-tx);
    finish283(tx,before283,1);
    /* Copy from the verified final image, including overlapping moves. */
    for(unsigned j=0;j<h;j++){
        unsigned off=(y0+j)*800+x0;
        memcpy(view283->previous+off,screen+off,2*w);
    }
}
/* Up to two horizontal spans per stripe. In particular do not send a
 * large copied window again just because both borders have changed. */
static uint16_t spans283[75][4];
static void residual283(unsigned row)
{
    unsigned off=row*6400;
    uint16_t *span=spans283[row];
    unsigned first=800,last=0,left=0,right=0;
    if(full){first=0;last=800;}
    else for(unsigned x=0;x<800;x+=16){
        if(same283(screen+off+x,view283->previous+off+x,16,8))continue;
        if(!last)first=x;
        else if(x-last>right-left){left=last;right=x;}
        last=x+16;
    }
    if(!last)return;
    memcpy(view283->previous+off,screen+off,12800);
    span[0]=(uint16_t)first;span[1]=(uint16_t)last;
    dirty[row]=1;
    if(right-left>=80){
        span[1]=(uint16_t)left;span[2]=(uint16_t)right;span[3]=(uint16_t)last;
        dirty[row]=3;
    }
}
static void prepare283(void)
{
    labelCount283=chars283=maskCount283=before283=orderCount283=0;
    orderBytes283=HEADER283;
    memset(dirty,0,sizeof dirty);
    paint278();
    scroll283();
    for(unsigned i=0;i<labelCount283;i++)textOrder283(labels283+i);
    tiles283();
    for(unsigned row=0;row<75;row++)residual283(row);
    /* Leave the compression input flat below the final drawing orders.
     * The previous buffer retains the exact composite for the next frame. */
    for(unsigned i=0;i<maskCount283;i++){
        mask283 m=masks283[i];
        fill278(m.x,m.y,m.w,m.h,m.bg);
    }
    nextRow=redraw=full=0;
    drawing283=1;
}
