#ifndef REDE_DISK115_COMMON_H
#define REDE_DISK115_COMMON_H
#include "common.h"
#include "../shell32/abi.h"
static inline const char *disk_reason115(uint32_t code)
{
    static const char *const text[] = {"OK",
                                       "ATA IDENTIFY failed",
                                       "Boot sector read failed",
                                       "Unknown volume signature",
                                       "Unsupported partition offset",
                                       "Volume capacity mismatch",
                                       "Invalid FAT32 geometry",
                                       "FAT mirror mismatch",
                                       "FAT metadata read failed",
                                       "Invalid root cluster",
                                       "Invalid FAT allocation entry",
                                       "Format confirmation pending",
                                       "Invalid root directory chain",
                                       "Blank boot sector",
                                       "DMA audit failed"};
    return code < sizeof text / sizeof *text ? text[code] : "Filesystem service failed";
}
static inline void field115(rede_app70 *r, const char *name, uint32_t value)
{
    out70(r, name);
    num70(r, value);
    out70(r, "\n");
}
static inline int disk_app115(rede_app70 *r, int check)
{
    r->length = 0;
    if (r->op == APP70_STOP)
        return done70(r);
    if (r->op != APP70_START)
        return fail70(r, "Invalid disk diagnostic request");
    char *tail, *arg = token70(r->input, &tail);
    int dma = !check && eq70(arg, "/dma");
    if (*tail || (*arg && !eq70(arg, "C:") && !dma))
        return fail70(r, check ? "Usage: CHKDSK C: (read-only)" : "Usage: DISKINFO [C: | /DMA]");
    rede_request54 q = {0};
    q.version = REDE54_ABI;
    q.op = dma ? R54_DMAINFO115 : check ? R54_CHECK115 : R54_DISKINFO115;
    q.result = REDE54_ERR;
    uint32_t rc = RedeFsCall(&q);
    if (rc && !q.result)
        q.result = REDE54_ERR;
    if (dma)
    {
        field115(r, "NIC DMA regions: ", q.offset);
        field115(r, "Audit flags: ", q.flags);
        if (rc || q.result)
            return fail70(r, "DMA audit failed or unavailable");
        out70(r, q.offset ? "DMA range/ownership/mapping checks passed.\n"
                          : "No active NIC DMA regions.\n");
        return done70(r);
    }
    out70(r, "C: Primary IDE slave; read-only diagnostic\n");
    field115(r, "Sectors: ", q.offset);
    if (rc || q.result)
    {
        out70(r, "C: ");
        out70(r, disk_reason115(q.result));
        out70(r, "\n");
        if (q.result == D115_CAPACITY)
            field115(r, "BPB sectors: ", q.buffer);
        else if (q.result == D115_OFFSET)
            field115(r, "BPB hidden sectors: ", q.buffer);
        else if (q.result == D115_MIRROR || q.result == D115_FATIO)
            field115(r, "Failure LBA: ", q.buffer);
        else if (q.result == D115_SCAN || q.result == D115_ROOT_CHAIN)
            field115(r, "Invalid cluster: ", q.buffer);
        if (q.flags)
        {
            out70(r, "ATA cmd/status/error/reason (decimal): ");
            for (unsigned i = 0; i < 4; i++)
            {
                if (i)
                    out70(r, "/");
                num70(r, (q.flags >> (i * 8)) & 255);
            }
            out70(r, "\n");
            field115(r, "ATA phase: ", q.attr);
        }
        return fail70(r, "Volume unchanged.");
    }
    out70(r, "Boot sector, FAT geometry and mirrors: OK\n");
    field115(r, "Sectors per cluster: ", q.length);
    field115(r, "FAT copies: ", q.attr);
    if (check)
    {
        field115(r, "Free clusters: ", q.size);
        out70(r, "FAT entries and root chain OK (not full CHKDSK).\n");
    }
    out70(r, "Volume unchanged.\n");
    return done70(r);
}
#endif
