/* Reuse the in-memory FAT device and short-file fixture helpers. */
#define main short_file_tests
#include "fat117_host.c"
#undef main

static unsigned list_count;
static const char long_name[]="Projektmappe mit Umlaut Ä.docx";

static int collect(void *ctx,const char *name,unsigned attr)
{
    (void)ctx;
    assert(!(attr&8));
    if (!strcmp(name,long_name)) ++list_count;
    assert(strncmp(name,"DX",2)); /* The WordPad list shows the long name. */
    return 0;
}

static void check_docx(fat32 *fs,const char *path,const char *content)
{
    fatfile file;
    u8 attr=0;
    assert(!fat_open_docx369(fs,path,&file,&attr) && (attr&32));
    char b[32];
    u32 got=0;
    assert(!fat_read(&file,b,sizeof b,&got) && got==strlen(content) && !memcmp(b,content,got));
}

int main(void)
{
    fat32 f={0,rd,wr,128,1,3,125,2,1,1,2};
    memset(disk[1]+8,255,4);
    memcpy(disk[2],disk[1],512);
    for (unsigned i=0;i<14;++i) {
        char name[12];
        assert(snprintf(name,sizeof name,"ITEM%04uTXT",i)==11);
        fatfile empty;
        assert(!fat_create(&f,name,&empty));
    }
    add(&f,"TEMP    TMP","first");
    assert(!fat_publish_docx369(&f,"TEMP    TMP",long_name,0));
    check_docx(&f,"PROJEKTMAPPE MIT UMLAUT ä.DOCX","first");
    assert(!fat_list_docx369(&f,"",collect,0) && list_count==1);
    add(&f,"TEMP    TMP","second");
    assert(fat_publish_docx369(&f,"TEMP    TMP",long_name,0));
    check_docx(&f,long_name,"first");
    assert(!fat_publish_docx369(&f,"TEMP    TMP",long_name,1));
    check_docx(&f,long_name,"second");
    fatfile old;
    assert(fat_open(&f,"TEMP    TMP",&old));

    assert(!fat_mkdir(&f,"SUB        "));
    add(&f,"SUB        /TEMP    TMP","nested");
    assert(!fat_publish_docx369(&f,"SUB        /TEMP    TMP","SUB        /A.docx",0));
    check_docx(&f,"SUB        /a.DOCX","nested");
    assert(fat_open_docx369(&f,"A.docx",&old,0));
    puts("Project 369: VFAT DOCX names, directory boundary, collision and verified replacement OK");
    return 0;
}
