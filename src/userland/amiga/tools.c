#include "adf.h"
#include "../netapps/common.h"
#include "../shell32/abi.h"
#ifndef AMIGA_TOOL_ROLE
#define AMIGA_TOOL_ROLE 0
#endif
static char file[12];
static int formatting179;
static unsigned allocated179, format_bytes297=ADF_BYTES, image_blocks297=ADF_BLOCKS;
static int replace297;
static unsigned format_ffs297;
static char replacement297[12];
#define AMIGA_IMAGE_DIR297 "AMIGA      /ADF        "
typedef struct {char file[12];unsigned blocks;} image297;
static unsigned skip, seen, emitted;
static int graphical;
static char directory[128];
static int pack(const char *s)
{
    unsigned n = 0, e = 0;
    for (unsigned i = 0; i < 11; i++)
        file[i] = ' ';
    file[11] = 0;
    while (*s && *s != '.')
    {
        int c = up70(*s++);
        if (n == 8 || !((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-'))
            return 0;
        file[n++] = c;
    }
    if (!n || *s++ != '.')
        return 0;
    while (*s)
    {
        if (e == 3)
            return 0;
        file[8 + e++] = up70(*s++);
    }
    return e==3&&(file[8]=='A'||file[8]=='H')&&file[9]=='D'&&file[10]=='F';
}
static void req(rede_request54 *r, unsigned op)
{
    *r = (rede_request54){0};
    r->version = REDE54_ABI;
    r->op = op;
    const char prefix[]=AMIGA_IMAGE_DIR297 "/";
    for(unsigned i=0;i<24;i++)r->path[i]=prefix[i];
    for(unsigned i=0;i<12;i++)r->path[24+i]=file[i];
}
static int io(unsigned op, unsigned n, void *b)
{
    rede_request54 r;
    req(&r, op);
    r.offset = n * 512;
    r.length = 512;
    r.buffer = (uint32_t)(uintptr_t)b;
    return !RedeFsCall(&r) && r.result == 512;
}
static unsigned select_file177(void *c){
    if(!c)return image_blocks297;
    image297 *v=c;for(unsigned i=0;i<12;i++)file[i]=v->file[i];return v->blocks;
}
static int rd(void *c,unsigned n,unsigned char *b){return n<select_file177(c)&&io(R54_READ,n,b);}
static int wr(void *c,unsigned n,const unsigned char *b){return n<select_file177(c)&&io(R54_WRITE,n,(void *)b);}
static int directory297(const char *path,int create){
    rede_request54 r={.version=REDE54_ABI,.op=R54_DIR};
    for(unsigned i=0;path[i];i++)r.path[i]=path[i];
    if(!RedeFsCall(&r))return 1;
    if(!create)return 0;
    r.op=R54_MKDIR;return !RedeFsCall(&r);
}
static int valid_size297(unsigned size){
    return file[8]=='A'?(size==ADF_BYTES||size==2*ADF_BYTES):
        size>=2u*1024u*1024u&&size<=ADF_MAX_BYTES297&&!(size%512);
}
static int visit(void *c, const char *s, int dir, unsigned size)
{
    rede_app70 *r = c;
    if (seen++ < skip)
        return 1;
    if (r->length + len70(s) + 24 >= APP70_OUT)
        return 0;
    if (graphical)
    {
        out70(r, dir ? "D" : "F");
        out70(r, s);
        out70(r, "\n");
        emitted++;
        return 1;
    }
    out70(r, s);
    out70(r, dir ? " <DIR>\n" : " ");
    if (!dir)
    {
        num70(r, size);
        out70(r, " bytes\n");
    }
    emitted++;
    return 1;
}
static int listing(rede_app70 *r)
{
    adf174 d = {0, rd, wr,image_blocks297};
    seen = emitted = 0;
    if (graphical && !skip)
    {
        unsigned free, total;
        if (!adf_space(&d, &free, &total))
            return fail70(r, "Invalid ADF bitmap");
        out70(r, "S");
        num70(r, free);
        out70(r, "/");
        num70(r, total);
        out70(r, "\n");
    }
    int rc = adf_dir(&d, directory, visit, r);
    skip += emitted;
    if (!rc)
        return fail70(r, "DIR failed (path, invalid image or I/O error)");
    if (rc == 2)
    {
        r->status = APP70_RUNNING;
        return 0;
    }
    if (!skip && !graphical)
        out70(r, "Empty directory.\n");
    return done70(r);
}
static char *field177(char *s)
{
    while (*s && *s != 31)
        s++;
    if (!*s)
        return 0;
    *s = 0;
    return s + 1;
}
/* Explicit carrier file transfers. The image itself is always accessed via
 * req(), never by this carrier-file helper. No raw device or image path is
 * accepted as a carrier target. */
static int carrier_path297(const char *p,char *out){
    if(up70(p[0])=='C'&&p[1]==':')p+=2;
    if(*p=='/'||*p=='\\')p++;
    unsigned at=0;
    while(*p){
        if(at+12>255)return 0;
        unsigned n=0,e=0;int ext=0;for(unsigned i=0;i<11;i++)out[at+i]=' ';
        while(*p&&*p!='/'&&*p!='\\'){
            int c=up70(*p++);if(c=='.'&&!ext&&n){ext=1;continue;}
            if(!((c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'))return 0;
            if(ext){if(e==3)return 0;out[at+8+e++]=(char)c;}else{if(n==8)return 0;out[at+n++]=(char)c;}
        }
        if(!n||(ext&&!e))return 0;
        at+=11;if(*p){out[at++]='/';p++;if(!*p)return 0;}
    }
    if(!at)return 0;
    out[at]=0;
    const char prefix[]=AMIGA_IMAGE_DIR297;unsigned i=0;
    while(i<23&&out[i]==prefix[i])i++;
    return i!=23;
}
typedef struct{char path[256];unsigned offset,size;} carrier297;
static int carrier_call297(carrier297 *c,unsigned op,void *buf,unsigned n,rede_request54 *r){
    *r=(rede_request54){.version=REDE54_ABI,.op=op,.offset=c->offset,.length=n,.buffer=(uint32_t)(uintptr_t)buf};
    for(unsigned i=0;i<=len70(c->path);i++)r->path[i]=c->path[i];
    return !RedeFsCall(r);
}
static int carrier_read297(void *ctx,unsigned char *b,unsigned n){
    carrier297 *c=ctx;rede_request54 r;
    if(n>c->size-c->offset||!carrier_call297(c,R54_READ,b,n,&r)||r.result!=n)return 0;
    c->offset+=n;return 1;
}
static int carrier_write297(void *ctx,const unsigned char *b,unsigned n){
    carrier297 *c=ctx;rede_request54 r;
    if(n>0xffffffffu-c->offset||!carrier_call297(c,R54_EXTEND,(void *)b,n,&r)||r.result!=n)return 0;
    c->offset+=n;return 1;
}
static int import_export297(rede_app70 *r,adf174 *d,char mode,char *p){
    char *fat=field177(p);carrier297 c={{0},0,0};rede_request54 q;
    if(!fat||!carrier_path297(fat,c.path))return fail70(r,"Use a C: 8.3 file outside /AMIGA/ADF");
    if(mode=='I'){
        if(!carrier_call297(&c,R54_OPEN,0,0,&q))return fail70(r,"Import source not found");
        c.size=q.size;
        if(!adf_write_file297(d,p,c.size,carrier_read297,&c)||c.offset!=c.size)return fail70(r,"Import failed (name, space or I/O)");
        out70(r,"Imported.\n");return done70(r);
    }
    if(carrier_call297(&c,R54_OPEN,0,0,&q))return fail70(r,"Export target already exists");
    char target[256];unsigned l=len70(c.path),start=0;
    for(unsigned i=0;i<=l;i++){target[i]=c.path[i];if(c.path[i]=='/')start=i+1;}
    unsigned made=0;
    for(unsigned i=0;i<256;i++){
        const char leaf[]="AE000000TMP";static const char hex[]="0123456789ABCDEF";
        for(unsigned j=0;j<12;j++)c.path[start+j]=leaf[j];
        c.path[start+6]=hex[i>>4];c.path[start+7]=hex[i&15];
        if(eq70(c.path,target))continue;
        if(carrier_call297(&c,R54_CREATE,0,0,&q)){made=1;break;}
    }
    if(!made)return fail70(r,"Cannot create export temporary file");
    if(!adf_read_file(d,p,carrier_write297,&c)||!carrier_call297(&c,R54_OPEN,0,0,&q)||q.size!=c.offset||
       !carrier_call297(&c,R54_RENAME117,target,l+1,&q)){
        if(!carrier_call297(&c,R54_DELETE,0,0,&q))return fail70(r,"Export failed; temporary file retained");
        return fail70(r,"Export failed");
    }
    out70(r,"Exported.\n");return done70(r);
}
#include "../shell32/transfer298.h"
static image297 transfer_src298,transfer_dst298;
static adf174 transfer_a298;
static char transfer_path298[128];
static unsigned transfer_mode298,transfer_inside298;
static tm_progress298 transfer_progress298;
static unsigned transfer_clock298(void){rede_request54 r={.version=REDE54_ABI,.op=R54_CLOCK298};return RedeFsCall(&r)?0:r.result;}
static int transfer_step298(rede_app70 *r){
    adf_transfer298 info;int rc=adf_clone_step298(&info);
    if(!rc){transfer_mode298=0;return fail70(r,"Copy failed (space, invalid tree or I/O error)");}
    transfer_progress298.bytes=info.bytes;transfer_progress298.files=info.files;transfer_progress298.dirs=info.dirs;
    unsigned now=transfer_clock298();if(now&&transfer_progress298.started)transfer_progress298.seconds=(now+86400u-transfer_progress298.started)%86400u;
    /* Private worker reply; APP70 prompt is otherwise unused by FILEOP. */
    unsigned metrics[5]={info.bytes,info.total,info.files,info.dirs,tm_rate298(&transfer_progress298)};
    r->prompt[0]='T';r->prompt[1]='3';r->prompt[2]='0';r->prompt[3]='0';
    for(unsigned i=0;i<5;i++)for(unsigned j=0;j<4;j++)r->prompt[4+i*4+j]=(char)(metrics[i]>>(j*8));
    if(rc==1){unsigned move=transfer_mode298=='M'&&!transfer_inside298;transfer_mode298=0;
        if(move&&!adf_remove(&transfer_a298,transfer_path298))return fail70(r,"Copy succeeded, source retained (delete failed)");
        out70(r,move?"Moved.\n":"Copied.\n");return done70(r);}
    unsigned percent=info.total? (info.total<1024?info.bytes*100u/info.total:(info.bytes>>8)*100u/(info.total>>8)):0;
    out70(r,"T");num70(r,percent);out70(r," ");num70(r,info.bytes>>10);out70(r," KiB | ");num70(r,tm_rate298(&transfer_progress298));out70(r," KiB/s | Esc Cancel");r->status=APP70_RUNNING;return 0;
}
static int transfer177(rede_app70 *r, char *p)
{
    image297 src={{0},image_blocks297},dst={{0},0};
    for(unsigned i=0;i<12;i++)src.file[i]=file[i];
    adf174 a={&src,rd,wr,src.blocks},b={&dst,rd,wr,0};
    unsigned mode = (unsigned char)*p++;
    if(mode=='I'||mode=='E')return import_export297(r,&a,(char)mode,p);
    if (mode == 'D')
    {
        if (!adf_remove(&a, p))
            return fail70(r, "Delete failed (protected, invalid or I/O error)");
        out70(r, "Deleted.\n");
        return done70(r);
    }
    char *target = field177(p);
    if (!target)
        return fail70(r, "Invalid transfer arguments");
    char *path = field177(target);
    if (!path || !pack(target))
        return fail70(r, "Invalid target image");
    for (unsigned i = 0; i < 12; i++)
        dst.file[i] = file[i];
    rede_request54 q;
    req(&q, R54_OPEN);
    if (RedeFsCall(&q) || !valid_size297(q.size))
        return fail70(r, "Target ADF not found");
    dst.blocks=b.blocks=q.size/512;
    int same = eq70(src.file,dst.file), inside = 0;
    if (mode == 'M' && same)
    {
        char parent[128];
        unsigned len = len70(p), split = 0;
        if (len >= sizeof parent)
            return fail70(r, "Invalid source path");
        for (unsigned i = 0; i < len; i++)
            if (p[i] == '/')
                split = i;
        for (unsigned i = 0; i < split; i++)
            parent[i] = p[i];
        parent[split] = 0;
        if (eq70(parent, path))
        {
            out70(r, "Already in target directory.\n");
            return done70(r);
        }
        inside = adf_inside(&a, p, path);
        if (inside < 0)
            return fail70(r, "Invalid move destination");
    }
    if(mode!='C'&&mode!='M')return fail70(r,"Invalid transfer mode");
    if(len70(p)>=sizeof transfer_path298)return fail70(r,"Invalid source path");
    for(unsigned i=0;i<=len70(p);i++)transfer_path298[i]=p[i];
    transfer_src298=src;transfer_dst298=dst;a.ctx=&transfer_src298;b.ctx=&transfer_dst298;transfer_a298=a;
    if(!adf_clone_begin298(&a,p,&b,path))return fail70(r,"Copy failed (space, invalid tree or I/O error)");
    transfer_mode298=mode;transfer_inside298=inside;transfer_progress298=(tm_progress298){0,0,0,transfer_clock298(),0};
    return transfer_step298(r);
}
static int format_fail179(rede_app70 *r)
{
    rede_request54 q;
    formatting179 = 0;
    req(&q, R54_DELETE);
    if (RedeFsCall(&q))
        return fail70(r, "ADF format failed; incomplete file could not be removed");
    return fail70(r, "ADF format failed");
}
static int format_progress179(rede_app70 *r, unsigned percent)
{
    out70(r, "P");
    num70(r, percent);
    r->status = APP70_RUNNING;
    return 0;
}
static int format_step179(rede_app70 *r)
{
    if (allocated179 < format_bytes297)
    {
        rede_request54 q;
        req(&q, R54_TRUNCATE);
        unsigned n = allocated179 + (format_bytes297>32u*1024u*1024u?1024u:128u) * 1024u;
        if (n > format_bytes297)
            n = format_bytes297;
        q.length = n;
        if (RedeFsCall(&q) || q.size != n)
            return format_fail179(r);
        allocated179 = n;
        return format_progress179(r, (allocated179/512u) * 95u / (format_bytes297/512u));
    }
    if (allocated179 == format_bytes297)
    {
        adf174 d = {0, rd, wr,image_blocks297};
        if (!adf_format_empty297(&d,"Empty",format_ffs297) || !adf_probe(&d))
            return format_fail179(r);
        if(replace297){
            rede_request54 q,t;req(&q,R54_REPLACE117);
            for(unsigned i=0;i<12;i++)file[i]=replacement297[i];
            req(&t,R54_OPEN);
            for(unsigned i=0;i<12;i++)file[i]=q.path[24+i];
            q.buffer=(uint32_t)(uintptr_t)t.path;q.length=36;
            if(RedeFsCall(&q))return format_fail179(r);
            for(unsigned i=0;i<12;i++)file[i]=replacement297[i];
        }
        allocated179++;
        return format_progress179(r, 100);
    }
    formatting179 = 0;
    out70(r,format_ffs297?"FFS image created.\n":"OFS image created.\n");
    return done70(r);
}
#ifdef _WIN32
/* SYS: is a read-only alias of the actual ISO application directory. */
static int sys_dir181(rede_app70 *r)
{
    rede_cd56 q = {0};
    const char *p = "D:/AMIGA/APPS";
    for (unsigned i = 0; p[i]; i++)
        q.path[i] = p[i];
    for (unsigned i = 0; i < 64; i++)
    {
        if (RedeCdNext(&q))
            return fail70(r, "SYS: unavailable");
        if (!q.result)
            return done70(r);
        if (eq70(q.name, ".") || eq70(q.name, ".."))
            continue;
        if (r->length + len70(q.name) + 2 >= APP70_OUT)
            return fail70(r, "SYS: listing too long");
        out70(r, q.name);
        out70(r, "\n");
    }
    return fail70(r, "SYS: listing limit");
}
#endif
int app_entry(rede_app70 *r)
{
#ifdef _WIN32
    if (r->op == APP70_START && AMIGA_TOOL_ROLE == 3 && eq70(r->input, ":SYS"))
        return sys_dir181(r);
#endif
    if(r->op==APP70_STOP&&transfer_mode298){adf_clone_cancel298();transfer_mode298=0;return fail70(r,"Transfer cancelled");}
    if (r->op == APP70_STEP)
        return transfer_mode298?transfer_step298(r):formatting179 ? format_step179(r) : listing(r);
    if (r->op != APP70_START)
        return done70(r);
    char *p = r->input;
    while (*p && *p != '|')
        p++;
    if (*p != '|')
        return fail70(r, "Missing image/path separator");
    *p++ = 0;
    if (!pack(r->input))
        return fail70(r, "ADF filename must use 8.3 format");
    rede_request54 q = {0};
    q.version = REDE54_ABI;
    q.op = R54_MOUNT;
    q.flags=REDE290_MOUNT_REUSE;
    if (RedeFsCall(&q))
    {
        if (q.result == D115_BLANK)
            return fail70(r, "C: blank disk; prepare the FAT32 carrier separately");
        if (q.result == D115_SIGNATURE)
            return fail70(r, "C: not a ReactOS DE FAT32 carrier");
        if (q.result == D115_MIRROR)
            return fail70(r, "C: FAT32 mirror mismatch");
        return fail70(r, "C: FAT32 unavailable");
    }
    int format=AMIGA_TOOL_ROLE==1||(!AMIGA_TOOL_ROLE&&eq70(r->program,"FORMAT.EXE"));
    if(!directory297("AMIGA      ",format)||!directory297(AMIGA_IMAGE_DIR297,format))
        return fail70(r,"/AMIGA/ADF unavailable");
    req(&q,R54_OPEN);int exists=!RedeFsCall(&q);unsigned oldsize=q.size;
    if(format){
        replace297=eq70(p,"ERASE");
        unsigned bytes=file[8]=='A'?ADF_BYTES:16u*1024u*1024u;
        format_ffs297=file[8]=='H';
        if(replace297){
            if(!exists||!valid_size297(oldsize))return fail70(r,"ERASE requires an existing valid image");
            image_blocks297=oldsize/512;adf174 old={0,rd,wr,image_blocks297};
            if(!adf_probe(&old))return fail70(r,"ERASE refused: unsupported image");
            bytes=oldsize;format_ffs297=(unsigned)adf_kind297(&old);
        }else if(*p){
            if(*p>='0'&&*p<='9'){
                unsigned mib=0;while(*p>='0'&&*p<='9'&&mib<=256)mib=mib*10+(unsigned)(*p++-'0');
                if(file[8]!='H'||mib<2||mib>256||(*p&&*p!=' '))return fail70(r,"Hardfile size: 2..256 MiB");
                bytes=mib*1024u*1024u;while(*p==' ')p++;
            }
            if(*p){if(eq70(p,"OFS"))format_ffs297=0;else if(eq70(p,"FFS"))format_ffs297=1;else return fail70(r,"Use OFS or FFS");}
        }
        if(exists&&!replace297)return fail70(r,"Image already exists; use ERASE to reformat the image only");
        if(replace297){
            for(unsigned i=0;i<12;i++)replacement297[i]=file[i];
            unsigned made=0;
            for(unsigned i=0;i<256;i++){
                static const char hex[]="0123456789ABCDEF";const char temp[]="AF000000TMP";
                for(unsigned j=0;j<12;j++)file[j]=temp[j];
                file[6]=hex[i>>4];file[7]=hex[i&15];
                req(&q,R54_CREATE);if(!RedeFsCall(&q)){made=1;break;}
            }
            if(!made)return fail70(r,"Cannot create temporary image");
        }else{req(&q,R54_CREATE);if(RedeFsCall(&q))return fail70(r,"Cannot create image");}
        format_bytes297=bytes;image_blocks297=bytes/512;formatting179=1;allocated179=0;
        return format_progress179(r,0);
    }
    if(!exists||!valid_size297(oldsize))return fail70(r,"ADF/HDF not found or invalid size");
    image_blocks297=oldsize/512;adf174 d={0,rd,wr,image_blocks297};
    if (!adf_probe(&d))
        return fail70(r, "Invalid or unsupported ADF/HDF (OFS/FFS/bitmap)");
    if (AMIGA_TOOL_ROLE == 5 || (!AMIGA_TOOL_ROLE && eq70(r->program, "FILEOP.EXE")))
        return transfer177(r, p);
    if (AMIGA_TOOL_ROLE == 4 || (!AMIGA_TOOL_ROLE && eq70(r->program, "MOUNT.EXE")))
    {
        out70(r,adf_kind297(&d)==1?"Image mounted (FFS).\n":"Image mounted (OFS).\n");
        return done70(r);
    }
    int dir_tool = AMIGA_TOOL_ROLE == 3 || (!AMIGA_TOOL_ROLE && eq70(r->program, "DIR.EXE"));
    if (dir_tool && eq70(p, ":MOUNT"))
    {
        out70(r,adf_kind297(&d)==1?"Image mounted (FFS).\n":"Image mounted (OFS).\n");
        return done70(r);
    }
    if (dir_tool && p[0] == ':' && p[1] == 'C' && p[2] == 'D' && p[3] == '/')
    {
        if (!adf_isdir(&d, p + 4))
            return fail70(r, "Directory not found");
        return done70(r);
    }
    if (AMIGA_TOOL_ROLE == 2 || (!AMIGA_TOOL_ROLE && eq70(r->program, "MKDIR.EXE")))
    {
        if (!adf_mkdir(&d, p))
            return fail70(r, "MKDIR failed (path, duplicate, bitmap or I/O error)");
        out70(r, "Directory created.\n");
        return done70(r);
    }
    graphical = p[0] == ':' && p[1] == 'G' && p[2] == 'U' && p[3] == 'I' && p[4] == '/';
    if (graphical)
        p += 5;
    if (len70(p) >= sizeof directory)
    {
        return fail70(r, "Path too long");
    }
    unsigned i = 0;
    do
    {
        directory[i] = p[i];
    } while (p[i++]);
    skip = 0;
    return listing(r);
}
