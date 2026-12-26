#ifndef VMWARE271_BAR_H
#define VMWARE271_BAR_H
/* Validate a 32-bit memory BAR against its probed sizing mask and FIFO range.
 * This establishes containment, not exclusive ownership or cache safety. */
static int vmware271_bar(unsigned bar,unsigned mask,unsigned fifo,unsigned bytes) {
 unsigned base=bar&~15u, m=mask&~15u, size=0u-m;
 if((bar&7u)||!base||!m||!size||(size&(size-1u))||m!=~(size-1u)|| (base&(size-1u))) return -1;
 if(base>0xffffffffu-size || !bytes || (fifo&4095u)||(bytes&4095u)||bytes>0x01000000u || fifo<base || bytes>size || fifo-base>size-bytes) return -1;
 return 0;
}
#endif
