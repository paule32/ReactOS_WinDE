/* DOS batch commands share the prompt's parser, file paths and output. */
#define DOS_BATCH_BYTES (16u * 1024u)
#define DOS_BATCH_STEPS 1024u
#define DOS_BATCH_DEPTH 8u

typedef struct {
    unsigned used;
    int reported;
} dos_batch_budget;

enum { DOS_JOB_BATCH, DOS_JOB_FOR, DOS_JOB_CHAIN };
typedef struct dos_job {
    struct dos_job *previous;
    unsigned kind;
} dos_job;

typedef struct dos_batch_state {
    dos_job job;
    const char *source, *next;
    const char *arguments[9];
    char *remaining_arguments;
    struct dos_batch_state *caller;
    dos_batch_budget budget;
    dos_batch_budget *limit;
    unsigned depth;
    int jumped;
    char data[];
} dos_batch_state;

typedef struct {
    int64_t next;
    int32_t step, end;
    char text[12]; /* Sign, ten decimal digits and terminator. */
} dos_for_range;

typedef struct {
    fatfile fat;
#ifdef REDE_SHELL54
    rede_cd56 cd;
    int optical;
#endif
    u32 size, offset;
} dos_text_file;

#define DOS_FOR_TOKENS 26u

typedef struct {
    char *names;
    unsigned size, capacity, next;
    int error;
} dos_for_names;

typedef struct {
    fat32 volume;
    char directory[DOS_LINE];
    dos_for_names entries;
    char mask[13];
    int directories_only, exact_directory;
#ifdef REDE_SHELL54
    int optical;
#endif
} dos_for_matches;

typedef struct {
    dos_for_matches matches;
    const char *pattern;
    unsigned prefix;
    char item[DOS_INPUT];
} dos_for_directories;

typedef struct {
    dos_for_names directories, matches;
    fat32 volume;
    char directory[DOS_LINE], item[DOS_LINE];
    char drive;
    int directories_only;
    unsigned pattern_count;
    char patterns[DOS_INPUT];
} dos_for_tree;

typedef struct {
    dos_text_file input;
    char *files;
    char *command;
    const char *text;
    dos_command_output output;
    dos_for_matches *matches;
    unsigned first, last;
    int usebackq, memory_read;
    int open, skip_lf;
    u32 skip_lines, lines_to_skip;
    u8 eol;
    unsigned token_count, last_token;
    int remainder;
    unsigned tokens[DOS_FOR_TOKENS];
    const char *values[DOS_FOR_TOKENS];
    u8 delimiters[256];
    u8 buffer[512];
    char line[DOS_INPUT];
} dos_for_file;

typedef struct {
    dos_job job;
    dos_batch_state *batch;
    char *next;
    const char *item;
    dos_for_file *file;
    dos_for_tree *tree;
    dos_for_directories *dirs;
    int variable;
    dos_for_range range;
    char body[DOS_INPUT], items[DOS_INPUT];
} dos_for_state;

typedef struct {
    dos_job job;
    int echo;
    char line[];
} dos_chain_state;

static dos_job *dos_jobs;
static dos_batch_state *dos_batch;
static dos_batch_budget dos_prompt_budget;
static void dos_execute_chain(char *line, const char *original, int echo);
static int dos_job_step_allowed(dos_batch_state *batch);
static void dos_run_until(dos_job *stop);

static void dos_job_push(dos_job *job, unsigned kind)
{
    job->previous = dos_jobs;
    job->kind = kind;
    dos_jobs = job;
}

static void dos_for_names_free(dos_for_names *names)
{
    if (names->names)
        dos_free(names->names);
}

static void dos_job_pop(void)
{
    dos_job *job = dos_jobs;
    dos_jobs = job->previous;
    if (job->kind == DOS_JOB_BATCH)
        dos_batch = ((dos_batch_state *)job)->caller;
    else if (job->kind == DOS_JOB_FOR)
    {
        dos_for_state *loop = (dos_for_state *)job;
        dos_for_file *file = loop->file;
        if (file)
        {
            if (file->output.data)
                dos_free(file->output.data);
            if (file->matches)
            {
                dos_for_names_free(&file->matches->entries);
                dos_free(file->matches);
            }
            dos_free(file);
        }
        if (loop->tree)
        {
            dos_for_names_free(&loop->tree->directories);
            dos_for_names_free(&loop->tree->matches);
            dos_free(loop->tree);
        }
        if (loop->dirs)
        {
            dos_for_names_free(&loop->dirs->matches.entries);
            dos_free(loop->dirs);
        }
    }
    dos_free(job);
}

