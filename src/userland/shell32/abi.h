#ifndef REDE_SHELL_ABI54_H
#define REDE_SHELL_ABI54_H
#include <stdint.h>
#include "../../common/dos21_386.h"
/* Versioned, fixed-width private ABI; not a Win32 binary API. User pointers
 * are 32-bit virtual addresses, never native FAT structures or disk LBAs. */
#define REDE54_ABI 1u
#define REDE54_IO 4096u
#define REDE298_IO 32768u
/* R54_MOUNT C: only: reuse the already mounted fixed disk. */
#define REDE290_MOUNT_REUSE 1u
#define REDE54_LIST 64u
#define REDE54_ERR 0xffffffffu
#define REDE_BREAK263 0x0154u
#define REDE54_FS 0x0140u
/* FAT paths: legacy packed 8.3 path = C:, or E:..Z: prefix + packed path.
 * R54_MOUNT with "E:" queries or attaches that volume; FORMAT remains C: only.
 * USB requests: upper 16 bits of flags are a nonzero media generation, returned
 * by MOUNT and required for all subsequent operations. Attribute bits remain low.
 * A stale generation must never be retried against a replacement device. */
#define REDE69_GENERATION_SHIFT 16u
#define REDE69_GENERATION_MASK 0xffff0000u
#define REDE54_PRESENT 0x0141u
/* Shell-only extended present: bit 30 + 16-bit caret (ffff = hidden). */
#define REDE211_FRAME50 0x40000000u
#define REDE212_FRAME60 0x40010000u
/* Mode index is carried in bits 16..18, caret in the low word. */
#define REDE213_FRAME 0x40100000u
#define REDE54_DATE 0x0142u
#define REDE54_BEEP 0x0143u
#define REDE56_CD 0x0144u
enum
{
    R56_STAT = 1,
    R56_READ,
    R56_NEXT
};
/* UTF-8 path, absolute D:\\ or D:/. NEXT uses offset as opaque cursor.
 * STAT returns the FAT-format date/time in result. Zero means unknown. */
typedef struct
{
    uint32_t version, op, offset, length, buffer, result, size, attr;
    char path[256];
    char name[256];
} rede_cd56;
/* INIT arguments: a = custom font, b = RTC seconds,
 * c = validated live GUI capability (1 available, 0 unavailable), d reserved. */
#define REDE54_INIT 0u
#define REDE54_EVENT 1u
#define REDE54_REFRESH 2u
/* Shell event result and supervisor failure notification (kernel-only). */
#define REDE219_START_GUI 4u
#define REDE228_POWER_OFF 5u
#define REDE228_POWER_FAILED_EVENT 5u
#define REDE219_GUI_FAILED_EVENT 4u
#define REDE219_GUI_BUSY 2u
#define REDE219_GUI_UNSUPPORTED 3u
#define REDE219_GUI_RESOURCES 4u
enum
{
    R54_MOUNT = 1,
    R54_OPEN,
    R54_CREATE,
    R54_READ,
    R54_WRITE,
    R54_EXTEND,
    R54_TRUNCATE,
    R54_LIST,
    R54_FREE,
    R54_DIR,
    R54_MKDIR,
    R54_RMDIR,
    R54_DELETE,
    R54_ATTR,
    R54_FORMAT_PREPARE,
    R54_FORMAT_COMMIT,
    R54_FORMAT_CANCEL,
    R54_USB_EJECT69,
    R54_DISKINFO115,
    R54_CHECK115,
    R54_DMAINFO115,
    R54_RENAME117,
    R54_REPLACE117,
    R54_LIST130,
    R54_RENAME_DIR130,
    R54_REMOVE_DIR130,
    R54_DATE193, /* length=0 query; offset=1: file stamp and size; length=1 set date */
    R54_PRINT_GET209, R54_PRINT_SET209, R54_DISPLAY_GET213, R54_DISPLAY_SET213,
    R54_FTP_GET214, R54_FTP_SET214, /* large registry value, buffer/length */
    R54_FETCH250, R54_STORE250, /* bounded whole-file transfers */
    R54_CLOCK298, /* seconds since midnight + 1; zero if unavailable */
    R54_TRANSFER300, /* buffer = rede_transfer300; local console only */
    R54_GRAPHICS_GET350, R54_GRAPHICS_SET350, /* 464-byte graphics preference, offset=generation */
    R54_VIDEO_QUERY351, R54_VIDEO_BEGIN351, R54_VIDEO_CONFIRM351, R54_VIDEO_CANCEL351,
    R54_WALLPAPER361 /* DISPLAY.EXE only */,
    R54_SAVE_DIALOG362, R54_LIST_DOCX369,
    /* The trusted FTP process submits a copy of the input. Poll/cancel use
     * the same temporary path. A zero result means busy/pending. */
    R54_FTP_CREATE370, R54_FTP_APPEND370, R54_FTP_RENAME370, R54_FTP_REPLACE370,
    R54_FTP_POLL370, R54_FTP_CANCEL370,
    R54_VIDEO_DEFAULT /* DISPLAY.EXE only: restore 800x600 and clear the saved mode */
};
#define REDE54_METADATA354 2u /* DATE193 query: result=date/time, size=bytes, attr=attribute bits */
enum { FTP_IO_READY370 = 1, FTP_IO_FAILED370 };
typedef struct {
    char name[64]; /* A verified DOCX leaf or packed 8.3 component. */
    uint32_t attr;
} rede_dirent369;

