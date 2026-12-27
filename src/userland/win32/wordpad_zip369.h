/* ZIP subset used by WordprocessingML (32-bit local/central headers,
 * single disk, STORE and raw DEFLATE, optional data descriptors). */
#include "../../common/inflate244.h"

enum { ZIP_END369=22, ZIP_CENTRAL369=46, ZIP_LOCAL369=30, ZIP_MAX369=4096,
       XML_MAX369=16*1024*1024, XML_TOTAL369=24*1024*1024 };
typedef struct {
    const byte *file;
    unsigned central,end,count,expanded;
    uint32_t crc[256];
} zip369;

static unsigned read16(const byte *p) { return p[0]|((unsigned)p[1]<<8); }
static unsigned read32(const byte *p) { return read16(p)|(read16(p+2)<<16); }
static void write16(byte *p,unsigned v) { p[0]=(byte)v; p[1]=(byte)(v>>8); }
static void write32(byte *p,unsigned v) { write16(p,v); write16(p+2,v>>16); }

static int in_range(unsigned size,unsigned at,unsigned count)
{
    return at<=size && count<=size-at;
}
static void copy369(void *dst,const void *src,unsigned n)
{
    byte *d=dst;
    const byte *s=src;
    while (n--) *d++=*s++;
}
static unsigned string_len(const char *s)
{
    unsigned n=0;
    while (s[n]) ++n;
    return n;
}
static int equal_bytes(const char *a,const char *b,unsigned n)
{
    for (unsigned i=0;i<n;++i) if (a[i]!=b[i]) return 0;
    return 1;
}
static int equal_string(const char *a,const char *b)
{
    unsigned n=string_len(a);
    return n==string_len(b) && equal_bytes(a,b,n);
}
static void crc_table(uint32_t *table)
{
    for (unsigned i=0;i<256;++i) {
        uint32_t c=i;
        for (unsigned j=0;j<8;++j) c=(c>>1)^((0-(c&1))&0xedb88320u);
        table[i]=c;
    }
}
static uint32_t crc_bytes(const uint32_t *table,const byte *data,unsigned size)
{
    uint32_t c=0xffffffffu;
    for (unsigned i=0;i<size;++i) c=(c>>8)^table[(c^data[i])&255];
    return ~c;
}
static wordpad_doc_result zip_open369(zip369 *zip,const byte *f,unsigned size)
{
    if (size<ZIP_END369) return DOC_INVALID;
    unsigned at=size-ZIP_END369,lower=at>65535?at-65535:0;
    for (;;--at) {
        if (read32(f+at)==0x06054b50 && read16(f+at+20)==size-at-ZIP_END369) break;
        if (at==lower) return DOC_INVALID;
    }
    const byte *e=f+at;
    unsigned count=read16(e+10), offset=read32(e+16), bytes=read32(e+12);
    if (read16(e+4) || read16(e+6) || read16(e+8)!=count) return DOC_VERSION;
    if (count>ZIP_MAX369) return DOC_LIMIT;
    if (!count || offset>at || bytes!=at-offset) return DOC_INVALID;
    unsigned p=offset;
    for (unsigned i=0;i<count;++i) {
        if (!in_range(at,p,ZIP_CENTRAL369) || read32(f+p)!=0x02014b50 || read16(f+p+34))
            return DOC_INVALID;
        unsigned rest=read16(f+p+28)+read16(f+p+30)+read16(f+p+32);
        p+=ZIP_CENTRAL369;
        if (!in_range(at,p,rest)) return DOC_INVALID;
        p+=rest;
    }
    if (p!=at) return DOC_INVALID;
    zip->file=f; zip->central=offset; zip->end=at; zip->count=count; zip->expanded=0;
    crc_table(zip->crc);
    return DOC_OK;
}
static wordpad_doc_result zip_read369(zip369 *zip,const char *path,byte **out,unsigned *size,int required)
{
    *out=0; *size=0;
    const byte *file=zip->file,*p=file+zip->central,*match=0;
    unsigned len=string_len(path);
    for (unsigned i=0;i<zip->count;++i) {
        unsigned n=read16(p+28);
        if (n==len && equal_bytes((const char *)p+ZIP_CENTRAL369,path,n)) {
            if (match) return DOC_INVALID;
            match=p;
        }
        p+=ZIP_CENTRAL369+n+read16(p+30)+read16(p+32);
    }
    if (!match) return required?DOC_INVALID:DOC_OK;
    unsigned flags=read16(match+8),method=read16(match+10),crc=read32(match+16);
    unsigned packed=read32(match+20),n=read32(match+24),at=read32(match+42);
    if (flags&(1|64)) return DOC_PASSWORD;
    if ((method!=0 && method!=8) || (flags&~0x080eu)) return DOC_VERSION;
    if (!n || n>XML_MAX369 || n>XML_TOTAL369-zip->expanded) return DOC_LIMIT;
    if (!in_range(zip->central,at,ZIP_LOCAL369) || read32(file+at)!=0x04034b50) return DOC_INVALID;
    const byte *l=file+at;
    unsigned extra=read16(l+28);
    if (read16(l+6)!=flags || read16(l+8)!=method ||
        (!(flags&8) && (read32(l+14)!=crc || read32(l+18)!=packed || read32(l+22)!=n)) ||
        read16(l+26)!=len || !in_range(zip->central,at+ZIP_LOCAL369,len+extra) ||
        !equal_bytes((const char *)l+ZIP_LOCAL369,path,len)) return DOC_INVALID;
    at+=ZIP_LOCAL369+len+extra;
    if (!in_range(zip->central,at,packed) || (method==0 && packed!=n)) return DOC_INVALID;
    byte *xml=HeapAlloc(GetProcessHeap(),0,n);
    if (!xml) return DOC_MEMORY;
    if (method==0) copy369(xml,file+at,n);
    if ((method==8 && !df244_inflate(file+at,packed,xml,n)) || crc_bytes(zip->crc,xml,n)!=crc) {
        HeapFree(GetProcessHeap(),0,xml);
        return DOC_INVALID;
    }
    zip->expanded+=n;
    *out=xml; *size=n;
    return DOC_OK;
}
