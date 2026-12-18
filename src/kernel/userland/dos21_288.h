#ifndef REDE_DOS21_288_KERNEL_H
#define REDE_DOS21_288_KERNEL_H
#include "service.h"
#define DOS288_FILES 16u
#define DOS288_VECTORS 8u
#define DOS288_RESIDENT_MAX 8u
#define DOS288_OUTPUT 2048u
#define DOS288_VECTOR_MARK 0x21373360u
/* Kernel-owned state; never expose this structure to the user. */
typedef struct {
    char path[256];
    ul32 pos, epoch, lba, off;
    unsigned mode, used, iso;
    iso_node55 node;
} ul_dos_file288;
typedef struct ul_dos_state288 {
    ul_dos_file288 file[DOS288_FILES];
    ul32 vector[DOS288_VECTORS];
    ul32 parent, retained_paragraphs, output_len, output_dropped;
    char output[DOS288_OUTPUT];
} ul_dos_state288;
ul_dos_state288 *ul_dos_state_get288(ul_processes *, ul_process *, int);
void ul_dos_append288(ul_processes *, ul_process *, const char *, ul32);
int ul_dos_dispatch288(ul_gate49 *, ul_trap46 *);
int ul_dos_vector288(ul_gate49 *, ul_trap46 *, unsigned);
int ul_dos_path288(const char *, char [256]);
#endif
