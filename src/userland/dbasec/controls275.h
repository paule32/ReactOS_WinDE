#ifndef REDE_CONTROLS275_H
#define REDE_CONTROLS275_H
/* Palette, designer, bytecode and the GUI renderer agree on these IDs.
   Zero retains the old wire representation of a pushbutton. */
enum { PUSH275, CHECK275, RADIO275, LIST275, GRID275, SESSION275, SOURCE275,
       TABLE275, QUERY275, TYPES275 };
static const char *const classes275[TYPES275] = {
    "PUSHBUTTON", "CHECKBOX", "RADIOBUTTON", "LISTBOX", "TABLEGRID",
    "SESSION", "DATASOURCE", "TABLE", "QUERY"
};
/* The original NEW IDs 0..73, class bias and exception IDs are unchanged. */
enum { NEW275 = 256 };
static inline int class275(int kind) { return -10 - kind; }
static inline int kind275(int cls)
{
    return cls < -10 && cls > -10 - TYPES275 ? -10 - cls : 0;
}
#endif
