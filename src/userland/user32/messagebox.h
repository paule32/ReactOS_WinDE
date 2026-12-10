#ifndef REDE_MESSAGEBOX193_H
#define REDE_MESSAGEBOX193_H
#include <stdint.h>
#include "../wdm/wdm.h"
#define REDE_MESSAGEBOX193 0x0153u
#define MB_OK 0u
#define MB_OKCANCEL 1u
#define MB_YESNOCANCEL 3u
#define MB_YESNO 4u
#define MB_ICONERROR 0x10u
#define MB_ICONQUESTION 0x20u
#define MB_ICONWARNING 0x30u
#define MB_ICONINFORMATION 0x40u
#define MB_DEFBUTTON1 0u
#define MB_DEFBUTTON2 0x100u
#define MB_DEFBUTTON3 0x200u
#define IDOK 1
#define IDCANCEL 2
#define IDYES 6
#define IDNO 7
/* Fixed-size, pointer-free syscall wire; ANSI (single-byte) strings. */
typedef struct rede_messagebox193 { uint32_t owner, type; char text[256], caption[80]; } rede_messagebox193;
#if defined(_WIN32)
#define MB193_CALL __stdcall
#else
#define MB193_CALL
#endif
#if defined(_WIN32) && defined(REDE_USER32_BUILD)
#define MB193_IMPORT __declspec(dllexport)
#elif defined(_WIN32)
#define MB193_IMPORT __declspec(dllimport)
#else
#define MB193_IMPORT
#endif
/* IA-32 Win32 ABI: HWND is a 32-bit handle, LPCSTR is a NUL-terminated string. */
MB193_IMPORT int MB193_CALL MessageBoxA(uint32_t owner, const char *text, const char *caption, uint32_t type);
MB193_IMPORT int MB193_CALL MessageBox(uint32_t owner, const char *text, const char *caption, uint32_t type);
#endif
