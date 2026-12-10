/* Exercise production mixer and Paula sample engine, then real mocked AC97. */
#define main legacy_audio_main
#include "pcm187_host.c"
#undef main
#include <stdio.h>
int main(void)
{
    assert(!legacy_audio_main());
    mix189_state m={0};m.volume=100;
    int16_t a[960],b[960],out[960];
    for(unsigned i=0;i<960;i++) { a[i]=25000;b[i]=15000; }
    assert(mix189_write(&m,100,a,480)==480);
    assert(mix189_write(&m,200,b,480)==480);
    assert(mix189_render(&m,out,480)&&out[0]==32767&&out[959]==32767);
    assert(!mix189_pending(&m,100)&&!mix189_pending(&m,200));
    m.volume=50;
    assert(mix189_write(&m,100,a,480)==480&&mix189_write(&m,200,b,240)==240);
    assert(mix189_render(&m,out,480)&&out[0]==20000&&out[479]==20000&&out[480]==12500);
    mix189_close(&m,100);assert(!mix189_find(&m,100,0));
    paula189_state p={0};
    for(unsigned i=0;i<960;i++) a[i]=16384;
    assert(!paula189_set(&p,0,a,1,124,64,1));
    assert(paula189_render(&p,out,480)&&out[0]==8192&&out[1]==0);
    assert(!paula189_set(&p,1,a,1,200,32,1));
    assert(!paula189_set(&p,2,a,1,300,16,1));
    assert(!paula189_set(&p,3,a,1,400,8,1));
    assert(paula189_render(&p,out,480)&&out[0]==9216&&out[1]==6144);
    assert(paula189_set(&p,4,a,1,124,64,1));
    assert(paula189_set(&p,0,a,1,0,64,1));
    assert(paula189_set(&p,0,a,1,124,65,1));
    assert(!paula189_set(&p,0,a,2,124,64,0));
    assert(paula189_render(&p,out,480)&&!p.ch[0].length);
    clean();present=1;
    rede_pcm187 r={PCM187_ABI,PCM189_MIX_WRITE,0,480,0,0,100,0};
    assert(!pcm187_call(&r,a)&&r.accepted==480);
    r.queued=200;assert(!pcm187_call(&r,b)&&r.accepted==480);
    pcm188_tick();assert(outstanding==1&&samples187[0][0]==31384&&!running);
    r.op=PCM189_VOLUME;r.frames=50;assert(!pcm187_call(&r,0)&&r.accepted==50);
    r.op=PCM189_MIX_WRITE;r.queued=100;r.frames=480;assert(!pcm187_call(&r,a)&&r.accepted==480);
    pcm188_tick();assert(outstanding==2&&running&&samples187[1][0]==8192);
    r.op=PCM189_PENDING;r.queued=100;assert(!pcm187_call(&r,0)&&!r.accepted);
    r.op=PCM189_CLOSE;r.queued=100;assert(!pcm187_call(&r,0)&&!mix189_find(&mixer189,100,0));
    puts("Mixer / Paula / AC97 integration OK");return 0;
}
