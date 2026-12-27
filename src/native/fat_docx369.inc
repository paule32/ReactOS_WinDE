/* VFAT long names for .docx leaves. The existing packed paths for folders
 * and all ordinary short-file services retain their original semantics. */
#include "../common/docx_path369.h"

typedef struct {
    u16 name[260];
    unsigned next, units, checksum;
} lfn369;

static const u8 lfn_fields369[]={1,3,5,7,9,14,16,18,20,22,24,28,30};

static unsigned lfn_sum369(const u8 *p)
{
    unsigned sum=0;
    for (unsigned i=0;i<11;++i) sum=(((sum>>1)|((sum&1)<<7))+p[i])&255;
    return sum;
}

static void lfn_slot369(lfn369 *s,const u8 *p)
{
    unsigned order=p[0]&31;
    if (!order || order>20 || (p[0]&0xa0) || p[12] || s16(p+26)) {
        s->next=s->units=0; return;
    }
    if (p[0]&64) {
        s->next=order; s->units=13*order; s->checksum=p[13];
    }
    if (s->next!=order || s->checksum!=p[13]) {
        s->next=s->units=0; return;
    }
    for (unsigned i=0;i<13;++i) s->name[13*(order-1)+i]=(u16)s16(p+lfn_fields369[i]);
    --s->next;
}
static unsigned lfn_utf8_put369(char *p,unsigned c)
{
    unsigned n=c<128?1:c<2048?2:c<65536?3:4;
    for (unsigned i=n;i>1;--i) { p[i-1]=(char)(0x80|(c&63)); c>>=6; }
    static const u8 lead[]={0,0,0xc0,0xe0,0xf0};
    *p=(char)(c|lead[n]);
    return n;
}
static int lfn_name369(const lfn369 *s,const u8 *entry,char name[DOCX_LEAF_CAP369])
{
    if (!s->units || s->next || lfn_sum369(entry)!=s->checksum) return 0;
    unsigned n=0;
    for (unsigned i=0;i<s->units;++i) {
        unsigned c=s->name[i];
        if (!c) {
            for (++i;i<s->units;++i) if (s->name[i]!=0xffff) return 0;
            break;
        }
        if (c>=0xd800 && c<=0xdbff) {
            if (++i==s->units || s->name[i]<0xdc00 || s->name[i]>0xdfff) return 0;
            c=0x10000+((c-0xd800)<<10)+s->name[i]-0xdc00;
        } else if ((c>=0xdc00 && c<=0xdfff) || c==0xffff) return 0;
        char utf[4];
        unsigned count=lfn_utf8_put369(utf,c);
        if (count>=DOCX_LEAF_CAP369-n) return 0;
        for (unsigned k=0;k<count;++k) name[n++]=utf[k];
    }
    name[n]=0;
    return docx_leaf369(name);
}
static unsigned lfn_utf8_get369(const char **at)
{
    const u8 *p=(const u8 *)*at;
    unsigned c=*p++;
    if (c>=128) {
        if (c<0xc2 || c>0xf4) return 0;
        unsigned n=c<0xe0?2:c<0xf0?3:4;
        c&=0x7f>>n;
        for (unsigned i=1;i<n;++i) {
            if ((*p&0xc0)!=0x80) return 0;
            c=(c<<6)|(*p++&63);
        }
        if ((n==3&&c<0x800)||(n==4&&c<0x10000)||c>0x10ffff||
            (c>=0xd800&&c<=0xdfff)||c==0xfffe||c==0xffff) return 0;
    }
    *at=(const char *)p;
    return c;
}
static unsigned lfn_upper369(unsigned c)
{
    if ((c>='a'&&c<='z')||(c>=0xe0&&c<=0xfe&&c!=0xf7)) return c-32;
    return c==0xff?0x178:c;
}
static int lfn_equal369(const char *a,const char *b)
{
    while (*a && *b) {
        unsigned x=lfn_utf8_get369(&a),y=lfn_utf8_get369(&b);
        if (!x || !y || lfn_upper369(x)!=lfn_upper369(y)) return 0;
    }
    return !*a && !*b;
}
static int docx_parent369(fat32 *f,const char *path,const char *leaf,u32 *dir)
{
    u32 cluster=f->root;
    for (unsigned depth=0;path!=leaf && depth<21;++depth,path+=12) {
        u8 e[32]; u32 l,o;
        if (leaf-path<12 || !name_ok(path) || path[11]!='/' ||
            lookup(f,cluster,path,e,&l,&o) || !(e[11]&16)) return -1;
        cluster=entry_cluster(e);
        if (!valid(f,cluster)) return -1;
    }
    if (path!=leaf) return -1;
    *dir=cluster;
    return 0;
}

