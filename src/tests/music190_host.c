#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "../userland/netapps/mod190.h"
#include "../userland/netapps/sid190.h"
static uint8_t input[1048576];
static unsigned load(const char *p){FILE *f=fopen(p,"rb");assert(f);unsigned n=(unsigned)fread(input,1,sizeof input,f);fclose(f);return n;}
int main(int argc,char **argv){assert(argc==3);mod190 m;int16_t out[960];unsigned n=load(argv[1]);assert(mod_open190(&m,input,n));assert(!mod_open190(&m,input,n-1));assert(mod_open190(&m,input,n));mod_tick190(&m);unsigned peak=0;for(unsigned i=0;i<10;i++){assert(mod_render190(&m,out,480)==480);for(unsigned j=0;j<960;j++)peak|=(unsigned)(out[j]!=0);}assert(peak&&m.v[0].active&&m.v[3].active);n=load(argv[2]);assert(sid_open190(input,n,1));assert(sid[24]==15&&sid[4]==0x21);peak=0;for(unsigned i=0;i<10;i++){assert(sid_render190(out,480));for(unsigned j=0;j<960;j++)peak|=(unsigned)(out[j]!=0);}assert(peak&&sid[0]!=0x25);assert(!sid_open190(input,n,2));input[0]='R';assert(!sid_open190(input,n,1));puts("MOD stereo Paula channels and PSID 6502 playback fixtures OK");return 0;}
