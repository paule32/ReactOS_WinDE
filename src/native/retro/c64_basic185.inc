/* Small, bounded BASIC V2-style interpreter, not a 6510 ROM emulator. */
#define B185_LINES 128
#define B185_VARS (26*37)
typedef struct {unsigned number;char text[81];} BasicLine;
static BasicLine basic_lines[B185_LINES];
static int basic_count,basic_running,basic_pc,basic_offset,basic_error;
static int32_t basic_vars[B185_VARS];
static const char *bp;
typedef struct {int pc,offset;} BasicPos;
typedef struct {int var;int32_t limit,step;BasicPos body;} BasicFor;
static BasicFor basic_for[16];static int basic_for_count;
static BasicPos basic_sub[16];static int basic_sub_count;
static BasicPos bresume(void){const char*p=bp;while(*p==' ')p++;if(*p==':')return (BasicPos){basic_pc,(int)(p-basic_lines[basic_pc].text)+1};return (BasicPos){basic_pc+1,0};}
static void bposition(BasicPos p){basic_pc=p.pc;basic_offset=p.offset;}
static void bspace(void){while(*bp==' ')bp++;}
static int bmatch(const char*s){bspace();const char*p=bp;while(*s&&*p==*s){p++;s++;}if(*s)return 0;bp=p;return 1;}
static int bletter(char c){return c>='A'&&c<='Z';}
static int bdigit(char c){return c>='0'&&c<='9';}
static int bvar(void){bspace();if(!bletter(*bp)){basic_error=1;return 0;}int v=(*bp++-'A')*37;if(bletter(*bp))v+=1+*bp++-'A';else if(bdigit(*bp))v+=27+*bp++-'0';while(bletter(*bp)||bdigit(*bp))bp++;return v;}
static int32_t bcheck(int64_t v){if(v>2147483647LL||v<(-2147483647LL-1)){basic_error=2;return 0;}return (int32_t)v;}
static int32_t bnumber(void){int32_t n=0;bspace();if(!bdigit(*bp)){basic_error=1;return 0;}while(bdigit(*bp)){int d=*bp++-'0';n=bcheck((int64_t)n*10+d);}return n;}
static int bchar(char c){bspace();if(*bp!=c)return 0;bp++;return 1;}
static void brequire(char c){if(!bchar(c))basic_error=1;}
static int32_t bexpr(int depth);
static int32_t bpeek(int32_t a){if(a>=1024&&a<2024)return c64_cells[a-1024];if(a>=55296&&a<56296)return c64_colors[a-55296];if(a==53280)return c64_border;if(a==53281)return c64_bg;if(a==646)return c64_current_color;basic_error=4;return 0;}
static void bpoke(int32_t a,int32_t v){if(v<0||v>255){basic_error=4;return;}if(a>=1024&&a<2024){c64_cells[a-1024]=(u8)v;c64_dirty[a-1024]=1;}else if(a>=55296&&a<56296){c64_colors[a-55296]=(u8)(v&15);c64_dirty[a-55296]=1;}else if(a==53280){c64_border=(u8)(v&15);c64_full=1;}else if(a==53281){c64_bg=(u8)(v&15);c64_all();}else if(a==646)c64_current_color=(u8)(v&15);else basic_error=4;}
static int32_t bfactor(int depth){if(depth>16){basic_error=1;return 0;}bspace();if(bchar('+'))return bfactor(depth+1);if(bchar('-'))return bcheck(-(int64_t)bfactor(depth+1));if(bchar('(')){int32_t v=bexpr(depth+1);brequire(')');return v;}if(bmatch("PEEK")){brequire('(');int32_t a=bexpr(depth+1);brequire(')');return bpeek(a);}if(bdigit(*bp))return bnumber();if(bletter(*bp))return basic_vars[bvar()];basic_error=1;return 0;}
static int32_t bterm(int depth){int32_t v=bfactor(depth);while(!basic_error){if(bchar('*'))v=bcheck((int64_t)v*bfactor(depth));else if(bchar('/')){int32_t n=bfactor(depth);if(!n)basic_error=3;else if(v==(-2147483647-1)&&n==-1)basic_error=2;else v/=n;}else break;}return v;}
static int32_t bsum(int depth){int32_t v=bterm(depth);while(!basic_error){if(bchar('+'))v=bcheck((int64_t)v+bterm(depth));else if(bchar('-'))v=bcheck((int64_t)v-bterm(depth));else break;}return v;}
static int32_t bexpr(int depth){int32_t a=bsum(depth);if(bmatch("<>"))return -(a!=bsum(depth));if(bmatch("<="))return -(a<=bsum(depth));if(bmatch(">="))return -(a>=bsum(depth));if(bchar('='))return -(a==bsum(depth));if(bchar('<'))return -(a<bsum(depth));if(bchar('>'))return -(a>bsum(depth));return a;}
static void bprintnum(int32_t v){char d[11];int n=0;uint32_t u=(uint32_t)v;if(v<0){c64_putc('-');u=0u-u;}else c64_putc(' ');do{d[n++]=(char)('0'+u%10);u/=10;}while(u);while(n)c64_putc((u8)d[--n]);c64_putc(' ');}
static void bline_number(unsigned v){char d[6];int n=0;do{d[n++]=(char)('0'+v%10);v/=10;}while(v);while(n)c64_putc((u8)d[--n]);}
static void bready(void){if(c64_cx)c64_newline();c64_newline();c64_text("READY.");c64_newline();c64_cursor_on=1;}
static void bfinish(void){basic_running=0;bready();}
static void bfail(void){const char*e=basic_error==2?"?OVERFLOW ERROR":basic_error==3?"?DIVISION BY ZERO ERROR":basic_error==4?"?ILLEGAL QUANTITY ERROR":basic_error==5?"?UNDEF'D STATEMENT ERROR":basic_error==6?"?OUT OF MEMORY ERROR":basic_error==7?"?NEXT WITHOUT FOR ERROR":basic_error==8?"?RETURN WITHOUT GOSUB ERROR":"?SYNTAX ERROR";if(c64_cx)c64_newline();c64_text(e);if(basic_running&&basic_pc>=0&&basic_pc<basic_count){c64_text(" IN ");bline_number(basic_lines[basic_pc].number);}c64_newline();bfinish();}
static void breset_vars(void){basic_for_count=basic_sub_count=0;for(int i=0;i<B185_VARS;i++)basic_vars[i]=0;}
static int bfind(unsigned n){int i=0;while(i<basic_count&&basic_lines[i].number<n)i++;return i;}
static void bstore(unsigned n,const char*s){int i=bfind(n),exists=i<basic_count&&basic_lines[i].number==n;while(*s==' ')s++;if(!*s){if(exists){for(int j=i+1;j<basic_count;j++)basic_lines[j-1]=basic_lines[j];basic_count--;}breset_vars();return;}if(!exists){if(basic_count==B185_LINES){basic_error=6;return;}for(int j=basic_count;j>i;j--)basic_lines[j]=basic_lines[j-1];basic_count++;}basic_lines[i].number=n;int j=0;while(s[j]&&j<80){basic_lines[i].text[j]=s[j];j++;}basic_lines[i].text[j]=0;breset_vars();}
static int bjump(int32_t n){if(n<0||n>63999){basic_error=4;return 0;}int i=bfind((unsigned)n);if(i==basic_count||basic_lines[i].number!=(unsigned)n){basic_error=5;return 0;}basic_pc=i;basic_offset=0;basic_running=1;return 1;}
static void bprint(void){int suppress=0;bspace();while(*bp&&*bp!=':'&&!basic_error){suppress=0;if(bchar(';')){suppress=1;continue;}if(bchar(',')){int n=10-c64_cx%10;while(n--)c64_putc(' ');suppress=1;continue;}if(bchar('"')){while(*bp&&*bp!='"')c64_putc((u8)*bp++);if(*bp=='"')bp++;}else if(bmatch("CHR$")){brequire('(');int32_t v=bexpr(0);brequire(')');if(v<0||v>255)basic_error=4;else if(!basic_error)c64_putc((unsigned)v);}else{int32_t v=bexpr(0);if(!basic_error)bprintnum(v);}bspace();if(*bp&&*bp!=':'&&*bp!=';'&&*bp!=','){basic_error=1;break;}}if(!suppress&&!basic_error)c64_newline();}
/* Return 1 when program control flow changes, 2 to skip rest of line. */
static int bstatement(int depth){if(depth>8){basic_error=1;return 0;}bspace();if(!*bp)return 0;
 if(bmatch("REM")){while(*bp)bp++;return 2;}
 if(bmatch("PRINT")||bchar('?')){bprint();return 0;}
 if(bmatch("FOR")){if(!basic_running||basic_for_count==16){basic_error=1;return 0;}int var=bvar();brequire('=');int32_t start=bexpr(0);if(!bmatch("TO")){basic_error=1;return 0;}int32_t limit=bexpr(0),step=1;if(bmatch("STEP"))step=bexpr(0);if(!step)basic_error=4;if(!basic_error){basic_vars[var]=start;basic_for[basic_for_count++]=(BasicFor){var,limit,step,bresume()};}return 0;}
 if(bmatch("NEXT")){if(!basic_running||!basic_for_count){basic_error=7;return 0;}BasicFor*f=&basic_for[basic_for_count-1];bspace();if(bletter(*bp)&&bvar()!=f->var){basic_error=7;return 0;}int32_t v=bcheck((int64_t)basic_vars[f->var]+f->step);if(basic_error)return 0;basic_vars[f->var]=v;if(f->step>0?v<=f->limit:v>=f->limit){bposition(f->body);return 1;}basic_for_count--;return 0;}
 if(bmatch("GOSUB")){if(!basic_running||basic_sub_count==16){basic_error=1;return 0;}int32_t n=bexpr(0);BasicPos ret=bresume();if(!basic_error&&bjump(n)){basic_sub[basic_sub_count++]=ret;return 1;}return 0;}
 if(bmatch("RETURN")){if(!basic_running||!basic_sub_count){basic_error=8;return 0;}bposition(basic_sub[--basic_sub_count]);return 1;}
 if(bmatch("GOTO")){int32_t n=bexpr(0);if(!basic_error&&bjump(n))return 1;return 0;}
 if(bmatch("IF")){int32_t v=bexpr(0);if(!bmatch("THEN")){basic_error=1;return 0;}if(!v){while(*bp)bp++;return 2;}bspace();if(bdigit(*bp)){int32_t n=bnumber();if(!basic_error&&bjump(n))return 1;return 0;}return bstatement(depth+1);}
 if(bmatch("POKE")){int32_t a=bexpr(0);brequire(',');int32_t v=bexpr(0);if(!basic_error)bpoke(a,v);return 0;}
 if(bmatch("END")||bmatch("STOP")){if(basic_running)bfinish();return 1;}
 if(bmatch("CLR")){breset_vars();return 0;}
 if(bmatch("RUN")){if(basic_running){basic_error=1;return 0;}breset_vars();basic_pc=basic_offset=0;basic_running=basic_count>0;bspace();if(*bp&&*bp!=':'){int32_t n=bnumber();if(!basic_error)bjump(n);}return basic_running?1:0;}
 if(bmatch("NEW")){if(basic_running){basic_error=1;return 0;}basic_count=0;breset_vars();return 0;}
 if(bmatch("LIST")){if(basic_running){basic_error=1;return 0;}int32_t lo=0,hi=63999;bspace();if(bdigit(*bp)){lo=bnumber();hi=lo;if(bchar('-')){hi=63999;bspace();if(bdigit(*bp))hi=bnumber();}}for(int i=0;i<basic_count;i++)if((int32_t)basic_lines[i].number>=lo&&(int32_t)basic_lines[i].number<=hi){bline_number(basic_lines[i].number);c64_putc(' ');c64_text(basic_lines[i].text);c64_newline();}return 0;}
 (void)bmatch("LET");int var=bvar();brequire('=');int32_t v=bexpr(0);if(!basic_error)basic_vars[var]=v;return 0;
}
static void basic_step(void){for(int budget=0;basic_running&&budget<8;budget++){if(basic_pc>=basic_count){bfinish();break;}bp=basic_lines[basic_pc].text+basic_offset;basic_error=0;int flow=bstatement(0);if(basic_error){bfail();break;}if(!basic_running)break;if(flow==1)continue;bspace();if(*bp==':'){basic_offset=(int)(bp-basic_lines[basic_pc].text)+1;}else if(!*bp){basic_pc++;basic_offset=0;}else{basic_error=1;bfail();break;}}}
static void basic_enter(void){char line[81];int row=c64_cy;if(c64_cont[row]&&row)row--;int count=(row<24&&c64_cont[row+1])?80:40;for(int i=0;i<count;i++)line[i]=(char)c64_screen_petscii(c64_cells[row*40+i]);while(count&&line[count-1]==' ')count--;line[count]=0;c64_cy=row;c64_newline();bp=line;basic_error=0;bspace();if(!*bp)return;if(bdigit(*bp)){int32_t n=bnumber();if(n<0||n>63999)basic_error=4;if(!basic_error)bstore((unsigned)n,bp);if(basic_error)bfail();return;}while(*bp&&!basic_error){int flow=bstatement(0);if(flow==1)break;bspace();if(!*bp)break;if(!bchar(':')){basic_error=1;break;}}if(basic_error)bfail();else if(!basic_running)bready();}
static void c64_key185(u32 scan,u32 ascii,u32 flags){u32 s=scan&255u;if(s==0x1d){c64_ctrl=!(flags&1);return;}if(flags&1)return;c64_mark(c64_cx,c64_cy);if(basic_running){if(s==1||(c64_ctrl&&(ascii==3||ascii=='c'||ascii=='C'))){c64_text("BREAK");c64_newline();bfinish();}goto done;}
 if(c64_ctrl&&s>=2&&s<=9)c64_current_color=(u8)(s-2);
 else if(c64_ctrl&&s>=0x3b&&s<=0x42)c64_current_color=(u8)(s-0x3b+8);
 else if(c64_ctrl&&s==10)c64_reverse=1;else if(c64_ctrl&&s==11)c64_reverse=0;
 else if(s==0x43){c64_bank^=1;c64_all();}
 else if(s==0x44){c64_clear();}
 else if(s==0x47&&!ascii){if(flags&8)c64_clear();else c64_cx=c64_cy=0;}
 else if(s==0x4b&&!ascii){c64_pending_wrap=0;c64_left();}else if(s==0x4d&&!ascii){c64_pending_wrap=0;c64_right();}else if(s==0x48&&!ascii){c64_pending_wrap=0;if(c64_cy)c64_cy--;}else if(s==0x50&&!ascii){c64_pending_wrap=0;c64_down();}
 else if(ascii==13||s==0x1c)basic_enter();else if(ascii==8||s==14)c64_delete(1);else if(s==0x53&&!ascii)c64_delete(0);else if(s==0x52&&!ascii)c64_insert();
 else if(!c64_ctrl&&ascii>=32&&ascii<=126){if(ascii>='a'&&ascii<='z')ascii-=32;c64_putc(ascii);}
 done:c64_cursor_on=!basic_running;c64_mark(c64_cx,c64_cy);c64_present();
}
int retro_c64_draw(const u8 *rom,u16 *surface,volatile u16 *fb,u32 pitch){if(!rom||!surface||!fb||pitch<1600||(pitch&1)||pitch>65536)return -1;scene=surface;screen=fb;stride=pitch/2;c64_rom=rom;c64_active=1;basic_count=basic_running=basic_pc=basic_offset=basic_error=0;breset_vars();c64_boot_text();c64_present();return 0;}
