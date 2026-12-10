/* Functional register model, not cycle-accurate MOS hardware. All addresses
 * are virtual; only the optional mono PC-speaker backend touches host I/O. */
static u8 *c64_ram;
#ifndef REDE_FREESTANDING
static u8 c64_host_ram[65536];
#endif
static u8 vic[64],sid[32];
static struct { u8 r[16],mask,pending; u16 latch[2]; u32 counter[2]; } cia[2];
static u8 c64_matrix[8];
static unsigned c64_raster,c64_cycles,c64_frame_phase;
static unsigned cia_tod[2],cia_alarm[2],cia_latched[2];
static u8 cia_tod_stopped[2],cia_tod_latch[2];
static unsigned sid_phase[3],sid_env[3],sid_divisor;
static unsigned sid_state[3],sid_noise[3],sid_sample_phase,sid_clock_phase;
static int16_t sid_pcm[221];
static unsigned sid_pcm_count, sid_ticks188, sid_peak188;
static const unsigned sid_attack_ms[16]={2,8,16,24,38,56,68,80,100,250,500,800,1000,3000,5000,8000};
static const unsigned sid_decay_ms[16]={6,24,48,72,114,168,204,240,300,750,1500,2400,3000,9000,15000,24000};
#define SID_MAX_ENV (255u<<16)
#include "sid_filter187.inc"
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

