/* AC97 host register model: production queue logic, fake port I/O only. */
#define PCM187_HOST 1
#include "../drivers/audio/pcm187.c"
#include <assert.h>
#include <string.h>
#define MIX 0xc000u
#define BM 0xc100u
static unsigned addr, command, sr, civ, lvi, cr, bdbar, present, run_count, fail_reset;
static unsigned capture_sr,capture_picb,capture_cr;
static unsigned output_count, bad, mixer_master, mixer_pcm, picb;
unsigned pcm187_host_in(unsigned p,unsigned n)
{
    (void)n;
    if(p==0xcfc)
    {
        if((addr&0xffffff00u)!=0x80002800u||!present) return 0xffffffffu;
        switch(addr&255u)
        {
        case 0: return 0x24158086u;
        case 4: return command;
        case 16: return MIX|1u;
        case 20: return BM|1u;
        }
    }
    if(p==MIX+2) return mixer_master;
    if(p==MIX+0x18) return mixer_pcm;
    if(p==BM+0x30) return 0x100;
    if(p==BM+6)return capture_sr;
    if(p==BM+8)return capture_picb;
    if(p==BM+11)return capture_cr;
    if(p==BM+PO+8) return picb;
    if(p==BM+PO+5) return lvi;
    if(p==BM+PO+6) return sr;
    if(p==BM+PO+4) return civ;
    if(p==BM+PO+11) return cr;
    return 0;
}
void pcm187_host_out(unsigned p,unsigned n,unsigned v)
{
    if(p==0xcf8) { addr=v; return; }
    if(p==0xcfc&&n==2) { command=v; return; }
    output_count++;
    if(p==BM+11) {capture_cr=v==CR_RESET?0:v;if(v==CR_RUN){capture_sr=0;capture_picb=960;}}
    else if(p==BM+6) capture_sr&=~(v&0x1cu);
    else if(p==BM||p==BM+5) {}
    else if(p==BM+PO+11)
    {
        if(v==CR_RESET) { cr=fail_reset?CR_RESET:0; sr=SR_DCH; civ=lvi=0; }
        else if(v==CR_RUN) { cr=v; sr=0; run_count++; }
        else if(v==0) cr=0;
        else bad++;
    }
    else if(p==BM+PO) bdbar=v;
    else if(p==BM+PO+5) lvi=v;
    else if(p==BM+PO+6) sr&=~(v&0x1cu);
    else if(p==MIX+0x2a) { mixer_master=mixer_pcm=0x8000; }
    else if(p==MIX+2) mixer_master=v;
    else if(p==MIX+0x18) mixer_pcm=v;
    else if(!(p>=MIX&&p<MIX+256)&&p!=BM+0x2c) bad++;
}
static void clean(void)
{
    ready=probed=io=codec=next=outstanding=head=errors=running=0;
    sid_phase187=sid_frames187=0; addr=command=sr=civ=lvi=cr=bdbar=0;
    present=run_count=fail_reset=output_count=bad=0;
    capture_sr=capture_picb=capture_cr=0;
    mixer_master=mixer_pcm=picb=0;
    submitted188=completed188=peak188=nonzero188=stalled188=0;
    watchdog188=last_civ188=last_picb188=0;
    test_left188=test_active188=test_phase188=test_age188=0;
}
int main(void)
{
    clean(); rede_pcm187 r={PCM187_ABI,PCM187_QUERY,0,0,0,0,0,0};
    assert(!pcm187_call(&r,0)&&!r.backend&&!output_count);
    clean();present=1;
    assert(!pcm187_call(&r,0)&&r.backend==PCM187_AC97&&(command&5)==5);
    assert(bdbar==(uint32_t)(uintptr_t)bdl&&!bad);
    int16_t input[960]; for(unsigned i=0;i<960;i++) input[i]=(int16_t)(i-480);
    r.op=PCM187_WRITE;r.frames=481;assert(pcm187_call(&r,input));
    r.frames=480;assert(pcm187_call(&r,0));
    for(unsigned i=0;i<7;i++)
    {
        input[0]=(int16_t)i;
        assert(!pcm187_call(&r,input)&&r.accepted==480&&r.queued==i+1);
        assert(bdl[i].samples==960&&bdl[i].address==(uint32_t)(uintptr_t)samples187[i]);
        assert(samples187[i][0]==(int16_t)i&&lvi==i);
    }
    input[0]=99; assert(!pcm187_call(&r,input)&&!r.accepted&&samples187[0][0]==0);
    assert(run_count==1);
    for(unsigned i=1;i<=70;i++)
    {
        civ=i&31u; sr=0; pcm187_poll();
        assert(outstanding==6);
        assert(!pcm187_call(&r,input)&&r.accepted==480&&outstanding==7);
        assert(lvi==((i+6)&31u));
    }
    sr=SR_DCH;pcm187_poll();assert(!running&&!outstanding&&!next);
    assert(!pcm187_call(&r,input)&&r.accepted==480&&lvi==0&&run_count==2);
    sr=SR_FIFOE;pcm187_poll();assert(errors==1&&!outstanding);
    clean();present=1;int16_t mono[22050];for(unsigned i=0;i<22050;i++) mono[i]=1234;
    for(unsigned n=0;n<100;n++)
    {
        unsigned start=n*22050u/100u,end=(n+1)*22050u/100u;
        pcm187_sid(mono+start,end-start);
        if(running&&outstanding>2) { civ=(head+1)&31u;pcm187_poll(); }
    }
    assert(!sid_phase187&&!sid_frames187&&run_count==1&&!errors);
    assert(samples187[(next+31)%PCM187_SLOTS][0]==1234);
    assert(samples187[(next+31)%PCM187_SLOTS][1]==1234);
    sr=SR_FIFOE;fail_reset=1;pcm187_poll();assert(!ready&&errors==1);
    return 0;
}
