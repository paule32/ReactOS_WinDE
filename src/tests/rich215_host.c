#define REDE_RICH215 1
#define main original_editor_main
#include "editor159_host.c"
#undef main
static char printed[4096];static unsigned printed_n;
int OpenPrinterA(char *n,void **p,void *d){(void)n;(void)d;*p=(void*)1;return 1;}
int ClosePrinter(void *p){(void)p;return 1;}
uint32_t StartDocPrinterA(void *p,uint32_t n,unsigned char *d){(void)p;assert(n==1);assert(!strcmp(((REDE_DOC_INFO_1A*)d)->pDatatype,"RICH"));printed_n=0;return 7;}
int StartPagePrinter(void *p){(void)p;return 1;}
int EndPagePrinter(void *p){(void)p;return 1;}
int EndDocPrinter(void *p){(void)p;return 1;}
int AbortPrinter(void *p){(void)p;assert(0);return 1;}
int WritePrinter(void *p,void *b,uint32_t n,uint32_t *written){(void)p;assert(n<sizeof printed);memcpy(printed,b,n);printed[n]=0;printed_n=n;*written=n;return 1;}
int main(void){
    const unsigned char code[]="CLASS Foo OF FORM\n  ? \"CLASS & <\" // ENDCLASS\n  local x\n  /* FOR */ x = 1\nENDCLASS\n";
    char xml[4096];int styled;unsigned n=r215_dbase(code,sizeof code-1,xml,sizeof xml-1,&styled);assert(n&&styled);xml[n]=0;
    puts(xml);assert(strstr(xml,"<b>CLASS</b> Foo <b>OF</b> FORM"));assert(strstr(xml,"\"CLASS &amp; &lt;\" <color value=\"#404040\">// ENDCLASS</color>"));
    uint16_t decoded[4096];unsigned dn;assert(r215_decode(xml,n,decoded,&dn));assert(dn==sizeof code-1&&!memcmp(xml,code,dn));
    editor159_wire w={.version=ED159_ABI};assert(!graph_editor_entry(&w));document159 *e=&document;fat32 fs={.write=marker};
    assert(replace161(e,0,0,"AB<&",4));e->anchor=0;e->cursor=2;e->selecting=1;
    format215(e,13);format215(e,14);format215(e,15);format215(e,16);format215(e,18);format215(e,23);
    assert(e->styles215[0]==(R215_B|R215_I|R215_U|R215_S|R215_SUP|(3<<6)));assert(!e->styles215[2]);
    assert(history161(e,0));assert(!(e->styles215[0]&R215_COLOR));assert(history161(e,1));assert((e->styles215[0]&R215_COLOR)==(3<<6));
    assert(save(e,&fs,"STYLE.RPT"));assert(!e->dirty);document159 other={0};assert(load(&other,&fs,"STYLE.RPT"));assert(other.len==4&&!memcmp(other.data,"AB<&",4));assert(other.styles215[0]==e->styles215[0]);
    assert(!save(&other,&fs,"STYLE.TXT"));assert(strstr(other.status,".RPT"));
    w.op=3;w.a=28;assert(!graph_editor_entry(&w));assert(w.job215==7&&printed_n);assert(strstr(printed,"<b><i><u><s><sup><color value=\"#0000FF\">AB</color></sup></s></u></i></b>&lt;&amp;"));puts(printed);
    assert(!graph_editor_entry(&w)); /* each explicit print produces a new job, no stale job id */
    w.op=1;assert(!graph_editor_entry(&w));assert(!w.job215);
    puts("Stage215 syntax, formatting, undo/redo, RPT save/load and spool OK");return 0;
}