static unsigned c64_vic_base(void)
{
    return ((~((cia[1].r[0]&cia[1].r[2])|~cia[1].r[2]))&3u)*16384u;
}
static unsigned c64_video_base(void) { return c64_vic_base()+((vic[24]>>4)&15)*1024u; }
static u8 c64_raw(unsigned a)
{
    a &= 65535u;
    if(a>=1024 && a<2024) return c64_cells[a-1024];
    return c64_ram[a];
}
static void c64_audio(void)
{
    unsigned hz=0;
    if(sid[24]&15) for(unsigned i=0;i<3;i++)
    {
        unsigned b=i*7, f=sid[b]|((unsigned)sid[b+1]<<8);
        if(f && (sid[b+4]&1) && (sid[b+4]&0xf0) && !(sid[b+4]&8))
        { hz=(f*985248ULL)>>24; break; }
    }
    unsigned divisor=hz>=19?1193182u/hz:0;
#ifdef REDE_FREESTANDING
    if(pcm187_available()) divisor=0; /* PCM is preferred, speaker is fallback. */
#endif
    if(divisor==sid_divisor) return;
    sid_divisor=divisor;
#ifdef REDE_FREESTANDING
    u8 port; __asm__ volatile("inb $0x61,%0":"=a"(port));
    if(divisor)
    {
        __asm__ volatile("outb %0,$0x43"::"a"((u8)0xb6));
        __asm__ volatile("outb %0,$0x42"::"a"((u8)divisor));
        __asm__ volatile("outb %0,$0x42"::"a"((u8)(divisor>>8)));
        port|=3;
    }
    else port&=(u8)~3u;
    __asm__ volatile("outb %0,$0x61"::"a"(port));
#endif
}
static void c64_chip_reset(u16 *surface)
{
#ifdef REDE_FREESTANDING
    /* RETRO_SURFACE maps one MiB, of which 960000 bytes hold RGB565. */
    c64_ram=(u8 *)(surface+W*H);
#else
    (void)surface; c64_ram=c64_host_ram;
#endif
    for(unsigned i=0;i<65536;i++) c64_ram[i]=0;
    for(int i=0;i<64;i++) vic[i]=0;
    for(int i=0;i<32;i++) sid[i]=0;
    for(int i=0;i<8;i++) c64_matrix[i]=255;
    for(int i=0;i<3;i++) { sid_phase[i]=sid_env[i]=sid_state[i]=0; sid_noise[i]=0x7ffff8u; }
    sid_sample_phase=sid_clock_phase=sid_pcm_count=0;
    sid_ticks188=sid_peak188=0;
    sid_filter_reset187();
    for(int i=0;i<2;i++)
    {
        for(int j=0;j<16;j++) cia[i].r[j]=0;
        cia[i].r[0]=cia[i].r[1]=255; cia[i].mask=cia[i].pending=0;
        cia_tod[i]=cia_alarm[i]=cia_latched[i]=0; cia_tod_stopped[i]=cia_tod_latch[i]=0;
        for(int j=0;j<2;j++) { cia[i].latch[j]=65535; cia[i].counter[j]=65536; }
    }
    cia[1].r[2]=3; vic[17]=0x1b; vic[22]=0xc8; vic[24]=0x14; vic[32]=14; vic[33]=6;
    c64_raster=c64_cycles=c64_frame_phase=0;
    c64_audio();
}
static u8 c64_bcd(unsigned n) { return (u8)((n/10)*16+n%10); }
static u8 cia_read(unsigned chip,unsigned r)
{
    if(r<=1)
    {
        unsigned port=(cia[chip].r[r]&cia[chip].r[r+2])|(~cia[chip].r[r+2]&255u);
        if(chip==0)
        {
            unsigned other=(cia[0].r[1-r]&cia[0].r[3-r])|(~cia[0].r[3-r]&255u);
            if(r==1) { for(unsigned i=0;i<8;i++) if(!(other&(1u<<i))) port&=c64_matrix[i]; }
            else { for(unsigned i=0;i<8;i++) if((c64_matrix[i]|other)!=255u) port&=~(1u<<i); }
        }
        return (u8)port;
    }
    if(r>=4&&r<=7) return (u8)((cia[chip].counter[(r-4)/2]-1)>>((r&1)*8));
    if(r==13) { u8 v=cia[chip].pending; cia[chip].pending=0; return v|((v&cia[chip].mask)?128:0); }
    if(r>=8&&r<=11)
    {
        if(r==11&&!cia_tod_latch[chip]) { cia_latched[chip]=cia_tod[chip]; cia_tod_latch[chip]=1; }
        unsigned t=cia_tod_latch[chip]?cia_latched[chip]:cia_tod[chip];
        if(r==8) { cia_tod_latch[chip]=0; return (u8)(t/10%10); }
        if(r==9) return c64_bcd(t/100%60);
        if(r==10) return c64_bcd(t/6000%60);
        unsigned h=t/360000%24; return c64_bcd(h%12?h%12:12)|(h>=12?128:0);
    }
    return cia[chip].r[r];
}
static void cia_write(unsigned chip,unsigned r,u8 v)
{
    if(r>=8&&r<=11)
    {
        int alarm=(cia[chip].r[15]&128)!=0;
        unsigned *t=alarm?&cia_alarm[chip]:&cia_tod[chip];
        unsigned n=(v&15)+10*((v>>4)&7);
        if(r==8) { if(n>9) n=9; *t=*t/100*100+n*10; if(!alarm) cia_tod_stopped[chip]=0; }
        else if(r==9) { if(n>59) n=59; *t=*t-(*t/100%60)*100+n*100; }
        else if(r==10) { if(n>59) n=59; *t=*t-(*t/6000%60)*6000+n*6000; }
        else { n=n%12+((v&128)?12:0); *t=*t%360000+n*360000; if(!alarm) cia_tod_stopped[chip]=1; }
        return;
    }
    if(r==13) { if(v&128) cia[chip].mask|=v&31; else cia[chip].mask&=(u8)~v; return; }
    if(r>=4&&r<=7)
    {
        unsigned i=(r-4)/2;
        if(r&1) { cia[chip].latch[i]=(cia[chip].latch[i]&255u)|((u16)v<<8); if(!(cia[chip].r[14+i]&1)) cia[chip].counter[i]=(u32)cia[chip].latch[i]+1; }
        else cia[chip].latch[i]=(cia[chip].latch[i]&65280u)|v;
    }
    if(r>=14) { if(v&16) cia[chip].counter[r-14]=(u32)cia[chip].latch[r-14]+1; v&=(u8)~16; }
    cia[chip].r[r]=v;
    if(chip==1&&(r==0||r==2)) c64_all();
}
static unsigned cia_timer(unsigned chip,unsigned i,unsigned cycles)
{
    unsigned under=0;
    if(!(cia[chip].r[14+i]&1)) return 0;
    if(cycles>=cia[chip].counter[i])
    {
        cycles-=cia[chip].counter[i]; cia[chip].counter[i]=(u32)cia[chip].latch[i]+1;
        cia[chip].pending|=(u8)(1u<<i); under=1;
        if(cia[chip].r[14+i]&8) { cia[chip].r[14+i]&=(u8)~1u; return under; }
        under+=cycles/cia[chip].counter[i]; cycles%=cia[chip].counter[i];
    }
    cia[chip].counter[i]-=cycles;
    return under;
}
static void c64_chip_tick(void)
{
    /* 985248 Hz PAL clock approximated using fractional 100 Hz ticks. */
    c64_cycles+=985248u; unsigned cycles=c64_cycles/100; c64_cycles%=100;
    c64_frame_phase+=cycles; unsigned old=c64_raster;
    c64_raster=(c64_raster+c64_frame_phase/63)%312; c64_frame_phase%=63;
    unsigned compare=vic[18]|((vic[17]&128)?256u:0u);
    if((old<=c64_raster&&compare>old&&compare<=c64_raster)||(old>c64_raster&&(compare>old||compare<=c64_raster))) vic[25]|=1;
    for(unsigned j=0;j<2;j++)
    {
        if(!cia_tod_stopped[j])
        {
            if(++cia_tod[j]>=8640000u) cia_tod[j]=0;
            if(cia_tod[j]%10==0 && cia_tod[j]==cia_alarm[j]) cia[j].pending|=4;
        }
        unsigned under=cia_timer(j,0,(cia[j].r[14]&32)?0:cycles);
        unsigned mode=(cia[j].r[15]>>5)&3;
        (void)cia_timer(j,1,mode==0?cycles:mode==2?under:0);
    }
    sid_render();
#ifdef REDE_FREESTANDING
    if(pcm187_available()) pcm187_sid(sid_pcm,sid_pcm_count);
    c64_audio();
#endif
}
static unsigned c64_mem_read(unsigned a)
{
    if(a>=0xd000 && a<0xd400)
    {
        unsigned r=a&63; if(r>=47) return 255;
        if(r==17) return (vic[r]&127)|(c64_raster>=256?128:0);
        if(r==18) return c64_raster&255;
        if(r==25) return (vic[r]&15)|((vic[r]&vic[26]&15)?128:0);
        if(r==30||r==31) { unsigned v=vic[r]; vic[r]=0; return v; }
        return vic[r];
    }
    if(a>=0xd400&&a<0xd800)
    {
        unsigned r=a&31;
        if(r==27) return sid_phase[2]>>16;
        if(r==28) return sid_env[2]>>16;
        return r==25||r==26?255:sid[r];
    }
    if(a>=0xd800&&a<0xdbe8) return c64_colors[a-0xd800];
    if(a>=0xdc00&&a<0xde00) return cia_read((a>>8)&1,a&15);
    if(a==646) return c64_current_color;
    return c64_raw(a);
}
static void c64_mem_write(unsigned a,u8 v)
{
    if(a>=0xd000&&a<0xd400)
    {
        unsigned r=a&63; if(r>=47) return;
        if(r==25) { vic[r]&=(u8)~(v&15); return; }
        if(r==30||r==31) return;
        vic[r]=v;
        if(r==32) { c64_border=v&15; c64_full=1; }
        else if(r==33) c64_bg=v&15;
        if(r==24) c64_bank=(v&2)?1:0;
        if(r!=18&&r!=26) c64_all();
        return;
    }
    if(a>=0xd400&&a<0xd800)
    {
        unsigned r=a&31;
        if(r==4||r==11||r==18)
        {
            unsigned i=r/7;
            if((v&1)&&!(sid[r]&1)) sid_state[i]=1;
            else if(!(v&1)&&(sid[r]&1)) sid_state[i]=0;
        }
        sid[r]=v; c64_audio(); return;
    }
    if(a>=0xd800&&a<0xdbe8) { c64_colors[a-0xd800]=v&15; c64_dirty[a-0xd800]=1; return; }
    if(a>=0xdc00&&a<0xde00) { cia_write((a>>8)&1,a&15,v); return; }
    if(a==646) { c64_current_color=v&15; return; }
    if(a>=1024&&a<2024) { c64_cells[a-1024]=v; c64_dirty[a-1024]=1; }
    else c64_ram[a]=v;
    unsigned base=c64_video_base();
    if(a>=base&&a<base+1000) c64_dirty[a-base]=1;
    if((vic[17]&32)||base!=1024||vic[21]||((vic[24]&14)!=4&&(vic[24]&14)!=6)) c64_all();
}
/* PC scan codes mapped to the C64 keyboard matrix (row selected via CIA1 PA). */
static void c64_matrix_key(unsigned scan,unsigned flags)
{
    static const u8 keys[8][8]={
        {14,28,77,66,59,61,63,80},{4,17,30,42,44,31,18,5},
        {6,19,32,33,46,34,20,7},{8,21,35,36,48,37,22,9},
        {10,23,38,39,50,24,25,11},{12,26,27,43,52,40,53,13},
        {0,0,0,0,54,0,72,0},{2,0,29,3,57,0,16,1}};
    for(unsigned r=0;r<8;r++) for(unsigned c=0;c<8;c++) if(scan&&keys[r][c]==scan)
    { if(flags&1) c64_matrix[r]|=(u8)(1u<<c); else c64_matrix[r]&=(u8)~(1u<<c); }
}
static unsigned c64_pixel186(unsigned cell,unsigned gx,unsigned gy,unsigned code,unsigned ink,unsigned bg)
{
    unsigned bit=7-gx, x=cell%40*8+gx,y=cell/40*8+gy, base=c64_video_base();
    if(!(vic[17]&16)) return c64_border;
    unsigned color,fg;
    if(vic[17]&32)
    {
        unsigned b=c64_raw(c64_vic_base()+((vic[24]&8)?8192:0)+cell*8+gy), attr=c64_raw(base+cell);
        if(vic[22]&16) { unsigned v=(b>>(6-(gx/2)*2))&3; color=v==0?bg:v==1?attr>>4:v==2?attr&15:ink; fg=v!=0; }
        else { fg=(b>>bit)&1; color=fg?attr>>4:attr&15; }
    }
    else
    {
        if(base!=1024) code=c64_raw(base+cell);
        unsigned cb=(vic[24]&14)*1024u;
        if(vic[17]&64) { unsigned select=code>>6; bg=select?vic[33+select]&15:bg; code&=63; }
        unsigned b=((c64_vic_base()&16384u)==0&&(cb==4096||cb==6144))?c64_rom[(c64_bank*256u+code)*8+gy]:c64_raw(c64_vic_base()+cb+code*8+gy);
        if((vic[22]&16)&&(ink&8)) { unsigned v=(b>>(6-(gx/2)*2))&3; color=v==0?bg:v==1?vic[34]&15:v==2?vic[35]&15:ink&7; fg=v!=0; }
        else { fg=(b>>bit)&1; color=fg?ink:bg; }
    }
    unsigned sprite_mask=0;
    for(int i=7;i>=0;i--) if(vic[21]&(1u<<i))
    {
        int sx=(int)x+24-(int)(vic[i*2]+((vic[16]&(1u<<i))?256:0));
        int sy=(int)y+50-(int)vic[i*2+1];
        if(sx<0||sy<0) continue;
        if(vic[29]&(1u<<i)) sx/=2;
        if(vic[23]&(1u<<i)) sy/=2;
        if(sx>=24||sy>=21) continue;
        unsigned addr=c64_vic_base()+c64_raw(base+1016u+(unsigned)i)*64u+(unsigned)sy*3u+(unsigned)sx/8u;
        unsigned b=c64_raw(addr),v;
        unsigned sprite_color=vic[39+i]&15;
        if(vic[28]&(1u<<i))
        {
            v=(b>>(6-((unsigned)sx%8/2)*2))&3;
            sprite_color=(v==1?vic[37]:v==2?vic[39+i]:vic[38])&15;
        }
        else v=(b>>(7-((unsigned)sx&7)))&1;
        if(!v) continue;
        unsigned mask=1u<<i;
        if(sprite_mask) { vic[30]|=(u8)(sprite_mask|mask); vic[25]|=4; }
        sprite_mask|=mask;
        if(fg) { vic[31]|=(u8)mask; vic[25]|=2; }
        if(!(fg&&(vic[27]&mask))) color=sprite_color;
    }
    return color;
}

unsigned retro_c64_pcm(const int16_t **samples)
{
    if(samples) *samples=sid_pcm;
    return sid_pcm_count;
}
