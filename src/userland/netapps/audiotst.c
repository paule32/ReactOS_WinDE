#include "files.h"
#include "../shell32/pcm.h"
#include "../winmm/winmm.h"
/* Cooperative WAV reader: bounded RIFF chunk walk, 4 KiB file cache,
 * 8/16-bit PCM, 1/2 channels, nearest-neighbour conversion to 48 kHz. */
static char path[256];
static unsigned cd, file_size, data_start, data_size, rate, channels, bits, align;
static unsigned cache_at,cache_n,source_frame,phase,total_frames,playing,header_busy,mode,timeout;
static uint8_t cache[4096];
static int16_t block[PCM187_FRAMES*2];
static HWAVEOUT wave;
static WAVEHDR header;
static unsigned u16le(const uint8_t *p) { return p[0]|((unsigned)p[1]<<8); }
static uint32_t u32le(const uint8_t *p) { return u16le(p)|((uint32_t)u16le(p+2)<<16); }
static int tag(const uint8_t *p,const char *s) { return p[0]==s[0]&&p[1]==s[1]&&p[2]==s[2]&&p[3]==s[3]; }
static int readfile(unsigned off,void *dst,unsigned n)
{
#ifdef AUDIO189_HOST
    extern int audio189_host_read(unsigned,void *,unsigned);
    if(off>file_size||n>file_size-off||n>4096) return 0;
    return audio189_host_read(off,dst,n);
#else
    if(off>file_size||n>file_size-off||n>4096) return 0;
    if(cd) {
        rede_cd56 r={0};r.version=REDE54_ABI;r.op=R56_READ;r.offset=off;r.length=n;r.buffer=(uint32_t)(uintptr_t)dst;
        for(unsigned i=0;i<=len70(path);i++) r.path[i]=path[i];
        return !RedeCdRead(&r)&&r.result==n;
    }
    rede_request54 r; return !fs72(R54_READ,path,off,dst,n,&r)&&r.result==n;
#endif
}
static int parse_wave(void);
static int openfile(const char *name)
{
    cd=up70(name[0])=='D'&&name[1]==':';
    if(cd) {
        rede_cd56 r={0};r.version=REDE54_ABI;r.op=R56_STAT;
        unsigned n=len70(name);if(n>=sizeof path) return 0;
        for(unsigned i=0;i<=n;i++) r.path[i]=path[i]=name[i];
        if(RedeCdStat(&r)||(r.attr&16)) return 0;
        file_size=r.size;
    } else {
        rede_request54 r;
        if(up70(name[0])=='C'&&name[1]==':') { if(!root72(name,path)) return 0; }
        else if(!pack72(name,path)) return 0;
        if(fs72(R54_OPEN,path,0,0,0,&r)) return 0;
        file_size=r.size;
    }
    return parse_wave();
}
static int parse_wave(void)
{
    uint8_t h[16]; if(!readfile(0,h,12)||!tag(h,"RIFF")||!tag(h+8,"WAVE")) return 0;
    uint32_t riff=u32le(h+4); if(riff<4||riff>file_size-8) return 0;
    unsigned end=riff+8,at=12,fmt=0,dat=0;
    for(unsigned chunks=0;chunks<1024&&at<=end&&end-at>=8;chunks++) {
        if(!readfile(at,h,8)) return 0;
        unsigned n=u32le(h+4),start=at+8;
        if(n>end-start||((n&1)&&n==end-start)) return 0;
        if(tag(h,"fmt ")&&!fmt) {
            if(n<16||!readfile(start,h,16)||u16le(h)!=1) return 0;
            channels=u16le(h+2);rate=u32le(h+4);align=u16le(h+12);bits=u16le(h+14);
            if((channels!=1&&channels!=2)||(bits!=8&&bits!=16)||rate<8000||rate>48000||align!=channels*(bits/8)||u32le(h+8)!=rate*align) return 0;
            fmt=1;
        } else if(tag(h,"data")&&!dat) { data_start=start;data_size=n;dat=1; }
        if(fmt&&dat) break;
        at=start+n+(n&1);
    }
    if(!fmt||!dat||!data_size||data_size%align) return 0;
    total_frames=data_size/align;source_frame=phase=cache_n=0;return 1;
}
static int sample(unsigned f,int16_t *l,int16_t *r)
{
    unsigned off=f*align;
    if(!cache_n||off<cache_at||off-cache_at>cache_n-align) {
        cache_at=off;cache_n=data_size-off;if(cache_n>sizeof cache) cache_n=sizeof cache;
        if(!readfile(data_start+off,cache,cache_n)) return 0;
    }
    const uint8_t *p=cache+off-cache_at;
    *l=bits==8?(int16_t)(((int)p[0]-128)*256):(int16_t)u16le(p);
    *r=channels==1?*l:bits==8?(int16_t)(((int)p[1]-128)*256):(int16_t)u16le(p+2);return 1;
}
static void count(rede_app70 *r,const char *label,unsigned v) { out70(r,label);num70(r,v);out70(r,"\n"); }
static int pcm(unsigned op,unsigned frames,rede_pcm187 *q) { *q=(rede_pcm187){0};q->version=PCM187_ABI;q->op=op;q->frames=frames;return !RedePcmCall(q); }
static int stop(rede_app70 *r,const char *error)
{
    if(playing) { (void)waveOutReset(wave);(void)waveOutClose(wave);playing=0; }
    mode=0;return error?fail70(r,error):done70(r);
}
/* Polling capture with a fixed target frame count, exclusive device owner.
 * Write a valid RIFF header after each successful block; incomplete files
 * remain valid after cancellation. Existing files are not overwritten. */
