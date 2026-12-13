#ifndef REDE_DISPLAY213_H
#define REDE_DISPLAY213_H
#define DISPLAY213_COUNT 7u
#define DISPLAY213_MAX_COLS 132u
#define DISPLAY213_MAX_ROWS 60u
#define DISPLAY213_MAX_CELLS (DISPLAY213_MAX_COLS*DISPLAY213_MAX_ROWS)
static inline unsigned display213_cols(unsigned mode){return mode<3?80u:132u;}
static inline unsigned display213_rows(unsigned mode){static const unsigned rows[]={25,50,60,25,43,50,60};return mode<DISPLAY213_COUNT?rows[mode]:0;}
static inline int display213_mode(unsigned cols,unsigned rows){for(unsigned m=0;m<DISPLAY213_COUNT;m++)if(display213_cols(m)==cols&&display213_rows(m)==rows)return (int)m;return -1;}
#endif
