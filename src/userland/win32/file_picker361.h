#ifndef REDE_FILE_PICKER361_H
#define REDE_FILE_PICKER361_H

enum { PICKER361_FILE_LIMIT=8*1024*1024 };
typedef REDE_OPENFILE_RESULTA file361;

static int name_match361(const char *a,const char *b)
{
    while (*a || *b) {
        unsigned x=(unsigned char)*a++, y=(unsigned char)*b++;
        if (x>='a' && x<='z') x-=32;
        if (y>='a' && y<='z') y-=32;
        if (x!=y) return 0;
    }
    return 1;
}

static void fat_name361(char *text,const char *packed)
{
    const char *part=packed;
    while (*packed) if (*packed++=='/') part=packed;
    unsigned n=0;
    for (unsigned i=0;i<8 && part[i] && part[i]!=' ';++i) text[n++]=part[i];
    if (n && part[8] && part[8]!=' ') {
        text[n++]='.';
        for (unsigned i=8;i<11 && part[i] && part[i]!=' ';++i) text[n++]=part[i];
    }
    text[n]=0;
}

static rede_request54 file_request361(const file361 *file,unsigned op)
{
    rede_request54 r={.version=REDE54_ABI,.op=op,.flags=file->generation};
    if (file->drive>='E') { r.path[0]=file->drive; r.path[1]=':'; }
    append(r.path,sizeof r.path,file->path);
    return r;
}

static const char *leaf361(const char *path)
{
    const char *leaf=path;
    while (*path) if (*path++=='/') leaf=path;
    return leaf;
}

static void *read_file361(const file361 *file,unsigned *size)
{
    unsigned bytes;
    rede_cd56 cd={.version=REDE54_ABI,.op=R56_STAT};
    rede_request54 fat=file_request361(file,R54_OPEN);
    if (file->drive=='D') {
        append(cd.path,sizeof cd.path,file->path);
        if (RedeCdStat(&cd) || (cd.attr&16u)) return 0;
        bytes=cd.size;
    } else {
        if (RedeFsCall(&fat)) return 0;
        bytes=fat.size;
    }
    if (!bytes || bytes>PICKER361_FILE_LIMIT) return 0;
    uint8_t *data=VirtualAlloc(0,bytes,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    if (!data) return 0;
    if (file->drive=='D') {
        for (unsigned off=0;off<bytes;) {
            unsigned n=bytes-off;
            if (n>REDE54_IO) n=REDE54_IO;
            cd.offset=off; cd.length=n; cd.buffer=(uint32_t)(uintptr_t)(data+off);
            if (RedeCdRead(&cd) || cd.result!=n || cd.size!=bytes) goto failed;
            off+=n;
        }
    } else {
        fat=file_request361(file,R54_FETCH250); fat.length=bytes; fat.buffer=(uint32_t)(uintptr_t)data;
        if (RedeFsCall(&fat) || fat.result!=bytes) goto failed;
    }
    *size=bytes;
    return data;
failed:
    VirtualFree(data,0,MEM_RELEASE);
    return 0;
}

#endif
