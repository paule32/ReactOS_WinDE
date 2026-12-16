#ifndef REDE_DBWIRE267_H
#define REDE_DBWIRE267_H
/* Private bootstrap exchanged via the normal Ring-3 request page. Only the
   supervisor resolves addresses, always in the process that supplied them. */
#define DB_RESERVE267 0x267dba01u
#define DB_READY267 0x267dba02u
enum
{
    DB_MEMORY267 = 0,
    DB_SAVED267 = 1,
    DB_HIT267 = 2,
    DB_EXPLICIT267 = 3
};
typedef struct
{
    unsigned version, size, address, mode, drive, media;
    int x, y, width;
} db_wire267;
#endif
