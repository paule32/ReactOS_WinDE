#ifndef ADF174_H
#define ADF174_H
#include <stdint.h>
#define ADF_BLOCKS 1760u
#define ADF_ROOT 880u
#define ADF_BYTES (ADF_BLOCKS*512u)
typedef struct
{
    void *ctx;
    int (*read)(void *, unsigned, unsigned char *);
    int (*write)(void *, unsigned, const unsigned char *);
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
ADF_API int adf_clone(adf174 *, const char *, adf174 *, const char *);
ADF_API int adf_remove(adf174 *, const char *);
ADF_API int adf_inside(adf174 *, const char *, const char *);
ADF_API int adf_space(adf174 *, unsigned *, unsigned *);
ADF_API int adf_probe(adf174 *);
ADF_API int adf_isdir(adf174 *, const char *);
ADF_API int adf_format(adf174 *, const char *);
/* Only for a newly allocated, zero-initialized image. */
ADF_API int adf_format_empty179(adf174 *, const char *);
ADF_API int adf_mkdir(adf174 *, const char *);
/* 1 complete, 2 visitor paused, 0 invalid or I/O error. */
ADF_API int adf_dir(adf174 *, const char *, int (*)(void *, const char *, int, unsigned), void *);
/* Stream OFS file payload, not the directory header; 1 success, 0 error. */
ADF_API int adf_read_file(adf174 *, const char *, int (*)(void *, const unsigned char *, unsigned),
                          void *);
#endif