static void dos_jobs_cancel(void)
{
    while (dos_jobs)
        dos_job_pop();
    dos.paused = 0;
}

/* Insert the rest of an && chain after its CALL, FOR or PAUSE. */
static void dos_queue_chain(dos_job *before, const char *line, int echo)
{
    unsigned n = (unsigned)length(line);
    dos_chain_state *chain = dos_alloc(sizeof *chain + n + 1);
    if (!chain)
    {
        dos.errorlevel = 8;
        dos_line("Not enough memory to continue command chain.");
        return;
    }
    for (unsigned i = 0; i <= n; i++)
        chain->line[i] = line[i];
    chain->echo = echo;
    chain->job.kind = DOS_JOB_CHAIN;
    chain->job.previous = before;
    if (dos_jobs == before)
        dos_jobs = &chain->job;
    else
        dos_jobs->previous = &chain->job;
}

static char *dos_keyword(char *p, const char *word)
{
    while (*word && dos_upper((u8)*p) == *word)
    {
        p++;
        word++;
    }
    return !*word && (!*p || *p == ' ' || *p == '\t' || *p == '(') ? dos_skip(p) : 0;
}

static int dos_number(const char *p, const char **end, u32 *value)
{
    u32 n = 0;
    const char *start = p;
    while (*p >= '0' && *p <= '9')
    {
        u32 digit = (u32)(*p++ - '0');
        if (n > (0xffffffffu - digit) / 10u)
            return 0;
        n = n * 10u + digit;
    }
    *end = p;
    *value = n;
    return p != start;
}

static char *dos_if_group(char *p, char **rest)
{
    if (*p != '(')
        return 0;
    char *start = dos_skip(p + 1);
    unsigned depth = 1;
    int quoted = 0;
    for (p = start; *p; p++)
    {
        if (*p == '"')
            quoted = !quoted;
        if (!quoted && *p == '(')
            depth++;
        if (!quoted && *p == ')' && !--depth)
            break;
    }
    if (!*p || p == start)
        return 0;
    *rest = dos_skip(p + 1);
    while (p > start && (p[-1] == ' ' || p[-1] == '\t'))
        p--;
    *p = 0;
    return start;
}

static int dos_level_test(u32 level, int op, int equal, u32 limit)
{
    switch (op)
    {
    case '>': return level > limit || (equal && level == limit);
    case '<': return level < limit || (equal && level == limit);
    case '=': return level == limit;
    case '!': return level != limit;
    default:  return level >= limit;
    }
}

/* Read a comparison operand, including quotes when supplied. */
static char *dos_if_operand(char *p, int left)
{
    if (*p == '"')
    {
        for (char *q = p + 1; *q; q++)
            if (*q == '"')
            {
                char *next = dos_skip(q + 1);
                if (left ? next[0] == '=' && next[1] == '='
                         : !q[1] || q[1] == ' ' || q[1] == '\t' || q[1] == '(')
                    return q + 1;
            }
        return p;
    }
    char *end = p;
    while (*end && *end != ' ' && *end != '\t' && *end != '(' &&
           (!left || *end != '='))
        end++;
    return end;
}

