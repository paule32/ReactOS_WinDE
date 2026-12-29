/* Standard BASIC V2 token values $80-$CB; raw quoted/REM/DATA bytes. */
static const char *const b_tokens[]={
    "END","FOR","NEXT","DATA","INPUT#","INPUT","DIM","READ","LET","GOTO","RUN","IF","RESTORE","GOSUB","RETURN","REM",
    "STOP","ON","WAIT","LOAD","SAVE","VERIFY","DEF","POKE","PRINT#","PRINT","CONT","LIST","CLR","CMD","SYS","OPEN",
    "CLOSE","GET","NEW","TAB(","TO","FN","SPC(","THEN","NOT","STEP","+","-","*","/","^","AND","OR",">","=","<",
    "SGN","INT","ABS","USR","FRE","POS","SQR","RND","LOG","EXP","COS","SIN","TAN","ATN","PEEK","LEN","STR$","VAL","ASC","CHR$","LEFT$","RIGHT$","MID$","GO"
};
#define PRG_CAP (2+B185_LINES*85+2)
static u8 prg_bytes[PRG_CAP];
static int (*prg_io)(int,const char *,u8 *,u32,u32 *);
void retro_c64_bind_storage(int (*io)(int,const char *,u8 *,u32,u32 *)) { prg_io=io; }
static unsigned prg_word(unsigned p) { return prg_bytes[p]|((unsigned)prg_bytes[p+1]<<8); }
static void prg_setword(unsigned p,unsigned v) { prg_bytes[p]=(u8)v; prg_bytes[p+1]=(u8)(v>>8); }
static int token_match(const char *p,const char *t)
{
    int n=0; while(t[n] && p[n]==t[n]) n++; return t[n]?0:n;
}
static unsigned prg_encode(void)
{
    unsigned at=2; prg_setword(0,0x801);
    for(int i=0;i<basic_count;i++)
    {
        unsigned start=at; at+=2; prg_setword(at,basic_lines[i].number); at+=2;
        int quote=0,rem=0,data=0;
        const char *p=basic_lines[i].text;
        while(*p)
        {
            unsigned ch=(u8)*p;
            if(!quote&&!rem&&!data)
            {
                int best=0,tok=-1;
                if(ch=='?') { best=1; tok=0x99-0x80; }
                else for(unsigned k=0;k<sizeof b_tokens/sizeof *b_tokens;k++)
                { int n=token_match(p,b_tokens[k]); if(n>best) { best=n; tok=(int)k; } }
                if(best) { prg_bytes[at++]=(u8)(0x80+tok); p+=best; if(tok==15) rem=1; if(tok==3) data=1; continue; }
            }
            if(ch=='"'&&!rem) quote=!quote;
            if(ch==':'&&!quote&&!rem) data=0;
            prg_bytes[at++]=(u8)ch; p++;
        }
        prg_bytes[at++]=0; prg_setword(start,0x801+at-2);
    }
    prg_setword(at,0); return at+2;
}
/* Validate entire file before modifying program. Unknown extension tokens and
 * lines too large for this editor are rejected, not silently truncated. */
