/* Sequential DOS input shared by batch loading and FOR /F. */
#ifdef REDE_SHELL54
static int dos_text_open_cd(dos_text_file *input, const char *path)
{
    if (!cd_request56(&input->cd, path) || RedeCdStat(&input->cd) || (input->cd.attr & 16))
        return 2;
    input->optical = 1;
    input->size = input->cd.size;
    input->offset = 0;
    return 0;
}
#endif

static int dos_text_open_fat(dos_text_file *input, fat32 *fs, const char *path)
{
    if (fat_open(fs, path, &input->fat))
        return 2;
#ifdef REDE_SHELL54
    input->optical = 0;
#endif
    input->size = input->fat.size;
    input->offset = 0;
    return 0;
}

static int dos_text_open(dos_text_file *input, const char *name)
{
    char path[DOS_LINE];
#ifdef REDE_SHELL54
    if (cd_prefix56(name) || (cd_active56 && !c_prefix56(name) && !usb_prefix69(name)))
        return cd_path56(name, path, 0) ? dos_text_open_cd(input, path) : 2;
#endif
    fat32 *fs = &dos_fs;
#ifdef REDE_SHELL54
    if (dos_use_usb69(name))
    {
        if (!dos_usb_ready69() || dos_usb_path69(name, path, 0, 0))
            return 2;
        fs = &dos_usb69;
    }
    else
#endif
    if (dos_path(name, path, 0) || dos_mount())
        return 2;
    return dos_text_open_fat(input, fs, path);
}

/* Return bytes read, zero at EOF or -1 on short read or I/O error. */
static int dos_text_read(dos_text_file *input, void *data, u32 capacity)
{
    u32 size = input->size - input->offset;
    if (size > capacity)
        size = capacity;
    if (!size)
        return 0;
    u32 got;
#ifdef REDE_SHELL54
    if (input->optical)
    {
        rede_cd56 *r = &input->cd;
        if (size > REDE54_IO)
            size = REDE54_IO;
        r->offset = input->offset;
        r->length = size;
        r->buffer = (u32)(uintptr_t)data;
        if (RedeCdRead(r))
            return -1;
        got = r->result;
    }
    else
#endif
    if (fat_read(&input->fat, data, size, &got))
        return -1;
    if (got != size)
        return -1;
    input->offset += got;
    return (int)got;
}

static char *dos_for_option(char *p, const char *keyword)
{
    while (*keyword && dos_upper((u8)*p) == *keyword)
    {
        p++;
        keyword++;
    }
    return *keyword ? 0 : p;
}

static int dos_for_option_end(int c)
{
    return !c || c == ' ' || c == '\t';
}

static int dos_for_token_list(dos_for_file *file, char *p)
{
    file->token_count = file->last_token = 0;
    file->remainder = 0;
    for (;;)
    {
        if (*p == '*')
        {
            if (p[1] || file->token_count == DOS_FOR_TOKENS)
                return 0;
            file->remainder = 1;
            return 1;
        }
        u32 first, last;
        const char *end;
        if (!dos_number(p, &end, &first) || !first)
            return 0;
        last = first;
        if (*end == '-' && (!dos_number(end + 1, &end, &last) || last < first))
            return 0;
        if (last - first >= DOS_FOR_TOKENS - file->token_count)
            return 0;
        for (u32 i = first;; i++)
        {
            file->tokens[file->token_count++] = i;
            if (i == last)
                break;
        }
        if (last > file->last_token)
            file->last_token = last;
        if (!*end)
            return 1;
        if (*end != ',')
            return 0;
        p = (char *)end + 1;
    }
}

/* Spaces can themselves be delimiters. Stop at whitespace before the next option. */
static char *dos_for_delims(dos_for_file *file, char *p)
{
    for (unsigned i = 0; i < sizeof file->delimiters; i++)
        file->delimiters[i] = 0;
    for (; *p; p++)
    {
        if (*p == ' ' || *p == '\t')
        {
            char *next = dos_skip(p);
            if (dos_for_option(next, "TOKENS=") || dos_for_option(next, "DELIMS=") ||
                dos_for_option(next, "SKIP=") || dos_for_option(next, "EOL=") ||
                dos_keyword(next, "USEBACKQ"))
                return next;
        }
        file->delimiters[(u8)*p] = 1;
    }
    return p;
}

