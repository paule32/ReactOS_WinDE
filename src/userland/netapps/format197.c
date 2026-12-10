/* Standalone Win32 console formatter. No raw device access in Ring 3.
 * The kernel verifies disk identity and guards every destructive operation. */
#include "disk_common.h"
static int prepared197;
static unsigned fs197(unsigned op, rede_request54 *q)
{
    *q = (rede_request54){0};
    q->version = REDE54_ABI;
    q->op = op;
    return RedeFsCall(q);
}
int app_entry(rede_app70 *r)
{
    rede_request54 q;
    r->length = 0;
    if (r->op == APP70_STOP)
    {
        if (prepared197) (void)fs197(R54_FORMAT_CANCEL, &q);
        prepared197 = 0;
        return done70(r);
    }
    if (r->op == APP70_START)
    {
        char *tail, *arg = token70(r->input, &tail);
        if (prepared197 || !eq70(arg, "C:") || *tail)
            return fail70(r, "Usage: FORMAT C: (IDE primary slave only)");
        if (fs197(R54_FORMAT_PREPARE, &q))
            return fail70(r, "FORMAT refused: missing, unsupported, protected or busy disk. Run DISKINFO C:.");
        prepared197 = 1;
        out70(r, "WARNING: ALL FILES on C: (IDE primary slave) will be lost!\n");
        field115(r, "Disk capacity (MiB): ", q.capacity / 2048);
        prompt70(r, "Type YES or JA to format: ", 0);
        return 0;
    }
    if (r->op == APP70_STEP && prepared197)
    {
        prompt70(r, "Type YES or JA to format: ", 0);
        return 0;
    }
    if (r->op != APP70_INPUT || !prepared197)
        return fail70(r, "No format confirmation pending.");
    prepared197 = 0;
    char *tail, *arg = token70(r->input, &tail);
    if (*tail || (!eq70(arg, "YES") && !eq70(arg, "JA")))
    {
        (void)fs197(R54_FORMAT_CANCEL, &q);
        out70(r, "Format cancelled. No changes made.\n");
        return done70(r);
    }
    if (fs197(R54_FORMAT_COMMIT, &q))
        return fail70(r, "Format failed or refused. Disk may be incomplete; run DISKINFO C:.");
    if (fs197(R54_MOUNT, &q))
    {
        out70(r, "Format completed, but C: could not be mounted: ");
        return fail70(r, disk_reason115(q.result));
    }
    out70(r, "Format complete. C: mounted as FAT32.\n");
    return done70(r);
}
