#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "wordpad_doc.h"
#include "heap.h"

void *GetProcessHeap(void) { return 0; }
void *HeapAlloc(void *heap, uint32_t flags, uint32_t bytes)
{
    (void)heap;
    return flags & HEAP_ZERO_MEMORY ? calloc(1,bytes) : malloc(bytes);
}
int HeapFree(void *heap, uint32_t flags, void *memory)
{
    (void)heap; (void)flags;
    free(memory);
    return 1;
}

static void roundtrip(const char *text, const uint16_t *styles, unsigned bytes)
{
    unsigned size;
    void *file;
    wordpad_document doc;
    assert(wordpad_doc_write(text,styles,bytes,&file,&size)==DOC_OK);
    assert(wordpad_doc_read(file,size,&doc)==DOC_OK);
    assert(doc.length==bytes && (!bytes || !memcmp(doc.text,text,bytes)) && !doc.text[bytes]);
    for (unsigned i=0; i<bytes; ++i) assert(doc.styles[i]==(styles ? styles[i] : 0));
    free(doc.text);
    free(doc.styles);

    unsigned char *data=file;
    assert(wordpad_doc_read(file,size-1,&doc)==DOC_INVALID && !doc.text);
    data[512+11]|=1; /* FibBase.fEncrypted */
    assert(wordpad_doc_read(file,size,&doc)==DOC_PASSWORD && !doc.text);
    data[512+11]&=~1;
    data[28]=0; /* Invalid CFB byte order. */
    assert(wordpad_doc_read(file,size,&doc)==DOC_INVALID && !doc.text);
    free(file);
}

int main(void)
{
    static const char sample[]="Gr\xc3\xbc\xc3\x9f" "e \xe2\x82\xac \xf0\x9f\x98\x80\t!\n\n";
    uint16_t styles[sizeof sample-1]={0};
    for (unsigned i=1; i<6; ++i) styles[i]=0x1af;
    roundtrip(sample,styles,sizeof sample-1);
    roundtrip(0,0,0);

    /* Cross character and paragraph FKP boundaries. */
    char many[1500];
    uint16_t mixed[sizeof many];
    for (unsigned i=0; i<sizeof many; ++i) {
        many[i]=i%3 ? 'x' : '\n';
        mixed[i]=(i%7u)<<6 | ((i&1u) ? 0x2f : 0x1f);
    }
    roundtrip(many,mixed,sizeof many);

    /* This payload needs more FAT sectors than the 109 header DIFAT slots. */
    unsigned large_n=3600000;
    char *large=malloc(large_n);
    assert(large);
    memset(large,'q',large_n);
    roundtrip(large,0,large_n);
    free(large);

    void *file;
    unsigned size;
    assert(wordpad_doc_write("\xc0\x80",0,2,&file,&size)==DOC_INVALID && !file);
    assert(wordpad_doc_write("x",0,WORDPAD_DOC_LIMIT,&file,&size)==DOC_LIMIT && !file);
    puts("Project 367: DOC Unicode, format runs, DIFAT and invalid file handling OK");
    return 0;
}
