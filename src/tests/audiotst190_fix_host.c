/* Same application as the WAV fixture, with a simulated diagnostic backend. */
#define AUDIO189_HOST 1
#include "../userland/netapps/audiotst.c"
#include <assert.h>
#include <string.h>
static unsigned backend=1, active, started;
int audio189_host_read(unsigned off,void *dst,unsigned n){(void)off;(void)dst;(void)n;return 0;}
uint32_t RedeFsCall(rede_request54 *r){(void)r;return 1;}
uint32_t RedeCdStat(rede_cd56 *r){(void)r;return 1;}
uint32_t RedePcmCall(rede_pcm187 *r){r->backend=backend;if(r->op==PCM189_TEST){if(!backend)return 1;active=1;started++;}if(r->op==PCM189_STATUS){r->buffer=2|active;r->accepted=active?0:200;r->queued=r->accepted;r->frames=4000;}return 0;}
#include "../userland/winmm/winmm.c"
static void run(rede_app70 *r,const char *arg){memset(r,0,sizeof *r);r->op=APP70_START;strcpy(r->input,arg);assert(!app_entry(r));}
int main(void){rede_app70 r;run(&r,"/STATUS");assert(r.status==APP70_DONE&&!started);run(&r,"");assert(r.status==APP70_RUNNING&&started==1);r.op=APP70_STEP;r.length=0;assert(!app_entry(&r)&&r.status==APP70_RUNNING);active=0;r.length=0;assert(!app_entry(&r)&&r.status==APP70_DONE);run(&r,"/TEST");assert(r.status==APP70_RUNNING&&started==2);backend=0;run(&r,"/TEST");assert(r.status==APP70_FAILED&&started==2);return 0;}
