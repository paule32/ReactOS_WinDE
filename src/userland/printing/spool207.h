#ifndef REDE_SPOOL207_H
#define REDE_SPOOL207_H
#include <stdint.h>
#define PRINT207_MAX 1048576u
#if defined(_WIN32)
#define PS_CALL __stdcall
#if defined(REDE_SPOOL_BUILD)
#define PS_API __declspec(dllexport)
#else
#define PS_API __declspec(dllimport)
#endif
#else
#define PS_CALL
#define PS_API
#endif
typedef struct {char *pDocName,*pOutputFile,*pDatatype;} REDE_DOC_INFO_1A;
PS_API int PS_CALL OpenPrinterA(char *,void **,void *);
PS_API int PS_CALL ClosePrinter(void *);
PS_API uint32_t PS_CALL StartDocPrinterA(void *,uint32_t,unsigned char *);
PS_API int PS_CALL StartPagePrinter(void *);
PS_API int PS_CALL WritePrinter(void *,void *,uint32_t,uint32_t *);
PS_API int PS_CALL EndPagePrinter(void *);
PS_API int PS_CALL EndDocPrinter(void *);
PS_API int PS_CALL AbortPrinter(void *);
#endif
