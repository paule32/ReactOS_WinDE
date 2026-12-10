#include "files.h"
#include "../shell32/heap.h"
#include "../shell32/pcm.h"
#ifdef MUSIC190_SID
#include "sid190.h"
#else
#include "mod190.h"
static mod190 mod;
#endif
static uint8_t *file;
static unsigned active,pending,finished,stalls;
static int16_t block[PCM187_FRAMES*2];
static int load190(const char *name,unsigned *size){char path[256];unsigned cd=up70(name[0])=='D'&&name[1]==':',n=len70(name);if(!n||n>=sizeof path)return 0;
    if(cd){rede_cd56 q={0};q.version=REDE54_ABI;q.op=R56_STAT;for(unsigned i=0;i<=n;i++)q.path[i]=path[i]=name[i];if(RedeCdStat(&q)||(q.attr&16))return 0;*size=q.size;}
    else{rede_request54 q;if(up70(name[0])=='C'&&name[1]==':'){if(!root72(name,path))return 0;}else if(!pack72(name,path))return 0;if(fs72(R54_OPEN,path,0,0,0,&q))return 0;*size=q.size;}
    if(!*size||*size>1048576u)return 0;file=HeapAlloc(GetProcessHeap(),0,*size);if(!file)return 0;
    for(unsigned off=0;off<*size;){unsigned z=*size-off;if(z>4096)z=4096;if(cd){rede_cd56 q={0};q.version=REDE54_ABI;q.op=R56_READ;q.offset=off;q.length=z;q.buffer=(uint32_t)(uintptr_t)(file+off);for(unsigned i=0;i<=n;i++)q.path[i]=path[i];if(RedeCdRead(&q)||q.result!=z)return 0;}else{rede_request54 q;if(fs72(R54_READ,path,off,file+off,z,&q)||q.result!=z)return 0;}off+=z;}return 1;
}
static int end190(rede_app70 *r,const char *err){if(active){rede_pcm187 q={PCM187_ABI,PCM189_CLOSE,0,0,0,0,0,0};(void)RedePcmCall(&q);}if(file)HeapFree(GetProcessHeap(),0,file);file=0;active=pending=finished=0;return err?fail70(r,err):done70(r);}
static int step190(rede_app70 *r){if(!active)return done70(r);
    if(!pending&&!finished){
#ifdef MUSIC190_SID
        if(!sid_render190(block,PCM187_FRAMES))return end190(r,"Unsupported SID CPU instruction or play budget exceeded");pending=PCM187_FRAMES;
#else
        pending=mod_render190(&mod,block,PCM187_FRAMES);finished=mod.ended;
#endif
    }
    rede_pcm187 q={0};q.version=PCM187_ABI;q.op=pending?PCM189_MIX_WRITE:PCM189_PENDING;q.frames=pending;q.buffer=(uint32_t)(uintptr_t)block;
    if(RedePcmCall(&q))return end190(r,"PCM unavailable");if(pending){if(q.accepted==pending){pending=0;stalls=0;}else if(q.accepted||++stalls>10000)return end190(r,"PCM queue stalled");}else if(finished&&!q.accepted)return end190(r,0);else if(++stalls>10000)return end190(r,"PCM drain stalled");r->status=APP70_RUNNING;return 0;
}
int app_entry(rede_app70 *r){if(r->op==APP70_STOP)return end190(r,0);if(r->op==APP70_STEP)return step190(r);if(r->op!=APP70_START)return done70(r);if(active||file)end190(r,0);
    char *arg;char *name=token70(r->input,&arg);unsigned size;
#ifdef MUSIC190_SID
    unsigned song=0;if(!*name||eq70(name,"/?")){out70(r,"SIDPLAY <C: or D: file.SID> [song] (PSID single SID; Ctrl+C stops)\n");return done70(r);}if(*arg&&(!number70(arg,&song,256)||!song))return fail70(r,"Invalid song");
#else
    if(!*name||eq70(name,"/?")){out70(r,"MODPLAY <C: or D: file.MOD> (4-channel ProTracker; Ctrl+C stops)\n");return done70(r);}if(*arg)return fail70(r,"Unexpected argument");
#endif
    if(!load190(name,&size))return end190(r,"File read failed (max 1 MiB)");
#ifdef MUSIC190_SID
    if(!sid_open190(file,size,song))return end190(r,"Unsupported PSID or init routine");out70(r,"Playing PSID (bounded 6502 interpreter)\n");
#else
    if(!mod_open190(&mod,file,size))return end190(r,"Invalid or unsupported 4-channel MOD");mod_tick190(&mod);out70(r,"Playing MOD (4 Paula channels)\n");
#endif
    active=1;pending=finished=stalls=0;return step190(r);
}
