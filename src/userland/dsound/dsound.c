#include "dsound.h"
#include "../shell32/heap.h"
#include "../shell32/pcm.h"
/* One device and one secondary buffer per address space (same owner as
 * WinMM; concurrent WinMM+DirectSound use in one process is unsupported). */
static IDirectSound device;
static IDirectSoundBuffer buffer;
static unsigned refs,brefs,bytes,flags,pos,playing,looping,locked;
static unsigned submitted_bytes;
static void *lock_a,*lock_b;
static uint32_t lock_na,lock_nb;
static int32_t vol,pan;
static int16_t *pcm;
static int16_t scratch[PCM187_FRAMES*2];
static WAVEFORMATEX format;
static int dv(IDirectSound *d){return d==&device&&refs;}
static int bv(IDirectSoundBuffer *b){return b==&buffer&&brefs;}
static int fmt(const WAVEFORMATEX *f){return f&&f->wFormatTag==1&&f->nChannels==2&&f->nSamplesPerSec==48000&&f->nAvgBytesPerSec==192000&&f->nBlockAlign==4&&f->wBitsPerSample==16;}
static int query(unsigned op,unsigned n,rede_pcm187 *r){*r=(rede_pcm187){0};r->version=PCM187_ABI;r->op=op;r->frames=n;return !RedePcmCall(r);}
static int guid_eq(const DSGUID *g,const DSGUID *want){if(!g)return 0;for(unsigned i=0;i<sizeof(*g);i++)if(((const uint8_t *)g)[i]!=((const uint8_t *)want)[i])return 0;return 1;}
static const DSGUID iid_unknown={0,0,0,{0xc0,0,0,0,0,0,0,0x46}},iid_ds={0x279afa83u,0x4981,0x11ce,{0xa5,0x21,0,0x20,0xaf,0xb,0xe5,0x60}},iid_buf={0x279afa85u,0x4981,0x11ce,{0xa5,0x21,0,0,0xaf,0xb,0xe5,0x60}};
static uint32_t DS_CALL dadd(IDirectSound *d){return dv(d)?++refs:0;}
static uint32_t DS_CALL drel(IDirectSound *d){return dv(d)?--refs:0;}
static DSRESULT DS_CALL dqi(IDirectSound *d,const DSGUID *g,void **o){if(!dv(d)||!o)return DSERR_INVALIDPARAM;*o=0;if(!guid_eq(g,&iid_unknown)&&!guid_eq(g,&iid_ds))return (DSRESULT)0x80004002u;*o=d;dadd(d);return DS_OK;}
static uint32_t DS_CALL badd(IDirectSoundBuffer *b){return bv(b)?++brefs:0;}
static DSRESULT DS_CALL bstop(IDirectSoundBuffer *b){if(!bv(b))return DSERR_INVALIDPARAM;rede_pcm187 r;if(!query(PCM189_CLOSE,0,&r))return DSERR_GENERIC;playing=looping=0;submitted_bytes=0;return DS_OK;}
static uint32_t DS_CALL brel(IDirectSoundBuffer *b){if(!bv(b))return 0;if(brefs==1){(void)bstop(b);HeapFree(GetProcessHeap(),0,pcm);pcm=0;locked=0;}return --brefs;}
static DSRESULT DS_CALL bqi(IDirectSoundBuffer *b,const DSGUID *g,void **o){if(!bv(b)||!o)return DSERR_INVALIDPARAM;*o=0;if(!guid_eq(g,&iid_unknown)&&!guid_eq(g,&iid_buf))return (DSRESULT)0x80004002u;*o=b;badd(b);return DS_OK;}
static DSRESULT DS_CALL bcaps(IDirectSoundBuffer *b,DSBCAPS *c){if(!bv(b)||!c||c->dwSize!=sizeof(*c))return DSERR_INVALIDPARAM;c->dwFlags=flags;c->dwBufferBytes=bytes;c->dwUnlockTransferRate=0;c->dwPlayCpuOverhead=0;return DS_OK;}
static DSRESULT DS_CALL bformat(IDirectSoundBuffer *b,WAVEFORMATEX *f,uint32_t n,uint32_t *written){if(!bv(b)||(!f&&!written)||(f&&n<sizeof format))return DSERR_INVALIDPARAM;if(f)*f=format;if(written)*written=sizeof format;return DS_OK;}
static DSRESULT DS_CALL bvol(IDirectSoundBuffer *b,int32_t *v){if(!bv(b)||!v)return DSERR_INVALIDPARAM;*v=vol;return DS_OK;}
static DSRESULT DS_CALL bpan(IDirectSoundBuffer *b,int32_t *v){if(!bv(b)||!v)return DSERR_INVALIDPARAM;*v=pan;return DS_OK;}
static DSRESULT DS_CALL bfreq(IDirectSoundBuffer *b,uint32_t *v){if(!bv(b)||!v)return DSERR_INVALIDPARAM;*v=48000;return DS_OK;}
/* Approximate hundredths-of-dB amplitude using 6 dB halving and interpolation. */
static unsigned gain190(unsigned db){if(db>=10000)return 0;unsigned v=65536u>>(db/600u);return v-(v/2u)*(db%600u)/600u;}
DSRESULT DS_CALL DirectSoundPump(IDirectSoundBuffer *b)
{
 if(!bv(b))return DSERR_INVALIDPARAM;
 if(!playing||locked)return DS_OK;
 rede_pcm187 r;if(!query(PCM189_PENDING,0,&r)||!r.backend)return DSERR_GENERIC;
 if(!looping&&pos==bytes){if(!r.accepted){playing=0;pos=0;}return DS_OK;}
 unsigned gl=gain190((unsigned)-vol+(pan>0?(unsigned)pan:0)),gr=gain190((unsigned)-vol+(pan<0?(unsigned)-pan:0));
 for(unsigned k=0;k<4;k++){
  unsigned n=(bytes-pos)/4u;if(n>PCM187_FRAMES)n=PCM187_FRAMES;
  if(!n)break;
  for(unsigned i=0;i<n;i++){scratch[2*i]=(int16_t)((int32_t)pcm[pos/2+2*i]*(int32_t)gl/65536);scratch[2*i+1]=(int16_t)((int32_t)pcm[pos/2+2*i+1]*(int32_t)gr/65536);}
  r=(rede_pcm187){0};r.version=PCM187_ABI;r.op=PCM189_MIX_WRITE;r.frames=n;r.buffer=(uint32_t)(uintptr_t)scratch;
  if(RedePcmCall(&r)||r.accepted>n)return DSERR_GENERIC;
  if(!r.accepted)break;
  pos+=4*r.accepted;submitted_bytes+=4*r.accepted;
  if(pos==bytes){if(!looping)break;pos=0;}
 }
 return DS_OK;
}
static DSRESULT DS_CALL bposition(IDirectSoundBuffer *b,uint32_t *p,uint32_t *w){if(!bv(b))return DSERR_INVALIDPARAM;DSRESULT rc=DirectSoundPump(b);if(rc)return rc;rede_pcm187 r;if(!query(PCM189_PENDING,0,&r))return DSERR_GENERIC;unsigned pending=r.accepted*4u;if(p)*p=(pos+bytes-pending%bytes)%bytes;if(w)*w=pos%bytes;return DS_OK;}
static DSRESULT DS_CALL bstatus(IDirectSoundBuffer *b,uint32_t *v){if(!bv(b)||!v)return DSERR_INVALIDPARAM;DSRESULT rc=DirectSoundPump(b);if(rc)return rc;*v=playing?(DSBSTATUS_PLAYING|(looping?DSBSTATUS_LOOPING:0)):0;return DS_OK;}
static DSRESULT DS_CALL binit(IDirectSoundBuffer *b,IDirectSound *d,const DSBUFFERDESC *c){(void)b;(void)d;(void)c;return DSERR_INVALIDCALL;}
static DSRESULT DS_CALL block(IDirectSoundBuffer *b,uint32_t at,uint32_t n,void **a,uint32_t *na,void **z,uint32_t *nz,uint32_t f){
 if(!bv(b)||!a||!na||!z||!nz||locked||(f&~DSBLOCK_ENTIREBUFFER))return DSERR_INVALIDPARAM;
 if(f&DSBLOCK_ENTIREBUFFER){at=0;n=bytes;}if(at>=bytes||!n||n>bytes||(at&3)||(n&3))return DSERR_INVALIDPARAM;
 *a=lock_a=(uint8_t *)pcm+at;*na=lock_na=n>bytes-at?bytes-at:n;*nz=lock_nb=n-lock_na;*z=lock_b=lock_nb?pcm:0;locked=1;return DS_OK;
}
static DSRESULT DS_CALL bunlock(IDirectSoundBuffer *b,void *a,uint32_t na,void *z,uint32_t nz){if(!bv(b)||!locked||a!=lock_a||na!=lock_na||z!=lock_b||nz!=lock_nb)return DSERR_INVALIDPARAM;locked=0;return DS_OK;}
static DSRESULT DS_CALL bplay(IDirectSoundBuffer *b,uint32_t reserved,uint32_t priority,uint32_t f){if(!bv(b)||reserved||priority||(f&~DSBPLAY_LOOPING)||locked)return DSERR_INVALIDPARAM;if(!playing&&pos==bytes)pos=0;playing=1;looping=!!(f&DSBPLAY_LOOPING);return DirectSoundPump(b);}
static DSRESULT DS_CALL bseek(IDirectSoundBuffer *b,uint32_t p){if(!bv(b)||p>=bytes||(p&3))return DSERR_INVALIDPARAM;if(playing)return DSERR_INVALIDCALL;pos=p;return DS_OK;}
static DSRESULT DS_CALL bsetfmt(IDirectSoundBuffer *b,const WAVEFORMATEX *f){(void)b;(void)f;return DSERR_UNSUPPORTED;}
static DSRESULT DS_CALL bsetvol(IDirectSoundBuffer *b,int32_t v){if(!bv(b)||v< -10000||v>0)return DSERR_INVALIDPARAM;if(!(flags&DSBCAPS_CTRLVOLUME))return DSERR_INVALIDCALL;vol=v;return DS_OK;}
static DSRESULT DS_CALL bsetpan(IDirectSoundBuffer *b,int32_t v){if(!bv(b)||v< -10000||v>10000)return DSERR_INVALIDPARAM;if(!(flags&DSBCAPS_CTRLPAN))return DSERR_INVALIDCALL;pan=v;return DS_OK;}
static DSRESULT DS_CALL bsetfreq(IDirectSoundBuffer *b,uint32_t f){return bv(b)&&(f==48000||f==0)?DS_OK:DSERR_UNSUPPORTED;}
static DSRESULT DS_CALL brestore(IDirectSoundBuffer *b){return bv(b)?DS_OK:DSERR_INVALIDPARAM;}
static const dsb190_vtbl buffer_v={bqi,badd,brel,bcaps,bposition,bformat,bvol,bpan,bfreq,bstatus,binit,block,bplay,bseek,bsetfmt,bsetvol,bsetpan,bsetfreq,bstop,bunlock,brestore};
static DSRESULT DS_CALL dcreate(IDirectSound *d,const DSBUFFERDESC *c,IDirectSoundBuffer **b,void *outer){
 if(!dv(d)||!b||!c||outer||c->dwSize<20u||c->dwReserved||!fmt(c->lpwfxFormat)||!c->dwBufferBytes||c->dwBufferBytes>1024u*1024u||(c->dwBufferBytes&3)||c->dwFlags&~(DSBCAPS_CTRLVOLUME|DSBCAPS_CTRLPAN|0x10000u|0x8000u))return DSERR_INVALIDPARAM;
 *b=0;if(brefs)return DSERR_ALLOCATED;pcm=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,c->dwBufferBytes);if(!pcm)return DSERR_OUTOFMEMORY;
 buffer.lpVtbl=&buffer_v;bytes=c->dwBufferBytes;flags=c->dwFlags;format=*c->lpwfxFormat;brefs=1;pos=playing=looping=locked=submitted_bytes=0;vol=pan=0;*b=&buffer;return DS_OK;
}
static DSRESULT DS_CALL dcaps(IDirectSound *d,void *c){(void)d;(void)c;return DSERR_UNSUPPORTED;}
static DSRESULT DS_CALL ddup(IDirectSound *d,IDirectSoundBuffer *a,IDirectSoundBuffer **b){(void)d;(void)a;(void)b;return DSERR_UNSUPPORTED;}
static DSRESULT DS_CALL dlevel(IDirectSound *d,void *win,uint32_t level){(void)win;return dv(d)&&level==1?DS_OK:DSERR_UNSUPPORTED;}
static DSRESULT DS_CALL dcompact(IDirectSound *d){return dv(d)?DS_OK:DSERR_INVALIDPARAM;}
static DSRESULT DS_CALL dgetsp(IDirectSound *d,uint32_t *v){if(!dv(d)||!v)return DSERR_INVALIDPARAM;*v=4;return DS_OK;}
static DSRESULT DS_CALL dsetsp(IDirectSound *d,uint32_t v){return dv(d)&&v==4?DS_OK:DSERR_UNSUPPORTED;}
static DSRESULT DS_CALL dinit(IDirectSound *d,const DSGUID *g){(void)d;(void)g;return DSERR_INVALIDCALL;}
static const ds190_vtbl device_v={dqi,dadd,drel,dcreate,dcaps,ddup,dlevel,dcompact,dgetsp,dsetsp,dinit};
DSRESULT DS_CALL DirectSoundCreate(const DSGUID *g,IDirectSound **d,void *outer){
 if(!d||g||outer)return DSERR_INVALIDPARAM;
 *d=0;if(refs||brefs)return DSERR_ALLOCATED;rede_pcm187 r;if(!query(PCM187_QUERY,0,&r)||!r.backend)return DSERR_GENERIC;
 device.lpVtbl=&device_v;refs=1;*d=&device;return DS_OK;
}
