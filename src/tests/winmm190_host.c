#include <assert.h>
#include <stdio.h>
#include "../userland/winmm/winmm.c"
static unsigned queued,submitted,events,done_count;
static WAVEHDR *done_headers[8];
uint32_t RedePcmCall(rede_pcm187 *r){r->backend=1;if(r->op==PCM189_MIX_WRITE){r->accepted=queued+r->frames<=960?r->frames:0;queued+=r->accepted;submitted+=r->accepted;}if(r->op==PCM189_PENDING)r->accepted=queued;if(r->op==PCM189_CLOSE)queued=0;return 0;}
static void MM_CALL cb(HWAVEOUT h,uint32_t m,uintptr_t c,uintptr_t w,uintptr_t unused){(void)h;(void)unused;assert(c==123);if(m==WOM_OPEN)events|=1;if(m==WOM_CLOSE)events|=2;if(m==WOM_DONE){assert(((WAVEHDR *)w)->dwFlags&WHDR_DONE);done_headers[done_count++]=(WAVEHDR *)w;}}
int main(void){HWAVEOUT h;WAVEFORMATEX f={1,2,48000,192000,4,16,0};assert(!waveOutOpen(&h,WAVE_MAPPER,&f,(uintptr_t)cb,123,CALLBACK_FUNCTION)&&events==1);
    static char data[4800];WAVEHDR headers[9]={0};for(unsigned i=0;i<9;i++){headers[i].lpData=data;headers[i].dwBufferLength=sizeof data;assert(!waveOutPrepareHeader(h,&headers[i],sizeof headers[i]));if(i<8)assert(!waveOutWrite(h,&headers[i],sizeof headers[i]));else assert(waveOutWrite(h,&headers[i],sizeof headers[i])==WAVERR_STILLPLAYING);}assert(queued==960&&!done_count);for(unsigned i=0;i<30&&done_count<8;i++){queued=0;assert(!waveOutPoll(h));}assert(done_count==8&&submitted==8*1200);for(unsigned i=0;i<8;i++)assert(done_headers[i]==&headers[i]);assert(!waveOutClose(h)&&events==3);puts("WinMM 8 queued buffers, long chunks and FIFO callbacks OK");return 0;}
