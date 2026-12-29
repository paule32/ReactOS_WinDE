/* FOR /R keeps its own directory queue and volume across DO and PAUSE. */
static int dos_for_tree_root(dos_for_tree *tree, const char *root)
{
    char expanded[DOS_INPUT];
    if (!dos_expand_batch(expanded, root))
        return 3;
    char *dir = dos_for_unquote(expanded);
    tree->drive = 'C';
#ifdef REDE_SHELL54
    if (cd_prefix56(dir) || (cd_active56 && !c_prefix56(dir) && !usb_prefix69(dir)))
    {
        tree->drive = 'D';
        return cd_path56(dir, tree->directory, 0) ? 0 : 3;
    }
    if (dos_use_usb69(dir))
    {
        tree->drive = 'E';
        if (dos_usb_path69(dir, tree->directory, 1, 0))
            return 3;
        if (!dos_usb_ready69())
            return 2;
        tree->volume = dos_usb69;
        return 0;
    }
#endif
    if (dos_path(dir, tree->directory, 1))
        return 3;
    if (dos_mount())
        return 2;
    tree->volume = dos_fs;
    return 0;
}

static int dos_for_tree_patterns(dos_for_tree *tree, char *items)
{
    if (dos_eq(items, "."))
        return 1;
    unsigned used = 0;
    for (;;)
    {
        char *word = dos_batch_argument(&items);
        if (!word)
            return 0;
        if (!*word)
            return tree->pattern_count != 0;
        word = dos_for_unquote(word);
        if (!*word || dos_qualified(word) || dos_eq(word, ".") || dos_eq(word, ".."))
            return 0;
        char mask[13];
        const char *pattern = mask;
#ifdef REDE_SHELL54
        char cd_path[DOS_LINE], cd_mask[DOS_LINE];
        if (tree->drive == 'D')
        {
            char absolute[DOS_LINE];
            unsigned n = (unsigned)length(word);
            if (n + 4 > sizeof absolute)
                return 0;
            absolute[0] = 'D';
            absolute[1] = ':';
            absolute[2] = '/';
            for (unsigned i = 0; i <= n; i++)
                absolute[i + 3] = word[i];
            if (!cd_path56(absolute, cd_path, cd_mask))
                return 0;
            pattern = *cd_mask ? cd_mask : cd_path + 3;
        }
        else
#endif
        if (dos_dir_mask(word, mask))
            return 0;
        unsigned bytes = (unsigned)length(pattern) + 1;
        if (bytes > sizeof tree->patterns - used)
            return 0;
        for (unsigned i = 0; i < bytes; i++)
            tree->patterns[used++] = pattern[i];
        tree->pattern_count++;
    }
}

static int dos_for_tree_init(dos_for_state *loop, const char *root, int directories_only)
{
    dos_for_tree *tree = dos_alloc(sizeof *tree);
    if (!tree)
    {
        dos.errorlevel = 8;
        dos_line("Not enough memory for FOR /R.");
        return 0;
    }
    *tree = (dos_for_tree){.directories_only = directories_only};
    int error = dos_for_tree_root(tree, root);
    if (!error && !dos_for_tree_patterns(tree, loop->items))
        error = 1;
    if (!error)
    {
        dos_for_name_add(&tree->directories, tree->directory, (unsigned)length(tree->directory));
        error = tree->directories.error;
    }
    if (error)
    {
        dos_for_names_free(&tree->directories);
        dos_free(tree);
        dos_for_file_error(error, "FOR /R cannot start. Check the directory and filename patterns.", "");
        return 0;
    }
    loop->tree = tree;
    return 1;
}

static void dos_for_tree_entry(void *ctx, const char *name, u8 attr, u16 date, u32 size)
{
    (void)date;
    (void)size;
    dos_for_tree *tree = ctx;
    if (tree->directories.error || tree->matches.error)
        return;
    unsigned bytes = tree->drive == 'D' ? (unsigned)length(name) : 11u;
    int directory = !!(attr & 16);
    if (directory)
    {
        if (name[0] == '.' && (bytes == 1 || (bytes == 2 && name[1] == '.')))
            return;
        char path[DOS_LINE];
        if (!dos_for_child_path(path, tree->directory, name, bytes))
        {
            tree->directories.error = 3;
            return;
        }
        /* Even a directory that does not match can contain matching entries. */
        dos_for_name_add(&tree->directories, path, (unsigned)length(path));
    }
    if (directory != tree->directories_only)
        return;
    const char *pattern = tree->patterns;
    for (unsigned i = 0; i < tree->pattern_count; i++)
    {
#ifdef REDE_SHELL54
        int match = tree->drive == 'D' ? cd_glob56(pattern, name) : dos_dir_match(pattern, name);
#else
        int match = dos_dir_match(pattern, name);
#endif
        if (match)
        {
            dos_for_name_add(&tree->matches, name, bytes);
            break;
        }
        pattern += length(pattern) + 1;
    }
}

static const char *dos_for_tree_item(dos_for_tree *tree, const char *path)
{
#ifdef REDE_SHELL54
    if (tree->drive == 'D')
    {
        cd_display56(tree->item, path);
        return tree->item;
    }
#endif
    char *out = tree->item;
    *out++ = tree->drive;
    *out++ = ':';
    *out++ = '\\';
    while (*path)
    {
        out = dos_for_short_name(out, path);
        if (!path[11])
            break;
        *out++ = '\\';
        path += 12;
    }
    *out = 0;
    return tree->item;
}

static const char *dos_for_tree_next(dos_for_tree *tree)
{
    for (;;)
    {
        if (tree->matches.next < tree->matches.size)
        {
            const char *name = dos_for_name_next(&tree->matches);
            char path[DOS_LINE];
            if (dos_for_child_path(path, tree->directory, name, (unsigned)length(name)))
                return dos_for_tree_item(tree, path);
            dos_for_file_error(3, "FOR /R path too long: ", name);
            return 0;
        }
        if (tree->directories.next == tree->directories.size)
            return 0;
        const char *dir = dos_for_name_next(&tree->directories);
        for (unsigned i = 0; (tree->directory[i] = dir[i]) != 0; i++)
        {
        }
        if (tree->directories.next == tree->directories.size)
            tree->directories.next = tree->directories.size = 0;
        tree->matches.next = tree->matches.size = 0;
        int error;
#ifdef REDE_SHELL54
        if (tree->drive == 'D')
            error = dos_for_cd_list(tree->directory, dos_for_tree_entry, tree);
        else
#endif
            error = fat_dos_list(&tree->volume, tree->directory, dos_for_tree_entry, tree) ? 30 : 0;
        if (!error)
            error = tree->directories.error ? tree->directories.error : tree->matches.error;
        if (error)
        {
            dos_for_file_error(error, "FOR /R cannot list directory: ",
                               dos_for_tree_item(tree, tree->directory));
            return 0;
        }
        if (!tree->pattern_count)
            return dos_for_tree_item(tree, tree->directory);
    }
}