typedef struct {
    u32 lba,off;
    u8 data[32];
} docx_entry369;

static int scan_docx369(fat32 *f,u32 c,const char *name,docx_entry369 *match,
                        fat_visit_name369 visit,void *ctx)
{
    u8 b[512];
    lfn369 lfn={0};
    for (u32 hops=0;valid(f,c)&&hops<f->clusters;++hops) {
        for (u32 s=0;s<f->spc;++s) {
            u32 l=f->data+(c-2)*f->spc+s;
            if (f->read(f->ctx,l,b)) return -1;
            for (u32 o=0;o<512;o+=32) {
                const u8 *p=b+o;
                if (!p[0]) return 0;
                if (p[0]==229) { lfn.next=lfn.units=0; continue; }
                if (p[11]==15) { lfn_slot369(&lfn,p); continue; }
                char text[DOCX_LEAF_CAP369];
                int long_name=!(p[11]&24) && lfn_name369(&lfn,p,text);
                lfn.next=lfn.units=0;
                if (name) {
                    if (long_name && lfn_equal369(name,text)) {
                        match->lba=l; match->off=o;
                        for (unsigned j=0;j<32;++j) match->data[j]=p[j];
                        return 1;
                    }
                } else if (!(p[11]&8) && p[0]!='.') {
                    if (!long_name) {
                        for (unsigned j=0;j<11;++j) text[j]=(char)p[j];
                        text[11]=0;
                    }
                    if (visit(ctx,text,p[11])) return 0;
                }
            }
        }
        if (next(f,c,&c)) return -1;
        if (c>=0xffffff8) return 0;
    }
    return -1;
}
int fat_list_docx369(fat32 *f,const char *p,fat_visit_name369 visit,void *ctx)
{
    u32 dir=f->root;
    if (*p) {
        u8 e[32]; u32 l,o;
        const char *leaf;
        if (parent(f,p,&dir,&leaf) || lookup(f,dir,leaf,e,&l,&o) || !(e[11]&16)) return -1;
        dir=entry_cluster(e);
    }
    return scan_docx369(f,dir,0,0,visit,ctx);
}

int fat_open_docx369(fat32 *f,const char *p,fatfile *out,u8 *attr)
{
    const char *leaf=docx_path369(p);
    u32 dir;
    docx_entry369 e;
    if (!leaf || docx_parent369(f,p,leaf,&dir) || scan_docx369(f,dir,leaf,&e,0,0)!=1)
        return -1;
    u32 c=entry_cluster(e.data),size=le(e.data+28);
    if (size && !valid(f,c)) return -1;
    *out=(fatfile){f,c,size,0,e.lba,e.off,0,0};
    if (attr) *attr=e.data[11];
    return 0;
}

/* Place the entire new LFN sequence and alias in one sector. If an end
 * marker is in the last few slots, publish the next sector first, then
 * retire the old marker. A partially completed save cannot cross-link. */
typedef struct {
    u32 lba,off,end_lba,end_off;
    int clear,at_end,advance;
} lfn_place369;

static int docx_place369(fat32 *f,u32 c,unsigned need,lfn_place369 *out)
{
    u8 b[512];
    for (u32 hops=0;valid(f,c)&&hops<f->clusters;++hops) {
        for (u32 s=0;s<f->spc;++s) {
            u32 l=f->data+(c-2)*f->spc+s;
            if (f->read(f->ctx,l,b)) return -1;
            unsigned run=0;
            for (u32 o=0;o<512;o+=32) {
                if (!b[o]) {
                    unsigned start=o-32*run;
                    if ((512-start)/32>need) {
                        *out=(lfn_place369){.lba=l,.off=start,.at_end=1};
                        return 0;
                    }
                    u32 next_lba=l+1;
                    if (s+1==f->spc) {
                        u32 n;
                        if (next(f,c,&n)) return -1;
                        if (n>=0xffffff8 && (alloc_from(f,c+1,&n)||setnext(f,c,n))) return -1;
                        if (!valid(f,n) || n==c) return -1;
                        next_lba=f->data+(n-2)*f->spc;
                    }
                    *out=(lfn_place369){.lba=next_lba,.end_lba=l,.end_off=o,
                                        .clear=1,.at_end=1,.advance=1};
                    return 0;
                }
                if (b[o]==229) {
                    if (++run==need) {
                        *out=(lfn_place369){.lba=l,.off=o+32-32*need};
                        return 0;
                    }
                } else run=0;
            }
        }
        u32 n;
        if (next(f,c,&n)) return -1;
        if (n>=0xffffff8) {
            if (alloc_from(f,c+1,&n)||setnext(f,c,n)) return -1;
            *out=(lfn_place369){.lba=f->data+(n-2)*f->spc,.clear=1,.at_end=1};
            return 0;
        }
        c=n;
    }
    return -1;
}

