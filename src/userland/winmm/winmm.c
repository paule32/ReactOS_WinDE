#include "winmm.h"
#include "../shell32/pcm.h"
/* Cooperative completion pump. Call waveOutPoll from each app tick;
 * callbacks execute in the caller, never on a kernel or IRQ stack.
 * WAVEHDR/data remain owned by the application until WOM_DONE. */
#define MM190_MAX 8u
#define MM190_MAX_BYTES (1024u*1024u)
typedef struct { WAVEHDR *header; unsigned frames, sent, done; } mm190_item;
static unsigned opened, head, used, dispatching, outstanding;
static mm190_item pending[MM190_MAX];
static uintptr_t callback, cookie;
typedef void (MM_CALL *mm_callback)(HWAVEOUT,uint32_t,uintptr_t,uintptr_t,uintptr_t);
static uint32_t request(unsigned op,unsigned frames,rede_pcm187 *r)
{
    *r=(rede_pcm187){0};r->version=PCM187_ABI;r->op=op;r->frames=frames;
    return RedePcmCall(r);
}
static int valid(HWAVEOUT h) { return opened&&h==(void *)&opened; }
static void notify(unsigned msg,WAVEHDR *w)
{
    if(callback) { dispatching=1;((mm_callback)callback)(&opened,msg,cookie,(uintptr_t)w,0);dispatching=0; }
}
static void finish(void)
{
    WAVEHDR *w=pending[head].header;
    pending[head]=(mm190_item){0};head=(head+1)%MM190_MAX;used--;
    w->dwFlags=(w->dwFlags&~WHDR_INQUEUE)|WHDR_DONE;notify(WOM_DONE,w);
}
static uint32_t pump(void)
{
    rede_pcm187 r;
    if(!used) return 0;
    if(request(PCM189_PENDING,0,&r)||!r.backend||r.accepted>outstanding) return MMSYSERR_ERROR;
    unsigned completed=outstanding-r.accepted;outstanding=r.accepted;
    while(used) {
        mm190_item *item=&pending[head];unsigned n=item->sent-item->done;
        if(n>completed) n=completed;
        item->done+=n;completed-=n;
        if(item->done!=item->frames) break;
        finish();
    }
    /* Submit only in FIFO order. Each syscall is bounded to one 10-ms block. */
    for(unsigned i=0,budget=8;i<used&&budget;i++) {
        mm190_item *item=&pending[(head+i)%MM190_MAX];
        while(item->sent<item->frames&&budget) {
            budget--;r=(rede_pcm187){0};r.version=PCM187_ABI;r.op=PCM189_MIX_WRITE;
            r.frames=item->frames-item->sent;if(r.frames>PCM187_FRAMES)r.frames=PCM187_FRAMES;
            r.buffer=(uint32_t)(uintptr_t)(item->header->lpData+item->sent*4u);
            if(RedePcmCall(&r)||r.accepted>r.frames) return MMSYSERR_ERROR;
            if(!r.accepted) return WAVERR_STILLPLAYING;
            item->sent+=r.accepted;outstanding+=r.accepted;
        }
        if(item->sent!=item->frames) break;
    }
    return used?WAVERR_STILLPLAYING:0;
}
uint32_t MM_CALL waveOutPoll(HWAVEOUT h)
{ if(!valid(h)) return MMSYSERR_INVALHANDLE; if(dispatching) return MMSYSERR_ERROR;unsigned rc=pump();return rc==WAVERR_STILLPLAYING?0:rc; }
uint32_t MM_CALL waveOutGetNumDevs(void)
{ rede_pcm187 r; return !request(PCM187_QUERY,0,&r)&&r.backend?1:0; }
uint32_t MM_CALL waveOutOpen(HWAVEOUT *h,uint32_t device,const WAVEFORMATEX *f,uintptr_t cb,uintptr_t instance,uint32_t flags)
{
    unsigned kind=flags&0x00070000u;
    if(device!=0&&device!=WAVE_MAPPER) return MMSYSERR_BADDEVICEID;
    if(dispatching||(flags&~(0x00070000u|WAVE_FORMAT_QUERY))||(kind!=CALLBACK_NULL&&kind!=CALLBACK_FUNCTION)||((kind==CALLBACK_FUNCTION)!=!!cb)) return MMSYSERR_NOTSUPPORTED;
    if(!f||f->wFormatTag!=1||f->nChannels!=2||f->nSamplesPerSec!=48000||f->wBitsPerSample!=16||f->nBlockAlign!=4||f->nAvgBytesPerSec!=192000) return WAVERR_BADFORMAT;
    if(!waveOutGetNumDevs()) return MMSYSERR_ERROR;
    if(flags&WAVE_FORMAT_QUERY) return 0;
    if(!h) return MMSYSERR_INVALPARAM;
    if(opened) return MMSYSERR_ALLOCATED;
    opened=1;head=used=outstanding=0;callback=cb;cookie=instance;*h=&opened;notify(WOM_OPEN,0);return 0;
}
static int header_valid(WAVEHDR *w,uint32_t size)
{ return w&&size==sizeof(*w)&&w->lpData&&w->dwBufferLength&&!(w->dwBufferLength%4)&&w->dwBufferLength<=MM190_MAX_BYTES; }
uint32_t MM_CALL waveOutPrepareHeader(HWAVEOUT h,WAVEHDR *w,uint32_t size)
{
    if(!valid(h)) return MMSYSERR_INVALHANDLE;
    if(!header_valid(w,size)) return MMSYSERR_INVALPARAM;
    if(w->dwFlags&WHDR_INQUEUE) return WAVERR_STILLPLAYING;
    w->dwFlags=WHDR_PREPARED;return 0;
}
uint32_t MM_CALL waveOutWrite(HWAVEOUT h,WAVEHDR *w,uint32_t size)
{
    if(!valid(h)) return MMSYSERR_INVALHANDLE;
    if(!header_valid(w,size)) return MMSYSERR_INVALPARAM;
    if(!(w->dwFlags&WHDR_PREPARED)) return WAVERR_UNPREPARED;
    if(dispatching) return MMSYSERR_ERROR;
    if(w->dwFlags&WHDR_INQUEUE) return WAVERR_STILLPLAYING;
    uint32_t rc=pump();if(rc&&rc!=WAVERR_STILLPLAYING) return rc;
    if(used==MM190_MAX) return WAVERR_STILLPLAYING;
    w->dwFlags=(w->dwFlags&~WHDR_DONE)|WHDR_INQUEUE;
    pending[(head+used)%MM190_MAX]=(mm190_item){w,w->dwBufferLength/4,0,0};used++;
    rc=pump();
    /* On a driver failure after accepting a header, ownership is retained
     * until Reset; never give the caller a false successful completion. */
    return rc==WAVERR_STILLPLAYING?0:rc;
}
uint32_t MM_CALL waveOutUnprepareHeader(HWAVEOUT h,WAVEHDR *w,uint32_t size)
{
    if(!valid(h)) return MMSYSERR_INVALHANDLE;
    if(!w||size!=sizeof(*w)) return MMSYSERR_INVALPARAM;
    if(dispatching) return MMSYSERR_ERROR;
    uint32_t rc=pump();if(w->dwFlags&WHDR_INQUEUE) return rc?rc:WAVERR_STILLPLAYING;
    w->dwFlags&=~WHDR_PREPARED;return 0;
}
uint32_t MM_CALL waveOutReset(HWAVEOUT h)
{
    if(!valid(h)) return MMSYSERR_INVALHANDLE;
    if(dispatching) return MMSYSERR_ERROR;
    rede_pcm187 r;if(request(PCM189_CLOSE,0,&r)) return MMSYSERR_ERROR;
    outstanding=0;while(used) finish();
    return 0;
}
uint32_t MM_CALL waveOutClose(HWAVEOUT h)
{
    if(!valid(h)) return MMSYSERR_INVALHANDLE;
    if(dispatching) return MMSYSERR_ERROR;
    uint32_t rc=pump();if(rc) return rc;
    rede_pcm187 r;if(request(PCM189_CLOSE,0,&r)) return MMSYSERR_ERROR;
    notify(WOM_CLOSE,0);opened=0;callback=0;return 0;
}
uint32_t MM_CALL waveOutSetVolume(HWAVEOUT h,uint32_t v)
{
    if(h&&!valid(h)) return MMSYSERR_INVALHANDLE;
    rede_pcm187 r;unsigned n=((v&65535u)+(v>>16))*100u/131070u;
    return request(PCM189_VOLUME,n,&r)?MMSYSERR_ERROR:0;
}
uint32_t MM_CALL waveOutGetVolume(HWAVEOUT h,uint32_t *v)
{
    if(h&&!valid(h)) return MMSYSERR_INVALHANDLE;
    if(!v) return MMSYSERR_INVALPARAM;
    rede_pcm187 r;if(request(PCM189_VOLUME,UINT32_MAX,&r)) return MMSYSERR_ERROR;
    *v=(r.accepted*65535u/100u)*65537u;return 0;
}
