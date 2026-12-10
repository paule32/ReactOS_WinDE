#include <stdint.h>
#include <math.h>
#include <assert.h>
#include "../native/retro/sid_filter187.inc"
static double energy(unsigned cutoff,unsigned resonance,unsigned mode,double freq)
{
    sid_filter_reset187();sid_filter_coeff187(cutoff,resonance);
    double sum=0;
    for(int i=0;i<22050;i++)
    {
        double in=sin(6.283185307179586*freq*i/22050.0)*1000.0;
        double out=sid_filter_sample187(in,mode);
        assert(isfinite(out));if(i>=1000) sum+=out*out;
    }
    return sum/21050.0;
}
int main(void)
{
    /* ~500 Hz cutoff. LP rejects high frequencies, HP rejects low, BP
     * peaks near cutoff, combined LP+HP produces a notch. */
    unsigned fc=102;
    assert(energy(fc,0,16,100)>30*energy(fc,0,16,4000));
    assert(energy(fc,0,64,4000)>30*energy(fc,0,64,100));
    assert(energy(fc,12,32,500)>10*energy(fc,12,32,50));
    assert(energy(fc,12,32,500)>10*energy(fc,12,32,4000));
    assert(energy(fc,12,80,500)<energy(fc,12,80,100)/10);
    assert(energy(fc,15,32,500)>energy(fc,0,32,500)*4);
    for(unsigned c=0;c<=2047;c+=2047) for(unsigned r=0;r<=15;r+=15)
        assert(energy(c,r,112,4000)<1e9);
    sid_filter_reset187();sid_filter_coeff187(fc,0);
    assert(sid_filter_mix187(1000,0,15)==3750);
    assert(sid_filter_mix187(100000,0,15)==32767);
    assert(sid_filter_mix187(-100000,0,15)==-32768);
    return 0;
}