int fat_publish_docx369(fat32 *f,const char *from,const char *to,int replace)
{
    const char *leaf=docx_path369(to),*source;
    u32 dir,dst,l,o;
    u8 entry[32];
    docx_entry369 e;
    if (!f->write || !leaf || docx_parent369(f,to,leaf,&dst) ||
        parent(f,from,&dir,&source) || dir!=dst ||
        find117(f,dir,source,entry,&l,&o)!=1 || (entry[11]&25)) return -1;
    int found=scan_docx369(f,dst,leaf,&e,0,0);
    if (found<0 || !!found!=!!replace) return -1;
    if (found) return replace_entry117(f,entry,l,o,e.data,e.lba,e.off);

    u16 name[DOCX_LEAF_CAP369+1];
    unsigned len=0,hash=0;
    for (const char *p=leaf;*p;) {
        unsigned code=lfn_utf8_get369(&p);
        if (!code) return -1;
        hash=31*hash+lfn_upper369(code);
        if (code>=0x10000) {
            name[len++]=(u16)(0xd800+((code-0x10000)>>10));
            code=0xdc00+((code-0x10000)&1023);
        }
        name[len++]=(u16)code;
    }
    char alias[12]="DX000000DOC";
    unsigned available=0;
    for (unsigned i=0;i<256;++i) {
        static const char digits[]="0123456789ABCDEF";
        for (unsigned j=0;j<6;++j) alias[7-j]=digits[((hash+i)>>(4*j))&15];
        found=find117(f,dir,alias,e.data,&e.lba,&e.off);
        if (found<0) return -1;
        if (!found) { available=1; break; }
    }
    if (!available) return -1;
    unsigned entries=(len+12)/13;
    lfn_place369 place;
    if (docx_place369(f,dir,entries+1,&place)) return -1;
    u8 b[512],target[512],end[512];
    if (f->read(f->ctx,l,b)) return -1;
    u8 *sector=place.lba==l?b:target;
    if (place.clear) {
        for (unsigned i=0;i<512;++i) sector[i]=0;
    } else if (place.lba!=l && f->read(f->ctx,place.lba,sector)) return -1;
    if (place.advance && place.end_lba!=l && f->read(f->ctx,place.end_lba,end)) return -1;
    u8 *out=sector+place.off;
    unsigned sum=lfn_sum369((const u8 *)alias);
    for (unsigned i=entries;i;--i,out+=32) {
        for (unsigned j=0;j<32;++j) out[j]=0;
        out[0]=(u8)(i|(i==entries?64:0)); out[11]=15; out[13]=(u8)sum;
        for (unsigned j=0;j<13;++j) {
            unsigned k=13*(i-1)+j, c=k<len?name[k]:k==len?0:0xffff;
            out[lfn_fields369[j]]=(u8)c; out[lfn_fields369[j]+1]=(u8)(c>>8);
        }
    }
    for (unsigned j=0;j<32;++j) out[j]=j<11?(u8)alias[j]:entry[j];
    if (place.at_end && out+32<sector+512) out[32]=0;
    b[o]=229;
    /* When the marker shares the temp sector, wait for the data entry
       to be written before exposing it, with the temporary entry detached. */
    if (f->write(f->ctx,l,b) || (place.lba!=l && f->write(f->ctx,place.lba,sector))) goto lock;
    if (place.advance) {
        u8 *marker=place.end_lba==l?b:end;
        for (unsigned i=place.end_off;i<512;i+=32) marker[i]=229;
        if (f->write(f->ctx,place.end_lba,marker)) goto lock;
    }
    return 0;
lock:
    f->write=0;
    return -1;
}
