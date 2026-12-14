#ifndef REDE_DBASE_PARSER_H
#define REDE_DBASE_PARSER_H
/* Stage 151: bounded, two-pass interpreter. All offsets are owned by program. */
#define DB_CLASS_LIMIT 64
#define DB_NAME_CAP 64
#define DB_CODE_LIMIT 16384
#define DB_POOL_CAP 262144
#define DB_TEXT_CAP 256
#define DB_LOG_LIMIT 128
#define DB_TRY_LIMIT 16
#define DB_GLOBAL_LIMIT 2048
#define DB_LOCAL_LIMIT 512
#define DB_VAR_LIMIT DB_GLOBAL_LIMIT
#define DB_SCOPE_LIMIT 4096
#define DB_CALL_LIMIT 256
#define DB_PARAM_LIMIT 128
#define DB_MODULE_LIMIT 64
#define DB_DO_LIMIT 32
#define DB_STEP_LIMIT 500000u
#define DB_BASE_FORM (-2)
#define DB_BASE_OBJECT (-3)
#define DB_BASE_EXCEPTION (-4)
#define DB_DIV_ZERO (-5)
#define DB_OVERFLOW (-6)
#define DB_TYPE_ERROR (-7)
#define DB_CLASS_BIAS 10
#define DB_EXPR_LIMIT 24
#define DB_EVAL_LIMIT 2048
#define DB_MEMBER_LIMIT 192
#define DB_METHOD_LIMIT 96
#define DB_BASE_BUTTON (-8)
#define DB_BASE_STRING (-9)
#define DB_BASE_PRINTER (-10)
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
    unsigned op, line, a, b, c, d, lex;
} db_instruction;
typedef struct
{
    int class_id, active, open;
    unsigned generation;
    int owner, x, y, w, h, handler;
    unsigned printer_handle, printer_job;
    char text[DB_TEXT_CAP];
} db_object;
typedef struct
{
    int owner, declaring, visibility, kind, number;
    unsigned name, reader, writer;
    char text[DB_TEXT_CAP];
} db_member;
typedef struct
{
    int declaring, visibility;
    unsigned name, param, start, end;
    unsigned argc, params[DB_PARAM_LIMIT], function;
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
    unsigned name, lex, call;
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
    unsigned instruction, phase, handler, transfer, target;
    db_exception pending;
} db_try_frame;
typedef struct
{
    int kind, number;
    char text[DB_TEXT_CAP];
} db_value;
typedef struct
{
    unsigned pc, depth, var_count, generation;
    int status, modal_object, self, scope, sender;
    unsigned param, call_depth, base_depth, stop;
    db_variable vars[DB_VAR_LIMIT];
    unsigned local_count, lex;
    db_variable locals[DB_LOCAL_LIMIT];
    db_try_frame frames[DB_TRY_LIMIT];
    unsigned steps, eval_base;
    db_value result;
    /* Per-call expression stacks avoid exhausting the 64 KiB guest stack. */
    db_value eval_stack[DB_EVAL_LIMIT];
} db_runtime;
/* Each PRG owns a range in the same VM. Object IDs are valid across calls.
   DO frames survive a modal event without retaining the interpreter's C stack. */
typedef struct {
    char path[DB_TEXT_CAP];
    unsigned start, end, lex, argc, params[DB_PARAM_LIMIT];
} db_module248;
typedef struct {
    unsigned pc, stop, base, lex, param, depth, line, module;
    int self, scope, sender;
} db_do_frame248;
typedef struct db_program
{
    db_module248 modules[DB_MODULE_LIMIT];
    db_do_frame248 do_frames[DB_DO_LIMIT];
    unsigned module_count, do_depth;
    void *do_context;
    int (*do_loader)(struct db_program *, unsigned, const char *, unsigned, db_exception *);
    db_class classes[DB_CLASS_LIMIT];
    unsigned count, line, error_line;
    const char *error;
    db_instruction code[DB_CODE_LIMIT];
    unsigned code_count, pool_used, lex_count;
    int lex_parent[DB_SCOPE_LIMIT];
    char pool[DB_POOL_CAP];
    db_object objects[DB_CLASS_LIMIT];
    unsigned object_count;
    unsigned print_handle, print_started, print_job;
    unsigned exit_code, last_error, last_child_exit;
    int exited;
    void *script_context;
    int (*script_runner)(struct db_program *, void *, const char *, unsigned, unsigned *, unsigned *);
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
int db_compile_do248(db_program *, const char *, const unsigned char *, unsigned, db_exception *);
void db_do_error248(db_exception *, const char *, unsigned, const char *);
int db_find_do248(const db_program *, const char *);
unsigned db_module_at248(const db_program *, unsigned);
int db_resume_modal(db_program *, int object);
void db_cancel(db_program *);
int db_click(db_program *, int button);
int db_button_class(const db_program *, int class_id);
const char *db_exception_name(const db_program *, int type);
#endif