/* An inner command can contain its own parentheses and double quotes. */
static char *dos_for_command_end(char *group)
{
    if (*group != '(')
        return 0;
    char *p = dos_skip(group + 1);
    char quote = *p;
    if (quote != '\'' && quote != '`')
        return 0;
    int quoted = 0;
    for (p++; *p; p++)
    {
        if (*p == '"')
            quoted = !quoted;
        if (!quoted && *p == quote)
        {
            char *end = dos_skip(p + 1);
            if (*end == ')')
                return end;
        }
    }
    return 0;
}

static void dos_capture_put(int ch)
{
    dos_command_output *output = dos_capture;
    output->column = ch == '\n' ? 0 : output->column + 1;
    if (output->error || output->rejected)
        return;
    if (output->size == output->capacity)
    {
        unsigned capacity = output->capacity ? 2 * output->capacity : DOS_PIPE_CAP;
        if (capacity > DOS_BATCH_STEPS * DOS_INPUT)
        {
            output->error = 1;
            return;
        }
        char *data = dos_resize(output->data, capacity);
        if (!data)
        {
            output->error = 8;
            return;
        }
        output->data = data;
        output->capacity = capacity;
    }
    output->data[output->size++] = (char)ch;
}

static int dos_for_capture_command(dos_for_state *loop)
{
    dos_for_file *file = loop->file;
    dos_command_output *parent = dos_capture;
    dos_command_output *output = &file->output;
    if (parent && parent->depth >= DOS_BATCH_DEPTH)
    {
        dos.errorlevel = 1;
        dos_line("FOR /F command nesting limit reached.");
        return 0;
    }
    output->caller = dos_batch;
    output->depth = parent ? parent->depth + 1 : 1;
    dos_capture = output;
    dos_execute_chain(file->command, file->command, 0);
    dos_run_until(&loop->job);
    while (dos_jobs != &loop->job)
        dos_job_pop();
    dos_capture = parent;
    if (output->error || output->rejected)
    {
        dos.errorlevel = output->error ? (u32)output->error : 1;
        dos_line(output->error == 8 ? "Not enough memory for FOR /F output."
                 : output->error == 29 ? "FOR /F command pipe exceeds 8 KiB."
                 : output->error ? "FOR /F command output exceeds 512 KiB."
                 : "FOR /F cannot capture this interactive or batch-control command.");
        return 0;
    }
    return 1;
}

static int dos_for_file_options(dos_for_file *file, char *p)
{
    file->tokens[0] = file->token_count = file->last_token = 1;
    file->delimiters[' '] = file->delimiters['\t'] = 1;
    file->eol = ';';
    while (*(p = dos_skip(p)) != 0)
    {
        char *value = dos_for_option(p, "TOKENS=");
        if (value)
        {
            p = value;
            while (!dos_for_option_end(*p))
                p++;
            if (*p)
                *p++ = 0;
            if (!dos_for_token_list(file, value))
                return 0;
        }
        else if ((value = dos_for_option(p, "DELIMS=")) != 0)
            p = dos_for_delims(file, value);
        else if ((value = dos_for_option(p, "SKIP=")) != 0)
        {
            const char *end;
            if (!dos_number(value, &end, &file->skip_lines) || !dos_for_option_end(*end))
                return 0;
            p = (char *)end;
        }
        else if ((value = dos_for_option(p, "EOL=")) != 0)
        {
            if (dos_for_option_end(*value) || !dos_for_option_end(value[1]))
                return 0;
            file->eol = (u8)*value;
            p = value + 1;
        }
        else if ((value = dos_keyword(p, "USEBACKQ")) != 0)
        {
            file->usebackq = 1;
            p = value;
        }
        else
            return 0;
    }
    return 1;
}

