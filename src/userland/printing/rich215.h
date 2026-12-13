#ifndef REDE_RICH215_H
#define REDE_RICH215_H
/* Shared bounded RPT serializer. Styles are attached to source bytes. */
#include <stdint.h>
#define R215_B 1u
#define R215_I 2u
#define R215_U 4u
#define R215_S 8u
#define R215_SUB 16u
#define R215_SUP 32u
#define R215_COLOR 448u
static const char *const r215_colors[]={"#000000","#FF0000","#008000","#0000FF","#404040","#800080","#FF8000","#008080"};
typedef struct {char *p; unsigned n,cap,failed,runs;} r215_writer;
static inline void r215_put(r215_writer *w,const char *s){while(*s){if(w->n==w->cap){w->failed=1;return;}if(w->p)w->p[w->n]=*s;w->n++;s++;}}
static inline void r215_char(r215_writer *w,unsigned char c){
    if(c=='&')r215_put(w,"&amp;");else if(c=='<')r215_put(w,"&lt;");else if(c=='>')r215_put(w,"&gt;");
    else if(c=='\f')r215_put(w,"<page/>");else if(c=='\r')r215_put(w,"&#13;");
    else if(c<32&&c!='\n'&&c!='\t')w->failed=1;else if(w->n<w->cap){if(w->p)w->p[w->n]=(char)c;w->n++;}else w->failed=1;
}
static inline void r215_open(r215_writer *w,unsigned s){
    if(++w->runs>4000)w->failed=1;
    if(s&R215_B)r215_put(w,"<b>");if(s&R215_I)r215_put(w,"<i>");if(s&R215_U)r215_put(w,"<u>");if(s&R215_S)r215_put(w,"<s>");
    if(s&R215_SUB)r215_put(w,"<sub>");else if(s&R215_SUP)r215_put(w,"<sup>");
    if(s&R215_COLOR){r215_put(w,"<color value=\"");r215_put(w,r215_colors[(s&R215_COLOR)>>6]);r215_put(w,"\">");}
}
static inline void r215_close(r215_writer *w,unsigned s){
    if(s&R215_COLOR)r215_put(w,"</color>");if(s&R215_SUB)r215_put(w,"</sub>");else if(s&R215_SUP)r215_put(w,"</sup>");
    if(s&R215_S)r215_put(w,"</s>");if(s&R215_U)r215_put(w,"</u>");if(s&R215_I)r215_put(w,"</i>");if(s&R215_B)r215_put(w,"</b>");
}
static inline unsigned r215_encode(const unsigned char *p,const uint16_t *styles,unsigned n,char *out,unsigned cap){
    r215_writer w={out,0,cap,0,0};unsigned s=0;r215_put(&w,"<print>");
    for(unsigned i=0;i<n&&!w.failed;i++){unsigned t=styles?styles[i]:0;if(t!=s){r215_close(&w,s);r215_open(&w,t);s=t;}r215_char(&w,p[i]);}
    r215_close(&w,s);r215_put(&w,"</print>");return w.failed?0:w.n;
}
static inline int r215_ident(unsigned c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c>=128;}
static inline int r215_keyword(const unsigned char *p,unsigned n){
    static const char *const keys[]={"CLASS","OF","ENDCLASS","TRY","CATCH","FINALLY","ENDTRY","END","NEW","THROW","RAISE","WITH","ENDWITH","PROCEDURE","RETURN","PUBLIC","PRIVATE","PROTECTED","LOCAL","IF","ELSE","ENDIF","FUNCTION","WHILE","ENDWHILE","FOR","TO","ENDFOR","BREAK","PROPERTY","READ","WRITE","THIS","SUPER","SET","PRINTER","ON","OFF","AND","OR","NOT","TRUE","FALSE","NULL"};
    for(unsigned k=0;k<sizeof keys/sizeof keys[0];k++){unsigned j=0;while(j<n&&keys[k][j]&&(p[j]>='a'&&p[j]<='z'?p[j]-32:p[j])==(unsigned char)keys[k][j])j++;if(j==n&&!keys[k][j])return 1;}return 0;
}
/* Same comments and doubled-quote literals as DBASEC's lexer, plus classic
 * leading * and NOTE comments. No keyword styling inside strings/comments. */
