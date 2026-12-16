/* Each companion is written and verified under a free name before the
 * first rename. Rollback uses reserved originals and needs no new data
 * clusters. Existing recovery files are never reused or deleted. */
typedef struct
{
    char path[PATH241], work[PATH241], backup[PATH241];
    int original, staged, moved, installed;
} Swap271;
static Swap271 swaps271[3];
static const char *const extension271[] = {"DBT", "MDX", "NDX"};
static const char *const work271[] = {"DT1", "MX1", "NX1"};
static const char *const backup271[] = {"DT0", "MX0", "NX0"};
static int cleanupWarning271;
static int check_backups271(const char *path)
{
    char file[PATH241];
    for (int i = 0; i < 3; i++)
    {
        sibling271(file, path, backup271[i]);
        if (fat_call(R54_OPEN, file, 0, 0, 0) >= 0)
        {
            status("Recovery file found (.DT0/.MX0/.NX0). Check the table set before opening.");
            return 0;
        }
    }
    return 1;
}
static int rename271(const char *from, const char *to, int replace)
{
    return !fat_call(replace ? R54_REPLACE117 : R54_RENAME117, from, 0,
                     (void *)to, length(to) + 1);
}
static void rollback_files271(void)
{
    int failed = 0;
    for (int i = 2; i >= 0; i--)
    {
        Swap271 *s = swaps271 + i;
        if (s->moved)
            failed |= !rename271(s->backup, s->path, s->installed);
        else if (s->installed)
            failed |= !!fat_call(R54_DELETE, s->path, 0, 0, 0);
        if (s->staged)
            failed |= !!fat_call(R54_DELETE, s->work, 0, 0, 0);
    }
    if (failed)
        status("Save failed. Keep recovery files and check DBF, DBT, MDX and NDX.");
}
static int publish_files271(DbFile242 *d, const char *path, int local)
{
    cleanupWarning271 = 0;
    if (!check_backups271(path))
        return 0;
    for (int i = 0; i < 3; i++)
        swaps271[i] = (Swap271){0};
    for (int i = 0; i < 3; i++)
    {
        Swap271 *s = swaps271 + i;
        Dbt270 old = i ? d->ix[i - 1] : d->memo;
        Dbt270 next = i ? nextFiles271[i - 1] : pending270;
        s->original = local && old.size;
        sibling271(s->path, path, extension271[i]);
        if (!s->original && !next.size)
        {
            if (i == 2 && fat_call(R54_OPEN, s->path, 0, 0, 0) >= 0)
                goto conflict;
            continue;
        }
        if (!same241(s->path, old.data, s->original ? old.size : -1))
            goto conflict;
        if (s->original && same_image271(old, next))
            continue;
        if (!i && s->original && !next.size &&
            (old.size != DBT_BLOCK270 || !dbt_name270(old.data, path)))
        {
            kept270 = 1;
            continue;
        }
        sibling271(s->backup, path, backup271[i]);
        sibling271(s->work, path, work271[i]);
        if (next.size)
        {
            if (!publish241(s->work, next.data, next.size, 0, -1))
                goto cancel;
            s->staged = 1;
        }
    }
    for (int i = 0; i < 3; i++)
    {
        Swap271 *s = swaps271 + i;
        if (!s->backup[0])
            continue;
        if (s->original)
        {
            if (!rename271(s->path, s->backup, 0))
                goto conflict;
            s->moved = 1;
        }
        if (s->staged)
        {
            if (!rename271(s->work, s->path, 0))
                goto conflict;
            s->installed = 1;
            s->staged = 0;
        }
    }
    return 1;
conflict:
    status("DBT, MDX or NDX missing, changed, or already present. DBF not replaced.");
cancel:
    rollback_files271();
    return 0;
}
static void commit_files271(DbFile242 *d)
{
    for (int i = 0; i < 3; i++)
    {
        Swap271 *s = swaps271 + i;
        if (s->moved && fat_call(R54_DELETE, s->backup, 0, 0, 0))
            cleanupWarning271 = 1;
        Dbt270 *old = i ? &d->ix[i - 1] : &d->memo;
        Dbt270 *next = i ? &nextFiles271[i - 1] : &pending270;
        release_dbt270(old);
        *old = *next;
        *next = (Dbt270){0};
    }
}