static int dos_for_file_source(dos_for_state *loop, dos_for_file *file, char *source, int quote)
{
    int literal = quote == '\'' && file->usebackq;
    if (quote && !literal)
    {
        if (quote != (file->usebackq ? '`' : '\'') || !*dos_skip(source))
        {
            dos.errorlevel = 1;
            dos_line("FOR /F expects a command in single quotes, or backticks with USEBACKQ.");
            return 0;
        }
        for (unsigned i = 0; (loop->items[i] = source[i]) != 0; i++)
        {
        }
        file->command = loop->items;
        return 1;
    }
    if (!quote && !file->usebackq && *source == '"')
    {
        char *end = source + 1;
        while (*end && *end != '"')
            end++;
        if (*end == '"' && !*dos_skip(end + 1))
        {
            *end = 0;
            source++;
            literal = 1;
        }
    }
    if (!dos_expand_batch(loop->items, source))
    {
        dos.errorlevel = 1;
        dos_line("Expanded FOR /F source is too long.");
        return 0;
    }
    if (literal)
        file->text = loop->items;
    else
        file->files = loop->items;
    return 1;
}

static int dos_for_file_init(dos_for_state *loop, const char *options, char *source, int quote)
{
    dos_for_file *file = dos_alloc(sizeof *file);
    if (!file)
    {
        dos.errorlevel = 8;
        dos_line("Not enough memory for FOR /F.");
        return 0;
    }
    *file = (dos_for_file){0};
    char expanded[DOS_INPUT];
    int max_variable = loop->variable >= 'a' ? 'z' : 'Z';
    if (!dos_expand_batch(expanded, options ? options : "") ||
        !dos_for_file_options(file, expanded) ||
        file->token_count + (unsigned)file->remainder > (unsigned)(max_variable - loop->variable + 1))
    {
        dos_free(file);
        dos.errorlevel = 1;
        dos_line("Invalid FOR /F options or too many token variables.");
        return 0;
    }
    if (!dos_for_file_source(loop, file, source, quote))
    {
        dos_free(file);
        return 0;
    }
    loop->file = file;
    return 1;
}

/* Snapshot matching names before running the body, which can change drives
 * or directories, modify files, or pause before the next match is opened. */
static void dos_for_name_add(dos_for_names *matches, const char *name, unsigned length)
{
    if (matches->error)
        return;
    if (length + 1 > matches->capacity - matches->size)
    {
        unsigned capacity = matches->capacity ? 2 * matches->capacity : DOS_LINE;
        if (capacity <= matches->capacity)
        {
            matches->error = 8;
            return;
        }
        char *names = dos_resize(matches->names, capacity);
        if (!names)
        {
            matches->error = 8;
            return;
        }
        matches->names = names;
        matches->capacity = capacity;
    }
    for (unsigned i = 0; i < length; i++)
        matches->names[matches->size++] = name[i];
    matches->names[matches->size++] = 0;
}

static const char *dos_for_name_next(dos_for_names *names)
{
    const char *name = names->names + names->next;
    names->next += (unsigned)length(name) + 1;
    return name;
}

static void dos_for_match_fat(void *ctx, const char *name, u8 attr, u16 date, u32 size)
{
    (void)date;
    (void)size;
    dos_for_matches *matches = ctx;
    if (!matches->entries.error && !!(attr & 16) == matches->directories_only &&
        dos_dir_match(matches->mask, name))
        dos_for_name_add(&matches->entries, name, 11);
}

#ifdef REDE_SHELL54
static int dos_for_cd_list(const char *path, fat_dos_visit visit, void *ctx)
{
    rede_cd56 dir;
    if (!cd_request56(&dir, path) || RedeCdStat(&dir) || !(dir.attr & 16))
        return 2;
    dir.offset = 0;
    for (;;)
    {
        u32 offset = dir.offset;
        if (RedeCdNext(&dir))
            return 30;
        if (!dir.result)
            return 0;
        if (dir.offset <= offset)
            return 30;
        visit(ctx, dir.name, (u8)dir.attr, 0, dir.size);
    }
}

struct dos_for_cd_mask
{
    dos_for_names *entries;
    const char *mask;
    int directories_only;
};

static void dos_for_match_cd(void *ctx, const char *name, u8 attr, u16 date, u32 size)
{
    (void)date;
    (void)size;
    struct dos_for_cd_mask *filter = ctx;
    if (!filter->entries->error && !!(attr & 16) == filter->directories_only &&
        !dos_eq(name, ".") && !dos_eq(name, "..") && cd_glob56(filter->mask, name))
        dos_for_name_add(filter->entries, name, (unsigned)length(name));
}
#endif

