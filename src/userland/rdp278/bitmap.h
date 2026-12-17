/* MS-RDPBCGR interleaved RLE, contiguous color runs and literal spans.
 * Each stripe fits one unfragmented MCS message, even as raw RGB565. */
static unsigned hashes[75][10];
static uint16_t dirty[75];
static unsigned nextRow;
static void damage278(void)
{
    paint278();
    for(unsigned y=0;y<75;y++)for(unsigned x=0;x<10;x++){
        unsigned h=2166136261u;
        for(unsigned j=0;j<8;j++){
            pixel *p=screen+(y*8+j)*800+x*80;
            for(unsigned i=0;i<80;i++)h=(h^p[i])*16777619u;
        }
        if(full||h!=hashes[y][x])dirty[y]|=(uint16_t)(1u<<x);
        hashes[y][x]=h;
    }
    redraw=full=0;
}
static byte *opcode278(byte *p,unsigned kind,unsigned n)
{
    if(n<=31)*p++=(byte)(kind*32+n);
    else if(n<=287){*p++=(byte)(kind*32);*p++=(byte)(n-32);}
    else{*p++=(byte)(240+kind);put(p,n);p+=2;}
    return p;
}
/* A rectangle is encoded bottom-up. A background run copies pixels
 * from the preceding decoded scanline. Extend it across scanline boundaries
 * so two consecutive BG orders never trigger the special foreground pixel. */
static pixel stripe282[800*8];
static int background282(unsigned i,unsigned w,unsigned total)
{
    return i>=w && i+3<=total &&
        stripe282[i]==stripe282[i-w] && stripe282[i+1]==stripe282[i+1-w] &&
        stripe282[i+2]==stripe282[i+2-w];
}
static int color282(unsigned i,unsigned total)
{
    return i+3<=total && stripe282[i]==stripe282[i+1] && stripe282[i]==stripe282[i+2];
}
static unsigned encode283(byte *dst,unsigned w,unsigned height)
{
    unsigned total=w*height;
    byte *p=dst;
    for(unsigned i=0;i<total;){
        unsigned start=i,kind;
        if(background282(i,w,total)){
            kind=0;
            do{++i;}while(i<total && stripe282[i]==stripe282[i-w]);
        }else if(color282(i,total)){
            kind=3;
            do{++i;}while(i<total && stripe282[i]==stripe282[start]);
        }else{
            kind=4;
            do{++i;}while(i<total && !background282(i,w,total) && !color282(i,total));
        }
        unsigned n=i-start, payload=kind==4?2*n:kind==3?2:0;
        if((unsigned)(p-dst)+3+payload>total*2)return 0;
        p=opcode278(p,kind,n);
        if(payload){memcpy(p,stripe282+start,payload);p+=payload;}
    }
    return (unsigned)(p-dst);
}
#include "orders283.h"
static int stripe278(byte *packet)
{
    unsigned skip=0;
    while(!dirty[nextRow] && skip++<75)nextRow=(nextRow+1)%75;
    if(!dirty[nextRow])return 0;
    unsigned y=nextRow*8,x=0,w;
    if(drawing283){
        const uint16_t *span=spans283[nextRow]+((dirty[nextRow]&1)?0:2);
        x=span[0];w=span[1]-x;
        dirty[nextRow]&=(uint16_t)(dirty[nextRow]-1);
    }else{
        unsigned end=10;
        while(!(dirty[nextRow]&(1u<<x)))++x;
        while(!(dirty[nextRow]&(1u<<(end-1))))--end;
        dirty[nextRow]=0;
        x*=80;w=end*80-x;
    }
    if(!dirty[nextRow])nextRow=(nextRow+1)%75;
    for(unsigned j=0;j<8;j++)
        memcpy(stripe282+w*j,screen+(y+7-j)*800+x,2*w);
    unsigned size=encode283(packet+55,w,8),flags=0x401;
    if(!size||size>=w*16){
        size=w*16;flags=0;
        memcpy(packet+55,stripe282,size);
    }
    payload284(w*16,size);
    unsigned length=55+size;
    static const byte header[]={3,0,0,0,2,240,128,104,0,1,3,235,112,0,0,
        0,0,23,0,234,3,234,3,1,0,0,1,0,0,2,0,0,0,1,0,1,0};
    memcpy(packet,header,sizeof header);
    big(packet+2,length);big(packet+13,32768+length-15);
    put(packet+15,length-15);put(packet+27,length-15);
    put(packet+37,x);put(packet+39,y);put(packet+41,x+w-1);put(packet+43,y+7);
    put(packet+45,w);put(packet+47,8);put(packet+49,16);put(packet+51,flags);put(packet+53,size);
    return (int)length;
}

static unsigned frameData284;
static int draw278(void)
{
    if(!screen){
        screen=VirtualAlloc(0,800*600*2,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
        if(!screen){stopping=1;return 0;}
    }
    if(!drawing283 && !flow.busy && redraw){
        if(!ready284(tick))return 0;
        if(flow.on)begin284(tick);
        if(account && (caps283.scr || caps283.tiles || caps283.glyphs)){
            if(!view283)view283=VirtualAlloc(0,sizeof(*view283),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
            if(!view283)memset(&caps283,0,sizeof caps283);
        }
        if(view283)prepare283();
        else damage278();
    }
    if(flow.on && !flow.busy)return 0;
    if(drawing283 && before283){
        frameData284=1;
        outlen=before283;
        before283=0;
        return 1;
    }
    /* Keep TPKT and MCS framing intact. Batch small stripes before a TLS
     * flush, always reserving room for one uncompressed rectangle. */
    for(unsigned i=0;i<batch284() && sizeof tx-outlen>=55+800*16;i++){
        int n=stripe278(tx+outlen);
        if(!n){
            if(drawing283){
                if(orderCount283){
                    if(outlen+orderBytes283>sizeof tx)break;
                    finish283(orders283,orderBytes283,orderCount283);
                    append(orders283,orderBytes283);
                }
                drawing283=0;
            }
            if(flow.busy){
                if(!outlen && !frameData284)flow.busy=0;
                else flow.sealed=1;
                frameData284=0;
            }
            break;
        }
        outlen+=(unsigned)n;
    }
    if(outlen && flow.busy && !flow.sealed)frameData284=1;
    if(!outlen && flow.sealed)complete284(tick);
    return outlen!=0;
}
