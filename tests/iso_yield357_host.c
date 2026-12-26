#include "../src/kernel/userland/iso9660.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BLOCKS=80, ROOT_LBA=20, DATA_LBA=22, FILE_BYTES=70000 };
static unsigned yields, data_reads, last_reads, allocs, fail_at;
static unsigned char directory[ISO_BLOCK];

static void both32(unsigned char *p,unsigned v)
{
    for(unsigned i=0;i<4;i++) {
        p[i]=(unsigned char)(v>>(i*8));
        p[7-i]=p[i];
    }
}

static int read_sector(void *ctx,ul32 lba,void *out)
{
    (void)ctx;
    if(lba==ROOT_LBA) memcpy(out,directory,ISO_BLOCK);
    else if(lba>=DATA_LBA && lba<BLOCKS) {
        if(lba==fail_at) return -1;
        memset(out,(int)lba,ISO_BLOCK);
        ++data_reads;
    } else return -1;
    return 0;
}

static void *alloc(void *ctx,ul32 size)
{
    (void)ctx;
    assert(size==FILE_BYTES);
    void *p=malloc(size);
    if(p) ++allocs;
    return p;
}

static void release(void *ctx,void *p)
{
    (void)ctx;
    assert(allocs>0);
    --allocs;
    free(p);
}

static void yielded(void)
{
    assert(data_reads>last_reads && data_reads-last_reads<=16);
    last_reads=data_reads;
    ++yields;
}

int main(void)
{
    directory[0]=44;
    both32(directory+2,DATA_LBA);
    both32(directory+10,FILE_BYTES);
    directory[28]=directory[31]=1;
    directory[32]=10;
    memcpy(directory+33,"DEMO.EXE;1",10);
    iso_fs55 iso={.read=read_sector,.blocks=BLOCKS,.capacity=BLOCKS,
                  .root={ROOT_LBA,ISO_BLOCK,2},.mounted=1};
    const ul_backend io={.alloc=alloc,.release=release};
    ul8 *data=0; ul32 length=0;
    assert(iso_image_progress357(&iso,"DEMO    EXE",&io,&data,&length,yielded));
    assert(length==FILE_BYTES && yields==3 && allocs==1);
    for (unsigned i=0;i<length;++i) assert(data[i]==DATA_LBA+i/ISO_BLOCK);
    release(0,data);
    data_reads=last_reads=yields=0;
    fail_at=DATA_LBA+17;
    assert(!iso_image_progress357(&iso,"DEMO    EXE",&io,&data,&length,yielded));
    assert(!data && !length && !allocs && yields==1);
    puts("Project 357: ISO read yields between 32 KiB slices and frees failed loads");
}
