/* Exact phase checks, not just comparison between unrelated time windows. */
#include "c64186_host.c"
#include <assert.h>
int main(void)
{
    memset(sid,0,sizeof sid);memset(sid_phase,0,sizeof sid_phase);
    memset(sid_env,0,sizeof sid_env);memset(sid_state,0,sizeof sid_state);
    sid_model189=8580;sid_filter_reset187();
    sid_env[0]=SID_MAX_ENV;sid_state[0]=2;sid[6]=0xf0;sid[24]=15;
    sid_phase[0]=0x200000;sid_phase[2]=0x800000;
    sid[4]=0x11;sid_render();int normal=sid_pcm[0];
    sid[4]=0x15;sid_render();int ring=sid_pcm[0];
    assert(normal<0&&ring>0);
    sid_phase[0]=0x123456;sid_phase[2]=0x7ffff0;sid[14]=32;sid[4]=0x11;
    sid_render();assert(sid_phase[0]==0x123456);
    sid_phase[2]=0x7ffff0;sid[4]=0x13;sid_render();assert(sid_phase[0]==0);
    sid_model189=6581;sid_filter_coeff187(1024,8);double a=sid_a2;
    sid_model189=8580;sid_filter_coeff187(1024,8);assert(a!=sid_a2);
    return 0;
}