/* Return the start of the selected inline command, or null on false/error. */
static char *dos_if_branch(char *p)
{
    char *inverted = dos_keyword(p, "NOT");
    if (inverted)
        p = inverted;
    int match;
    char *test = dos_keyword(p, "ERRORLEVEL");
    if (test)
    {
        p = test;
        int op = 0, equal = 0;
        if (*p == '>' || *p == '<' || *p == '=' || (*p == '!' && p[1] == '='))
        {
            op = *p++;
            if (*p == '=')
            {
                equal = 1;
                p++;
            }
            p = dos_skip(p);
        }
        u32 limit;
        const char *end;
        if (!dos_number(p, &end, &limit))
            goto invalid;
        match = dos_level_test(dos.errorlevel, op, equal, limit);
        p = (char *)end;
    }
    else
    {
        char *left = p, *left_end = dos_if_operand(p, 1);
        p = dos_skip(left_end);
        if (left_end == left || p[0] != '=' || p[1] != '=')
            goto invalid;
        char *right = dos_skip(p + 2), *right_end = dos_if_operand(right, 0);
        if (right == right_end)
            goto invalid;
        match = left_end - left == right_end - right;
        for (; match && left < left_end; left++, right++)
            match = *left == *right;
        p = right_end;
    }
    int take = match != (inverted != 0);
    if (*p != ' ' && *p != '\t' && *p != '(')
        goto invalid;
    p = dos_skip(p);
    if (*p && *p != '(')
        return take ? p : 0;
    char *rest;
    char *yes = dos_if_group(p, &rest);
    if (yes)
    {
        if (!*rest)
            return take ? yes : 0;
        p = dos_keyword(rest, "ELSE");
        if (p)
        {
            char *no = dos_if_group(p, &rest);
            if (no && !*rest)
                return take ? yes : no;
        }
    }
invalid:
    dos.errorlevel = 1;
    dos_line("Usage: IF [NOT] ERRORLEVEL n command");
    dos_line("       IF [NOT] left==right command");
    return 0;
}

static const char *dos_for_value(int variable)
{
    for (dos_job *job = dos_jobs; job; job = job->previous)
        if (job->kind == DOS_JOB_FOR)
        {
            dos_for_state *loop = (dos_for_state *)job;
            if (loop->batch != dos_batch)
                continue;
            unsigned index = (unsigned)(variable - loop->variable);
            if (loop->file)
            {
                if (index < loop->file->token_count + (unsigned)loop->file->remainder &&
                    loop->file->values[index])
                    return loop->file->values[index];
            }
            else if (!index)
                return loop->item;
        }
    return 0;
}

#include "for_modifier.inc"

static int dos_expand_batch(char *out, const char *p)
{
    char number[11], path_value[DOS_INPUT];
    char *digits = number + sizeof number - 1;
    unsigned used = 0;
    u32 code = dos.errorlevel;
    *digits = 0;
    do
    {
        *--digits = '0' + code % 10u;
        code /= 10u;
    } while (code);
    while (*p)
    {
        const char *value = p;
        unsigned count = 1, consume = 1;
        if (*p == '%')
        {
            unsigned n = 0;
            while (dos_name_char((u8)p[n + 1]))
                n++;
            if (dos_batch && p[1] >= '1' && p[1] <= '9')
            {
                value = dos_batch->arguments[p[1] - '1'];
                consume = 2;
            }
            else if (n && p[n + 1] == '%')
            {
                if (dos_name_matches(p + 1, n, "ERRORLEVEL"))
                    value = digits;
                else if (dos_name_matches(p + 1, n, "CD"))
                {
                    dos_cwd_string(path_value, dos_current_drive());
                    value = path_value;
                }
                else
                    value = dos_env_get(p + 1, n);
                consume = n + 2;
            }
            else
            {
                unsigned marker = dos_batch ? 2 : 1;
                if (!dos_batch || p[1] == '%')
                {
                    int modified = p[marker] == '~' ?
                                   dos_for_expand_modifier(path_value, p + marker + 1) : 0;
                    if (modified < 0)
                        return 0;
                    const char *item = modified ? path_value : dos_for_value((u8)p[marker]);
                    if (item)
                    {
                        value = item;
                        consume = marker + 1 + (unsigned)modified;
                    }
                    else if (dos_batch && p[2])
                    {
                        /* An unbound %% variable can belong to a nested FOR. */
                        count = 2;
                        consume = 2;
                    }
                }
            }
            if (value != p)
                count = value ? (unsigned)length(value) : 0;
        }
        if (count >= DOS_INPUT - used)
            return 0;
        for (unsigned i = 0; i < count; i++)
            out[used++] = value[i];
        p += consume;
    }
    out[used] = 0;
    return 1;
}

/* Retain argument quotes so forwarding %1 as an argument preserves its grouping. */
static char *dos_batch_argument(char **tail)
{
    char *word = dos_skip(*tail);
    char *p = word;
    int quoted = 0;
    for (; *p; p++)
    {
        if (*p == '"')
            quoted = !quoted;
        if (!quoted && (*p == ' ' || *p == '\t'))
            break;
    }
    if (quoted)
        return 0;
    if (*p)
        *p++ = 0;
    *tail = p;
    return word;
}

