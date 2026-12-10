#ifndef REDE_DBASE_PARSER_H
#define REDE_DBASE_PARSER_H
/* Stage 151: bounded, two-pass interpreter. All offsets are owned by program. */
#define DB_CLASS_LIMIT 64
#define DB_NAME_CAP 64
#define DB_CODE_LIMIT 512
#define DB_POOL_CAP 16384
#define DB_TEXT_CAP 256
#define DB_LOG_LIMIT 128
#define DB_TRY_LIMIT 16
#define DB_VAR_LIMIT 64
#define DB_BASE_FORM (-2)
#define DB_BASE_OBJECT (-3)
#define DB_BASE_EXCEPTION (-4)
#define DB_DIV_ZERO (-5)
#define DB_OVERFLOW (-6)
#define DB_TYPE_ERROR (-7)
#define DB_CLASS_BIAS 8
#define DB_EXPR_LIMIT 24
#define DB_MEMBER_LIMIT 192
#define DB_METHOD_LIMIT 96
#define DB_BASE_BUTTON (-8)
enum
{
    DB_PUBLIC,
    DB_PROTECTED,
    DB_PRIVATE
};
typedef struct
{
    char name[DB_NAME_CAP], base_name[DB_NAME_CAP];
    int parent, form;
    unsigned line, base_line, start, end;
} db_class;
typedef struct
{
    unsigned op, line, a, b, c, d;
} db_instruction;
typedef struct
{
    int class_id, active, open;
    unsigned generation;
    int owner, x, y, w, h, handler;
    char text[DB_TEXT_CAP];
} db_object;
typedef struct
{
    int owner, declaring, visibility, kind, number;
    unsigned name;
    char text[DB_TEXT_CAP];
} db_member;
typedef struct
{
    int declaring, visibility;
    unsigned name, param, start, end;
} db_method;
/* Pass 2 continuation: stored in the program, not on a guest call stack. */
enum
{
    DB_FAILED = 0,
    DB_DONE = 1,
    DB_WAIT_MODAL = 2
};
typedef struct
{
    unsigned name;
    int object, kind, number;
    char text[DB_TEXT_CAP];
} db_variable;
typedef struct
{
    unsigned line;
    int type;
    char message[DB_TEXT_CAP];
} db_exception;
typedef struct
{
    unsigned instruction, phase, handler;
    db_exception pending;
} db_try_frame;
typedef struct
{
    unsigned pc, depth, var_count, generation;
    int status, modal_object, self, scope, sender;
    unsigned param, call_depth, base_depth, stop;
    db_variable vars[DB_VAR_LIMIT];
    db_try_frame frames[DB_TRY_LIMIT];
} db_runtime;
typedef struct
{
    db_class classes[DB_CLASS_LIMIT];
    unsigned count, line, error_line;
    const char *error;
    db_instruction code[DB_CODE_LIMIT];
    unsigned code_count, pool_used;
    char pool[DB_POOL_CAP];
    db_object objects[DB_CLASS_LIMIT];
    unsigned object_count;
    char output[DB_LOG_LIMIT][DB_TEXT_CAP];
    unsigned output_count;
    const char *runtime_error;
    unsigned runtime_line;
    int runtime_type;
    char runtime_message[DB_TEXT_CAP];
    db_runtime exec;
    db_member members[DB_MEMBER_LIMIT];
    unsigned member_count;
    db_method methods[DB_METHOD_LIMIT];
    unsigned method_count;
} db_program;
int db_parse(db_program *, const unsigned char *, unsigned);
int db_execute(db_program *);
int db_resume_modal(db_program *, int object);
void db_cancel(db_program *);
int db_click(db_program *, int button);
const char *db_exception_name(const db_program *, int type);
#endif
