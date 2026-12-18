#ifndef REDE_CACHE267_H
#define REDE_CACHE267_H
#include "bytecode267.h"
#include "opcodes267.h"
#include "../../common/dbwire267.h"
static db_blob267 image267;
static db_wire267 wire267;
static db_inputs267 inputs267;
static int tracking267;
static int same267(const char *a, const char *b)
{
    while (*a && pp_upper218(*a) == pp_upper218(*b))
    {
        a++;
        b++;
    }
    return !*a && !*b;
}
static void move267(void *dst, const void *src, unsigned n)
{
    unsigned char *a = dst;
    const unsigned char *b = src;
    while (n--)
        *a++ = *b++;
}
void db_volatile267(void)
{
    if (tracking267)
        inputs267.volatile_input = 1;
}
void db_track267(const char *path, const unsigned char *src, unsigned n)
{
    if (!tracking267)
        return;
    unsigned hash = db_hash267(src, n);
    for (unsigned i = 0; i < inputs267.count; i++)
    {
        db_input267 *v = &inputs267.item[i];
        if (same267(path, v->path))
        {
            if (v->size != n || v->hash != hash)
                db_volatile267();
            return;
        }
    }
    if (inputs267.count == PP218_FILES)
    {
        db_volatile267();
        return;
    }
    db_input267 *v = &inputs267.item[inputs267.count++];
    *v = (db_input267){.size = n, .hash = hash};
    move267(v->path, path, pp_len218(path) + 1);
}
static void reset_image267(void)
{
    if (image267.data)
        do_free248(image267.data);
    image267 = (db_blob267){0};
    wire267 = (db_wire267){0};
    tracking267 = 0;
}
static int name267(const char *root, char *dest)
{
    unsigned n = pp_len218(root);
    if (n < 7 || pp_upper218(root[0]) != 'C' || root[n - 4] != '.' || !pp_pack218(root, dest, 0))
        return 0;
    int form = same267(root + n - 3, "WFM");
    if (!form && !same267(root + n - 3, "PRG"))
        return 0;
    move267(dest, root, n + 1);
    move267(dest + n - 3, form ? "WFO" : "PRO", 4);
    return 1;
}
#ifdef REDE_DBRUN267
#include "../../common/dbarg268.h"
/* The command names a bytecode file, not a source cache key. Neither
   dependency freshness nor the original compilation path is required. */
static const char *read_command268(const char *path, unsigned drive, unsigned media)
{
    reset_image267();
    if ((drive != 'C' && drive != 'D' && drive != 'E') || (unsigned char)path[0] != drive ||
        path[1] != ':' || path[2] != '/' || !db_kind268(path))
        return "Expected a .PRO or .WFO file.";
    pp_drive218 = drive;
    pp_media218 = media;
    wire267.mode = DB_EXPLICIT267;
    if (!pp_read_path266(drive, media, path, 0x7fffffffu, &image267.data, &image267.size))
        return "Cannot read bytecode file.";
    return 0;
}
static unsigned reserve267(const db_wire267 *w)
{
    if (image267.data || !w->size || w->size > 0x7fffffffu || w->mode > DB_EXPLICIT267)
        return 0;
    image267.data = do_alloc248(w->size);
    if (!image267.data)
        return 0;
    image267.size = w->size;
    wire267 = *w;
    pp_drive218 = w->drive;
    pp_media218 = w->media;
    return (unsigned)(uintptr_t)image267.data;
}
static const char *decode_error268;
static int launch267(db_program *vm267, pp218 *pp)
{
    decode_error268 = 0;
    int ok = db_decode267(vm267, pp, image267.data, image267.size);
    if (!ok)
    {
        db_header267 h;
        unsigned offset;
        decode_error268 = "Invalid bytecode or insufficient memory.";
        if (db_select267(image267.data, image267.size, &h, &offset) == 2)
#ifdef REDE_DBASEW262
            decode_error268 = "File contains no WIN32 bytecode.";
#else
            decode_error268 = "File contains no DOS32 bytecode.";
#endif
    }
    do_free248(image267.data);
    image267 = (db_blob267){0};
    if (!ok)
        return 0;
    connect_do248(vm267, pp);
    db_execute(vm267);
    return 1;
}
#else
static db_blob267 previous267;
static char output_path267[256];
static int owned267;
#if defined(_WIN32) || defined(REDE_CACHE296_TEST)
/* R54_DATE193 offset=1: FAT write date/time + size. Zero date or ambiguous
 * equal timestamps fall back to content hashes. Only fixed C: is cached. */