static char *dos_for_unquote(char *word)
{
    unsigned n = (unsigned)length(word);
    if (*word == '"' && n >= 2 && word[n - 1] == '"')
    {
        word[n - 1] = 0;
        return word + 1;
    }
    return word;
}

static char *dos_for_integer(char *p, int32_t *value)
{
    p = dos_skip(p);
    int negative = *p == '-';
    if (negative || *p == '+')
        p++;
    const char *end;
    u32 magnitude;
    if (!dos_number(p, &end, &magnitude) ||
        magnitude > (negative ? 0x80000000u : 0x7fffffffu))
        return 0;
    *value = (int32_t)(negative ? -(int64_t)magnitude : (int64_t)magnitude);
    return dos_skip((char *)end);
}

static int dos_for_parse_range(dos_for_range *range, char *p)
{
    int32_t start, step, end;
    p = dos_for_integer(p, &start);
    if (!p || *p != ',')
        return 0;
    p = dos_for_integer(p + 1, &step);
    if (!p || *p != ',')
        return 0;
    p = dos_for_integer(p + 1, &end);
    if (!p || *p || !step)
        return 0;
    range->next = start;
    range->step = step;
    range->end = end;
    return 1;
}

static const char *dos_for_next_number(dos_for_range *range)
{
    if (range->step > 0 ? range->next > range->end : range->next < range->end)
        return 0;
    int32_t current = (int32_t)range->next;
    /* The next value can cross an int32 limit before the next bound check. */
    range->next += range->step;
    u32 magnitude = current < 0 ? (u32)(-(int64_t)current) : (u32)current;
    char *digits = range->text + sizeof range->text - 1;
    *digits = 0;
    do
    {
        *--digits = '0' + magnitude % 10u;
        magnitude /= 10u;
    } while (magnitude);
    if (current < 0)
        *--digits = '-';
    return digits;
}

#include "for_file.inc"
#include "for_tree.inc"
#include "for_directory.inc"

