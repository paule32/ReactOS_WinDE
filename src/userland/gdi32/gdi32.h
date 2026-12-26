#ifndef REDE_GDI32_H
#define REDE_GDI32_H
#include <stdint.h>

#if defined(__i386__) || defined(_M_IX86)
#define REDE_GDI_CALL __attribute__((stdcall))
#else
#define REDE_GDI_CALL
#endif
#if defined(_WIN32) && !defined(REDE_GDI_BUILD)
#define REDE_GDI_API __declspec(dllimport)
#else
#define REDE_GDI_API
#endif

/* Freestanding i386 PE declarations. Use these or the platform SDK headers,
 * rather than including both sets of Win32 type declarations in one file. */
typedef uint32_t GDIHANDLE;
typedef uint32_t GDICOLOR;
typedef struct { int32_t left,top,right,bottom; } GDI_RECT;
typedef struct {
    uint32_t size;
    int32_t width, height;
    uint16_t planes, bit_count;
    uint32_t compression, image_size;
    int32_t x_ppm, y_ppm;
    uint32_t colors_used, colors_important;
} GDI_BITMAPINFOHEADER;

#define GDI_BI_RGB 0u
#define GDI_DIB_RGB_COLORS 0u
#define GDI_CLR_INVALID UINT32_C(0xffffffff)
#define GDI_SRCCOPY UINT32_C(0x00cc0020)
#define GDI_PATCOPY UINT32_C(0x00f00021)
#define GDI_RGB(r,g,b) (((uint32_t)(uint8_t)(r)) | ((uint32_t)(uint8_t)(g)<<8) | ((uint32_t)(uint8_t)(b)<<16))

REDE_GDI_API GDIHANDLE REDE_GDI_CALL CreateCompatibleDC(GDIHANDLE);
REDE_GDI_API int REDE_GDI_CALL DeleteDC(GDIHANDLE);
REDE_GDI_API GDIHANDLE REDE_GDI_CALL CreateDIBSection(GDIHANDLE,
    const GDI_BITMAPINFOHEADER *, uint32_t, void **, GDIHANDLE, uint32_t);
REDE_GDI_API GDIHANDLE REDE_GDI_CALL CreateSolidBrush(GDICOLOR);
REDE_GDI_API GDIHANDLE REDE_GDI_CALL SelectObject(GDIHANDLE, GDIHANDLE);
REDE_GDI_API int REDE_GDI_CALL DeleteObject(GDIHANDLE);
REDE_GDI_API GDICOLOR REDE_GDI_CALL GetPixel(GDIHANDLE, int32_t, int32_t);
REDE_GDI_API GDICOLOR REDE_GDI_CALL SetPixel(GDIHANDLE, int32_t, int32_t, GDICOLOR);
REDE_GDI_API int REDE_GDI_CALL BitBlt(GDIHANDLE, int32_t, int32_t, int32_t, int32_t,
    GDIHANDLE, int32_t, int32_t, uint32_t);
REDE_GDI_API int REDE_GDI_CALL PatBlt(GDIHANDLE, int32_t, int32_t, int32_t, int32_t, uint32_t);
REDE_GDI_API int REDE_GDI_CALL RedeSetClipRect(GDIHANDLE, const GDI_RECT *);
#endif
