/* The actual AUDIOTST RIFF parser, resampler and WinMM bridge; mock file reads. */
#define AUDIO189_HOST 1
#include "../userland/netapps/audiotst.c"
#include "../userland/winmm/winmm.c"
#include <assert.h>
#include <string.h>
static unsigned char wav[] = {
    'R','I','F','F', 40,0,0,0, 'W','A','V','E',
    'f','m','t',' ', 16,0,0,0, 1,0,1,0, 0x40,0x1f,0,0, 0x40,0x1f,0,0, 1,0,8,0,
    'd','a','t','a', 4,0,0,0, 0,128,255,64
};
static unsigned written,queued;
int audio189_host_read(unsigned off,void *dst,unsigned n)
{
    if(off>sizeof wav||n>sizeof wav-off)return 0;
    memcpy(dst,wav+off,n);return 1;
}
uint32_t RedeFsCall(rede_request54 *r) { r->size=sizeof wav;return r->op==R54_OPEN?0:1; }
uint32_t RedeCdStat(rede_cd56 *r) { r->size=sizeof wav;r->attr=0;return 0; }
uint32_t RedePcmCall(rede_pcm187 *r)
{
    r->backend=1;
    if(r->op==PCM189_MIX_WRITE) { written+=r->frames;queued+=r->frames;r->accepted=r->frames; }
    if(r->op==PCM189_PENDING)r->accepted=queued;
    if(r->op==PCM189_CLOSE)queued=0;
    return 0;
}
int main(void)
{
    assert(openfile("TONE.WAV")&&rate==8000&&channels==1&&bits==8&&total_frames==4);
    int16_t l,r;assert(sample(0,&l,&r)&&l==-32768&&r==-32768);
    assert(sample(2,&l,&r)&&l==32512&&r==32512);
    rede_app70 req={0};req.op=APP70_START;strcpy(req.input,"/PLAY TONE.WAV");
    assert(!app_entry(&req)&&req.status==APP70_RUNNING&&written==24);
    for(unsigned i=0;i<24;i++) { int expected=i<6?-32768:i<12?0:i<18?32512:-16384;assert(block[2*i]==expected&&block[2*i+1]==expected); }
    queued=0;req.op=APP70_STEP;assert(!app_entry(&req)&&req.status==APP70_DONE);
    wav[40]=255;assert(!openfile("TONE.WAV"));wav[40]=4;
    wav[20]=3;assert(!openfile("TONE.WAV"));wav[20]=1;
    assert(openfile("D:/DBASE/TONE.WAV"));return 0;
}
