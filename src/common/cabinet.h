#ifndef REDE_CABINET120_H
#define REDE_CABINET120_H
/* Private PE section metadata, not a Microsoft Cabinet archive. All words LE. */
#define CAB120_MAGIC 0x30325043u /* CP20 */
#define CAB120_VERSION 1u
#define CAB230_VERSION 2u
/* Version 3: KCP2 code, LE section mask, then one checked KCD3 (raw
 * DEFLATE) packet per bit in .data, .rdata, .idata order. The normal PE
 * import and export directories are consumed only after restoration. */
#define CAB244_VERSION 3u
#define CAB244_DEFLATE 0x3344434bu
#define CAB230_DATA_HEADER 16u
#define CAB230_MAX_DATA (320u*1024u)
#define CAB120_HEADER 48u
#define CAB120_MAX_CODE 393216u
#define CAB120_MAX_IMAGE (32u*1024u*1024u)
#define CAB120_SYSCALL 0x120u
#define CAB120_ERROR 0xffffffffu
#define CAB120_STATUS 0u
#define CAB120_COMMIT 1u
#define CAB120_PENDING 1u
#define CAB120_READY 2u
/* Shared bounded KCP2 decoder, used by Ring-3 CABINET and the kernel
 * for initialized .data. No CRT, heap allocation or writable code pages. */
static inline unsigned cab_get32(const unsigned char *p)
{
    return (unsigned)p[0] | ((unsigned)p[1]<<8) | ((unsigned)p[2]<<16) | ((unsigned)p[3]<<24);
}
static inline int cab_decode(const unsigned char *src, unsigned sn, unsigned char *dst,
                             unsigned dn, unsigned limit)
{
    unsigned i=16, j=0, h=2166136261u;
    if (!src || !dst || sn<17 || !dn || dn>limit || cab_get32(src)!=0x3250434bu ||
        cab_get32(src+4)!=dn || cab_get32(src+8)!=sn) return 0;
    while (i<sn) {
        unsigned t=src[i++], n=(t&128u)?(t&127u)+3u:t+1u;
        if(n>dn-j) return 0;
        if(t&128u) {
            if(sn-i<2) return 0;
            unsigned d=(unsigned)src[i]|((unsigned)src[i+1]<<8); i+=2;
            if(!d || d>j) return 0;
            while(n--) { dst[j]=dst[j-d]; j++; }
        } else {
            if(n>sn-i) return 0;
            while(n--) dst[j++]=src[i++];
        }
    }
    if(j!=dn) return 0;
    for(i=0;i<dn;i++) h=(h^dst[i])*16777619u;
    return h==cab_get32(src+12);
}
#endif
