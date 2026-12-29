#ifndef REDE_RETRO30_H
#define REDE_RETRO30_H
#include "../native.h"
/* Packed 800x600 RGB565; the 4096-byte ROM contains 512 eight-byte glyphs. */
int retro_c64_draw(const u8 *rom, u16 *surface, volatile u16 *fb, u32 pitch);
int retro_wb_start(u16 *surface, volatile u16 *fb, u32 pitch, const u8 *chars, const u8 *rows,
                   u32 free_pages);
void retro_wb_mouse(int dx, int dy, u32 buttons, u32 ticks);
void retro_wb_key(u32 scan, u32 ascii, u32 flags);
void *retro_wb_exchange174(unsigned op);
unsigned retro_c64_pcm(const int16_t **samples);
void retro_c64_bind_storage(int (*io)(int,const char *,u8 *,u32,u32 *));
enum { C64_D64_MOUNT, C64_D64_CREATE, C64_D64_LOAD, C64_D64_SAVE,
       C64_D64_LIST, C64_D64_SCRATCH, C64_D64_RENAME, C64_D64_REPLACE, C64_D64_COPY,
       C64_D64_VALIDATE };
enum {
    C64_D64_FAT_DIR=19, C64_D64_CREATE_DIR, C64_D64_WRITE_IMAGE, C64_D64_READ_IMAGE,
    C64_D64_IMAGE_SLOT, C64_D64_IMAGE_ENTRY, C64_D64_FAT_FULL, C64_D64_RECLAIM,
    C64_D64_FAT_READ, C64_D64_FAT_MIRROR, C64_D64_FAT_WRITE, C64_D64_IMAGE_FLUSH
};
enum {
    C64_DOS_OK=0, C64_DOS_SCRATCHED=1, C64_DOS_READ=20, C64_DOS_WRITE=25,
    C64_DOS_PROTECT=26, C64_DOS_SYNTAX=30, C64_DOS_COMMAND=31,
    C64_DOS_NOT_FOUND=62, C64_DOS_EXISTS=63, C64_DOS_TYPE=64, C64_DOS_BLOCK=66,
    C64_DOS_DIRECTORY=71, C64_DOS_FULL=72, C64_DOS_NOT_READY=74
};
typedef struct { u8 code, track, sector; } c64_dos_status;
/* Track 18 has 18 directory sectors of eight entries each. */
#define C64_D64_DIR_MAX (18u * 8u)
typedef struct {
    u16 blocks;
    u8 type, name[16];
} c64_d64_entry;
typedef struct {
    u8 label[16], id[2], dos_type[2];
    u16 count, free_blocks;
    c64_d64_entry entries[C64_D64_DIR_MAX];
} c64_d64_listing;
/* CREATE receives a padded 16-byte disk label followed by its two-byte ID.
 * LOAD, SAVE and REPLACE use a zero-terminated PETSCII file name (up to 16 bytes).
 * COPY and RENAME take a source name and pass the destination via the data buffer.
 * LIST fills an aligned c64_d64_listing supplied via the data buffer.
 * VALIDATE reports whether it rebuilt the BAM via the size argument.
 * The last argument receives any specific DOS error and its D64 location. */
typedef int (*c64_d64_access)(int,const char *,const u8 *,u8 *,u32,u32 *,c64_dos_status *);
void retro_c64_bind_d64(c64_d64_access);
#endif
