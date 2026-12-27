#ifndef REDE_PEPACK299_H
#define REDE_PEPACK299_H
/* Transport encoding for ReactOS DE PE32 files. All original initialized
 * sections are KCD3 packets. The optional header marker is cleared on map. */
#define PE299_MARKER 0x39393250u /* P299, Win32VersionValue */
#define PE361_MARKER 0x31363350u /* P361, one initialized image packet */
#define PE299_PACKET 0x3344434bu /* KCD3 */
#define PE299_LIMIT (32u*1024u*1024u)
#include "inflate244.h"
static inline unsigned pe299_u32(const unsigned char *p)
{
    return (unsigned)p[0] | ((unsigned)p[1]<<8) | ((unsigned)p[2]<<16) | ((unsigned)p[3]<<24);
}
static inline unsigned pe299_size(const unsigned char *p, unsigned disk, unsigned align)
{
    if (disk<17 || pe299_u32(p)!=PE299_PACKET || !align || (align&(align-1))) return 0;
    unsigned n=pe299_u32(p+4), z=pe299_u32(p+8);
    if (!n || n>PE299_LIMIT || (n&(align-1)) || z<17 || z>disk || disk-z>=align || (disk&(align-1))) return 0;
    for (unsigned i=z;i<disk;i++) if (p[i]) return 0;
    return n;
}
static inline int pe299_decode(const unsigned char *p, unsigned disk, unsigned align,
                               unsigned char *out, unsigned n)
{
    if (!n || pe299_size(p,disk,align)!=n || !df244_inflate(p+16,pe299_u32(p+8)-16,out,n)) return 0;
    unsigned h=2166136261u;
    for (unsigned i=0;i<n;i++) h=(h^out[i])*16777619u;
    return h==pe299_u32(p+12);
}
#endif
