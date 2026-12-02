#ifndef REDE_PE40_H
#define REDE_PE40_H
typedef unsigned char ul8;
typedef unsigned short ul16;
typedef unsigned int ul32;
#define UL_MAX_IMAGE (32u*1024u*1024u)
#define UL_MAX_SECTIONS 96
#define UL_DLL 0x2000u
/* All buffers are caller-owned, disjoint, and accessible to the kernel. */
typedef struct {ul32 va,span,raw,size,flags;} ul_section;
typedef struct {ul32 base,size,headers,entry,flags,count; ul32 dir[16][2]; ul_section sec[UL_MAX_SECTIONS];} ul_pe;
int ul_pe_parse(const ul8*,ul32,ul_pe*);
int ul_pe_map(const ul8*,ul32,const ul_pe*,ul8*,ul32,ul32);
int ul_pe_range(const ul_pe*,ul32,ul32);
ul32 ul_get32(const ul8*);
void ul_put32(ul8*,ul32);
#endif