static void dos_for_start(char *p)
{
    char *variable = dos_batch_argument(&p);
    int numeric = variable && dos_eq(variable, "/L");
    int from_file = variable && dos_eq(variable, "/F");
    int recursive = variable && dos_eq(variable, "/R");
    int directories = variable && dos_eq(variable, "/D");
    unsigned marker = dos_batch ? 2 : 1;
    const char *root = "";
    if (numeric || from_file || recursive || directories)
        variable = dos_batch_argument(&p);
    if (variable && ((directories && dos_eq(variable, "/R")) ||
                     (recursive && dos_eq(variable, "/D"))))
    {
        recursive = directories = 1;
        variable = dos_batch_argument(&p);
    }
    if (recursive && variable && *variable &&
        (*variable != '%' || (unsigned)length(variable) != marker + 1))
    {
        root = variable;
        variable = dos_batch_argument(&p);
    }
    char *options = 0;
    if (from_file && variable && *variable == '"')
    {
        unsigned n = (unsigned)length(variable);
        if (n < 2 || variable[n - 1] != '"')
            goto invalid;
        variable[n - 1] = 0;
        options = variable + 1;
        variable = dos_batch_argument(&p);
    }
    p = dos_skip(p);
    if (!variable || variable[0] != '%' || (dos_batch && variable[1] != '%') ||
        (unsigned)length(variable) != marker + 1 ||
        dos_upper((u8)variable[marker]) < 'A' || dos_upper((u8)variable[marker]) > 'Z')
        goto invalid;
    p = dos_keyword(p, "IN");
    if (!p)
        goto invalid;
    char *rest, *items;
    int command_quote = 0;
    char *group_end = from_file ? dos_for_command_end(p) : 0;
    if (group_end)
    {
        items = dos_skip(p + 1);
        command_quote = (u8)*items++;
        char *end_quote = group_end - 1;
        while (*end_quote == ' ' || *end_quote == '\t')
            end_quote--;
        *end_quote = 0;
        rest = dos_skip(group_end + 1);
    }
    else
        items = dos_if_group(p, &rest);
    if (!items)
        goto invalid;
    char *body = dos_keyword(rest, "DO");
    if (!body || !*body)
        goto invalid;
    if (pipe_in >= 0 || pipe_out >= 0)
    {
        dos.errorlevel = 1;
        dos_line("FOR cannot be used in a pipe.");
        return;
    }
    dos_for_state *loop = dos_alloc(sizeof *loop);
    if (!loop)
    {
        dos.errorlevel = 8;
        dos_line("Not enough memory for FOR.");
        return;
    }
    if (!from_file && !dos_expand_batch(loop->items, items))
    {
        dos_free(loop);
        dos.errorlevel = 1;
        dos_line("Expanded FOR list is too long.");
        return;
    }
    loop->range.step = 0;
    if (numeric && !dos_for_parse_range(&loop->range, loop->items))
    {
        dos_free(loop);
        dos.errorlevel = 1;
        dos_line("FOR /L needs (start,step,end) as signed 32-bit integers and a nonzero step.");
        return;
    }
    loop->batch = dos_batch;
    loop->next = loop->items;
    loop->item = 0;
    loop->file = 0;
    loop->tree = 0;
    loop->dirs = 0;
    loop->variable = (u8)variable[marker];
    if (from_file && !dos_for_file_init(loop, options, items, command_quote))
    {
        dos_free(loop);
        return;
    }
    if (recursive && !dos_for_tree_init(loop, root, directories))
    {
        dos_free(loop);
        return;
    }
    if (directories && !recursive && !dos_for_directories_init(loop))
    {
        dos_free(loop);
        return;
    }
    for (unsigned i = 0; (loop->body[i] = body[i]) != 0; i++)
    {
    }
    dos_job_push(&loop->job, DOS_JOB_FOR);
    return;
invalid:
    dos.errorlevel = 1;
    if (numeric)
        dos_line("Usage: FOR /L %i IN (start,step,end) DO command (use %%i in batch files).");
    else if (from_file)
        dos_line("Usage: FOR /F [options] %i IN (source) DO command (use %%i in batch files).");
    else if (recursive && directories)
        dos_line("Usage: FOR /D /R [path] %i IN (directory patterns) DO command.");
    else if (recursive)
        dos_line("Usage: FOR /R [path] %i IN (patterns) DO command (use %%i in batch files).");
    else if (directories)
        dos_line("Usage: FOR /D %i IN (directory patterns) DO command (use %%i in batch files).");
    else
        dos_line("Usage: FOR %i IN (items) DO command (use %%i in batch files).");
}

static void dos_pause(char *arg)
{
    int silent = 0;
    if (*arg == '>')
    {
        const char *target = dos_skip(arg + 1);
        silent = dos_eq(target, "NUL") || dos_eq(target, "NUL:");
    }
    if ((*arg && !silent) || pipe_in >= 0 || pipe_out >= 0)
    {
        dos.errorlevel = 1;
        dos_line("Usage: PAUSE [> NUL:] (without pipes).");
        return;
    }
    dos.paused = 1;
    if (!silent)
        dos_line("press any key ...");
}

static void dos_batch_shift(const char *arg)
{
    if (!dos_batch || *arg)
    {
        dos.errorlevel = 1;
        dos_line("Use SHIFT without arguments in a batch file.");
        return;
    }
    char *next = dos_batch_argument(&dos_batch->remaining_arguments);
    if (!next)
    {
        dos.errorlevel = 1;
        dos_line("Unmatched quote in batch arguments.");
        return;
    }
    unsigned slots = sizeof dos_batch->arguments / sizeof dos_batch->arguments[0];
    for (unsigned i = 1; i < slots; i++)
        dos_batch->arguments[i - 1] = dos_batch->arguments[i];
    dos_batch->arguments[slots - 1] = *next ? next : 0;
}

static int dos_batch_read(const char *name, char *source)
{
    dos_text_file input;
    int error = dos_text_open(&input, name);
    if (error)
        return error;
    u32 size = input.size;
    if (size > DOS_BATCH_BYTES)
        return 8;
    while (input.offset < size)
    {
        u32 offset = input.offset;
        if (dos_text_read(&input, source + offset, size - offset) <= 0)
            return 30;
    }
    for (u32 i = 0; i < size; i++)
    {
        if ((u8)source[i] == 0x1a)
        {
            size = i;
            break;
        }
        if (!source[i])
            return 13;
    }
    source[size] = 0;
    return 0;
}