static unsigned stamp_file296(const char *path,unsigned *size)
{
    rede_request54 r={.version=REDE54_ABI,.op=R54_DATE193,.offset=1};
    if(path[0]!='C'||path[1]!=':'||path[2]!='/'||!pp_pack218(path,r.path,0)||RedeFsCall(&r))return 0;
    *size=r.size;return r.result>>16?r.result:0;
}
static unsigned decimal296(const char *s,unsigned n)
{
    unsigned v=0;while(n--){if(*s<'0'||*s>'9')return ~0u;v=v*10+(unsigned)(*s++-'0');}return v;
}
static unsigned header_stamp296(const db_header267 *h)
{
    unsigned y=decimal296(h->date,4),m=decimal296(h->date+5,2),d=decimal296(h->date+8,2);
    unsigned a=decimal296(h->time,2),b=decimal296(h->time+3,2),c=decimal296(h->time+6,2);
    if(y<1980||y>2107||!m||m>12||!d||d>31||a>23||b>59||c>59||h->date[4]!='-'||h->date[7]!='-'||h->time[2]!=':'||h->time[5]!=':')return 0;
    return (((y-1980)*512+m*32+d)<<16)|(a<<11)|(b<<5)|(c/2);
}
/* -1 stale, 0 require hashes, 1 all input timestamps strictly older. */
static int age296(unsigned off,const db_header267 *h,const char *root)
{
    unsigned size=0,stamp=stamp_file296(output_path267,&size),built=header_stamp296(h);
    if(!stamp||!built||size!=previous267.size||!h->inputs||h->flags)return 0;
    if(built<stamp)stamp=built;
    int certain=1;
    for(unsigned i=0;i<h->inputs;i++){
        db_input267 v;move267(&v,previous267.data+off+h->dependencies+i*sizeof v,sizeof v);
        if(v.path[255]||!v.path[0]||(!i&&!same267(root,v.path)))return -1;
        unsigned n=0,t=stamp_file296(v.path,&n);
        if(!t){certain=0;continue;}
        if(n!=v.size)return -1;
        if((t>>16)>(stamp>>16))return -1;
        if((t>>16)==(stamp>>16) && (!(t&65535u)||!(stamp&65535u))){certain=0;continue;}
        if(t>stamp)return -1;
        if(t==stamp)certain=0;
    }
    return certain;
}
#endif
static int fresh267(unsigned offset, db_header267 *h, const char *root, const unsigned char *src,
                    unsigned n)
{
    if (!h->inputs || h->flags)
        return 0;
    for (unsigned i = 0; i < h->inputs; i++)
    {
        db_input267 v;
        move267(&v, previous267.data + offset + h->dependencies + i * sizeof v, sizeof v);
        if (v.path[255] || !v.path[0])
            return 0;
        if (!i)
        {
            if (!same267(root, v.path) || v.size != n || v.hash != db_hash267(src, n))
                return 0;
        }
        else
        {
            unsigned char *p = 0;
            unsigned size = 0;
            if (!v.path[1] || v.path[1] != ':' || v.path[2] != '/' ||
                !pp_read_path266(pp_drive218, pp_media218, v.path, PP218_CAP, &p, &size))
                return 0;
            int ok = size == v.size && db_hash267(p, size) == v.hash;
            do_free248(p);
            if (!ok)
                return 0;
        }
    }
    return 1;
}
static void discard_previous267(void)
{
    if (previous267.data)
        do_free248(previous267.data);
    previous267 = (db_blob267){0};
}
/* Only a matching, owned cache may be replaced. The kernel checks that its
   bytes have not changed between the probe and the final atomic rename. */
