#include <assert.h>
#include "../src/drivers/video/video_stats292.h"
int main(void) {
 video292_sample a={.size=60,.abi=1,.now=0xfffffff0u},b=a;
 video292_rates r;
 assert(sizeof(a)==60);
 assert(video292_rates_get(&a,&b,&r)==-1);
 b.now+=100; b.frames[0]=50; b.bytes[0]=960000; b.rows[0]=600; b.ticks[0]=25;
 assert(!video292_rates_get(&a,&b,&r));
 assert(r.fps==50&&r.bytes_sec==960000&&r.rows_sec==600&&r.mean_ms==5);
 a.bytes[0]=0xfffffff0u; b.bytes[0]=16; b.bytes[1]=1;
 assert(!video292_rates_get(&a,&b,&r)&&r.bytes_sec==32);
 return 0;
}