/* Accept DOS CRLF, Unix LF and a final line without a terminator. */
static int dos_batch_line(const char **next, char line[DOS_INPUT])
{
    const char *p = *next;
    unsigned n = 0;
    while (*p && *p != '\r' && *p != '\n')
    {
        if (n < DOS_INPUT - 1)
            line[n] = *p == '\t' ? ' ' : *p;
        n++;
        p++;
    }
    if (*p == '\r')
        p++;
    if (*p == '\n')
        p++;
    *next = p;
    if (n >= DOS_INPUT)
        return 0;
    while (n && line[n - 1] == ' ')
        n--;
    line[n] = 0;
    return 1;
}

static void dos_batch_goto(char *label)
{
    if (!dos_batch)
    {
        dos_line("GOTO requires a running batch file.");
        return;
    }
    if (dos_eq(label, ":EOF"))
    {
        dos_batch->next = "";
        dos_batch->jumped = 1;
        return;
    }
    if (*label == ':')
        label = dos_skip(label + 1);
    const char *next = dos_batch->source;
    char line[DOS_INPUT];
    while (*label && *next)
    {
        if (!dos_batch_line(&next, line))
            continue;
        char *p = dos_skip(line);
        if (*p == ':' && dos_eq(dos_skip(p + 1), label))
        {
            dos_batch->next = next;
            dos_batch->jumped = 1;
            return;
        }
    }
    dos.errorlevel = 1;
    dos_batch->next = "";
    dos_batch->jumped = 1;
    dos_line("Batch label not found.");
}

static int dos_batch_name(const char *name)
{
    int n = length(name);
    return n > 4 && dos_eq(name + n - 4, ".BAT");
}

static int dos_job_step_allowed(dos_batch_state *batch)
{
    dos_batch_budget *limit = batch ? batch->limit : &dos_prompt_budget;
    if (limit->used < DOS_BATCH_STEPS)
    {
        limit->used++;
        return 1;
    }
    dos.errorlevel = 1;
    if (!limit->reported)
    {
        dos_line(batch ? "Batch execution limit reached." : "FOR execution limit reached.");
        limit->reported = 1;
    }
    return 0;
}

static void dos_batch_step(dos_batch_state *batch)
{
    if (!*batch->next || !dos_job_step_allowed(batch))
    {
        dos_job_pop();
        return;
    }
    batch->jumped = 0;
    char line[DOS_INPUT];
    if (!dos_batch_line(&batch->next, line))
    {
        dos.errorlevel = 1;
        dos_line("Batch line exceeds 511 bytes.");
        dos_job_pop();
        return;
    }
    char *command = dos_skip(line);
    if (!*command || *command == ':')
        return;
    int quiet = *command == '@';
    if (quiet)
        command = dos_skip(command + 1);
    if (!*command)
        return;
    if (!quiet && !dos.echo_off)
        dos_echo_command(command);
    dos_execute_chain(command, command, 0);
}

static void dos_for_step(dos_for_state *loop)
{
    if (loop->file)
    {
        if (!dos_for_file_next(loop))
        {
            dos_job_pop();
            return;
        }
    }
    else
    {
        int numeric = loop->range.step != 0;
        loop->item = loop->tree ? dos_for_tree_next(loop->tree)
                     : loop->dirs ? dos_for_directories_next(loop)
                     : numeric ? dos_for_next_number(&loop->range) : dos_batch_argument(&loop->next);
        if (!loop->tree && !loop->dirs && !numeric && !loop->item)
        {
            dos.errorlevel = 1;
            dos_line("Unmatched quote in FOR list.");
        }
        if (!loop->item || !*loop->item || !dos_job_step_allowed(loop->batch))
        {
            dos_job_pop();
            return;
        }
    }
    char body[DOS_INPUT];
    for (unsigned i = 0; (body[i] = loop->body[i]) != 0; i++)
    {
    }
    dos_execute_chain(body, body, 0);
}

