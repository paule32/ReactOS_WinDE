#ifndef VMWARE268_FIFO_H
#define VMWARE268_FIFO_H
/* Caller serializes producers and supplies an already initialized, uncached
 * FIFO mapping. Never initializes or takes ownership of a live hardware FIFO. */
static inline int vmware268_submit(volatile unsigned *fifo,unsigned bytes,const unsigned *cmd,unsigned count) {
 if(!fifo || !cmd || bytes<20 || (bytes&3) || !count || count>bytes/4) return -1;
 unsigned min=fifo[0],max=fifo[1],next=fifo[2],stop=fifo[3];
 if(min<16 || max>bytes || min>=max || ((min|max|next|stop)&3) || next<min || next>=max || stop<min || stop>=max) return -1;
 unsigned free=stop>next?stop-next:max-next+stop-min;
 if(count>=free/4) return -2;
 for(unsigned i=0;i<count;i++) { fifo[next/4]=cmd[i]; next+=4; if(next==max) next=min; }
 /* x86 uncached MMIO writes are ordered; compiler barrier before publishing. */
 __asm__ volatile("":::"memory"); fifo[2]=next; return 0;
}
#endif
