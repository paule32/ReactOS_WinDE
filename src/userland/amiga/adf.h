#ifndef ADF174_H
#define ADF174_H
#include <stdint.h>
#define ADF_BLOCKS 1760u
#define ADF_ROOT 880u
#define ADF_BYTES (ADF_BLOCKS*512u)
/* Flat AmigaDOS OFS/FFS hardfiles, 512-byte blocks, no RDB. */
#define ADF_MAX_BLOCKS297 524288u
#define ADF_MAX_BYTES297 (ADF_MAX_BLOCKS297*512u)
#define ADF_MAP_BITS297 4064u
typedef struct
{
    void *ctx;
    int (*read)(void *, unsigned, unsigned char *);
    int (*write)(void *, unsigned, const unsigned char *);
    unsigned blocks; /* 0 = legacy 880 KiB disk; otherwise exact image size / 512 */
} adf174;
#if defined(_WIN32) && defined(ADF176_BUILD)
#define ADF_API __declspec(dllexport)
#elif defined(_WIN32)
#define ADF_API __declspec(dllimport)
#else
#define ADF_API
#endif
/* Copy a snapshot of a subtree, auto-rename top-level collisions. Source and
 * destination may refer to the same image. Never delete on copy failure. */
typedef struct {unsigned bytes,total,files,dirs;} adf_transfer298;
ADF_API int adf_clone_begin298(adf174 *,const char *,adf174 *,const char *);
/* 0 failed, 1 complete, 2 more work. Cancel only before commit. */
ADF_API int adf_clone_step298(adf_transfer298 *);
ADF_API void adf_clone_cancel298(void);
ADF_API int adf_clone(adf174 *, const char *, adf174 *, const char *);
ADF_API int adf_remove(adf174 *, const char *);
ADF_API int adf_inside(adf174 *, const char *, const char *);
ADF_API int adf_space(adf174 *, unsigned *, unsigned *);
ADF_API int adf_probe(adf174 *);
ADF_API int adf_isdir(adf174 *, const char *);
ADF_API int adf_format(adf174 *, const char *);
/* Only for a newly allocated, zero-initialized image. */
ADF_API int adf_format_empty179(adf174 *, const char *);
ADF_API int adf_format_empty297(adf174 *, const char *, unsigned ffs);
ADF_API int adf_kind297(adf174 *); /* DOS0=0, DOS1=1, invalid=-1 */
ADF_API int adf_mkdir(adf174 *, const char *);
/* 1 complete, 2 visitor paused, 0 invalid or I/O error. */
ADF_API int adf_dir(adf174 *, const char *, int (*)(void *, const char *, int, unsigned), void *);
/* Stream OFS file payload, not the directory header; 1 success, 0 error. */
ADF_API int adf_read_file(adf174 *, const char *, int (*)(void *, const unsigned char *, unsigned),
                          void *);
/* Create a new OFS/FFS file; reader must provide exactly n bytes or fail. */
ADF_API int adf_write_file297(adf174 *, const char *, unsigned,
                             int (*)(void *, unsigned char *, unsigned), void *);
#endif
