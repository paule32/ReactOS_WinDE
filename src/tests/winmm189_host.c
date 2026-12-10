#include <assert.h>
#include "../userland/winmm/winmm.c"
static unsigned count,volume=100;
uint32_t RedePcmCall(rede_pcm187 *r)
{
    r->backend=1;
    if(r->op==PCM189_MIX_WRITE) { count+=r->frames;r->accepted=r->frames; }
    if(r->op==PCM189_PENDING) r->accepted=count;
    if(r->op==PCM189_CLOSE) count=0;
    if(r->op==PCM189_VOLUME) { if(r->frames!=UINT32_MAX)volume=r->frames;r->accepted=volume; }
    return 0;
}
int main(void)
{
    HWAVEOUT h=0;WAVEFORMATEX f={1,2,48000,192000,4,16,0};
    assert(waveOutGetNumDevs()==1);
    assert(!waveOutOpen(0,WAVE_MAPPER,&f,0,0,WAVE_FORMAT_QUERY));
    assert(!waveOutOpen(&h,WAVE_MAPPER,&f,0,0,0));
    assert(waveOutOpen(&h,0,&f,0,0,0)==MMSYSERR_ALLOCATED);
    char data[1920]={0};WAVEHDR w={0};w.lpData=data;w.dwBufferLength=sizeof data;
    assert(waveOutWrite(h,&w,sizeof w)==WAVERR_UNPREPARED);
    assert(!waveOutPrepareHeader(h,&w,sizeof w));
    assert(!waveOutWrite(h,&w,sizeof w)&&count==480&&(w.dwFlags&WHDR_INQUEUE));
    assert(waveOutClose(h)==WAVERR_STILLPLAYING);
    assert(waveOutUnprepareHeader(h,&w,sizeof w)==WAVERR_STILLPLAYING);
    count=0;assert(!waveOutUnprepareHeader(h,&w,sizeof w)&&(w.dwFlags&WHDR_DONE));
    assert(!waveOutSetVolume(h,0)&&!volume);uint32_t v=1;assert(!waveOutGetVolume(h,&v)&&!v);
    assert(!waveOutClose(h));return 0;
}
