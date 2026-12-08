#ifndef ADF174_H
#define ADF174_H
#include <stdint.h>
#define ADF_BLOCKS 1760u
#define ADF_ROOT 880u
#define ADF_BYTES (ADF_BLOCKS*512u)
typedef struct {void*ctx;int(*read)(void*,unsigned,unsigned char*);int(*write)(void*,unsigned,const unsigned char*);} adf174;
int adf_format(adf174*,const char*);
int adf_mkdir(adf174*,const char*);
/* 1 complete, 2 visitor paused, 0 invalid or I/O error. */
int adf_dir(adf174*,const char*,int(*)(void*,const char*,int,unsigned),void*);
#endif