static unsigned rec_frames,rec_target,rec_active;
static char rec_path[256];
static void le32(uint8_t *p,unsigned v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(i*8));}
static int rec_header(void){uint8_t h[44]={'R','I','F','F',0,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,1,0,2,0,0x80,0xbb,0,0,0,0xee,2,0,4,0,16,0,'d','a','t','a',0,0,0,0};le32(h+4,36+rec_frames*4);le32(h+40,rec_frames*4);rede_request54 f;return !fs72(rec_frames?R54_WRITE:R54_EXTEND,rec_path,0,h,sizeof h,&f)&&f.result==sizeof h;}
static int rec_stop(rede_app70 *r,const char *error){rede_pcm187 q;if(rec_active){(void)pcm(PCM190_CAPTURE_STOP,0,&q);rec_active=0;}mode=0;return error?fail70(r,error):done70(r);}
static int rec_step(rede_app70 *r){rede_pcm187 q={0};q.version=PCM187_ABI;q.op=PCM190_CAPTURE_READ;q.frames=rec_target-rec_frames;if(q.frames>PCM187_FRAMES)q.frames=PCM187_FRAMES;q.buffer=(uint32_t)(uintptr_t)block;if(RedePcmCall(&q)||q.accepted>q.frames)return rec_stop(r,"Capture failed");if(q.accepted){rede_request54 f;unsigned n=q.accepted*4;if(fs72(R54_EXTEND,rec_path,44+rec_frames*4,block,n,&f)||f.result!=n)return rec_stop(r,"WAV write failed");rec_frames+=q.accepted;if(!rec_header())return rec_stop(r,"WAV header update failed");timeout=0;}else if(++timeout>1000)return rec_stop(r,"Capture timeout");if(rec_frames>=rec_target){count(r,"Recorded frames: ",rec_frames);return rec_stop(r,0);}r->status=APP70_RUNNING;return 0;}
static int step(rede_app70 *r)
{
    rede_pcm187 q;
    if(mode==3)return rec_step(r);
    if(mode==1) {
        if(!pcm(PCM189_STATUS,0,&q)||!q.backend) return stop(r,"Audio backend unavailable");
        if(q.buffer&1u) { if(++timeout>10000) return stop(r,"Test timeout");r->status=APP70_RUNNING;return 0; }
        count(r,"DMA submitted: ",q.queued);count(r,"DMA completed: ",q.accepted);count(r,"Peak: ",q.frames);count(r,"Errors: ",q.errors);
        return stop(r,q.errors||q.accepted<200||!q.frames?"Audio test failed":0);
    }
    if(!playing) return done70(r);
    if(header_busy==2) {
        unsigned rc=waveOutUnprepareHeader(wave,&header,sizeof header);
        if(rc==WAVERR_STILLPLAYING) { if(++timeout>10000) return stop(r,"Playback stalled");r->status=APP70_RUNNING;return 0; }
        if(rc) return stop(r,"waveOutUnprepareHeader failed");
        header_busy=0;timeout=0;
    }
    if(!header_busy&&source_frame==total_frames) {
        if(waveOutClose(wave)) return stop(r,"waveOutClose failed");
        playing=0;out70(r,"WAV queued to DMA.\n");return done70(r);
    }
    if(!header_busy) {
        unsigned n=0;
        for(;n<PCM187_FRAMES&&source_frame<total_frames;n++) {
            if(!sample(source_frame,&block[2*n],&block[2*n+1])) return stop(r,"WAV read failed");
            phase+=rate;if(phase>=PCM187_RATE) { phase-=PCM187_RATE;source_frame++; }
        }
        header=(WAVEHDR){0};header.lpData=(char *)block;header.dwBufferLength=n*4;
        if(waveOutPrepareHeader(wave,&header,sizeof header)) return stop(r,"waveOutPrepareHeader failed");
        header_busy=1;
    }
    unsigned rc=waveOutWrite(wave,&header,sizeof header);
    if(rc==WAVERR_STILLPLAYING) { if(++timeout>10000) return stop(r,"Playback queue stalled"); }
    else if(rc) return stop(r,"waveOutWrite failed");
    else { header_busy=2;timeout=0; }
    r->status=APP70_RUNNING;return 0;
}
static int paula_demo(unsigned enabled)
{
    for(unsigned i=0;i<4;i++) {
        rede_pcm187 q={0};q.version=PCM187_ABI;q.op=PCM189_PAULA_SET;q.accepted=i;q.backend=428u+i*143u;q.errors=32;q.queued=1;
        for(unsigned j=0;j<16;j++) block[2*j]=block[2*j+1]=(int16_t)((int)j*4096-32768);
        if(enabled) { q.frames=16;q.buffer=(uint32_t)(uintptr_t)block; }
        if(RedePcmCall(&q)) return 0;
    }
    return 1;
}
int app_entry(rede_app70 *r)
{
    if(r->op==APP70_STOP) return rec_active?rec_stop(r,0):stop(r,0);
    if(r->op==APP70_STEP) return step(r);
    if(r->op!=APP70_START) return done70(r);
    char *arg;char *cmd=token70(r->input,&arg);rede_pcm187 q;
    if(eq70(cmd,"/?")) { out70(r,"AUDIOTST [/STATUS | /TEST | /VOL [0..100] | /PLAY C:\\FILE.WAV | /PAULA | /PAULAOFF | /REC <seconds> <C:path>]\n");return done70(r); }
    if(eq70(cmd,"/TEST") || !*cmd) {
        if(!pcm(PCM189_STATUS,0,&q)) return fail70(r,"PCM service unavailable");
        out70(r,(q.buffer&2u)?"Driver: AUDIO.SYS\n":"Driver: native fallback\n");
        count(r,"Audio backend (1=AC97, 2=HDA): ",q.backend);
        if(!q.backend) return fail70(r,"No audio backend (check QEMU audio device and DMA initialization)");
        if(!pcm(PCM189_TEST,0,&q)) return fail70(r,"Audio test could not start");
        out70(r,"Playing 440 Hz test tone (2 seconds).\n");
        mode=1;timeout=0;r->status=APP70_RUNNING;return 0;
    }
    if(eq70(cmd,"/VOL")) { unsigned v=UINT32_MAX;if(*arg&&!number70(arg,&v,100)) return fail70(r,"Volume must be 0..100");if(!pcm(PCM189_VOLUME,v,&q)) return fail70(r,"Volume service error");count(r,"Master volume: ",q.accepted);return done70(r); }
    if(eq70(cmd,"/PAULA")||eq70(cmd,"/PAULAOFF")) { if(!paula_demo(eq70(cmd,"/PAULA"))) return fail70(r,"Paula unavailable");out70(r,"Paula configured.\n");return done70(r); }
    if(eq70(cmd,"/REC")) {
        char *name;unsigned seconds;char *duration=token70(arg,&name);rede_request54 f;
        if(!number70(duration,&seconds,60)||!seconds||!*name||!root72(name,rec_path)||!rec_path[0])return fail70(r,"Use /REC 1..60 C:\\FILE.WAV");
        if(!fs72(R54_OPEN,rec_path,0,0,0,&f))return fail70(r,"Output file already exists");
        if(!pcm(PCM190_CAPTURE_START,0,&q))return fail70(r,"AC97 capture unavailable or busy");
        rec_active=1;rec_frames=0;rec_target=seconds*48000u;timeout=0;mode=3;
        if(fs72(R54_CREATE,rec_path,0,0,0,&f)||!rec_header())return rec_stop(r,"Cannot create WAV");
        out70(r,"Recording line-in (polling capture; possible gaps).\n");r->status=APP70_RUNNING;return 0;
    }
    if(eq70(cmd,"/PLAY")) {
        if(!*arg||!openfile(arg)) return fail70(r,"Invalid or unsupported WAV (PCM 8/16-bit, 8..48 kHz, mono/stereo)");
        WAVEFORMATEX f={1,2,48000,192000,4,16,0};
        if(waveOutOpen(&wave,WAVE_MAPPER,&f,0,0,0)) return fail70(r,"waveOutOpen failed");
        playing=1;header_busy=timeout=0;mode=2;out70(r,"Playing WAV via WINMM.DLL\n");return step(r);
    }
    if(!eq70(cmd,"/STATUS")) return fail70(r,"Use AUDIOTST /?");
    if(!pcm(PCM189_STATUS,0,&q)) return fail70(r,"PCM service unavailable");
    out70(r,(q.buffer&2u)?"Driver: AUDIO.SYS\n":"Driver: native fallback\n");
    count(r,"Audio backend (1=AC97, 2=HDA): ",q.backend);count(r,"DMA submitted: ",q.queued);count(r,"DMA completed: ",q.accepted);count(r,"Peak: ",q.frames);count(r,"Errors: ",q.errors);return done70(r);
}
