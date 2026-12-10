/* Shared functional SID renderer, Stage 190. */
static uint8_t sid[32];
static unsigned sid_phase[3],sid_env[3];
static unsigned sid_state[3],sid_noise[3],sid_sample_phase,sid_clock_phase;
static int16_t sid_pcm[221];
static unsigned sid_pcm_count, sid_ticks188, sid_peak188;
static const unsigned sid_attack_ms[16]={2,8,16,24,38,56,68,80,100,250,500,800,1000,3000,5000,8000};
static const unsigned sid_decay_ms[16]={6,24,48,72,114,168,204,240,300,750,1500,2400,3000,9000,15000,24000};
#define SID_MAX_ENV (255u<<16)
#ifdef SID190_FIXED
#include "sid_filter190_fixed.inc"
#else
#include "sid_filter187.inc"
#endif
/* 22.05 kHz signed mono PCM, linear ADSR and multimode analog filter model. */
static void sid_render(void)
{
    sid_ticks188++;
    sid_peak188=0;
    sid_sample_phase+=22050u;
    sid_pcm_count=sid_sample_phase/100u; sid_sample_phase%=100u;
    unsigned rate[3][3];
    sid_filter_coeff187((sid[21]&7u)|((unsigned)sid[22]<<3),sid[23]>>4);
    for(unsigned i=0;i<3;i++)
    {
        unsigned b=i*7;
        rate[i][0]=SID_MAX_ENV/(sid_decay_ms[sid[b+6]&15]*22050u/1000u);
        rate[i][1]=SID_MAX_ENV/(sid_attack_ms[sid[b+5]>>4]*22050u/1000u);
        rate[i][2]=SID_MAX_ENV/(sid_decay_ms[sid[b+5]&15]*22050u/1000u);
    }
    for(unsigned sample=0;sample<sid_pcm_count;sample++)
    {
        sid_clock_phase+=985248u;
        unsigned cycles=sid_clock_phase/22050u; sid_clock_phase%=22050u;
        /* Advance in SID clock cycles, detecting simultaneous MSB edges before
         * hard sync. Source order: voice 3->1, 1->2, 2->3. */
        unsigned frequency[3], control[3];
        for(unsigned i=0;i<3;i++) {
            unsigned b=i*7; frequency[i]=sid[b]|((unsigned)sid[b+1]<<8); control[i]=sid[b+4];
        }
        for(unsigned c=0;c<cycles;c++) {
            unsigned rise[3],sync[3];
            for(unsigned i=0;i<3;i++) {
                unsigned old=sid_phase[i];
                if(control[i]&8) { sid_phase[i]=0; sid_noise[i]=0x7ffff8u; }
                else sid_phase[i]=(old+frequency[i])&0xffffffu;
                rise[i]=!(old&0x800000u)&&(sid_phase[i]&0x800000u);
                if(!(old&0x80000u)&&(sid_phase[i]&0x80000u))
                    sid_noise[i]=((sid_noise[i]<<1)|(((sid_noise[i]>>22)^(sid_noise[i]>>17))&1u))&0x7fffffu;
            }
            for(unsigned i=0;i<3;i++) sync[i]=(control[i]&2)&&rise[(i+2)%3];
            for(unsigned i=0;i<3;i++) if(sync[i]&&!sync[(i+2)%3]) sid_phase[i]=0;
        }
        int direct=0, filtered=0;
        for(unsigned i=0;i<3;i++)
        {
            unsigned b=i*7,ctrl=sid[b+4];
            unsigned sustain=(sid[b+6]>>4)*17u<<16;
            unsigned step=rate[i][sid_state[i]]; if(!step) step=1;
            if(sid_state[i]==1)
            {
                if(step>=SID_MAX_ENV-sid_env[i]) { sid_env[i]=SID_MAX_ENV; sid_state[i]=2; }
                else sid_env[i]+=step;
            }
            else if(sid_state[i]==2)
            {
                if(sid_env[i]>sustain) sid_env[i]-=step>sid_env[i]-sustain?sid_env[i]-sustain:step;
            }
            else if(sid_env[i]) sid_env[i]-=step>sid_env[i]?sid_env[i]:step;
            if(!(ctrl&0xf0)||!sid_env[i]||(ctrl&8)) continue;
            unsigned phase=sid_phase[i]>>12,wave=4095;
            if(ctrl&16) {
                unsigned tri=phase;
                if((ctrl&4)&&(sid_phase[(i+2)%3]&0x800000u)) tri^=2048u;
                wave&=(tri&2048u)?(4095u-tri)*2u:tri*2u;
            }
            if(ctrl&32) wave&=phase;
            if(ctrl&64) wave&=phase>=(sid[b+2]|((unsigned)(sid[b+3]&15)<<8))?4095u:0;
            if(ctrl&128) wave&=(sid_noise[i]>>11)&4095u;
            int voice=((int)wave-2048)*(int)(sid_env[i]>>16)/255;
            if(sid[23]&(1u<<i)) filtered+=voice;
            else if(i!=2||!(sid[24]&128u)) direct+=voice;
        }
        sid_pcm[sample]=sid_filter_mix187(direct,filtered,sid[24]);
        int value=sid_pcm[sample];
        unsigned magnitude=(unsigned)(value<0?-value:value);
        if(magnitude>sid_peak188) sid_peak188=magnitude;
    }
}

