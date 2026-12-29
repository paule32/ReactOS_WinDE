static int dos_for_directories_init(dos_for_state *loop)
{
    dos_for_directories *dirs = dos_alloc(sizeof *dirs);
    if (!dirs)
    {
        dos.errorlevel = 8;
        dos_line("Not enough memory for FOR /D.");
        return 0;
    }
    *dirs = (dos_for_directories){.matches.directories_only = 1};
    loop->dirs = dirs;
    return 1;
}

static const char *dos_for_directory_item(dos_for_directories *dirs, const char *name)
{
    char leaf[DOS_LINE];
#ifdef REDE_SHELL54
    if (dirs->matches.optical)
        cd_display56(leaf, name);
    else
#endif
        dos_for_short_name(leaf, name);
    unsigned bytes = (unsigned)length(leaf) + 1;
    if (bytes > sizeof dirs->item - dirs->prefix)
    {
        dos_for_file_error(3, "FOR /D result path too long: ", name);
        return 0;
    }
    for (unsigned i = 0; i < dirs->prefix; i++)
        dirs->item[i] = dirs->pattern[i];
    for (unsigned i = 0; i < bytes; i++)
        dirs->item[dirs->prefix + i] = leaf[i];
    return dirs->item;
}

static const char *dos_for_directories_next(dos_for_state *loop)
{
    dos_for_directories *dirs = loop->dirs;
    dos_for_names *entries = &dirs->matches.entries;
    for (;;)
    {
        if (entries->next < entries->size)
            return dos_for_directory_item(dirs, dos_for_name_next(entries));
        char *pattern = dos_batch_argument(&loop->next);
        if (!pattern)
        {
            dos_for_file_error(1, "FOR /D expects directory names or patterns in IN.", "");
            return 0;
        }
        if (!*pattern)
            return 0;
        pattern = dos_for_unquote(pattern);
        if (!*pattern)
            continue;
        int error = dos_for_match_start(&dirs->matches, pattern);
        if (error)
        {
            dos_for_file_error(error, "FOR /D cannot expand directory pattern: ", pattern);
            return 0;
        }
        if (dirs->matches.exact_directory)
            return pattern;
        dirs->pattern = pattern;
        dirs->prefix = pattern[1] == ':' ? 2 : 0;
        for (unsigned i = dirs->prefix; pattern[i]; i++)
            if (pattern[i] == '\\' || pattern[i] == '/')
                dirs->prefix = i + 1;
    }
}
