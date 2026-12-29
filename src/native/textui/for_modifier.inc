static int dos_path_separator(char c)
{
    return c == '\\' || c == '/';
}

/* Resolve DOS paths lexically. A FOR value need not name an existing file,
 * and its text need not fit the FAT driver's short-name format. */
static int dos_for_full_path(char out[DOS_INPUT], const char *path)
{
    const char *end = path + length(path);
    if (end - path >= 2 && *path == '"' && end[-1] == '"')
    {
        path++;
        end--;
    }
    if (path == end)
    {
        out[0] = 0;
        return 1;
    }
    int trailing_separator = dos_path_separator(end[-1]);
    char drive = dos_current_drive();
    int letter = dos_upper((u8)*path);
    if (end - path >= 2 && path[1] == ':' && letter >= 'A' && letter <= 'Z')
    {
        drive = (char)letter;
        path += 2;
    }
    unsigned used;
    if (path < end && dos_path_separator(*path))
    {
        out[0] = drive;
        out[1] = ':';
        out[2] = '\\';
        used = 3;
    }
    else
        used = dos_cwd_string(out, drive);
    while (path < end)
    {
        if (dos_path_separator(*path))
        {
            path++;
            continue;
        }
        const char *start = path++;
        while (path < end && !dos_path_separator(*path))
            path++;
        unsigned n = (unsigned)(path - start);
        if (n == 1 && start[0] == '.')
            continue;
        if (n == 2 && start[0] == '.' && start[1] == '.')
        {
            while (used > 3 && out[used - 1] != '\\')
                used--;
            if (used > 3)
                used--;
            continue;
        }
        if (used + (used > 3) + n >= DOS_INPUT)
            return 0;
        if (used > 3)
            out[used++] = '\\';
        for (unsigned i = 0; i < n; i++)
            out[used++] = start[i];
    }
    if (trailing_separator && used > 3)
    {
        if (used + 1 >= DOS_INPUT)
            return 0;
        out[used++] = '\\';
    }
    out[used] = 0;
    return 1;
}

static int dos_for_read_metadata(const char *path, u32 *stamp, u32 *size, u8 *attr)
{
    if (!*path)
        return 0;
    fat32 *fs = &dos_fs;
    char packed[DOS_LINE];
#ifdef REDE_SHELL54
    if (*path == 'D')
    {
        rede_cd56 file;
        if (!cd_path56(path, packed, 0) || !cd_request56(&file, packed) || RedeCdStat(&file))
            return 0;
        *stamp = file.result;
        *size = file.attr & 16 ? 0 : file.size;
        *attr = (u8)file.attr;
        return 1;
    }
    if (*path == 'E')
    {
        if (!dos_usb69.fat)
            return 0;
        fs = &dos_usb69;
    }
    else
#endif
    if (*path != 'C')
        return 0;
    if (dos_path(path + 2, packed, 1) || (fs == &dos_fs && dos_mount290(0, 0)))
        return 0;
    return !fat_metadata354(fs, packed, stamp, size, attr);
}

static void dos_for_digits(char *out, unsigned width, u32 value)
{
    while (width)
    {
        out[--width] = (char)('0' + value % 10);
        value /= 10;
    }
}

static void dos_for_metadata(char *out, int modifier, u32 stamp, u32 size, u8 attr)
{
    *out = 0;
    if (modifier == 'Z')
    {
        unsigned width = 1;
        for (u32 n = size; n >= 10; n /= 10)
            width++;
        dos_for_digits(out, width, size);
        out[width] = 0;
    }
    else if (modifier == 'A')
    {
        static const u8 bits[] = {16, 1, 32, 2, 4};
        const char letters[] = "drahs";
        for (unsigned i = 0; i < sizeof bits; i++)
            out[i] = attr & bits[i] ? letters[i] : '-';
        out[sizeof bits] = 0;
    }
    else
    {
        unsigned year = 1980u + (stamp >> 25), month = (stamp >> 21) & 15, day = (stamp >> 16) & 31;
        unsigned hour = (stamp >> 11) & 31, minute = (stamp >> 5) & 63, second = (stamp & 31) * 2;
        if (!dos_valid_date(year, month, day) || hour > 23 || minute > 59 || second > 59)
            return;
        dos_for_digits(out, 4, year);
        out[4] = '-';
        dos_for_digits(out + 5, 2, month);
        out[7] = '-';
        dos_for_digits(out + 8, 2, day);
        out[10] = ' ';
        dos_for_digits(out + 11, 2, hour);
        out[13] = ':';
        dos_for_digits(out + 14, 2, minute);
        out[16] = ':';
        dos_for_digits(out + 17, 2, second);
        out[19] = 0;
    }
}

enum { FOR_MD_F, FOR_MD_DP, FOR_MD_NX, FOR_MD_Z, FOR_MD_T, FOR_MD_A };

/* Return the consumed length after '~', zero for an unbound or unsupported
 * reference, or -1 if the expanded path does not fit the command buffer. */
static int dos_for_expand_modifier(char out[DOS_INPUT], const char *p)
{
    static const char *const names[] = {"F", "DP", "NX", "Z", "T", "A"};
    unsigned fields[sizeof names / sizeof names[0]], used = 0, letters = 0, seen = 0;
    unsigned matched = 0, consumed = 0;
    const char *value = 0;
    while (used < sizeof fields / sizeof fields[0])
    {
        unsigned i = 0;
        while (i < sizeof fields / sizeof fields[0] && dos_upper((u8)p[letters]) != names[i][0])
            i++;
        if (i == sizeof fields / sizeof fields[0] || (seen & (1u << i)))
            break;
        unsigned length = names[i][1] ? 2 : 1;
        if (length == 2 && dos_upper((u8)p[letters + 1]) != names[i][1])
            break;
        letters += length;
        fields[used++] = i;
        seen |= 1u << i;
        const char *candidate = dos_for_value((u8)p[letters]);
        if (candidate)
        {
            matched = used;
            consumed = letters + 1;
            value = candidate;
        }
    }
    if (!value)
        return 0;
    char full[DOS_INPUT];
    if (!dos_for_full_path(full, value))
        return -1;
    const char *leaf = full;
    for (const char *part = full; *part; part++)
        if (*part == '\\')
            leaf = part + 1;

    u32 stamp, size;
    u8 attr;
    int read = 0, found = 0;
    used = 0;
    for (unsigned i = 0; i < matched; i++)
    {
        unsigned field = fields[i];
        char formatted[20];
        const char *text = full;
        unsigned count;
        if (field == FOR_MD_DP)
            count = (unsigned)(leaf - full);
        else
        {
            if (field == FOR_MD_NX)
                text = leaf;
            else if (field != FOR_MD_F)
            {
                if (!read)
                {
                    found = dos_for_read_metadata(full, &stamp, &size, &attr);
                    read = 1;
                }
                if (!found)
                    continue;
                dos_for_metadata(formatted, field == FOR_MD_Z ? 'Z' : field == FOR_MD_T ? 'T' : 'A',
                                 stamp, size, attr);
                text = formatted;
            }
            count = (unsigned)length(text);
        }
        if (!count)
            continue;
        if (count + (used != 0) >= DOS_INPUT - used)
            return -1;
        if (used)
            out[used++] = ' ';
        for (unsigned j = 0; j < count; j++)
            out[used++] = text[j];
    }
    out[used] = 0;
    return (int)consumed;
}
