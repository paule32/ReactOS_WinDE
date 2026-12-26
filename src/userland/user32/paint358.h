#ifndef REDE_PAINT358_H
#define REDE_PAINT358_H
#include "controls356.h"

enum { FACE, LIGHT, SHADE, INK, MARK, MUTED, NAVY, BRUSH_COUNT };
typedef struct {
    GDIHANDLE dc, brushes[BRUSH_COUNT], original;
    unsigned count, failed;
} control_painter;

int rede_painter_open(control_painter *,GDIHANDLE);
int rede_painter_close(control_painter *);
void rede_fill(control_painter *,int,int,int,int,unsigned);
void rede_edges(control_painter *,int,int,int,int,int,int);
void rede_text(control_painter *,int,int,int,const char *,unsigned);
void rede_glyph(control_painter *,int,int,unsigned char,unsigned,int,int,int);
int rede_text_width(const char *);
void rede_draw_control(control_painter *,const REDE_CONTROL *);

#endif
