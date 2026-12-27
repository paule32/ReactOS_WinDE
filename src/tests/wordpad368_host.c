#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "wordpad_rtf.h"
#include "heap.h"

void *GetProcessHeap(void) { return 0; }
void *HeapAlloc(void *heap,uint32_t flags,uint32_t bytes)
{
    (void)heap;
    return flags&HEAP_ZERO_MEMORY?calloc(1,bytes):malloc(bytes);
}
void *HeapReAlloc(void *heap,uint32_t flags,void *block,uint32_t bytes)
{
    (void)heap; (void)flags;
    return realloc(block,bytes);
}
int HeapFree(void *heap,uint32_t flags,void *memory)
{
    (void)heap; (void)flags;
    free(memory);
    return 1;
}
static void release(wordpad_rtf_document *d)
{
    free(d->doc.text); free(d->doc.styles); free(d->attrs);
}
static const char fixture[]=
    "{\\rtf1\\ansi\\ansicpg1252\\deff5\\uc1"
    "{\\fonttbl{\\f5\\froman Times New Roman;}{\\f9\\fswiss Arial;}{\\f77\\fmodern Custom Mono;}}"
    "{\\colortbl;\\red255\\green128\\blue0;}"
    "{\\stylesheet{\\s4\\f9\\fs36\\qc Base;}{\\s5\\sbasedon4\\b Child;}}"
    "\\pard\\s5 Titel {\\i schief}\\par\r\n"
    "\\pard\\qr\\f77\\fs21\\b0 Gr\\'fc\\'dfe \\u8364? \\u-10179?\\u-8704?\\line "
    "{\\*\\hidden \\bin3 {}x}\\cf1 Orange{\\field{\\*\\fldinst INERT}{\\fldrslt !}}\\par "
    "\\pard\\qj\\f5\\fs24\\cf0 Links \\{Klammern\\}\\tab Text\\par "
    "\\pard\\qr\\f9\\fs48}";
int main(int argc,char **argv)
{
    const char expected[]="Titel schief\nGr\xc3\xbc\xc3\x9f" "e \xe2\x82\xac \xf0\x9f\x98\x80\nOrange!\nLinks {Klammern}\tText\n";
    wordpad_rtf_document a;
    assert(wordpad_rtf_read(fixture,sizeof fixture-1,&a)==DOC_OK);
    assert(!strcmp(a.doc.text,expected));
    const char *body=strstr(a.doc.text,"Gr"); unsigned off=(unsigned)(body-a.doc.text);
    assert(a.doc.styles[0]==1 && a.doc.styles[6]==3);
    assert(wp_font(a.attrs[0])==WP_SANS && wp_size(a.attrs[0])==36 && wp_align(a.attrs[0])==WP_CENTER);
    assert(wp_size(a.attrs[off])==21 && wp_align(a.attrs[off])==WP_RIGHT);
    assert(!strcmp(a.fonts.entries[wp_font(a.attrs[off])].name,"Custom Mono"));
    off=(unsigned)(strstr(a.doc.text,"Orange")-a.doc.text);
    assert(wp_align(a.attrs[off])==WP_RIGHT && (a.attrs[off-1]&WP_SOFT_BREAK));
    assert(a.doc.styles[off]==(6u<<6) && wp_align(a.attrs[off+8])==WP_JUSTIFY);
    assert(wp_align(a.attrs[a.doc.length])==WP_RIGHT && wp_size(a.attrs[a.doc.length])==48);
    void *file;
    unsigned size;
    assert(wordpad_rtf_write(a.doc.text,a.doc.styles,a.attrs,a.doc.length,&a.fonts,&file,&size)==DOC_OK);
    if (argc>1) {
        FILE *f=fopen(argv[1],"wb");
        assert(f && fwrite(file,1,size,f)==size && fclose(f)==0);
    }
    wordpad_rtf_document b;
    assert(wordpad_rtf_read(file,size,&b)==DOC_OK);
    assert(b.doc.length==a.doc.length && !strcmp(a.doc.text,b.doc.text));
    assert(!memcmp(a.attrs,b.attrs,(a.doc.length+1)*sizeof *a.attrs));
    assert(!memcmp(a.doc.styles,b.doc.styles,a.doc.length*sizeof *a.doc.styles));
    release(&b);
    assert(wordpad_rtf_read(file,size-1,&b)==DOC_INVALID && !b.doc.text);
    free(file); release(&a);

    static const char broken[]="{\\rtf1{\\pict\\bin999 x}}";
    assert(wordpad_rtf_read(broken,sizeof broken-1,&b)==DOC_INVALID && !b.doc.text);
    assert(wordpad_rtf_read("",WORDPAD_DOC_LIMIT+1,&b)==DOC_LIMIT);
    puts("Project 368: RTF font tables, styles, Unicode, paragraph layout and roundtrip OK");
    return 0;
}