static int prg_decode(unsigned size,int commit)
{
    if(size<4 || prg_word(0)!=0x801) return -1;
    unsigned at=2,previous=0; int count=0;
    while(at+2<=size)
    {
        unsigned link=prg_word(at);
        if(!link) { if(commit) basic_count=count; return at+2==size?0:-1; }
        if(at+5>size || count==B185_LINES) return -1;
        unsigned number=prg_word(at+2); if(number>63999 || (count&&number<=previous)) return -1; previous=number;
        at+=4; char line[81]; unsigned n=0; int quote=0,rem=0,data=0;
        while(at<size && prg_bytes[at])
        {
            unsigned c=prg_bytes[at++];
            if(c>=128&&c!=255&&!quote&&!rem&&!data)
            {
                if(c>=128+sizeof b_tokens/sizeof *b_tokens) return -1;
                const char *t=b_tokens[c-128];
                while(*t) { if(n==80) return -1; line[n++]=*t++; }
                if(c==0x8f) rem=1;
                if(c==0x83) data=1;
            }
            else { if(n==80) return -1; line[n++]=(char)c; if(c=='"'&&!rem) quote=!quote; if(c==':'&&!quote&&!rem) data=0; }
        }
        if(at>=size) return -1;
        at++; if(link!=0x801+at-2) return -1;
        if(commit) { basic_lines[count].number=number; line[n]=0; for(unsigned j=0;j<=n;j++) basic_lines[count].text[j]=line[j]; }
        count++;
    }
    return -1;
}
#include "c64_d64_basic384.inc"
static void bfile(int save)
{
    if(basic_running) { basic_error=1; return; }
    BString name; bstring(&name,0);
    int overwrite=0, absolute=0; unsigned at=0;
    if(name.len>=3 && name.data[0]=='@' && name.data[1]=='0' && name.data[2]==':') { overwrite=1; at=3; }
    if(bchar(',')) { int d=binteger(bexpr(0),0,255); if(d!=8) basic_error=11; if(bchar(',')) { int a=binteger(bexpr(0),0,255); if(a!=0 && (save || a!=1)) basic_error=4; else absolute=a; } }
    bspace(); if(*bp && *bp!=':') basic_error=1;
    if(basic_error) return;
    if(!save && !overwrite && name.len==1 && name.data[0]=='$') {
        if(absolute) basic_error=4;
        else disk_load_directory385();
        return;
    }
    char path[24];
    if(disk_suffix384(name.data+at,name.len-at)) {
        if(save || overwrite || absolute || !disk_path384(name.data,name.len,path)) { basic_error=13; return; }
        basic_error=disk_call(C64_D64_MOUNT,path,0,0,0,0);
        if(!basic_error) disk_attach384(path);
        return;
    }
    u32 size=0;
    int result;
    if(image_path384[0]) {
        u8 member[17];
        if(overwrite && !save) { basic_error=12; return; }
        if(!disk_prg_name384(member,name.data+at,name.len-at,save)) { basic_error=13; return; }
        if(save) size=prg_encode();
        int operation=save?(overwrite?C64_D64_REPLACE:C64_D64_SAVE):C64_D64_LOAD;
        result=disk_call(operation,image_path384,member,prg_bytes,PRG_CAP,&size);
        if (save && (!result || result==C64_D64_RECLAIM || result==C64_D64_IMAGE_ENTRY))
            directory_loaded385=0;
    } else {
        unsigned n=0;
        const char pattern[]="C64        /        PRG";
        for (unsigned i=0;i<sizeof pattern;++i) path[i]=pattern[i];
        while(at<name.len && name.data[at]!='.')
        {
            unsigned c=name.data[at++];
            if(n==8 || !((c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-')) { basic_error=13; break; }
            path[12+n++]=(char)c;
        }
        if(at<name.len && (name.len-at!=4 || name.data[at]!='.' || name.data[at+1]!='P' || name.data[at+2]!='R' || name.data[at+3]!='G')) basic_error=13;
        if(!n) basic_error=13;
        if(basic_error) return;
        if(!prg_io) { basic_error=11; return; }
        if(save) size=prg_encode();
        result=prg_io(save?(overwrite?2:1):0,path,prg_bytes,PRG_CAP,&size);
    }
    if(result) { basic_error=result; return; }
    if(!save)
    {
        if(absolute)
        {
            /* Machine-code PRG: little-endian load address, no BASIC decode.
             * Limit to ordinary RAM; no wrapping or device writes while loading. */
            if(size<3 || size>PRG_CAP) { basic_error=13; return; }
            unsigned start=prg_word(0), length=size-2;
            if(start<0x0800u || start>=0xd000u || length>0xd000u-start) { basic_error=13; return; }
            for(unsigned i=0;i<length;i++) c64_mem_write(start+i,prg_bytes[i+2]);
            directory_loaded385=0;
            return;
        }
        if(size>PRG_CAP || prg_decode(size,0)) { basic_error=13; return; }
        (void)prg_decode(size,1); breset_vars();
        directory_loaded385=0;
    }
}
