#ifndef REDE_NATIVE_H
#define REDE_NATIVE_H
#include <stdint.h>
#include <stddef.h>
typedef uint32_t u32;
typedef uint16_t u16;
typedef uint8_t u8;
typedef int (*sector_io)(void *, u32, void *);
typedef struct
{
    void *ctx;
    sector_io read, write;
    u32 total, fat, data, clusters, root, spf;
    u8 spc, nf;
} fat32;
typedef struct
{
    fat32 *fs;
    u32 first, size, pos, dir_lba, dir_off, cursor_cluster, cursor_index;
#ifdef REDE_SHELL54
    char user_path[256]; /* shell-side proxy; never crosses the ABI */
    u32 user_generation; /* immutable ticket from open */
#endif
} fatfile;
#define FAT_MOUNT_IO (-3)
#define FAT_MOUNT_ROOT (-4)
#define FAT_MOUNT_MIRROR_IO (-5)
#define FAT_MOUNT_MIRROR (-2) /* mismatched or unreadable FAT mirrors */
#define NATIVE_START_IDE_IO381 (-10) /* IDENTIFY or sector zero read failed before mount. */
int fat_mount(fat32 *, void *, sector_io, sector_io, u32);
/* Detailed mount status; legacy fat_mount retains its original return codes. */
int fat_mount115(fat32 *, void *, sector_io, sector_io, u32, u32 *);
int fat_open(fat32 *, const char *, fatfile *);
/* Probe a packed path without conflating absence (0) with an error (-1).
 * Returns 1 for an existing entry and optionally fills its attributes/file. */
int fat_probe(fat32 *, const char *, u8 *, fatfile *);
int fat_enum(fat32 *, const char *, u32 *, char[12], u8 *);
#if defined(REDE_TEXTUI_MODULE) || defined(REDE_DOS_HOST)
typedef void (*fat_dos_visit)(void *, const char *, u8, u16, u32);
typedef void (*fat_visit130)(void *, const char *, u8, u16, u16, u32);
int fat_list130(fat32 *, const char *, fat_visit130, void *);
int fat_remove_dir130(fat32 *, const char *);
int fat_rename_dir130(fat32 *, const char *, const char *);
int fat_dos_list(fat32 *, const char *, fat_dos_visit, void *);
int fat_free_clusters(fat32 *, u32 *);
int fat_check115(fat32 *, u32 *, u32 *);
int fat_dos_directory(fat32 *, const char *);
typedef int (*fat_visit_name369)(void *,const char *,unsigned);
int fat_list_docx369(fat32 *,const char *,fat_visit_name369,void *);
int fat_open_docx369(fat32 *,const char *,fatfile *,u8 *);
int fat_publish_docx369(fat32 *,const char *,const char *,int);
void fat_dos_date(u16);
void fat_dos_time296(u16);
int fat_touch296(fatfile *);
int fat_stat296(fat32 *,const char *,u32 *,u32 *);
int fat_metadata354(fat32 *, const char *, u32 *stamp, u32 *size, u8 *attr);
#endif
int fat_rename117(fat32 *, const char *, const char *, int replace);
int fat_read(fatfile *, void *, u32, u32 *);
int fat_write(fatfile *, const void *, u32, u32 *);
int fat_seek(fatfile *, u32);
int fat_alloc_cluster(fat32 *, u32 *);
int fat_create(fat32 *, const char *, fatfile *);
int fat_grow(fatfile *, u32);
int fat_chain_map144(fatfile *, u32 *, u32);
int fat_mkdir(fat32 *, const char *);
int fat_delete(fat32 *, const char *);
int fat_rmdir(fat32 *, const char *);
int fat_truncate(fatfile *, u32);
typedef int (*fat_init250)(void *, u32, u32);
int fat_visit253(fatfile *, fat_init250, void *);
int fat_seed250(fatfile *, u32, fat_init250, void *);
/* Initialize a new file before publishing its first directory entry. */
enum {
    FAT_SEEDED_FULL=-2, FAT_SEEDED_SLOT=-3, FAT_SEEDED_PUBLISH=-4, FAT_SEEDED_RECLAIM=-5,
    FAT_SEEDED_FAT_READ=-6, FAT_SEEDED_FAT_MIRROR=-7, FAT_SEEDED_FAT_WRITE=-8
};
int fat_create_seeded(fat32 *, const char *, u32, fat_init250, void *);
/* Replace a file with a detached chain of the same size. The edit callback
 * may use fat_seek/read/write within that chain and return an error to abort. */
