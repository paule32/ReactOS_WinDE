/* Mixer controls and the AC97 capture state machine with fake port I/O. */
#define main old_audio_main
#include "pcm187_host.c"
#undef main
#include <stdio.h>
int main(void){
    assert(!old_audio_main());clean();present=1;
    int16_t data[960],out[960];for(unsigned i=0;i<960;i++)data[i]=12000;
    rede_pcm187 q={PCM187_ABI,PCM190_STREAM_CTL,0,50u|(100u<<8),0,0,0x1234,0};
    assert(!pcm187_call(&q,0)&&q.accepted==(50u|(100u<<8)));
    q.op=PCM189_MIX_WRITE;q.frames=480;q.queued=0x1234;assert(!pcm187_call(&q,data)&&q.accepted==480);
    assert(mix189_render(&mixer189,out,480)&&out[0]==6000&&out[1]==12000);
    q.op=PCM190_MASTER_CTL;q.frames=PCM190_MUTE|0x6464;assert(!pcm187_call(&q,0));q.op=PCM189_MIX_WRITE;q.frames=480;q.queued=0x1234;assert(!pcm187_call(&q,data));assert(mix189_render(&mixer189,out,480)&&!out[0]&&!out[1]);
    q.op=PCM190_MASTER_CTL;q.frames=101;assert(pcm187_call(&q,0));
    q.frames=0;assert(!pcm187_call(&q,0)&&q.accepted==0);
    q.op=PCM190_SOURCE_LIST;q.frames=0;assert(!pcm187_call(&q,0));
    q.op=PCM190_CAPTURE_START;q.queued=0x1234;assert(!pcm187_call(&q,0)&&capture_owner==0x1234);
    q.queued=0x4321;assert(pcm187_call(&q,0));
    for(unsigned i=0;i<960;i++)capture_pcm[i]=(int16_t)i;
    capture_sr=SR_DCH;capture_picb=0;
    q.op=PCM190_CAPTURE_READ;q.frames=240;q.queued=0x4321;assert(pcm187_call(&q,out));
    q.queued=0x1234;assert(!pcm187_call(&q,out)&&q.accepted==240&&out[479]==479);
    q.queued=0x1234;assert(!pcm187_call(&q,out)&&q.accepted==240&&out[0]==480&&out[479]==959);
    q.op=PCM190_CAPTURE_STOP;q.queued=0x1234;assert(!pcm187_call(&q,0)&&!capture_owner);
    puts("Stage 190 mixer controls and mocked AC97 capture OK");return 0;
}