/* STORE: buffer points to this descriptor. length is the new file size.
 * expectedPlusOne = 0 requires absence, otherwise compare the old bytes.
 * FETCH: buffer is the destination and length is its capacity. */
typedef struct
{
    uint32_t data, expected, expectedPlusOne;
} rede_store250;
enum
{
    STORE250_CHANGED = 1, STORE250_CREATE, STORE250_WRITE, STORE250_VERIFY, STORE250_RENAME
};
/* RENAME/REPLACE: path = source file, buffer/length = NUL-terminated
 * packed destination path. Same directory; REPLACE requires both files. */
/* MOUNT/diagnostic result, size=free clusters on successful CHECK. */
enum
{
    D115_OK = 0,
    D115_PROBE,
    D115_READ,
    D115_SIGNATURE,
    D115_OFFSET,
    D115_CAPACITY,
    D115_GEOMETRY,
    D115_MIRROR,
    D115_FATIO,
    D115_ROOT,
    D115_SCAN,
    D115_PENDING,
    D115_ROOT_CHAIN,
    D115_BLANK,
    D115_DMA
};
enum
{
    DMA115_RECORD = 1,
    DMA115_RANGE = 2,
    DMA115_OWNERSHIP = 4,
    DMA115_OVERLAP = 8,
    DMA115_MAPPING = 16,
    DMA115_AHCI = 32,
    DMA115_MAP_INVALID = 64
};
/* For diagnostic operations: offset=capacity, length=sectors/cluster,
 * buffer=failing LBA or invalid cluster, flags=ATA cmd/status/error/reason,
 * attr=ATA phase. No user pointer is interpreted for these operations. */
typedef struct
{
    uint32_t version, op, offset, length, buffer, flags, result, size, capacity, spc, writable,
        attr;
    char path[256];
} rede_request54;
typedef struct
{
    char name[12];
    uint8_t attr, reserved;
    uint16_t date;
    uint32_t size;
} rede_dirent54;
typedef struct
{
    rede_dirent54 base;
    uint16_t created, reserved;
} rede_dirent130;
#if defined(_WIN32) && defined(REDE_K32_BUILD)
#define K32_API __declspec(dllexport)
#elif defined(_WIN32)
#define K32_API __declspec(dllimport)
#else
#define K32_API
#endif
#if defined(_WIN32)
#define K32_STDCALL218 __stdcall
#else
#define K32_STDCALL218
#endif
#if defined(_WIN32) && !defined(REDE_K32_BUILD)
#define K32_WINAPI218 __declspec(dllimport)
#else
#define K32_WINAPI218
#endif
#define REDE218_GET_LAST_ERROR 0x10du
#define REDE218_SET_LAST_ERROR 0x10eu
K32_WINAPI218 uint32_t K32_STDCALL218 GetLastError(void);
K32_WINAPI218 void K32_STDCALL218 SetLastError(uint32_t);
K32_WINAPI218 void K32_STDCALL218 ExitProcess(uint32_t);
K32_WINAPI218 int K32_STDCALL218 RedeDosInt21(REDE_DOS21_REGS *);
/* Synchronous. Returns 1 after the child finishes; 0 sets GetLastError().
 * The optional exit_code receives the child's full DWORD on success. */
K32_WINAPI218 int K32_STDCALL218 StartProcess(const char *path, uint32_t *exit_code);
typedef void (K32_STDCALL218 *REDE_FARPROC)(void);
K32_WINAPI218 void *K32_STDCALL218 LoadLibraryA(const char *);
K32_WINAPI218 REDE_FARPROC K32_STDCALL218 GetProcAddress(void *,const char *);
K32_WINAPI218 int K32_STDCALL218 FreeLibrary(void *);
K32_API uint32_t RedeFsCall(rede_request54 *);
/* Mount and eject helpers for the removable FAT namespace. The returned
 * generation in flags must be kept for file requests on the same medium. */
K32_API uint32_t RedeMountVolume(rede_request54 *, char);
K32_API uint32_t RedeEjectVolume(rede_request54 *, char);
K32_API uint32_t RedeReadFile(rede_request54 *);
K32_API uint32_t RedeWriteFile(rede_request54 *);
K32_API uint32_t RedePresent(const uint16_t *, int);
K32_API uint32_t RedePollBreak263(void);
K32_API uint32_t RedeGetDate(void);
K32_API uint32_t RedeBeep(void);
K32_API uint32_t RedeCdStat(rede_cd56 *);
K32_API uint32_t RedeCdRead(rede_cd56 *);
K32_API uint32_t RedeCdNext(rede_cd56 *);
#endif