typedef int (*fat_edit_seeded)(fatfile *, void *);
int fat_replace_seeded(fatfile *, fat_init250, void *, fat_edit_seeded, void *);
int fat_write_extend(fatfile *, const void *, u32, u32 *);
typedef int (*read_at)(void *, u32, void *, u32);
typedef struct
{
    void *ctx;
    read_at read;
    u32 size, head, cmap, loca, glyf, hhea, hmtx, maxp, clength, glength, llength, mlength, units,
        count, metrics, format;
} ttf;
int ttf_open(ttf *, void *, read_at, u32);
int ttf_glyph(ttf *, u32, u32 *);
int ttf_outline(ttf *, u32, u32 *, u32 *);
int ttf_bounds(ttf *, u32, int [4]);
int ttf_advance(ttf *, u32, u16 *);
int ttf_bearing(ttf *, u32, int *);
/* Save phases are deliberately distinct for diagnostics; the on-disk RVH1
   format is unchanged. The inactive slot is always committed last. */
enum
{
    HIVE_SAVE_CAPACITY = -1,
    HIVE_SAVE_HEADER = -2,
    HIVE_SAVE_PAYLOAD = -3,
    HIVE_SAVE_COMMIT = -4
};
#define HIVE_LOAD_IO (-2)
int hive_save(fatfile *, fatfile *, const void *, u32, u32);
int hive_load(fatfile *, fatfile *, void *, u32, u32 *);
int hive_load_checked(fatfile *, fatfile *, void *, u32, u32 *, int (*)(const u8 *));
int hive_load160(fatfile *, void *, u32, u32 *, int (*)(const u8 *));
int hive_save160(fatfile *, const void *, u32, u32);
int native_attach(void *, sector_io, sector_io, u32, void *, u32 *);
/* Shared with native_save_result in nativebridge.asm. */
enum
{
    NATIVE_REG_INVALID = -1,
    NATIVE_REG_SEQUENCE = -2,
    NATIVE_REG_HEADER = -3,
    NATIVE_REG_PAYLOAD = -4,
    NATIVE_REG_COMMIT = -5,
    NATIVE_REG_CAPACITY = -6,
    NATIVE_REG_LOAD_IO = -7,
    NATIVE_REG_UNMOUNTED = -8,
    NATIVE_REG_FAT_LOCKED = -9
};
int native_sync(const void *, u32);
int native_font_open(void);
int native_font_install(void);
int native_font_draw(u16 *, u32, u32);
int native_select_preview(u32, u16 *, u32, u32);
typedef struct
{
    u16 io, ctrl;
    u8 slave, writable;
    u32 sectors;
} ata_disk;
typedef struct
{
    u32 lba;
    u8 command, status, error, phase, reason;
} ata_diagnostic;
const ata_diagnostic *ata_pio_diagnostic(void);
int ata_pio_identify(ata_disk *);
int ata_pio_flush(ata_disk *);
int ata_pio_read(void *, u32, void *);
enum { ATA_READ253, ATA_COMMIT253, ATA_STAGE253 };
#define ATA_BATCH295 64u /* maximum 32 KiB, within LBA28 sector count */
void ata_set_cursor_yield(void (*yield)(void));
void ata_set_checkpoint370(void (*checkpoint)(int waiting));
void ata_set_fence370(void (*fence)(void));
typedef struct {u32 reads,writes,flushes,read_sectors,write_sectors,errors;} ata_stats295;
ata_stats295 ata_snapshot295(void);
int ata_batch253(ata_disk *, u32, void *, u32, unsigned);
int ata_stage250(void *, u32, void *);
int ata_zero295(ata_disk *,u32,u32);
int ata_pio_write(void *, u32, void *);
#ifdef REDE_DISKCACHE291
int ata_read_uncached291(void *,u32,void *);
int ata_batch_uncached291(ata_disk *,u32,void *,u32,unsigned);
void ata_forget291(void *);
#endif
#if defined(REDE_FREESTANDING) && defined(REDE_RETRO30)
void ata_cache_bind291(void (*)(void *,u32));
void ata_legacy_bind370(void (*fence)(void));
#endif
#define RASTER_POINTS 512
#define RASTER_CONTOURS 64
#define RASTER_EDGES 4096
typedef struct
{
    int x, y, xx, yy;
} raster_edge;
typedef struct
{
    int x[RASTER_POINTS], y[RASTER_POINTS];
    u8 flags[RASTER_POINTS];
    u16 ends[RASTER_CONTOURS];
    u32 edges;
    int lastx, lasty;
    raster_edge edge[RASTER_EDGES];
} raster_work;
int ttf_raster_simple(ttf *, u32, u32, u8 *, u32, u32, raster_work *);
int font_render_line(ttf *, const char *, u16 *, u32, u32, u32, u32, u32, raster_work *, u8 *);
#endif
