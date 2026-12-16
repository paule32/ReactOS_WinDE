/* Level 5 with DBT, MDX and NDX. When rows exist, keep the physical schema
 * and record positions fixed. Memo references may change during compaction. */
enum
{
    MAX_FIELDS = 255,
    DBF_BYTES = 34 + 32 * MAX_FIELDS
};
typedef struct
{
    char name[11], type;
    int width, dec;
} Field;
typedef struct
{
    Field fields[MAX_FIELDS];
    unsigned char indexes[MAX_FIELDS];
    int count, row, top, col, dirty, replace, original;
    unsigned char before[DBF_BYTES];
} Design;
static Design table;
static int designRows242 = 9;
static unsigned char encoded[DBF_BYTES];
static const char types[] = "CNFDLM";
static int valid_char(char c, int first)
{
    return (c >= 'A' && c <= 'Z') || (!first && ((c >= '0' && c <= '9') || c == '_'));
}
static int type_id(char c)
{
    for (int i = 0; types[i]; i++)
        if (c == types[i])
            return i;
    return -1;
}
static void set_type(Field *f, char c)
{
    f->type = c;
    f->width = c == 'D' ? 8 : c == 'L' ? 1 : c == 'C' ? 32 : 10;
    f->dec = 0;
}
static const char *validate(int *size)
{
    *size = 1;
    if (!table.count)
        return "Add at least one field.";
    for (int i = 0; i < table.count; i++)
    {
        Field *f = table.fields + i;
        if (!f->name[0])
            return "Enter a field name.";
        for (int k = 0; f->name[k]; k++)
            if (!valid_char(f->name[k], !k))
                return "Invalid field name.";
        for (int j = 0; j < i; j++)
            if (equal(f->name, table.fields[j].name))
                return "Duplicate field name.";
        int numeric = f->type == 'N' || f->type == 'F';
        if (type_id(f->type) < 0 || f->width < 1 || f->width > 254 || (numeric && f->width > 20) ||
            (f->type == 'D' && f->width != 8) || (f->type == 'L' && f->width != 1) ||
            (f->type == 'M' && f->width != 10))
            return "Width: C 1-254, N/F 1-20, D 8, L 1, M 10.";
        if (f->dec && (!numeric || f->dec > 15 || f->dec + 2 > f->width))
            return "Decimals need a numeric field and room for the point.";
        *size += f->width;
    }
    return *size > 4000 ? "Record exceeds 4000 bytes." : 0;
}
static int dbf_version270(const Field *fields, int count)
{
    for (int i = 0; i < count; i++)
        if (fields[i].type == 'M')
            return 0x8b;
    return 3;
}
static int unpack_table(const unsigned char *b, int n)
{
    if (n < 65 || n > DBF_BYTES || b[4] || b[5] || b[6] || b[7] || b[28] > 1)
        return 0;
    int hdr = b[8] + 256 * b[9], rec = b[10] + 256 * b[11];
    if (hdr < 65 || hdr > n || (hdr - 33) % 32 || b[hdr - 1] != 13 || n > hdr + 1 ||
        (n == hdr + 1 && b[hdr] != 26))
        return 0;
    table.count = (hdr - 33) / 32;
    for (int i = 0; i < table.count; i++)
    {
        const unsigned char *p = b + 32 + 32 * i;
        Field *f = table.fields + i;
        if (p[10] || p[31] > 1)
            return 0;
        copy(f->name, 11, (const char *)p);
        table.indexes[i] = p[31];
        f->type = p[11];
        f->width = p[16];
        f->dec = p[17];
    }
    int size;
    return b[0] == dbf_version270(table.fields, table.count) && !validate(&size) && size == rec;
}
#include "records242.h"
static int load_table(const char *path)
{
    if (!read_db242(&schema242, path))
        return 0;
    table = (Design){.replace = 1};
    table.count = schema242.count;
    for (int i = 0; i < table.count; i++)
        table.fields[i] = schema242.fields[i];
    bytes242(table.indexes, schema242.indexes, table.count);
    table.before[29] = schema242.bytes[29];
    table.original = schema242.local ? schema242.size : -1;
    status(schema242.total   ? "Records present. Field names and indexes can be changed."
           : schema242.local ? "Opened Level 5 table"
                             : "CD template. Save writes a copy on C:.");
    return 1;
}
static int encode_table(unsigned date)
{
    int rec;
    const char *error = validate(&rec);
    if (error)
    {
        status(error);
        return 0;
    }
    int hdr = 33 + 32 * table.count;
    unsigned char *b = encoded;
    for (int i = 0; i <= hdr; i++)
        b[i] = 0;
    b[0] = dbf_version270(table.fields, table.count);
    b[1] = 80 + (date >> 9);
    b[2] = (date >> 5) & 15;
    b[3] = date & 31;
    if (!b[2] || b[2] > 12 || !b[3])
    {
        status("Invalid system date.");
        return 0;
    }
    b[8] = hdr;
    b[9] = hdr >> 8;
    b[10] = rec;
    b[11] = rec >> 8;
    b[29] = table.before[29];
    for (int i = 0; i < table.count; i++)
    {
        Field *f = table.fields + i;
        unsigned char *p = b + 32 + i * 32;
        copy((char *)p, 11, f->name);
        p[11] = f->type;
        p[16] = f->width;
        p[17] = f->dec;
        p[31] = table.indexes[i] & 1;
        b[28] |= p[31];
    }
    b[hdr - 1] = 13;
    b[hdr] = 26;
    return hdr + 1;
}
static void save_table(void)
{
    if (!*dbTarget246 && !table.dirty && schema242.local && !schema242.memo.size &&
        !schema242.ix[0].size && !schema242.ix[1].size)
    {
        status("No schema changes.");
        return;
    }
    int n = encode_table(RedeGetDate());
    if (!n)
        return;
    if (schema242.total)
    {
        if (n != schema242.hdr + 1 || table.count != schema242.count)
            return;
        n = schema242.size;
        bytes242(staged242, schema242.bytes, n);
        bytes242(staged242 + 1, encoded + 1, 3);
        for (int i = 0; i < table.count; i++)
        {
            Field *a = table.fields + i, *b = schema242.fields + i;
            if (a->type != b->type || a->width != b->width || a->dec != b->dec)
                return;
            if (!equal(a->name, b->name))
                bytes242(staged242 + 32 + i * 32, encoded + 32 + i * 32, 11);
        }
    }
    else
        bytes242(staged242, encoded, n);
    schedule242(WRITE_SCHEMA242, n);
}
static void select_cell(int row, int col)
{
    table.col = col;
    table.row = table.count ? limit(row, 0, table.count - 1) : 0;
    table.replace = 1;
    if (table.top > table.row)
        table.top = table.row;
    if (table.row >= table.top + designRows242)
        table.top = table.row - designRows242 + 1;
}
static void add_field(void)
{
    if (schema242.total)
    {
        status("Records present. Only names and indexes can be changed.");
        return;
    }
    if (table.count == MAX_FIELDS)
    {
        status("Maximum of 255 fields reached.");
        return;
    }
    Field *f = table.fields + table.count;
    unsigned seq = table.count + 1;
    for (;;)
    {
        copy(f->name, 11, "FIELD");
        digits(f->name + 5, seq++);
        int i = 0;
        while (i < table.count && !equal(f->name, table.fields[i].name))
            i++;
        if (i == table.count)
            break;
    }
    table.indexes[table.count] = 0;
    set_type(f, 'C');
    table.dirty = 1;
    table.count++;
    select_cell(table.count - 1, 0);
    status("Type a name, then Tab. Click Type or press F4 to choose a data type.");
}
static void delete_field(void)
{
    if (schema242.total)
    {
        status("Records present. Only names and indexes can be changed.");
        return;
    }
    if (!table.count)
        return;
    for (int i = table.row + 1; i < table.count; i++)
    {
        table.fields[i - 1] = table.fields[i];
        table.indexes[i - 1] = table.indexes[i];
    }
    table.count--;
    select_cell(table.row, 0);
    table.dirty = 1;
}
static void edit_field(unsigned c, unsigned scan)
{
    if (scan == 0x52)
    {
        add_field();
        return;
    }
    if (!table.count)
        return;
    int row = table.row, col = table.col;
    if (c == 9 || c == 13)
    {
        select_cell(row + (col == 3), (col + 1) % 4);
        return;
    }
    if (scan == 0x48 || scan == 0x50)
    {
        select_cell(row + (scan == 0x48 ? -1 : 1), col);
        return;
    }
    if (scan == 0x4b || scan == 0x4d)
    {
        select_cell(row, limit(col + (scan == 0x4b ? -1 : 1), 0, 3));
        return;
    }
    if (schema242.total && col)
    {
        status("Records present. Only names and indexes can be changed.");
        return;
    }
    if (c >= 'a' && c <= 'z')
        c -= 32;
    Field *f = table.fields + row;
    if (!col)
    {
        int n = length(f->name);
        if (c == 8)
        {
            if (n)
                f->name[n - 1] = 0;
        }
        else if (valid_char(c, table.replace || !n))
        {
            if (table.replace)
                n = 0;
            if (n >= 10)
                return;
            f->name[n] = c;
            f->name[n + 1] = 0;
        }
        else
            return;
    }
    else if (col == 1)
    {
        /* Reselecting the current type preserves a custom width and scale. */
        if (c > 127 || type_id(c) < 0 || f->type == (char)c)
            return;
        set_type(f, c);
        if (c == 'M')
            table.indexes[row] = 0;
    }
    else
    {
        if (f->type == 'D' || f->type == 'L' || f->type == 'M' || (col == 3 && f->type == 'C'))
            return;
        int *v = col == 2 ? &f->width : &f->dec;
        if (c == 8)
            *v /= 10;
        else if (c >= '0' && c <= '9')
        {
            int next = table.replace ? 0 : *v;
            if (next >= 100)
                return;
            *v = next * 10 + (int)c - '0';
        }
        else
            return;
    }
    table.replace = 0;
    table.dirty = 1;
    status("Unsaved schema  -  Ctrl+S to save");
}
