#ifndef VMWARE269_FIFO_H
#define VMWARE269_FIFO_H
/* Legacy FIFO only. Caller owns exclusive, uncached mapping and device. */
static inline int vmware269_prepare(volatile unsigned *f,unsigned bytes) {
 if(!f || bytes<64 || (bytes&3u)) return -1;
 f[0]=16; f[1]=bytes; f[2]=16; f[3]=16;
 __asm__ volatile("":::"memory"); return 0;
}
#endif
