#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include "../userland/dsound/dsound.c"
static unsigned queued;
void *GetProcessHeap(void){return (void *)1;}
void *HeapAlloc(void *h,uint32_t f,uint32_t n){(void)h;return f?calloc(1,n):malloc(n);}
int HeapFree(void *h,uint32_t f,void *p){(void)h;(void)f;free(p);return 1;}
uint32_t RedePcmCall(rede_pcm187 *r){r->backend=1;if(r->op==PCM189_MIX_WRITE){r->accepted=r->frames;queued+=r->frames;}if(r->op==PCM189_PENDING)r->accepted=queued;if(r->op==PCM189_CLOSE)queued=0;return 0;}
int main(void){IDirectSound *d;IDirectSoundBuffer *b;WAVEFORMATEX f={1,2,48000,192000,4,16,0};DSBUFFERDESC desc={sizeof desc,DSBCAPS_CTRLVOLUME|DSBCAPS_CTRLPAN,1920,0,&f,{0}};assert(!DirectSoundCreate(0,&d,0));assert(!d->lpVtbl->CreateSoundBuffer(d,&desc,&b,0));void *a,*z;uint32_t na,nz;assert(!b->lpVtbl->Lock(b,1916,8,&a,&na,&z,&nz,0)&&na==4&&nz==4);assert(!b->lpVtbl->Unlock(b,a,na,z,nz));assert(!b->lpVtbl->SetVolume(b,-600));assert(!b->lpVtbl->SetPan(b,600));assert(!b->lpVtbl->Play(b,0,0,0)&&queued==480);queued=0;assert(!DirectSoundPump(b));uint32_t status;assert(!b->lpVtbl->GetStatus(b,&status)&&!status);assert(!b->lpVtbl->Release(b)&&!d->lpVtbl->Release(d));puts("DirectSound creation, wrapped lock, volume/pan and playback OK");return 0;}
