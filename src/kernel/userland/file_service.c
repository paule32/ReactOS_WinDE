#include "file_service.h"
int ul_file47(ul_platform43 *p, ul32 space, fat32 *fs, const char *path, ul32 offset, ul32 va,
              ul32 n, int write, ul32 *done)
{
    fatfile f;
    ul8 buffer[UL_IO_MAX];
    u32 got = 0;
    ul8 sector[512];
    if (!done)
        return 0;
    *done = 0;
    if (!p || !fs || !path || ul_swap_path144(path) || !n || n > UL_IO_MAX ||
        !ul_user_range(p, space, va, n, !write) || fat_open(fs, path, &f) || offset > f.size ||
        fat_seek(&f, offset))
        return 0;
    if (write)
    {
        if (!fs->write || f.dir_off > 480 || fs->read(fs->ctx, f.dir_lba, sector) ||
            (sector[f.dir_off + 11] & 1) || n > f.size - offset ||
            !ul_copy46(p, space, va, buffer, n, 0))
            return 0;
        if (fat_write(&f, buffer, n, &got))
            return 0;
    }
    else
    {
        if (fat_read(&f, buffer, n, &got) || !ul_copy46(p, space, va, buffer, got, 1))
            return 0;
    }
    *done = got;
    return 1;
}
