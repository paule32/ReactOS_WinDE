#include <string.h>
int memcmp(const void *p,const void *q,size_t n)
{
    const unsigned char *a=p,*b=q;
    for(size_t i=0;i<n;++i) if(a[i]!=b[i])return a[i]-b[i];
    return 0;
}
size_t strlen(const char *p){size_t i=0;while(p[i])++i;return i;}
