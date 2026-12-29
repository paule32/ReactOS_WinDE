/* Small, bounded BASIC V2-style interpreter, not a 6510 ROM emulator. */
#define B185_LINES 128
#define B185_VARS (26*37)
typedef struct
{
    unsigned number;
    char text[81];
} BasicLine;
static BasicLine basic_lines[B185_LINES];
static int basic_count, basic_running, basic_pc, basic_offset, basic_error;
static double basic_vars[B185_VARS];
static int16_t basic_ints[B185_VARS];
static int basic_wait, basic_key_count;
static u8 basic_keys[16];
static const char *bp;
typedef struct
{
    int pc, offset;
} BasicPos;
typedef struct
{
    int var;
    double limit, step;
    BasicPos body;
} BasicFor;
static BasicFor basic_for[16];
static int basic_for_count;
static BasicPos basic_sub[16];
static int basic_sub_count;
static BasicPos bresume(void)
{
    const char *p = bp;
    while (*p == ' ')
        p++;
    if (*p == ':')
        return (BasicPos){basic_pc, (int)(p - basic_lines[basic_pc].text) + 1};
    return (BasicPos){basic_pc + 1, 0};
}
static void bposition(BasicPos p)
{
    basic_pc = p.pc;
    basic_offset = p.offset;
}
static void bspace(void)
{
    while (*bp == ' ')
        bp++;
}
static int bmatch(const char *s)
{
    bspace();
    const char *p = bp;
    while (*s && *p == *s)
    {
        p++;
        s++;
    }
    if (*s)
        return 0;
    bp = p;
    return 1;
}
static int bletter(char c)
{
    return c >= 'A' && c <= 'Z';
}
static int bdigit(char c)
{
    return c >= '0' && c <= '9';
}
static int bvar(void)
{
    bspace();
    if (!bletter(*bp))
    {
        basic_error = 1;
        return 0;
    }
    int v = (*bp++ - 'A') * 37;
    if (bletter(*bp))
        v += 1 + *bp++ - 'A';
    else if (bdigit(*bp))
        v += 27 + *bp++ - '0';
    while (bletter(*bp) || bdigit(*bp))
        bp++;
    return v;
}
static double bcheck(double v)
{
    if (!(v >= -1.7014118e38 && v <= 1.7014118e38))
    {
        basic_error = 2;
        return 0;
    }
    return v;
}
static int32_t binteger(double v, int32_t lo, int32_t hi)
{
    if (!(v >= lo && v <= hi))
    {
        basic_error = 4;
        return 0;
    }
    return (int32_t)v;
}
static double bnumber(void)
{
    double n = 0, scale = 1;
    int digits = 0;
    bspace();
    while (bdigit(*bp)) { n = bcheck(n * 10 + *bp++ - '0'); digits++; }
    if (*bp == '.')
    {
        bp++;
        while (bdigit(*bp)) { scale *= 0.1; n += (*bp++ - '0') * scale; digits++; }
    }
    if (!digits) { basic_error = 1; return 0; }
    if (*bp == 'E')
    {
        const char *start = bp++;
        int sign = 1, exp = 0;
        if (*bp == '+' || *bp == '-') { if (*bp++ == '-') sign = -1; }
        if (!bdigit(*bp)) bp = start;
        else
        {
            while (bdigit(*bp)) { if (exp < 1000) exp = exp * 10 + *bp - '0'; bp++; }
            if (exp > 100) { if (sign > 0 && n) basic_error = 2; return 0; }
            while (exp-- && !basic_error) n = bcheck(n * (sign > 0 ? 10.0 : 0.1));
        }
    }
    return n;
}
static int bchar(char c)
{
    bspace();
    if (*bp != c)
        return 0;
    bp++;
    return 1;
}
static void brequire(char c)
{
    if (!bchar(c))
        basic_error = 1;
}
static double bexpr(int depth);
#include "c64_values186.inc"
#include "c64_cpu301.inc"
static int32_t bpeek(int32_t a) { return c64_mem_read((unsigned)a); }
static void bpoke(int32_t a, int32_t v)
{
    if (v < 0 || v > 255) { basic_error = 4; return; }
    c64_mem_write((unsigned)a, (u8)v);
}
/* Small libm-independent floating-point helpers, with explicit domain checks. */
static double blog(double x)
{
    if(x<=0) { basic_error=4; return 0; }
    int e=0;
    while(x>=2) { x*=0.5; e++; }
    while(x<1) { x*=2; e--; }
    double t=(x-1)/(x+1),t2=t*t,term=t,sum=t;
    for(int k=3;k<=25;k+=2) { term*=t2; sum+=term/k; }
    return 2*sum+e*0.6931471805599453;
}
static double bexp(double x)
{
    if(x>88.0296919) { basic_error=2; return 0; }
    if(x< -100) return 0;
    int e=(int)(x/0.6931471805599453);
    x-=e*0.6931471805599453;
    double term=1,sum=1;
    for(int k=1;k<=15;k++) { term*=x/k; sum+=term; }
    while(e>0) { sum*=2; e--; }
    while(e<0) { sum*=0.5; e++; }
    return bcheck(sum);
}
static double bpow(double a,double b)
{
    if(b==0) return 1;
    if(a==0) { if(b<0) basic_error=3; return 0; }
    if(b>=-2147483647.0 && b<=2147483647.0 && b==(int32_t)b)
    {
        int32_t n=(int32_t)b;
        if(n<0) { a=1/a; n=-n; }
        double v=1;
        while(n&&!basic_error)
        {
            if(n&1) v=bcheck(v*a);
            n>>=1; if(n) a=bcheck(a*a);
        }
        return v;
    }
    return bexp(b*blog(a));
}
static double bpower(int depth);
static double bfactor(int depth)
{
    if (depth > 16)
    {
        basic_error = 1;
        return 0;
    }
    bspace();
    if (bchar('+'))
        return bpower(depth + 1);
    if (bchar('-'))
        return bcheck(-bpower(depth + 1));
    if (bchar('('))
    {
        double v = bexpr(depth + 1);
        brequire(')');
        return v;
    }
    if (bmatch("PEEK"))
    {
        brequire('(');
        int32_t a = binteger(bexpr(depth + 1),0,65535);
        brequire(')');
        return bpeek(a);
    }
    if (bdigit(*bp) || *bp == '.')
        return bnumber();
    if (bmatch("LEN")) { BString v; brequire('('); bstring(&v, depth+1); brequire(')'); return v.len; }
    if (bmatch("ASC")) { BString v; brequire('('); bstring(&v, depth+1); brequire(')'); if (!v.len) basic_error=4; return v.len?v.data[0]:0; }
    if (bmatch("VAL")) { BString v; brequire('('); bstring(&v,depth+1); brequire(')'); const char *save=bp; bp=(const char *)v.data; double n=bexpr(depth+1); bp=save; return n; }
    if (bmatch("SQR")) { brequire('('); double n=bexpr(depth+1); brequire(')'); if(n<0) { basic_error=4; return 0; } return n?bexp(blog(n)*0.5):0; }
    if (bmatch("LOG")) { brequire('('); double n=bexpr(depth+1); brequire(')'); return blog(n); }
    if (bmatch("EXP")) { brequire('('); double n=bexpr(depth+1); brequire(')'); return bexp(n); }
    if ((u8)*bp==255) { bp++; return 3.141592653589793; }
    if (bmatch("ABS")) { brequire('('); double n=bexpr(depth+1); brequire(')'); return n<0?-n:n; }
    if (bmatch("INT")) { brequire('('); double n=bexpr(depth+1); brequire(')'); if(n>2147483647.0 || n< -2147483648.0) return n; int32_t i=(int32_t)n; return i>n?(double)i-1:i; }
    if (bmatch("SGN")) { brequire('('); double n=bexpr(depth+1); brequire(')'); return (n>0)-(n<0); }
    if (bletter(*bp)) { int v=bvar(); if (*bp=='%') { bp++; return basic_ints[v]; } if (*bp=='$') { basic_error=9; return 0; } return basic_vars[v]; }
    basic_error = 1;
    return 0;
}
static double bpower(int depth)
{
    if(depth>16) { basic_error=1; return 0; }
    double v=bfactor(depth);
    while(!basic_error && bchar('^')) v=bpow(v,bfactor(depth+1));
    return v;
}
static double bterm(int depth)
{
    double v = bpower(depth);
    while (!basic_error)
    {
        if (bchar('*'))
            v = bcheck(v * bpower(depth));
        else if (bchar('/'))
        {
            double n = bpower(depth);
            if (!n)
                basic_error = 3;
            else
                v = bcheck(v / n);
        }
        else
            break;
    }
    return v;
}
static double bsum(int depth)
{
    double v = bterm(depth);
    while (!basic_error)
    {
        if (bchar('+'))
            v = bcheck(v + bterm(depth));
        else if (bchar('-'))
            v = bcheck(v - bterm(depth));
        else
            break;
    }
    return v;
}
static double bexpr(int depth)
{
    if (b_is_string())
    {
        BString a,b; bstring(&a,depth+1);
        int relation=bmatch("<>")?1:bmatch("<=")?2:bmatch(">=")?3:bchar('=')?4:bchar('<')?5:bchar('>')?6:0;
        if(!relation) { basic_error=9; return 0; }
        bstring(&b,depth+1); int cmp=0;
        unsigned n=a.len<b.len?a.len:b.len;
        for(unsigned i=0;i<n&&!cmp;i++) cmp=(int)a.data[i]-(int)b.data[i];
        if(!cmp) cmp=(int)a.len-(int)b.len;
        return -(relation==1?cmp!=0:relation==2?cmp<=0:relation==3?cmp>=0:relation==4?cmp==0:relation==5?cmp<0:cmp>0);
    }
    double a = bsum(depth);
    if (bmatch("<>"))
        return -(a != bsum(depth));
    if (bmatch("<="))
        return -(a <= bsum(depth));
    if (bmatch(">="))
        return -(a >= bsum(depth));
    if (bchar('='))
        return -(a == bsum(depth));
    if (bchar('<'))
        return -(a < bsum(depth));
    if (bchar('>'))
        return -(a > bsum(depth));
    return a;
}
static void bprintnum(double v)
{
    BString out;
    bformat(v, &out, 1);
    for (unsigned i=0;i<out.len;i++) c64_putc(out.data[i]);
    c64_putc(' ');
}
static void bline_number(unsigned v)
{
    char d[6];
    int n = 0;
    do
    {
        d[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    while (n)
        c64_putc((u8)d[--n]);
}
static void bready(void)
{
    if (c64_cx)
        c64_newline();
    c64_newline();
    c64_text("READY.");
    c64_newline();
    c64_cursor_on = 1;
}
static void bfinish(void)
{
    basic_running = basic_wait = 0;
    bready();
}
static void bfail(void)
{
    const char *e = basic_error == 2   ? "?OVERFLOW ERROR"
                    : basic_error == 3 ? "?DIVISION BY ZERO ERROR"
                    : basic_error == 4 ? "?ILLEGAL QUANTITY ERROR"
                    : basic_error == 5 ? "?UNDEF'D STATEMENT ERROR"
                    : basic_error == 6 ? "?OUT OF MEMORY ERROR"
                    : basic_error == 7 ? "?NEXT WITHOUT FOR ERROR"
                    : basic_error == 8 ? "?RETURN WITHOUT GOSUB ERROR"
                    : basic_error == 9 ? "?TYPE MISMATCH ERROR"
                    : basic_error == 10 ? "?FILE NOT FOUND ERROR"
                    : basic_error == 11 ? "?DEVICE NOT PRESENT ERROR"
                    : basic_error == 12 ? "?FILE EXISTS ERROR"
                    : basic_error == 13 ? "?FILE DATA ERROR"
                    : basic_error == 14 ? "?DISK ERROR"
                    : basic_error == 15 ? "?UNSUPPORTED CPU OPCODE"
                    : basic_error == 16 ? "?CPU INSTRUCTION LIMIT"
                    : basic_error == 17 ? "?DISK FULL ERROR"
                    : basic_error == 18 ? "?WRITE PROTECT ERROR"
                    : basic_error == C64_D64_FAT_DIR ? "?DISK ERROR: FAT32 DIRECTORY"
                    : basic_error == C64_D64_CREATE_DIR ? "?DISK ERROR: CREATE C64 DIR"
                    : basic_error == C64_D64_WRITE_IMAGE ? "?DISK ERROR: WRITE D64"
                    : basic_error == C64_D64_READ_IMAGE ? "?DISK ERROR: READ D64"
                    : basic_error == C64_D64_IMAGE_SLOT ? "?DISK ERROR: FIND D64 DIR SLOT"
                    : basic_error == C64_D64_IMAGE_ENTRY ? "?DISK ERROR: WRITE D64 DIR ENTRY"
                    : basic_error == C64_D64_FAT_FULL ? "?DISK FULL ERROR: FAT32"
                    : basic_error == C64_D64_RECLAIM ? "?D64 UPDATED: FAT32 CLEANUP ERROR"
                    : basic_error == C64_D64_FAT_READ ? "?DISK ERROR: READ FAT32 TABLE"
                    : basic_error == C64_D64_FAT_MIRROR ? "?DISK ERROR: FAT32 MIRROR MISMATCH"
                    : basic_error == C64_D64_FAT_WRITE ? "?DISK ERROR: WRITE FAT32 TABLE"
                    : basic_error == C64_D64_IMAGE_FLUSH ? "?DISK ERROR: FLUSH D64"
                                       : "?SYNTAX ERROR";
    if (c64_cx)
        c64_newline();
    c64_text(e);
    if (basic_running && basic_pc >= 0 && basic_pc < basic_count)
    {
        c64_text(" IN ");
        bline_number(basic_lines[basic_pc].number);
    }
    c64_newline();
    bfinish();
}
static void breset_vars(void)
{
    basic_for_count = basic_sub_count = 0;
    for (int i = 0; i < B185_VARS; i++)
        { basic_vars[i] = 0; basic_ints[i] = 0; }
    bstrings_reset(); basic_wait = basic_key_count = 0;
}
static int bfind(unsigned n)
{
    int i = 0;
    while (i < basic_count && basic_lines[i].number < n)
        i++;
    return i;
}
static void bstore(unsigned n, const char *s)
{
    int i = bfind(n), exists = i < basic_count && basic_lines[i].number == n;
    while (*s == ' ')
        s++;
    if (!*s)
    {
        if (exists)
        {
            for (int j = i + 1; j < basic_count; j++)
                basic_lines[j - 1] = basic_lines[j];
            basic_count--;
        }
        breset_vars();
        return;
    }
    if (!exists)
    {
        if (basic_count == B185_LINES)
        {
            basic_error = 6;
            return;
        }
        for (int j = basic_count; j > i; j--)
            basic_lines[j] = basic_lines[j - 1];
        basic_count++;
    }
    basic_lines[i].number = n;
    int j = 0;
    while (s[j] && j < 80)
    {
        basic_lines[i].text[j] = s[j];
        j++;
    }
    basic_lines[i].text[j] = 0;
    breset_vars();
}
static int bjump(double n)
{
    if (!(n >= 0 && n <= 63999))
    {
        basic_error = 4;
        return 0;
    }
    int i = bfind((unsigned)n);
    if (i == basic_count || basic_lines[i].number != (unsigned)n)
    {
        basic_error = 5;
        return 0;
    }
    basic_pc = i;
    basic_offset = 0;
    basic_running = 1;
    return 1;
}
static void bprint(void)
{
    int suppress = 0;
    bspace();
    while (*bp && *bp != ':' && !basic_error)
    {
        suppress = 0;
        if (bchar(';'))
        {
            suppress = 1;
            continue;
        }
        if (bchar(','))
        {
            int n = 10 - c64_cx % 10;
            while (n--)
                c64_putc(' ');
            suppress = 1;
            continue;
        }
        if (b_is_string())
        {
            BString v; bstring(&v,0);
            if (!basic_error) for (unsigned i=0;i<v.len;i++) c64_putc(v.data[i]);
        }
        else
        {
            double v = bexpr(0);
            if (!basic_error) bprintnum(v);
        }
        bspace();
        if (*bp && *bp != ':' && *bp != ';' && *bp != ',')
        {
            basic_error = 1;
            break;
        }
    }
    if (!suppress && !basic_error)
        c64_newline();
}
#include "c64_prg186.inc"
#include "c64_input186.inc"
/* Diagnostic numbers are printed as full unsigned 32-bit integers. */
static void bdiag188(const char *label, unsigned n)
{
    char digits[10]; unsigned count=0;
    c64_text(label);
    do { digits[count++]=(char)('0'+n%10); n/=10; } while(n);
    while(count) c64_putc((u8)digits[--count]);
    c64_newline();
}
static void baudioinfo188(void)
{
    bdiag188("SID TICKS: ",sid_ticks188);
    bdiag188("SID PEAK: ",sid_peak188);
    bdiag188("SID MODEL: ",sid_model189);
    bdiag188("OSC 3: ",sid_phase[2]>>16);
    bdiag188("ENV 3: ",sid_env[2]>>16);
#ifdef REDE_FREESTANDING
    pcm188_info info;
    pcm188_snapshot(&info);
    bdiag188("AC97: ",info.backend);
    bdiag188("PCM BLOCKS IN: ",info.submitted);
    bdiag188("PCM BLOCKS DONE: ",info.completed);
    bdiag188("PCM PEAK: ",info.peak);
    bdiag188("PCM NONZERO: ",info.nonzero);
    bdiag188("DMA QUEUED: ",info.queued);
    bdiag188("DMA CIV: ",info.civ);
    bdiag188("DMA LVI: ",info.lvi);
    bdiag188("DMA PICB: ",info.picb);
    bdiag188("DMA STATUS: ",info.sr);
    bdiag188("MIX MASTER: ",info.master);
    bdiag188("MIX PCM: ",info.pcm);
    bdiag188("ERRORS: ",info.errors);
    bdiag188("DMA STOPS: ",info.stalled);
    bdiag188("TEST ACTIVE: ",info.test);
#else
    c64_text("HOST: NO AC97 DEVICE"); c64_newline();
#endif
}
/* Return 1 when program control flow changes, 2 to skip rest of line. */
static int bstatement(int depth)
{
    if (depth > 8)
    {
        basic_error = 1;
        return 0;
    }
    bspace();
    if (!*bp)
        return 0;
    if (!basic_running && bmatch("SIDMODEL")) {
        bspace();
        unsigned selected=sid_model189;
        if(bmatch("6581")) selected=6581;
        else if(bmatch("8580")) selected=8580;
        else if(*bp) { basic_error=1; return 0; }
        bspace(); if(*bp&&*bp!=':') { basic_error=1; return 0; }
        sid_model189=selected;
        sid_filter_reset187(); bdiag188("SID MODEL: ",sid_model189); return 0;
    }
    if (!basic_running && bmatch("AUDIOINFO"))
    {
        baudioinfo188(); return 0;
    }
    if (!basic_running && bmatch("SOUNDTEST"))
    {
#ifdef REDE_FREESTANDING
        c64_text(pcm188_test_start()?"PCM TEST: 440 HZ":"PCM DEVICE NOT READY");
#else
        c64_text("HOST: NO AC97 DEVICE");
#endif
        c64_newline(); return 0;
    }
    if (bmatch("REM"))
    {
        while (*bp)
            bp++;
        return 2;
    }
    int print=bmatch("PRINT");
    if (print && bchar('#')) { disk_print386(); return 0; }
    if (print || bchar('?'))
    {
        bprint();
        return 0;
    }
    if (bmatch("INPUT"))
    {
        if (bchar('#')) { disk_input(); return 0; }
        binput_start();
        return 1;
    }
    if (bmatch("GET")) { bget(); return 0; }
    if (bmatch("OPEN")) { disk_open384(); return 0; }
    if (bmatch("CLOSE")) { disk_close384(); return 0; }
    if (bmatch("SAVE")) { bfile(1); return 0; }
    if (bmatch("LOAD")) { bfile(0); return 0; }
    if (bmatch("FOR"))
    {
        if (!basic_running || basic_for_count == 16)
        {
            basic_error = 1;
            return 0;
        }
        int var = bvar();
        brequire('=');
        double start = bexpr(0);
        if (!bmatch("TO"))
        {
            basic_error = 1;
            return 0;
        }
        double limit = bexpr(0), step = 1;
        if (bmatch("STEP"))
            step = bexpr(0);
        if (!step)
            basic_error = 4;
        if (!basic_error)
        {
            basic_vars[var] = start;
            basic_for[basic_for_count++] = (BasicFor){var, limit, step, bresume()};
        }
        return 0;
    }
    if (bmatch("NEXT"))
    {
        if (!basic_running || !basic_for_count)
        {
            basic_error = 7;
            return 0;
        }
        BasicFor *f = &basic_for[basic_for_count - 1];
        bspace();
        if (bletter(*bp) && bvar() != f->var)
        {
            basic_error = 7;
            return 0;
        }
        double v = bcheck(basic_vars[f->var] + f->step);
        if (basic_error)
            return 0;
        basic_vars[f->var] = v;
        if (f->step > 0 ? v <= f->limit : v >= f->limit)
        {
            bposition(f->body);
            return 1;
        }
        basic_for_count--;
        return 0;
    }
    if (bmatch("GOSUB"))
    {
        if (!basic_running || basic_sub_count == 16)
        {
            basic_error = 1;
            return 0;
        }
        double n = bexpr(0);
        BasicPos ret = bresume();
        if (!basic_error && bjump(n))
        {
            basic_sub[basic_sub_count++] = ret;
            return 1;
        }
        return 0;
    }
    if (bmatch("RETURN"))
    {
        if (!basic_running || !basic_sub_count)
        {
            basic_error = 8;
            return 0;
        }
        bposition(basic_sub[--basic_sub_count]);
        return 1;
    }
    if (bmatch("GOTO"))
    {
        double n = bexpr(0);
        if (!basic_error && bjump(n))
            return 1;
        return 0;
    }
    if (bmatch("IF"))
    {
        double v = bexpr(0);
        if (!bmatch("THEN"))
        {
            basic_error = 1;
            return 0;
        }
        if (!v)
        {
            while (*bp)
                bp++;
            return 2;
        }
        bspace();
        if (bdigit(*bp))
        {
            int32_t n = binteger(bnumber(),0,63999);
            if (!basic_error && bjump(n))
                return 1;
            return 0;
        }
        return bstatement(depth + 1);
    }
    if (bmatch("SYS"))
    {
        int32_t address=binteger(bexpr(0),0,65535);
        bspace(); if(*bp && *bp!=':') basic_error=1;
        if(!basic_error) basic_error=cpu301_sys((u16)address);
        return 0;
    }
    if (bmatch("POKE"))
    {
        int32_t a = binteger(bexpr(0),0,65535);
        brequire(',');
        double v = bexpr(0);
        if (!basic_error)
            { int32_t value=binteger(v,0,255); if (!basic_error) bpoke(a,value); }
        return 0;
    }
    if (bmatch("END") || bmatch("STOP"))
    {
        if (basic_running)
            bfinish();
        return 1;
    }
    if (bmatch("CLR"))
    {
        breset_vars();
        return 0;
    }
    if (bmatch("RUN"))
    {
        if (basic_running)
        {
            basic_error = 1;
            return 0;
        }
        directory_loaded385 = 0;
        breset_vars();
        basic_pc = basic_offset = 0;
        basic_running = basic_count > 0;
        bspace();
        if (*bp && *bp != ':')
        {
            int32_t n = binteger(bnumber(),0,63999);
            if (!basic_error)
                bjump(n);
        }
        return basic_running ? 1 : 0;
    }
    if (bmatch("NEW"))
    {
        if (basic_running)
        {
            basic_error = 1;
            return 0;
        }
        basic_count = 0;
        directory_loaded385 = 0;
        breset_vars();
        return 0;
    }
    if (bmatch("LIST"))
    {
        if (basic_running)
        {
            basic_error = 1;
            return 0;
        }
        int32_t lo = 0, hi = 63999;
        bspace();
        if (directory_loaded385 && (!*bp || *bp==':')) {
            directory_next385=0;
            disk_list_page385();
            return directory_paging385;
        }
        if (bdigit(*bp))
        {
            lo = binteger(bnumber(),0,63999);
            hi = lo;
            if (bchar('-'))
            {
                hi = 63999;
                bspace();
                if (bdigit(*bp))
                    hi = binteger(bnumber(),0,63999);
            }
        }
        for (int i = 0; i < basic_count; i++)
            if ((int32_t)basic_lines[i].number >= lo && (int32_t)basic_lines[i].number <= hi)
            {
                bline_number(basic_lines[i].number);
                c64_putc(' ');
                c64_text(basic_lines[i].text);
                c64_newline();
            }
        return 0;
    }
    (void)bmatch("LET");
    BTarget target = btarget();
    brequire('=');
    if (target.kind == 2) { BString v; bstring(&v,0); if (!basic_error) bassign_string(target,&v); }
    else { double v=bexpr(0); if (!basic_error) bassign_num(target,v); }
    return 0;
}
static void basic_step(void)
{
    for (int budget = 0; basic_running && !basic_wait && budget < 8; budget++)
    {
        if (basic_pc >= basic_count)
        {
            bfinish();
            break;
        }
        bp = basic_lines[basic_pc].text + basic_offset;
        basic_error = 0;
        int flow = bstatement(0);
        if (basic_error)
        {
            bfail();
            break;
        }
        if (!basic_running)
            break;
        if (flow == 1)
            continue;
        bspace();
        if (*bp == ':')
        {
            basic_offset = (int)(bp - basic_lines[basic_pc].text) + 1;
        }
        else if (!*bp)
        {
            basic_pc++;
            basic_offset = 0;
        }
        else
        {
            basic_error = 1;
            bfail();
            break;
        }
    }
}
static void basic_enter(void)
{
    char line[81];
    int row = c64_cy;
    if (c64_cont[row] && row)
        row--;
    int count = (row < 24 && c64_cont[row + 1]) ? 80 : 40;
    for (int i = 0; i < count; i++)
        line[i] = (char)c64_screen_petscii(c64_cells[row * 40 + i]);
    while (count && line[count - 1] == ' ')
        count--;
    line[count] = 0;
    c64_cy = row;
    c64_newline();
    bp = line;
    basic_error = 0;
    bspace();
    if (!*bp)
        return;
    if (bdigit(*bp))
    {
        int32_t n = binteger(bnumber(),0,63999);
        if (!(n >= 0 && n <= 63999))
            basic_error = 4;
        if (!basic_error) {
            bstore((unsigned)n, bp);
            if (!basic_error) directory_loaded385=0;
        }
        if (basic_error)
            bfail();
        return;
    }
    while (*bp && !basic_error)
    {
        int flow = bstatement(0);
        if (flow == 1)
            break;
        bspace();
        if (!*bp)
            break;
        if (!bchar(':'))
        {
            basic_error = 1;
            break;
        }
    }
    if (basic_error)
        bfail();
    else if (!basic_running && !basic_wait && !directory_paging385)
        bready();
}
static void c64_key185(u32 scan, u32 ascii, u32 flags)
{
    u32 s = scan & 255u;
    c64_matrix_key(s,flags);
    if (s == 0x1d)
    {
        c64_ctrl = !(flags & 1);
        return;
    }
    if (flags & 1)
        return;
    c64_rx191=c64_ry191=0;
    c64_mark(c64_cx, c64_cy);
    if (directory_paging385) {
        if (s==1 || (c64_ctrl && (ascii==3 || ascii=='C' || ascii=='c'))) {
            directory_paging385=0;
            bready();
        } else if (ascii==' ' || ascii==13 || s==0x1c) {
            disk_list_page385();
            if (!directory_paging385) bready();
        }
        goto done;
    }
    if (basic_running || basic_wait)
    {
        if (s == 1 || (c64_ctrl && (ascii == 3 || ascii == 'c' || ascii == 'C')))
        {
            c64_text("BREAK");
            c64_newline();
            bfinish();
        }
        else if (basic_wait) binput_key(s,ascii);
        else if (ascii>=32 && ascii<=126 && basic_key_count<16)
            basic_keys[basic_key_count++]=(u8)(ascii>='a'&&ascii<='z'?ascii-32:ascii);
        goto done;
    }
    if (c64_ctrl && s >= 2 && s <= 9)
        c64_current_color = (u8)(s - 2);
    else if (c64_ctrl && s >= 0x3b && s <= 0x42)
        c64_current_color = (u8)(s - 0x3b + 8);
    else if (c64_ctrl && s == 10)
        c64_reverse = 1;
    else if (c64_ctrl && s == 11)
        c64_reverse = 0;
    else if (s == 0x43)
    {
        c64_bank ^= 1;
        c64_all();
    }
    else if (s == 0x44)
    {
        c64_clear();
    }
    else if (s == 0x47 && !ascii)
    {
        if (flags & 8)
            c64_clear();
        else
            c64_cx = c64_cy = 0;
    }
    else if (s == 0x4b && !ascii)
    {
        c64_pending_wrap = 0;
        c64_left();
    }
    else if (s == 0x4d && !ascii)
    {
        c64_pending_wrap = 0;
        c64_right();
    }
    else if (s == 0x48 && !ascii)
    {
        c64_pending_wrap = 0;
        if (c64_cy)
            c64_cy--;
    }
    else if (s == 0x50 && !ascii)
    {
        c64_pending_wrap = 0;
        c64_down();
    }
    else if (ascii == 13 || s == 0x1c)
        basic_enter();
    else if (ascii == 8 || s == 14)
        c64_delete(1);
    else if (s == 0x53 && !ascii)
        c64_delete(0);
    else if (s == 0x52 && !ascii)
        c64_insert();
    else if (!c64_ctrl && ascii >= 32 && ascii <= 126)
    {
        if (ascii >= 'a' && ascii <= 'z')
            ascii -= 32;
        c64_putc(ascii);
    }
done:
    c64_cursor_on = !directory_paging385 && (!basic_running || basic_wait);
    c64_mark(c64_cx, c64_cy);
    c64_present();
}
int retro_c64_draw(const u8 *rom, u16 *surface, volatile u16 *fb, u32 pitch)
{
    if (!rom || !surface || !fb || pitch < 1600 || (pitch & 1) || pitch > 65536)
        return -1;
    scene = surface;
    screen = fb;
    stride = pitch / 2;
    c64_rom = rom;
    c64_active = 1;
    image_path384[0]=0; command_open384=0; disk_status=(c64_dos_status){0};
    directory_loaded385=directory_paging385=0;
    basic_count = basic_running = basic_pc = basic_offset = basic_error = 0;
    breset_vars();
    c64_chip_reset(surface);
    cpu301_reset();
    c64_boot_text();
    c64_mouse_reset191();
    c64_present();
    return 0;
}
