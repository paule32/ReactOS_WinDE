#include "winmm.h"
#include "../shell32/pcm.h"
/* One polling-mode handle per process, no callbacks or asynchronous thread.
 * DLL writable data is private to the importing process. */
static unsigned opened;
static WAVEHDR *pending;
static uint32_t request(unsigned op,unsigned frames,rede_pcm187 *r)
{
    *r=(rede_pcm187){0};r->version=PCM187_ABI;r->op=op;r->frames=frames;
    return RedePcmCall(r);
}
static int valid(HWAVEOUT h) { return opened&&h==(void *)&opened; }
static uint32_t poll(void)
{
    rede_pcm187 r;
    if(!pending) return 0;
    if(request(PCM189_PENDING,0,&r)||!r.backend) return MMSYSERR_ERROR;
    if(r.accepted) return WAVERR_STILLPLAYING;
    pending->dwFlags=(pending->dwFlags&~WHDR_INQUEUE)|WHDR_DONE; pending=0; return 0;
}
uint32_t MM_CALL waveOutGetNumDevs(void)
{ rede_pcm187 r; return !request(PCM187_QUERY,0,&r)&&r.backend?1:0; }
uint32_t MM_CALL waveOutOpen(HWAVEOUT *h,uint32_t device,const WAVEFORMATEX *f,uintptr_t cb,uintptr_t instance,uint32_t flags)
{
    (void)instance;
    if(device!=0&&device!=WAVE_MAPPER) return MMSYSERR_BADDEVICEID;
    if(cb||(flags&~WAVE_FORMAT_QUERY)) return MMSYSERR_NOTSUPPORTED;
    if(!f||f->wFormatTag!=1||f->nChannels!=2||f->nSamplesPerSec!=48000||f->wBitsPerSample!=16||f->nBlockAlign!=4||f->nAvgBytesPerSec!=192000) return WAVERR_BADFORMAT;
    if(!waveOutGetNumDevs()) return MMSYSERR_ERROR;
    if(flags&WAVE_FORMAT_QUERY) return 0;
    if(!h) return MMSYSERR_INVALPARAM;
    if(opened) return MMSYSERR_ALLOCATED;
    opened=1;pending=0;*h=&opened;return 0;
}
uint32_t MM_CALL waveOutPrepareHeader(HWAVEOUT h,WAVEHDR *w,uint32_t size)
{
    if(!valid(h)) return MMSYSERR_INVALHANDLE;
    if(!w||size!=sizeof(*w)||!w->lpData||!w->dwBufferLength||w->dwBufferLength%4||w->dwBufferLength>PCM187_FRAMES*4) return MMSYSERR_INVALPARAM;
    if(w==pending) return WAVERR_STILLPLAYING;
    w->dwFlags=WHDR_PREPARED;return 0;
}
uint32_t MM_CALL waveOutWrite(HWAVEOUT h,WAVEHDR *w,uint32_t size)
{
    if(!valid(h)) return MMSYSERR_INVALHANDLE;
    if(!w||size!=sizeof(*w)||!w->lpData||!w->dwBufferLength||w->dwBufferLength%4||w->dwBufferLength>PCM187_FRAMES*4) return MMSYSERR_INVALPARAM;
    if(!(w->dwFlags&WHDR_PREPARED)) return WAVERR_UNPREPARED;
    uint32_t rc=poll();if(rc) return rc;
    rede_pcm187 r={0};r.version=PCM187_ABI;r.op=PCM189_MIX_WRITE;r.buffer=(uint32_t)(uintptr_t)w->lpData;r.frames=w->dwBufferLength/4;
    if(RedePcmCall(&r)) return MMSYSERR_ERROR;
    if(r.accepted!=r.frames) return WAVERR_STILLPLAYING;
    w->dwFlags=(w->dwFlags&~WHDR_DONE)|WHDR_INQUEUE;pending=w;return 0;
}
uint32_t MM_CALL waveOutUnprepareHeader(HWAVEOUT h,WAVEHDR *w,uint32_t size)
{
    if(!valid(h)) return MMSYSERR_INVALHANDLE;
    if(!w||size!=sizeof(*w)) return MMSYSERR_INVALPARAM;
    uint32_t rc=poll();if(rc&&pending==w) return rc;
    w->dwFlags&=~WHDR_PREPARED;return 0;
}
uint32_t MM_CALL waveOutReset(HWAVEOUT h)
{
    if(!valid(h)) return MMSYSERR_INVALHANDLE;
    rede_pcm187 r;if(request(PCM189_CLOSE,0,&r)) return MMSYSERR_ERROR;
    if(pending) { pending->dwFlags=(pending->dwFlags&~WHDR_INQUEUE)|WHDR_DONE;pending=0; }return 0;
}
uint32_t MM_CALL waveOutClose(HWAVEOUT h)
{
    if(!valid(h)) return MMSYSERR_INVALHANDLE;
    uint32_t rc=poll();if(rc) return rc;
    rede_pcm187 r;if(request(PCM189_CLOSE,0,&r)) return MMSYSERR_ERROR;
    opened=0;return 0;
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
