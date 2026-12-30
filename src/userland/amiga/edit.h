#ifndef AMIGA_EDIT_H
#define AMIGA_EDIT_H

enum { AMIGA_EDIT_CUT = 1, AMIGA_EDIT_COPY, AMIGA_EDIT_PASTE };

static inline unsigned amiga_edit_shortcut(unsigned scan, unsigned ascii, unsigned flags)
{
    if (flags & 1) return 0;
    if ((scan & 255) == 0x52 && (!ascii || (flags & 2)))
        return flags & 32 ? AMIGA_EDIT_COPY : flags & 8 ? AMIGA_EDIT_PASTE : 0;
    if (flags & 32)
    {
        if (ascii == 24 || ascii == 'x' || ascii == 'X') return AMIGA_EDIT_CUT;
        if (ascii == 3 || ascii == 'c' || ascii == 'C') return AMIGA_EDIT_COPY;
        if (ascii == 22 || ascii == 'v' || ascii == 'V') return AMIGA_EDIT_PASTE;
    }
    return 0;
}

static inline int amiga_edit_position(int pos, int len)
{
    return pos < 0 ? 0 : pos > len ? len : pos;
}

static inline int amiga_edit_word(unsigned char ch)
{
    return ch >= 128 || (ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'Z') ||
           (ch >= 'a' && ch <= 'z') || ch == '_';
}

static inline void amiga_edit_click(const char *text, int len, int pos, int twice,
                                    int *caret, int *anchor)
{
    *caret = *anchor = pos = amiga_edit_position(pos, len);
    if (!twice || !len) return;
    if (pos == len) --pos;
    int start = pos, end = pos + 1;
    if (amiga_edit_word((unsigned char)text[pos]))
    {
        while (start && amiga_edit_word((unsigned char)text[start - 1])) --start;
        while (end < len && amiga_edit_word((unsigned char)text[end])) ++end;
    }
    *anchor = start;
    *caret = end;
}

static inline int amiga_edit_move(unsigned scan, int shift, int len, int *caret, int *anchor)
{
    switch (scan)
    {
    case 0x47: *caret = 0; break;
    case 0x4f: *caret = len; break;
    case 0x4b:
        if (!shift && *anchor < *caret) *caret = *anchor;
        else if ((shift || *caret == *anchor) && *caret) --*caret;
        break;
    case 0x4d:
        if (!shift && *anchor > *caret) *caret = *anchor;
        else if ((shift || *caret == *anchor) && *caret < len) ++*caret;
        break;
    default: return 0;
    }
    if (!shift) *anchor = *caret;
    return 1;
}

static inline int amiga_edit_erase(char *text, int len, int *caret, int *anchor)
{
    int start = *caret < *anchor ? *caret : *anchor;
    int end = *caret > *anchor ? *caret : *anchor;
    if (start != end)
        for (int i = end; i <= len; ++i) text[start + i - end] = text[i];
    *anchor = *caret = start;
    return len - (end - start);
}
#endif
