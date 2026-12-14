/* Generation is retained for removable drives, never silently remounted. */
static void request250(rede_request54 *r, unsigned op, char drive, unsigned generation,
                       const char *file)
{
    memset(r, 0, sizeof *r);
    r->version = REDE54_ABI;
    r->op = op;
    r->flags = generation;
    if (drive != 'C')
    {
        r->path[0] = drive;
        r->path[1] = ':';
    }
    append(r->path, sizeof r->path, file);
}
static int fetch250(char drive, unsigned generation, const char *file, byte247 *bytes)
{
    rede_request54 r;
    request250(&r, R54_FETCH250, drive, generation, file);
    r.buffer = (uint32_t)(uintptr_t)bytes;
    r.length = FILE_MAX247;
    if (RedeFsCall(&r) || r.result > FILE_MAX247)
        return -1;
    return (int)r.result;
}
static int store250(char drive, unsigned generation, const char *file, int n,
                    const byte247 *expected, int previous)
{
    rede_request54 r;
    rede_store250 d = {(uint32_t)(uintptr_t)encoded, (uint32_t)(uintptr_t)expected, previous + 1};
    request250(&r, R54_STORE250, drive, generation, file);
    r.buffer = (uint32_t)(uintptr_t)&d;
    r.length = n;
    if (!RedeFsCall(&r) && r.result == (unsigned)n)
        return 1;
    switch (r.result)
    {
    case STORE250_CHANGED:
        status("Target changed or is read-only. Choose a new name.");
        break;
    case STORE250_CREATE:
        status("Cannot create a temporary file in this folder.");
        break;
    case STORE250_WRITE:
        status("Write failed. Check free space and drive.");
        break;
    case STORE250_VERIFY:
        status("Verification failed. Original file retained.");
        break;
    case STORE250_RENAME:
        status("Cannot finish save. Check the target file and drive.");
        break;
    default:
        status("Drive unavailable or read-only. Choose a writable drive.");
    }
    return 0;
}
