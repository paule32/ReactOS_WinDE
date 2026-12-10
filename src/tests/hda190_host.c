/* Register-memory model for stream ring only; not a codec emulator. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "../userland/shell32/pcm.h"
#include "../drivers/audio/hda190.h"
int main(void){
    static uint32_t regs[1024];static hda190_desc desc[8];static int16_t pcm[8][960],input[960];
    hda190_state h={0};h.mmio=(volatile uint8_t *)regs;h.sd=0x80;h.bdl=desc;h.pcm=pcm;
    for(unsigned i=0;i<960;i++)input[i]=123;
    assert(hda190_write(&h,input,480,0)==480&&!h.active&&h.queued==1);
    assert(hda190_write(&h,input,480,0)==480&&h.active&&h.queued==2);
    assert(desc[0].bytes==1920&&desc[7].bytes==1920&&pcm[0][0]==123);
    hda190_w(&h,h.sd+3,1,0);hda190_w(&h,h.sd+4,4,HDA190_BYTES);hda190_poll(&h);
    assert(h.completed==1&&h.queued==1&&!pcm[0][0]);
    assert(hda190_write(&h,input,480,0)==480&&h.valid[3]);
    hda190_w(&h,h.sd+4,4,4*HDA190_BYTES);hda190_poll(&h);
    assert(h.completed==3&&!h.queued&&!h.active);
    puts("HDA simulated descriptor ring and LPIB reclamation OK");return 0;
}
