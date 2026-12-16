#ifndef REDE_BYTECODE267_H
#define REDE_BYTECODE267_H
#include "parser.h"
#include "preproc218.h"
#include <stdint.h>
#define DB_MAGIC267 0x19790802u
#define DB_VERSION267 267u
#define DB_FORMAT267 1u
#ifdef REDE_DBASEW262
#define DB_TARGET267 2u
#else
#define DB_TARGET267 1u
#endif
/* All words are little endian. Offsets in the header are absolute file
   positions. Instruction operands are VM indices, never process addresses. */
typedef struct
{
    uint32_t magic, format, compiler, target, total, code, data, entry;
    uint32_t init, dependencies, count, strings, scopes, classes, methods, modules;
    uint32_t files, lines, maps, messages, inputs, flags, checksum, alternate;
    char date[16], time[16];
} db_header267;
typedef struct
{
    char path[256];
    uint32_t size, hash;
} db_input267;
typedef struct
{
    unsigned count, volatile_input;
    db_input267 item[PP218_FILES];
} db_inputs267;
typedef struct
{
    unsigned char *data;
    unsigned size;
} db_blob267;
enum
{
    DB_RECORD267 = 25,
    DB_HEADER267 = 128
};
_Static_assert(sizeof(db_header267) == DB_HEADER267 && sizeof(db_input267) == 264, "v1 header");
unsigned db_hash267(const unsigned char *, unsigned);
int db_encode267(db_program *, pp218 *, const db_inputs267 *, db_blob267 *);
int db_decode267(db_program *, pp218 *, const unsigned char *, unsigned);
int db_header_ok267(const unsigned char *, unsigned, db_header267 *);
int db_select267(const unsigned char *, unsigned, db_header267 *, unsigned *);
int db_pair267(db_blob267, db_blob267, db_blob267 *);
void db_track267(const char *, const unsigned char *, unsigned);
void db_volatile267(void);
#endif
