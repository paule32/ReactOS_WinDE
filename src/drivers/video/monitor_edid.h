#ifndef REDE_MONITOR_EDID_H
#define REDE_MONITOR_EDID_H
#include <stdint.h>

/* EDID base-block display product name, at most 13 ASCII characters. */
static inline void monitor_edid_name(const uint8_t edid[128], char name[16])
{
    static const uint8_t header[]={0,255,255,255,255,255,255,0};
    unsigned sum=0;
    for(unsigned i=0;i<16;++i) name[i]=0;
    for(unsigned i=0;i<sizeof header;++i) if(edid[i]!=header[i]) return;
    if(edid[18]!=1) return;
    for(unsigned i=0;i<128;++i) sum+=edid[i];
    if(sum&255) return;
    for(unsigned i=54;i<126;i+=18){
        const uint8_t *d=edid+i;
        if(d[0] || d[1] || d[2] || d[3]!=0xfc || d[4]) continue;
        unsigned n=0;
        for(unsigned j=5;j<18 && d[j]!=10;++j){
            if(d[j]<32 || d[j]>126) { n=0; break; }
            name[n++]=(char)d[j];
        }
        while(n && name[n-1]==' ') --n;
        for(unsigned j=n;j<16;++j) name[j]=0;
        if(n) return;
    }
}
#endif
