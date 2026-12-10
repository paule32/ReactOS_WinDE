/* Exercise the production diagnostic source and watchdog, using the existing
 * AC97 fake port model. This does not claim to emulate an actual sound card. */
#define main legacy_pcm187_main
#include "pcm187_host.c"
#undef main
int main(void)
{
    assert(!legacy_pcm187_main());
    clean(); present=1;
    assert(pcm188_test_start());
    assert(mixer_master==0 && mixer_pcm==0);
    pcm188_info state;
    pcm188_snapshot(&state);
    assert(state.test==1 && state.backend==PCM187_AC97 && state.peak==0);
    int16_t silence[221]={0};
    for(unsigned t=0;t<220&&test_active188;t++)
    {
        /* Complete one DMA descriptor every 10 ms after initial prefill. */
        if(running && outstanding>1) civ=(head+1)&31u;
        else if(running && outstanding==1 && !test_left188)
        { civ=(next+31u)&31u; sr=SR_DCH; picb=0; }
        pcm187_sid(silence,221); /* must not interleave with diagnostic */
        pcm188_tick();
    }
    pcm188_snapshot(&state);
    assert(!state.test && state.submitted==200 && state.completed==200);
    assert(state.nonzero==192000 && state.peak==4000 && state.errors==0);
    assert(!state.queued && !state.stalled);
    /* The independent source must contain both signs and stereo pairs. */
    unsigned positives=0,negatives=0;
    for(unsigned i=0;i<PCM187_FRAMES;i++)
    {
        assert(test_pcm188[i*2]==test_pcm188[i*2+1]);
        positives+=test_pcm188[i*2]>0; negatives+=test_pcm188[i*2]<0;
    }
    assert(positives && negatives);
    /* A stuck controller is detected, reset, and eventually timed out. */
    clean(); present=1; assert(pcm188_test_start());
    for(unsigned i=0;i<810;i++) pcm188_tick();
    pcm188_snapshot(&state);
    assert(state.stalled>0 && state.errors>0 && !state.test);
    return 0;
}
