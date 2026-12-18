#ifndef REDE_TRANSFER300_H
#define REDE_TRANSFER300_H
#include <stdint.h>
/* All data is copied into supervisor-owned storage. No retained user pointers. */
#define TM300_ABI 1u
#define TM300_SLOTS 16u
enum { TM300_SUBMIT=1, TM300_LIST, TM300_QUERY, TM300_PAUSE, TM300_RESUME, TM300_CANCEL };
enum { TM300_EMPTY, TM300_QUEUED, TM300_RUNNING, TM300_PAUSED, TM300_CLEANING, TM300_DONE, TM300_ERROR, TM300_CANCELLED };
enum { TM300_COPY=1, TM300_MOVE, TM300_DELETE, TM300_AMIGA };
typedef struct {
    uint32_t version, command, id, index, state, result, operation;
    uint32_t source_drive, target_drive, source_generation, target_generation;
    uint32_t directory, size, bytes_lo, bytes_hi, files, dirs, rate, file_offset, file_size;
    char from[256], to[256], current[256];
} rede_transfer300;
#if !defined(__cplusplus)
_Static_assert(sizeof(rede_transfer300)==848,"transfer300 wire ABI");
#endif
#endif
