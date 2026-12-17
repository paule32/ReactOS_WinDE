/* Native host PE structure/relocation verification (does not execute IA-32). */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../kernel/userland/dll.h"
int main(int argc,char **argv){
    assert(argc>2);FILE *f=fopen(argv[1],"rb");assert(f);assert(!fseek(f,0,SEEK_END));long n=ftell(f);assert(n>0);rewind(f);
    ul8 *data=malloc((size_t)n);assert(data&&fread(data,1,(size_t)n,f)==(size_t)n);fclose(f);
    ul_module m={0};assert(ul_pe_parse(data,(ul32)n,&m.pe));assert((m.pe.flags&UL_DLL)&&!m.pe.entry&&!m.pe.dir[1][0]&&m.pe.dir[5][0]);
    m.image=malloc(m.pe.size);assert(m.image);m.base=0x5f000000;m.refs=1;
    assert(ul_pe_map(data,(ul32)n,&m.pe,m.image,m.pe.size,m.base));
    for(int i=2;i<argc;i++){ul32 addr;assert(ul_module_export(&m,argv[i],0,&addr));assert(addr>=m.base&&addr-m.base<m.pe.size);}
    assert(ul_get32(m.image+m.pe.dir[0][0]+24)==(ul32)(argc-2));
    free(m.image);free(data);printf("GMP32: %d exports, PE32, no CRT imports, relocation verified\n",argc-2);return 0;
}
