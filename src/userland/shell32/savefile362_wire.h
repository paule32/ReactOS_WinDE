#ifndef REDE_SAVEFILE362_WIRE_H
#define REDE_SAVEFILE362_WIRE_H
#include "../user32/savefile362.h"

enum {
    SAVE362_START, SAVE362_RESULT, SAVE362_CONFIG, SAVE362_READ, SAVE362_COMPLETE,
    OPEN363_START, OPEN363_RESULT, OPEN363_SELECT,
    SAVE364_START, SAVE364_PICK, SAVE364_TARGET, SAVE364_SUPPLY, SAVE364_STATUS, SAVE364_RESET, OPEN364_START, SAVE365_PUBLISHED,
    APP379_START, APP379_SUBMIT, APP379_RESULT
};
enum {
    SAVE362_KIND=24, SAVE362_WIDTH=440, SAVE362_HEIGHT=424,
    SAVE362_OPEN_MODE=6, OPEN363_OPEN_MODE=7, FOLDER366_OPEN_MODE=8, APP379_OPEN_MODE=9,
    APP379_INPUT_WIDTH=416, APP379_INPUT_HEIGHT=160, APP379_QUESTION_WIDTH=248, APP379_QUESTION_HEIGHT=136,
    APP379_INPUT_MODE=25, APP380_OPTIONS_MODE=57, APP380_OPTIONS_HEIGHT=232, APP380_CHECK_LIMIT=4
};
typedef struct {
    REDE_SAVEFILEA options;
    uint32_t data, size;
} rede_savefile362;

enum {
    REDE_FILE_PREPARE364=0x46505245u, REDE_FILE_IDLE365=0x53415645u,
    ED_FILE_EVENT364=12, ED_FILE_SHIFT364=8,
    REDE_FILE_NEW_ONLY365=1, REDE_FILE_OWNER_WRITES365=2,
    REDE_FILE_FOLDER366=4, REDE_FILE_CREATE_DIR366=8,
    REDE_FILE_DOCX369=16,
    REDE_EXTRA_FILTERS365=8
};

typedef struct {
    REDE_OPENFILEA choices;
    char extra_extensions[REDE_EXTRA_FILTERS365][4];
    char extension[4]; /* Default for an entered name without an extension. */
    REDE_OPENFILE_RESULTA initial_file; /* A directory when REDE_FILE_FOLDER366 is set. */
    unsigned drives, flags; /* A-Z bit mask, zero for all. */
    char cd_root[64];
} rede_save_options364;

typedef struct {
    uint32_t data, size;
    char error[64];
} rede_save_payload364;

typedef struct {
    uint32_t count, selected, required_any;
    char label[APP380_CHECK_LIMIT][40];
} rede_dialog_checks380;

typedef struct {
    uint32_t buttons, input;
    char title[48], label[80], detail[80], initial[192], caption[3][16];
    rede_dialog_checks380 checks;
} rede_app_dialog379;

typedef struct {
    uint32_t choice, checked;
    char text[192];
} rede_dialog_answer379;

typedef struct {
    unsigned open, size, deferred;
    char extra_extensions[REDE_EXTRA_FILTERS365][4];
    REDE_OPENFILE_RESULTA initial_file; /* A directory when REDE_FILE_FOLDER366 is set. */
    unsigned drives, flags; /* A-Z bit mask, zero for all. */
    char cd_root[64];
    rede_app_dialog379 app;
    union {
        REDE_SAVEFILEA save;
        REDE_OPENFILEA open;
        struct {
            REDE_OPENFILEA choices;
            char extension[4];
        } save_as;
    } options;
} rede_file_dialog363;

#endif
