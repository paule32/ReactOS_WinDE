#ifndef REDE_WORDPAD_TTF371_H
#define REDE_WORDPAD_TTF371_H
#include "editor159.h"
#include "file_dialog364.h"
#include "wordpad_rtf.h"

void wp_ttf_reset(void);
int wp_ttf_choose(const REDE_OPENFILE_RESULTA *, wordpad_fonts *);
void wp_ttf_begin(editor159_wire *);
void wp_ttf_event(void);
unsigned wp_ttf_advance(const wordpad_fonts *, unsigned code, unsigned slot,
                        unsigned px, unsigned style);
int wp_ttf_pair_adjust(const wordpad_fonts *, unsigned left, unsigned right,
                       unsigned left_slot, unsigned right_slot, unsigned px, unsigned style);
void wp_ttf_cell(editor159_wire *, wordpad_draw *, const wordpad_fonts *,
                 unsigned code, unsigned slot, unsigned px, unsigned style);
void wp_ttf_end(editor159_wire *);

/* Independent of the catalog and of the file-dialog/viewport state. */
int wp_ttf_name(ttf *, char name[WP_FONT_NAME], unsigned *style);
int wp_ttf_mask(ttf *, unsigned code, unsigned px, unsigned style, unsigned synth,
                u8 *, unsigned width, unsigned height);
#endif
