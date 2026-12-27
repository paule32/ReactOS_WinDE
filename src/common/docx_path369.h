#ifndef REDE_DOCX_PATH369_H
#define REDE_DOCX_PATH369_H

enum { DOCX_LEAF_CAP369=64 };

static inline int docx_ending369(const char *name)
{
    unsigned n=0;
    while (name[n]) ++n;
    return n>5 && name[n-5]=='.' && (name[n-4]|32)=='d' &&
           (name[n-3]|32)=='o' && (name[n-2]|32)=='c' && (name[n-1]|32)=='x';
}

static inline int docx_leaf369(const char *name)
{
    unsigned n=0;
    if (*name==' ' || *name=='.') return 0;
    for (;name[n];++n) {
        unsigned c=(unsigned char)name[n];
        if (n>=DOCX_LEAF_CAP369-1 || c<32 || c==127 || c=='/' || c=='\\' ||
            c==':' || c=='"' || c=='*' || c=='?' || c=='<' || c=='>' || c=='|')
            return 0;
    }
    return docx_ending369(name);
}

static inline const char *docx_path369(const char *path)
{
    const char *leaf=path;
    unsigned n=0;
    for (;n<256 && path[n];++n)
        if (path[n]=='/') leaf=path+n+1;
    return n<256 && docx_leaf369(leaf)?leaf:0;
}
#endif
