#ifndef REDE_WORDPAD_DOC_H
#define REDE_WORDPAD_DOC_H
#include <stdint.h>

enum { WORDPAD_DOC_LIMIT = 8 * 1024 * 1024 };
typedef enum {
    DOC_OK, DOC_INVALID, DOC_VERSION, DOC_PASSWORD, DOC_LIMIT, DOC_MEMORY
} wordpad_doc_result;

typedef struct {
    char *text;
    uint16_t *styles; /* One rich215 style per UTF-8 byte. */
    unsigned length, capacity;
} wordpad_document;

/* Successful buffers belong to the caller's process heap. */
wordpad_doc_result wordpad_doc_read(const void *file, unsigned size, wordpad_document *out);
wordpad_doc_result wordpad_doc_write(const char *text, const uint16_t *styles, unsigned length,
                                      void **file, unsigned *size);

unsigned wordpad_utf8_read(const char *text, unsigned size, unsigned *code);
unsigned wordpad_utf8_write(char *text, unsigned code);
unsigned wordpad_display_char(unsigned code);
unsigned wordpad_keyboard_char(unsigned byte);
#endif