static int probe267(const char *root, const unsigned char *src, unsigned n, int direct)
{
    reset_image267();
    discard_previous267();
    owned267 = 0;
    inputs267.count = inputs267.volatile_input = 0;
    tracking267 = 1;
    if (!name267(root, output_path267))
    {
        output_path267[0] = 0;
        return 0;
    }
    if (!pp_read_path266(pp_drive218, pp_media218, output_path267, 0x7fffffffu, &previous267.data,
                         &previous267.size))
        return 0;
    db_header267 h;
    unsigned offset;
    int selected = db_select267(previous267.data, previous267.size, &h, &offset);
    if (!selected)
        return 0;
    if (h.inputs)
    {
        db_input267 v;
        move267(&v, previous267.data + offset + h.dependencies, sizeof v);
        owned267 = !v.path[255] && same267(v.path, root);
    }
    if (!owned267 || selected != 1) return 0;
    if(!direct){
#if defined(_WIN32) || defined(REDE_CACHE296_TEST)
        int age=age296(offset,&h,root);
        if(age<0)return 0;
        /* An unsaved editor buffer must always be compared with its contents. */
        if(!src){if(age!=1)return 0;}
        else if(!fresh267(offset,&h,root,src,n))return 0;
#else
        if(!src || !fresh267(offset,&h,root,src,n))return 0;
#endif
    }
    tracking267 = 0;
    image267 = previous267;
    previous267 = (db_blob267){0};
    wire267.mode = direct ? DB_EXPLICIT267 : DB_HIT267;
    return 1;
}
static int publish267(void)
{
    if (!output_path267[0] || (previous267.data && !owned267))
        return 0;
    db_blob267 combined;
    if (!db_pair267(image267, previous267, &combined))
        return 0;
    static rede_store250 d;
    d = (rede_store250){(uint32_t)(uintptr_t)combined.data, (uint32_t)(uintptr_t)previous267.data,
                        previous267.data ? previous267.size + 1 : 0};
    rede_request54 r = {.version = REDE54_ABI,
                        .op = R54_STORE250,
                        .length = combined.size,
                        .buffer = (uint32_t)(uintptr_t)&d};
    int ok = pp_pack218(output_path267, r.path, 0);
#ifdef REDE_DBASEW262
    if (db_break263())
        ok = 0;
#endif
    if (ok)
        ok = !RedeFsCall(&r) && r.result == combined.size;
    if (combined.data != image267.data)
        do_free248(combined.data);
    return ok;
}
static int finish267(db_program *p, pp218 *pp, int persist)
{
    /* Resolve static DO targets once into their own VM ranges. Missing DO files
    remain lazy so unreachable code and TRY/CATCH retain their semantics. */
    connect_do248(p, pp);
    for (unsigned k = 0; k < p->code_count; k++)
    {
        db_instruction *j = &DB_INS262(p, k);
        if (j->op != OP_DO)
            continue;
        db_exception e;
        if (!load_do248(p, db_module_at248(p, k), DB_STR262(p, j->a), j->line, &e))
            db_volatile267();
    }
    if (pp->breaks)
        db_volatile267();
    tracking267 = 0;
    int ok = db_encode267(p, pp, &inputs267, &image267);
    if (ok && persist && publish267())
        wire267.mode = DB_SAVED267;
    discard_previous267();
    return ok;
}
static unsigned handoff267(void)
{
    wire267.version = DB_READY267;
    wire267.size = image267.size;
    wire267.address = (unsigned)(uintptr_t)image267.data;
    wire267.drive = pp_drive218;
    wire267.media = pp_media218;
    return (unsigned)(uintptr_t)&wire267;
}
#endif
#endif
