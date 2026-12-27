#ifndef REDE_WORDPAD_RTF_H
#define REDE_WORDPAD_RTF_H
#include "wordpad_doc.h"

enum { WP_FONTS = 96, WP_FONT_NAME = 80, WP_DEFAULT_SIZE = 24 };
enum { WP_LEFT, WP_CENTER, WP_RIGHT, WP_JUSTIFY };
enum { WP_SERIF, WP_SANS, WP_MONO };

typedef struct {
    char name[WP_FONT_NAME];
    uint8_t family;
} wordpad_font;

typedef struct {
    unsigned count;
    wordpad_font entries[WP_FONTS];
} wordpad_fonts;

typedef struct {
    wordpad_document doc;
    uint32_t *attrs;
    wordpad_fonts fonts;
} wordpad_rich_document;
typedef wordpad_rich_document wordpad_rtf_document;

/* Font slot, size in half-points, paragraph alignment and a soft line break
 * share a word per UTF-8 byte. The final slot describes the empty last row. */
#define WP_SOFT_BREAK (1u << 26)
#define WP_ALIGN_MASK (3u << 24)
static inline unsigned wp_font(uint32_t a) { return a & 127; }
static inline unsigned wp_size(uint32_t a) { return (a >> 8) & 65535; }
static inline unsigned wp_align(uint32_t a) { return (a >> 24) & 3; }
static inline uint32_t wp_attr(unsigned font,unsigned size,unsigned align)
{
    return font | (size << 8) | (align << 24);
}
#define WP_DEFAULT_ATTR ((uint32_t)WP_DEFAULT_SIZE << 8)

void wordpad_fonts_init(wordpad_fonts *fonts);
wordpad_doc_result wordpad_rtf_read(const void *file,unsigned size,wordpad_rtf_document *out);
wordpad_doc_result wordpad_rtf_write(const char *text,const uint16_t *styles,const uint32_t *attrs,
                                    unsigned length,const wordpad_fonts *fonts,void **file,unsigned *size);
unsigned wordpad_rtf_display(unsigned code);
#endif
