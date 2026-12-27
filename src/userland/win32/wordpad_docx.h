#ifndef REDE_WORDPAD_DOCX_H
#define REDE_WORDPAD_DOCX_H
#include "wordpad_rtf.h"

wordpad_doc_result wordpad_docx_read(const void *file,unsigned size,wordpad_rich_document *out);
wordpad_doc_result wordpad_docx_write(const char *text,const uint16_t *styles,const uint32_t *attrs,
                                     unsigned length,const wordpad_fonts *fonts,void **file,unsigned *size);
#endif
