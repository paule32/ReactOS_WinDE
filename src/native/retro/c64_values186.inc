/* Bounded binary strings, independent numeric and integer namespaces. */
#define B186_STRINGS 32
typedef struct { unsigned len; u8 data[256]; } BString;
typedef struct { int id, kind; } BTarget;
static struct { int id; BString value; } basic_strings[B186_STRINGS];
static void bstrings_reset(void)
{
    for (int i=0;i<B186_STRINGS;i++) basic_strings[i].id=-1;
}
static BTarget btarget(void)
{
    BTarget t={bvar(),0};
    if (*bp=='%') { t.kind=1; bp++; }
    else if (*bp=='$') { t.kind=2; bp++; }
    return t;
}
static void bassign_num(BTarget t,double v)
{
    if (t.kind==1) { int n=binteger(v,-32768,32767); if(!basic_error) basic_ints[t.id]=(int16_t)n; }
    else { double n=bcheck(v); if(!basic_error) basic_vars[t.id]=n; }
}
static void bassign_string(BTarget t,const BString *s)
{
    int free_slot=-1;
    for (int i=0;i<B186_STRINGS;i++)
    {
        if (basic_strings[i].id==t.id) { basic_strings[i].value=*s; return; }
        if (basic_strings[i].id<0 && free_slot<0) free_slot=i;
    }
    if (free_slot<0) { basic_error=6; return; }
    basic_strings[free_slot].id=t.id; basic_strings[free_slot].value=*s;
}
static void bstr_add(BString *s,unsigned c)
{
    if (s->len>=255) { basic_error=6; return; }
    s->data[s->len++]=(u8)c; s->data[s->len]=0;
}
static void bformat(double v,BString *s,int leading)
{
    s->len=0; s->data[0]=0;
    if (v<0) { bstr_add(s,'-'); v=-v; }
    else if (leading) bstr_add(s,' ');
    if (!v) { bstr_add(s,'0'); return; }
    int exponent=0;
    while (v>=10) { v*=0.1; exponent++; }
    while (v<1 && exponent>-324) { v*=10; exponent--; }
    unsigned n=(unsigned)(v*100000000.0+0.5);
    if (n>=1000000000u) { n/=10; exponent++; }
    char digits[9];
    for (int i=8;i>=0;i--) { digits[i]=(char)('0'+n%10); n/=10; }
    int count=9; while(count>1 && digits[count-1]=='0') count--;
    int scientific=exponent>=9 || exponent< -2;
    int point=scientific?1:exponent+1;
    if(point<=0) { bstr_add(s,'.'); for(int i=0;i< -point;i++) bstr_add(s,'0'); }
    for(int i=0;i<count || i<point;i++)
    {
        if(i==point && i>0 && i<count) bstr_add(s,'.');
        bstr_add(s,i<count?digits[i]:'0');
    }
    if(scientific)
    {
        bstr_add(s,'E'); bstr_add(s,exponent<0?'-':'+');
        unsigned e=exponent<0?(unsigned)-exponent:(unsigned)exponent;
        if(e>=100) bstr_add(s,'0'+e/100);
        bstr_add(s,'0'+e/10%10); bstr_add(s,'0'+e%10);
    }
}
static int b_is_string(void)
{
    bspace(); if(*bp=='"') return 1;
    const char *p=bp; while(bletter(*p)||bdigit(*p)) p++;
    return *p=='$';
}
static void bstring(BString *s,int depth);
static void bstring_atom(BString *s,int depth)
{
    s->len=0; s->data[0]=0;
    if(depth>12) { basic_error=1; return; }
    if(bchar('"'))
    {
        while(*bp && *bp!='"' && !basic_error) bstr_add(s,(u8)*bp++);
        if(*bp=='"') bp++;
    }
    else if(bmatch("CHR$"))
    {
        brequire('('); int n=binteger(bexpr(depth+1),0,255); brequire(')');
        if(!basic_error) bstr_add(s,n);
    }
    else if(bmatch("STR$"))
    {
        brequire('('); double v=bexpr(depth+1); brequire(')'); bformat(v,s,1);
    }
    else if(bmatch("LEFT$") || bmatch("RIGHT$") || bmatch("MID$"))
    {
        /* Determine which function matched by the suffix before the parenthesis. */
        int which=bp[-2]=='T' ? (bp[-4]=='G'?1:0) : 2;
        brequire('('); BString src; bstring(&src,depth+1); brequire(',');
        int n=binteger(bexpr(depth+1),0,255), start=0, len=n;
        if(which==1) start=n<(int)src.len?(int)src.len-n:0;
        if(which==2) { if(!n) basic_error=4; start=n-1; len=255; if(bchar(',')) len=binteger(bexpr(depth+1),0,255); }
        brequire(')');
        for(int i=start;i>=0 && i<(int)src.len && len-->0 && !basic_error;i++) bstr_add(s,src.data[i]);
    }
    else
    {
        BTarget t=btarget(); if(t.kind!=2) { basic_error=9; return; }
        for(int i=0;i<B186_STRINGS;i++) if(basic_strings[i].id==t.id) { *s=basic_strings[i].value; break; }
    }
}
static void bstring(BString *s,int depth)
{
    bstring_atom(s,depth);
    while(!basic_error && bchar('+'))
    {
        BString rhs; bstring_atom(&rhs,depth+1);
        for(unsigned i=0;i<rhs.len && !basic_error;i++) bstr_add(s,rhs.data[i]);
    }
}
