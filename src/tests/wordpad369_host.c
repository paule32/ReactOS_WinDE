#include "wordpad_docx.h"
#include "heap.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
static void release(wordpad_rich_document *d)
{
    free(d->doc.text); free(d->doc.styles); free(d->attrs);
}
static unsigned at_text(const wordpad_rich_document *d,const char *pattern)
{
    const char *found=strstr(d->doc.text,pattern);
    assert(found);
    return (unsigned)(found-d->doc.text);
}

int main(int argc,char **argv)
{
    assert(argc==3);
    FILE *f=fopen(argv[1],"rb");
    assert(f && !fseek(f,0,SEEK_END));
    unsigned size=(unsigned)ftell(f);
    rewind(f);
    void *data=malloc(size);
    assert(data && fread(data,1,size,f)==size && fclose(f)==0);
    wordpad_rich_document a,b;
    assert(wordpad_docx_read(data,size,&a)==DOC_OK);
    assert(!strcmp(a.doc.text,"Titel & Mitte\nRechts Grüße € 😀\tTeal\nFortsetzung\nBlocksatz.\n"));
    unsigned title=at_text(&a,"Titel"), right=at_text(&a,"Rechts"), teal=at_text(&a,"Teal");
    assert(!strcmp(a.fonts.entries[wp_font(a.attrs[title])].name,"Theme Serif"));
    assert(wp_size(a.attrs[title])==36 && wp_align(a.attrs[title])==WP_CENTER);
    assert(a.doc.styles[title]==1);
    assert(!strcmp(a.fonts.entries[wp_font(a.attrs[right])].name,"Courier New"));
    assert(wp_size(a.attrs[right])==23 && wp_align(a.attrs[right])==WP_RIGHT);
    assert(a.doc.styles[teal]==(7u<<6) && (a.attrs[teal+4]&WP_SOFT_BREAK));
    assert(wp_align(a.attrs[at_text(&a,"Blocksatz")])==WP_JUSTIFY);
    assert(wp_align(a.attrs[a.doc.length])==WP_CENTER && wp_size(a.attrs[a.doc.length])==44);
    assert(wordpad_docx_read(data,size-1,&b)==DOC_INVALID && !b.doc.text);
    free(data);

    assert(wordpad_docx_write(a.doc.text,a.doc.styles,a.attrs,a.doc.length,&a.fonts,&data,&size)==DOC_OK);
    f=fopen(argv[2],"wb");
    assert(f && fwrite(data,1,size,f)==size && fclose(f)==0);
    assert(wordpad_docx_read(data,size,&b)==DOC_OK);
    assert(!strcmp(a.doc.text,b.doc.text) && a.doc.length==b.doc.length);
    for (unsigned i=0;i<=a.doc.length;++i) {
        uint32_t v=a.attrs[i],w=b.attrs[i];
        assert(!strcmp(a.fonts.entries[wp_font(v)].name,b.fonts.entries[wp_font(w)].name));
        assert((v&~127u)==(w&~127u));
        if (i<a.doc.length) assert(a.doc.styles[i]==b.doc.styles[i]);
    }
    release(&a); release(&b);
    /* A store-mode payload cannot evade verification if its bytes change. */
    unsigned char *p=data;
    p[64]^=1;
    assert(wordpad_docx_read(data,size,&b)==DOC_INVALID && !b.doc.text);
    free(data);
    assert(wordpad_docx_read("",WORDPAD_DOC_LIMIT+1,&b)==DOC_LIMIT);
    puts("Project 369: compressed DOCX, styles, theme fonts, Unicode, XML/ZIP and roundtrip OK");
    return 0;
}