static int dos_for_match_start(dos_for_matches *matches, const char *pattern)
{
    matches->entries.next = matches->entries.size = 0;
    matches->entries.error = 0;
    matches->exact_directory = 0;
    fat32 *volume = &dos_fs;
    int invalid;
#ifdef REDE_SHELL54
    matches->optical = cd_prefix56(pattern) ||
                       (cd_active56 && !c_prefix56(pattern) && !usb_prefix69(pattern));
    if (matches->optical)
    {
        char mask[DOS_LINE];
        if (!cd_path56(pattern, matches->directory, mask))
            return 3;
        if (!*mask)
        {
            if (!matches->directories_only)
                return 3;
            rede_cd56 dir;
            matches->exact_directory = cd_request56(&dir, matches->directory) &&
                                       !RedeCdStat(&dir) && (dir.attr & 16);
            return 0;
        }
        struct dos_for_cd_mask filter = {&matches->entries, mask, matches->directories_only};
        int error = dos_for_cd_list(matches->directory, dos_for_match_cd, &filter);
        return error ? error : matches->entries.error;
    }
    if (dos_use_usb69(pattern))
    {
        if (!dos_usb_ready69())
            return 2;
        volume = &dos_usb69;
        invalid = dos_usb_path69(pattern, matches->directory, 1, matches->mask);
    }
    else
#endif
        invalid = dos_dir_path(pattern, matches->directory, matches->mask);
    if (invalid || (!*matches->mask && !matches->directories_only))
        return 3;
    if (volume == &dos_fs && dos_mount())
        return 2;
    matches->volume = *volume;
    if (!*matches->mask)
    {
        matches->exact_directory = !fat_dos_directory(&matches->volume, matches->directory);
        return 0;
    }
    if (fat_dos_list(&matches->volume, matches->directory, dos_for_match_fat, matches))
        return 30;
    return matches->entries.error;
}

static char *dos_for_short_name(char *out, const char *name)
{
    for (unsigned i = 0; i < 8 && name[i] != ' '; i++)
        *out++ = name[i];
    if (name[8] != ' ')
    {
        *out++ = '.';
        for (unsigned i = 8; i < 11 && name[i] != ' '; i++)
            *out++ = name[i];
    }
    *out = 0;
    return out;
}

static int dos_for_child_path(char path[DOS_LINE], const char *directory,
                              const char *name, unsigned bytes)
{
    unsigned n = (unsigned)length(directory);
    if (n + bytes + (n && directory[n - 1] != '/') >= DOS_LINE)
        return 0;
    for (unsigned i = 0; i < n; i++)
        path[i] = directory[i];
    if (n && path[n - 1] != '/')
        path[n++] = '/';
    for (unsigned i = 0; i < bytes; i++)
        path[n + i] = name[i];
    path[n + bytes] = 0;
    return 1;
}

static int dos_for_match_open(dos_text_file *input, dos_for_matches *matches, const char *name)
{
    char path[DOS_LINE];
    if (!dos_for_child_path(path, matches->directory, name, (unsigned)length(name)))
        return 3;
#ifdef REDE_SHELL54
    if (matches->optical)
        return dos_text_open_cd(input, path);
#endif
    return dos_text_open_fat(input, &matches->volume, path);
}

static int dos_for_pattern(const char *name)
{
    for (; *name; name++)
        if (*name == '*' || *name == '?')
            return 1;
    return 0;
}

static int dos_for_file_error(int error, const char *message, const char *name)
{
    dos.errorlevel = (u32)error;
    dos_print(message);
    dos_line(name);
    return -1;
}

