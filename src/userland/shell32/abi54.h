#ifndef REDE_SHELL_ABI54_H
#define REDE_SHELL_ABI54_H
#include <stdint.h>
/* Versioned, fixed-width private ABI; not a Win32 binary API. User pointers
 * are 32-bit virtual addresses, never native FAT structures or disk LBAs. */
#define REDE54_ABI 1u
#define REDE54_IO 4096u
#define REDE54_LIST 64u
#define REDE54_ERR 0xffffffffu
#define REDE54_FS 0x0140u
/* FAT paths: legacy packed 8.3 path = C:, or E:..Z: prefix + packed path.
 * R54_MOUNT with "E:" queries or attaches that volume; FORMAT remains C: only.
 * USB requests: upper 16 bits of flags are a nonzero media generation, returned
 * by MOUNT and required for all subsequent operations. Attribute bits remain low.
 * A stale generation must never be retried against a replacement device. */
#define REDE69_GENERATION_SHIFT 16u
#define REDE69_GENERATION_MASK 0xffff0000u
#define REDE54_PRESENT 0x0141u
#define REDE54_DATE 0x0142u
#define REDE54_BEEP 0x0143u
#define REDE56_CD 0x0144u
enum { R56_STAT=1,R56_READ,R56_NEXT };
/* UTF-8 path, absolute D:\\ or D:/; NEXT uses offset as opaque cursor. */
typedef struct {uint32_t version,op,offset,length,buffer,result,size,attr;char path[256];char name[256];} rede_cd56;
#define REDE54_INIT 0u
#define REDE54_EVENT 1u
#define REDE54_REFRESH 2u
enum { R54_MOUNT=1,R54_OPEN,R54_CREATE,R54_READ,R54_WRITE,R54_EXTEND,
       R54_TRUNCATE,R54_LIST,R54_FREE,R54_DIR,R54_MKDIR,R54_RMDIR,R54_DELETE,
       R54_ATTR,R54_FORMAT_PREPARE,R54_FORMAT_COMMIT,R54_FORMAT_CANCEL,R54_USB_EJECT69 };
typedef struct {
 uint32_t version,op,offset,length,buffer,flags,result,size,capacity,spc,writable,attr;
 char path[256];
} rede_request54;
typedef struct {char name[12];uint8_t attr,reserved;uint16_t date;uint32_t size;} rede_dirent54;
#if defined(_WIN32) && defined(REDE_K32_BUILD)
#define K32_API __declspec(dllexport)
#elif defined(_WIN32)
#define K32_API __declspec(dllimport)
#else
#define K32_API
#endif
K32_API uint32_t RedeFsCall(rede_request54*);
/* Mount and eject helpers for the removable FAT namespace. The returned
 * generation in flags must be kept for file requests on the same medium. */
K32_API uint32_t RedeMountVolume(rede_request54*,char);
K32_API uint32_t RedeEjectVolume(rede_request54*,char);
K32_API uint32_t RedeReadFile(rede_request54*);
K32_API uint32_t RedeWriteFile(rede_request54*);
K32_API uint32_t RedePresent(const uint16_t*,int);
K32_API uint32_t RedeGetDate(void);
K32_API uint32_t RedeBeep(void);
K32_API uint32_t RedeCdStat(rede_cd56*);
K32_API uint32_t RedeCdRead(rede_cd56*);
K32_API uint32_t RedeCdNext(rede_cd56*);
#endif
