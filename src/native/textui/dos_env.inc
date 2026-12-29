/* Environment variables and search paths belong to this DOS prompt. */
#ifdef REDE_SHELL54
#include "../../userland/shell32/heap.h"
#else
#include <stdlib.h>
#endif

static void *dos_alloc(unsigned bytes)
{
#ifdef REDE_SHELL54
    return HeapAlloc(GetProcessHeap(), 0, bytes);
#else
    return malloc(bytes);
#endif
}

static void *dos_resize(void *memory, unsigned bytes)
{
#ifdef REDE_SHELL54
    return HeapReAlloc(GetProcessHeap(), 0, memory, bytes);
#else
    return realloc(memory, bytes);
#endif
}

static void dos_free(void *memory)
{
#ifdef REDE_SHELL54
    (void)HeapFree(GetProcessHeap(), 0, memory);
#else
    free(memory);
#endif
}

typedef struct dos_variable {
    struct dos_variable *next;
    char *value;
    char name[];
} dos_variable;

static dos_variable *dos_variables;

static void dos_env_reset(void)
{
    while (dos_variables)
    {
        dos_variable *entry = dos_variables;
        dos_variables = entry->next;
        dos_free(entry);
    }
}

static int dos_name_char(int ch)
{
    ch = dos_upper(ch);
    return (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '_';
}

static int dos_name_matches(const char *token, unsigned n, const char *name)
{
    unsigned i = 0;
    while (i < n && name[i] && dos_upper((u8)token[i]) == dos_upper((u8)name[i]))
        i++;
    return i == n && !name[i];
}

static dos_variable **dos_env_slot(const char *name, unsigned n)
{
    dos_variable **slot = &dos_variables;
    while (*slot && !dos_name_matches(name, n, (*slot)->name))
        slot = &(*slot)->next;
    return slot;
}

/* Return each nonempty PATH entry without surrounding whitespace or quotes. */
static int dos_path_entry(const char **next, char dir[DOS_LINE])
{
    const char *p = *next;
    while (*p)
    {
        const char *start = p;
        int quoted = 0;
        while (*p && (*p != ';' || quoted))
        {
            if (*p == '"')
                quoted = !quoted;
            p++;
        }
        const char *end = p;
        if (*p)
            p++;
        *next = p;
        while (start < end && (*start == ' ' || *start == '\t'))
            start++;
        while (end > start && (end[-1] == ' ' || end[-1] == '\t'))
            end--;
        if (start == end)
            continue;
        if (*start == '"' && end - start >= 2 && end[-1] == '"')
        {
            start++;
            end--;
        }
        unsigned n = (unsigned)(end - start);
        if (quoted || !n || n >= DOS_LINE)
            return -1;
        for (unsigned i = 0; i < n; i++)
        {
            int c = (u8)start[i];
            if (c < 32 || c == '"' || c == '*' || c == '?' || c == '<' || c == '>' ||
                c == '|' || (c == ':' && i != 1))
                return -1;
            dir[i] = (char)c;
        }
        dir[n] = 0;
        if (n >= 2 && dir[1] == ':' &&
            (dos_upper((u8)dir[0]) < 'C' || dos_upper((u8)dir[0]) > 'E' ||
             (n > 2 && dir[2] != '\\' && dir[2] != '/')))
            return -1;
        return 1;
    }
    return 0;
}

static int dos_path_valid(const char *value)
{
    char dir[DOS_LINE];
    int result;
    while ((result = dos_path_entry(&value, dir)) > 0)
    {
    }
    return result == 0;
}

static void dos_env_print(const dos_variable *entry)
{
    dos_print(entry->name);
    dos_put('=');
    dos_line(entry->value);
}

static void dos_set(char *arg)
{
    if (!*arg)
    {
        for (const dos_variable *entry = dos_variables; entry; entry = entry->next)
            dos_env_print(entry);
        return;
    }
    if (*arg == '"')
    {
        int n = length(arg);
        if (n < 2 || arg[n - 1] != '"')
            goto invalid;
        arg[n - 1] = 0;
        arg++;
    }
    unsigned n = 0;
    while (dos_name_char((u8)arg[n]))
        n++;
    if (!n || (arg[n] && arg[n] != '=') ||
        dos_name_matches(arg, n, "CD") || dos_name_matches(arg, n, "ERRORLEVEL"))
        goto invalid;
    dos_variable **slot = dos_env_slot(arg, n);
    dos_variable *old = *slot;
    if (!arg[n])
    {
        if (old)
            dos_env_print(old);
        else
        {
            dos.errorlevel = 1;
            dos_line("Environment variable not found.");
        }
        return;
    }
    char *value = arg + n + 1;
    if (dos_name_matches(arg, n, "PATH") && !dos_path_valid(value))
    {
        dos.errorlevel = 1;
        dos_line("Invalid PATH entry.");
        return;
    }
    if (*value)
    {
        dos_variable *entry = dos_alloc(sizeof *entry + n + 1 + (unsigned)length(value) + 1);
        if (!entry)
        {
            dos.errorlevel = 8;
            dos_line("Not enough memory for environment variable.");
            return;
        }
        entry->next = old ? old->next : 0;
        entry->value = entry->name + n + 1;
        for (unsigned i = 0; i < n; i++)
            entry->name[i] = (char)dos_upper((u8)arg[i]);
        entry->name[n] = 0;
        for (char *p = entry->value; (*p++ = *value++) != 0;)
        {
        }
        *slot = entry;
    }
    else if (old)
        *slot = old->next;
    if (old)
        dos_free(old);
    return;
invalid:
    dos.errorlevel = 1;
    dos_line("Usage: SET name=value");
}

static const char *dos_env_get(const char *name, unsigned n)
{
    const dos_variable *entry = *dos_env_slot(name, n);
    return entry ? entry->value : "";
}

static int dos_qualified(const char *name)
{
    for (; *name; name++)
        if (*name == ':' || *name == '\\' || *name == '/')
            return 1;
    return 0;
}

static int dos_path_join(char out[DOS_LINE], const char *dir, const char *name)
{
    char cwd[DOS_INPUT];
    unsigned n = 0;
    if (!*dir || dir[1] != ':')
    {
        dos_prompt_string(cwd);
        n = (*dir == '\\' || *dir == '/') ? 2u : (unsigned)length(cwd) - 1;
        if (n >= DOS_LINE)
            return 0;
        for (unsigned i = 0; i < n; i++)
            out[i] = cwd[i];
    }
    if (*dir && dir[1] != ':' && *dir != '\\' && *dir != '/' &&
        n && out[n - 1] != '\\' && out[n - 1] != '/')
        out[n++] = '\\';
    unsigned dlen = (unsigned)length(dir), flen = (unsigned)length(name);
    if (n + dlen + flen + 2 > DOS_LINE)
        return 0;
    while (*dir)
        out[n++] = *dir++;
    if (n && out[n - 1] != '\\' && out[n - 1] != '/')
        out[n++] = '\\';
    while (*name)
        out[n++] = *name++;
    out[n] = 0;
    return 1;
}

#ifdef REDE_SHELL54
static unsigned dos_find_candidate(const char *candidate, unsigned *subsystem)
{
    unsigned eligible = dos21_catalog288(candidate);
    *subsystem = eligible ? eligible : dos21_probe287(candidate);
    return eligible;
}

/* Search the current directory and PATH before the existing boot catalog. */
static unsigned dos_find_program(const char *name, char target[DOS_LINE], unsigned *subsystem)
{
    *subsystem = 0;
    unsigned n = (unsigned)length(name);
    if (!n || n >= DOS_LINE)
        return 0;
    if (!dos_qualified(name))
    {
        if (dos_path_join(target, "", name))
        {
            unsigned eligible = dos_find_candidate(target, subsystem);
            if (*subsystem)
                return eligible;
        }
        const char *search = dos_env_get("PATH", 4);
        char dir[DOS_LINE];
        while (dos_path_entry(&search, dir) > 0)
            if (dos_path_join(target, dir, name))
            {
                unsigned eligible = dos_find_candidate(target, subsystem);
                if (*subsystem)
                    return eligible;
            }
    }
    for (unsigned i = 0; i <= n; i++)
        target[i] = name[i];
    return dos_find_candidate(target, subsystem);
}
#endif