static int dos_for_file_open(dos_for_file *file)
{
    for (;;)
    {
        dos_for_matches *matches = file->matches;
        if (matches && matches->entries.next < matches->entries.size)
        {
            const char *name = dos_for_name_next(&matches->entries);
            int error = dos_for_match_open(&file->input, matches, name);
            if (error)
                return dos_for_file_error(error, "FOR /F cannot open matching file: ", name);
            break;
        }
        char *name = dos_batch_argument(&file->files);
        if (name && !*name)
            return 0;
        if (name && *name == '"')
        {
            unsigned n = (unsigned)length(name);
            if (n < 2 || name[n - 1] != '"')
                name = 0;
            else
            {
                name[n - 1] = 0;
                name++;
            }
        }
        if (!name || !*name || *name == '\'' || *name == '`')
            return dos_for_file_error(1, "FOR /F expects text file names in IN.", "");
        if (dos_for_pattern(name))
        {
            if (!matches)
            {
                matches = dos_alloc(sizeof *matches);
                if (!matches)
                    return dos_for_file_error(8, "FOR /F cannot expand file pattern: ", name);
                *matches = (dos_for_matches){0};
                file->matches = matches;
            }
            int error = dos_for_match_start(matches, name);
            if (error)
                return dos_for_file_error(error, "FOR /F cannot expand file pattern: ", name);
            continue;
        }
        int error = dos_text_open(&file->input, name);
        if (error)
            return dos_for_file_error(error, "FOR /F cannot open file: ", name);
        break;
    }
    file->open = 1;
    file->lines_to_skip = file->skip_lines;
    file->first = file->last = 0;
    file->skip_lf = 0;
    return 1;
}

static int dos_for_file_byte(dos_for_file *file)
{
    if (file->text || file->command)
        return file->first == file->last ? -1 : (u8)file->text[file->first++];
    if (file->first == file->last)
    {
        int n = dos_text_read(&file->input, file->buffer, sizeof file->buffer);
        if (n < 0)
            return -2;
        if (!n)
            return -1;
        file->first = 0;
        file->last = (unsigned)n;
    }
    return file->buffer[file->first++];
}

/* Return one DOS or Unix text line, including a final line without a newline. */
static int dos_for_file_line(dos_for_file *file)
{
    unsigned n = 0;
    for (;;)
    {
        int c = dos_for_file_byte(file);
        if (c == -2 || c == 0)
        {
            dos.errorlevel = c == 0 ? 13 : 30;
            dos_line("FOR /F cannot read text file.");
            return -1;
        }
        if (c == -1 || c == 0x1a)
        {
            file->open = 0;
            if (!n)
                return 0;
            break;
        }
        if (file->skip_lf)
        {
            file->skip_lf = 0;
            if (c == '\n')
                continue;
        }
        if (c == '\r' || c == '\n')
        {
            file->skip_lf = c == '\r';
            break;
        }
        if (n == sizeof file->line - 1)
        {
            dos.errorlevel = 13;
            dos_line("FOR /F input line exceeds 511 bytes.");
            return -1;
        }
        file->line[n++] = (char)c;
    }
    file->line[n] = 0;
    return 1;
}

static char *dos_for_skip_delims(const dos_for_file *file, char *p)
{
    while (*p && file->delimiters[(u8)*p])
        p++;
    return p;
}

static int dos_for_file_fields(dos_for_file *file)
{
    char *p = dos_for_skip_delims(file, file->line);
    if (!*p || (u8)*p == file->eol)
        return 0;
    for (unsigned i = 0; i < file->token_count; i++)
        file->values[i] = "";
    for (unsigned field = 1; field <= file->last_token && *p; field++)
    {
        char *end = p;
        while (*end && !file->delimiters[(u8)*end])
            end++;
        char *next = dos_for_skip_delims(file, end);
        *end = 0;
        for (unsigned i = 0; i < file->token_count; i++)
            if (file->tokens[i] == field)
                file->values[i] = p;
        p = next;
    }
    if (file->remainder)
        file->values[file->token_count] = p;
    return *file->values[0] != 0;
}

static int dos_for_file_next(dos_for_state *loop)
{
    dos_for_file *file = loop->file;
    for (;;)
    {
        if (!file->open)
        {
            if (file->text || file->command)
            {
                if (file->memory_read)
                    return 0;
                if (file->command && !dos_for_capture_command(loop))
                    return 0;
                file->memory_read = 1;
                file->open = 1;
                file->first = 0;
                if (file->command)
                {
                    file->text = file->output.data;
                    file->last = file->output.size;
                }
                else
                    file->last = (unsigned)length(file->text);
                file->lines_to_skip = file->skip_lines;
            }
            else if (dos_for_file_open(file) <= 0)
                return 0;
        }
        int line = dos_for_file_line(file);
        if (line < 0)
            return 0;
        if (line)
        {
            if (!dos_job_step_allowed(loop->batch))
                return 0;
            if (file->lines_to_skip)
            {
                file->lines_to_skip--;
                continue;
            }
            if (dos_for_file_fields(file))
                return 1;
        }
    }
}