static inline unsigned r215_dbase(const unsigned char *p,unsigned n,char *out,unsigned cap,int *styled){
    r215_writer w={out,0,cap,0,0};unsigned i=0;int bol=1;*styled=0;if(out)r215_put(&w,"<print>");
    while(i<n&&!w.failed){unsigned a=i,c=p[i],d=i+1<n?p[i+1]:0,s=0;
        if((c=='/'&&d=='/')||(c=='&'&&d=='&')||(c=='*'&&(d=='*'||bol))){while(i<n&&p[i]!='\n'&&p[i]!='\r')i++;s=4u<<6;}
        else if(c=='/'&&d=='*'){i+=2;while(i<n){if(p[i]=='*'&&i+1<n&&p[i+1]=='/'){i+=2;break;}i++;}s=4u<<6;}
        else if(c=='\''||c=='"'){i++;while(i<n&&p[i]!='\r'&&p[i]!='\n'){if(p[i++]==c){if(i<n&&p[i]==c)i++;else break;}}}
        else if(r215_ident(c)){while(i<n&&r215_ident(p[i]))i++;if(r215_keyword(p+a,i-a))s=R215_B;
            if(bol&&i-a==4&&(p[a]|32)=='n'&&(p[a+1]|32)=='o'&&(p[a+2]|32)=='t'&&(p[a+3]|32)=='e'){while(i<n&&p[i]!='\r'&&p[i]!='\n')i++;s=4u<<6;}}
        else i++;
        if(s){*styled=1;if(!out)return 1;r215_open(&w,s);}
        if(out){for(unsigned j=a;j<i&&!w.failed;j++)r215_char(&w,p[j]);if(s)r215_close(&w,s);}
        for(unsigned j=a;j<i;j++){if(p[j]=='\r'||p[j]=='\n')bol=1;else if(p[j]!=' '&&p[j]!='\t')bol=0;}
    }
    if(!out)return 1;
    r215_put(&w,"</print>");return w.failed?0:w.n;
}
/* Read the deliberately small RPT dialect (no DTD or arbitrary XML).
 * Output is compacted in place; caller provides n style entries. */
static inline int r215_eq(const char *p,unsigned n,const char *q){unsigned i=0;while(i<n&&q[i]&&p[i]==q[i])i++;return i==n&&!q[i];}
static inline int r215_decode(char *p,unsigned n,uint16_t *styles,unsigned *out){
    unsigned i=0,k=0,st=0,depth=0,stack[64],tags[64];
    if(n<15||!r215_eq(p,7,"<print>"))return 0;i=7;
    while(i<n){if(p[i]=='<'){unsigned a=++i;while(i<n&&p[i]!='>')i++;if(i==n)return 0;unsigned z=i++-a,t=0,v=0;
        if(r215_eq(p+a,z,"/print")){if(depth)return 0;while(i<n&&(p[i]==' '||p[i]=='\t'||p[i]=='\r'||p[i]=='\n'))i++;if(i!=n)return 0;*out=k;return 1;}
        if(r215_eq(p+a,z,"br/")||r215_eq(p+a,z,"page/")){styles[k]=st;p[k++]=p[a]=='b'?'\n':'\f';continue;}
        int close=p[a]=='/';if(close){a++;z--;}
        const char *names[]={"b","i","u","s","sub","sup","color"};
        for(unsigned j=0;j<7;j++)if(r215_eq(p+a,z,names[j])){t=j+1;break;}
        if(!close&&z==21&&r215_eq(p+a,13,"color value=\"")&&p[a+20]=='\"')for(unsigned j=0;j<8;j++)if(r215_eq(p+a+13,7,r215_colors[j])){t=7;v=j<<6;break;}
        if(!t||(!close&&t==7&&z!=21))return 0;
        if(close){if(!depth||tags[depth-1]!=t)return 0;st=stack[--depth];}
        else{if(depth==64)return 0;stack[depth]=st;tags[depth++]=t;if(t==7)st=(st&~R215_COLOR)|v;else if(t==5||t==6)st=(st&~(R215_SUB|R215_SUP))|(1u<<(t-1));else st|=1u<<(t-1);}
    }else{unsigned c=(unsigned char)p[i++];if(c=='&'){unsigned a=i;while(i<n&&p[i]!=';'&&i-a<5)i++;if(i==n||p[i]!=';')return 0;unsigned z=i++-a;
        if(r215_eq(p+a,z,"amp"))c='&';else if(r215_eq(p+a,z,"lt"))c='<';else if(r215_eq(p+a,z,"gt"))c='>';else if(r215_eq(p+a,z,"#13"))c='\r';else return 0;}
        styles[k]=st;p[k++]=(char)c;}}
    return 0;
}
#endif