static void dos_run_until(dos_job *stop)
{
    while (dos_jobs && dos_jobs != stop && !dos.paused && dos.open && !dos.confirm &&
           !(dos_capture && (dos_capture->error || dos_capture->rejected)))
    {
        dos_job *job = dos_jobs;
        if (job->kind == DOS_JOB_BATCH)
            dos_batch_step((dos_batch_state *)job);
        else if (dos_batch && dos_batch->jumped)
            dos_job_pop();
        else if (job->kind == DOS_JOB_FOR)
            dos_for_step((dos_for_state *)job);
        else
        {
            dos_chain_state *chain = (dos_chain_state *)job;
            char line[DOS_INPUT];
            for (unsigned i = 0; (line[i] = chain->line[i]) != 0; i++)
            {
            }
            int echo = chain->echo;
            dos_job_pop();
            dos_execute_chain(line, line, echo);
        }
    }
}

static void dos_run_jobs(void)
{
    dos_run_until(0);
    if (!dos.open || dos.confirm)
        dos_jobs_cancel();
}

static void dos_batch_run(const char *name, char *tail)
{
    if (pipe_in >= 0 || pipe_out >= 0)
    {
        dos.errorlevel = 1;
        dos_line("Batch commands cannot be used in a pipe.");
        return;
    }
    if (dos_batch && dos_batch->depth >= DOS_BATCH_DEPTH)
    {
        dos.errorlevel = 1;
        dos_line("Batch CALL nesting limit reached.");
        return;
    }
    unsigned n = (unsigned)length(tail);
    dos_batch_state *batch = dos_alloc(sizeof *batch + n + 1 + DOS_BATCH_BYTES + 1);
    if (!batch)
    {
        dos.errorlevel = 8;
        dos_line("Not enough memory to load batch file.");
        return;
    }
    *batch = (dos_batch_state){
        .caller = dos_batch,
        .limit = dos_batch ? dos_batch->limit : &batch->budget,
        .depth = dos_batch ? dos_batch->depth + 1 : 1
    };
    char *stored = batch->data;
    char *source = stored + n + 1;
    for (unsigned i = 0; i <= n; i++)
        stored[i] = tail[i];
    for (unsigned i = 0; i < sizeof batch->arguments / sizeof batch->arguments[0]; i++)
    {
        char *argument = dos_batch_argument(&stored);
        if (!argument)
        {
            dos.errorlevel = 1;
            dos_line("Unmatched quote in batch arguments.");
            dos_free(batch);
            return;
        }
        if (!*argument)
            break;
        batch->arguments[i] = argument;
    }
    batch->remaining_arguments = stored;
    int error = dos_batch_read(name, source);
    if (error == 2 && !dos_qualified(name))
    {
        const char *search = dos_env_get("PATH", 4);
        char dir[DOS_LINE], path[DOS_LINE];
        while (error == 2 && dos_path_entry(&search, dir) > 0)
            if (dos_path_join(path, dir, name))
                error = dos_batch_read(path, source);
    }
    if (error)
    {
        dos.errorlevel = (u32)error;
        dos_line(error == 8 ? "Batch file exceeds 16 KiB."
                 : error == 2 ? "Batch file not found or drive unavailable."
                 : "Cannot read batch file.");
        dos_free(batch);
        return;
    }
    batch->source = batch->next = source;
    dos_job_push(&batch->job, DOS_JOB_BATCH);
    dos_batch = batch;
}

static void dos_batch_call(char *tail)
{
    char *name = dos_batch_argument(&tail);
    if (name && *name == '"')
    {
        int n = length(name);
        if (n >= 2 && name[n - 1] == '"')
        {
            name[n - 1] = 0;
            name++;
        }
    }
    if (!name || !dos_batch_name(name))
    {
        dos.errorlevel = 1;
        dos_line("Usage: CALL file.BAT [arguments]");
        return;
    }
    dos_batch_run(name, tail);
}

static int dos_batch_exit(const char *arg)
{
    if (dos_upper((u8)arg[0]) != '/' || dos_upper((u8)arg[1]) != 'B' ||
        (arg[2] && arg[2] != ' ' && arg[2] != '\t'))
        return 0;
    arg += 2;
    while (*arg == ' ' || *arg == '\t')
        arg++;
    if (*arg)
    {
        const char *end;
        u32 code;
        if (!dos_number(arg, &end, &code) || *end)
        {
            dos.errorlevel = 1;
            dos_line("Usage: EXIT /B [code]");
            return 1;
        }
        dos.errorlevel = code;
    }
    if (dos_batch)
    {
        dos_batch->next = "";
        dos_batch->jumped = 1;
    }
    else
        dos.open = 0;
    return 1;
}
