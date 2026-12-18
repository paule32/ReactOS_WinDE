#ifndef REDE_DBASE_PARSER_H
#define REDE_DBASE_PARSER_H
/* Stage 151: bounded, two-pass interpreter. All offsets are owned by program. */
#include "formlimits293.h"
#define DB_CLASS_LIMIT 64
#define DB_NAME_CAP 64
#ifdef REDE_DBASEW262
#define DB_CODE_LIMIT (4096u * 4096u)
#define DB_POOL_CAP (8192u * 65536u)
#define DB_SCOPE_LIMIT (2048u * 8192u)
#else
#define DB_CODE_LIMIT 16384
#define DB_POOL_CAP 262144
#define DB_SCOPE_LIMIT 4096
#endif
#define DB_TEXT_CAP 256
#ifdef REDE_GMP285
struct db_big285;
#endif
#define DB_LOG_LIMIT 128
#define DB_TRY_LIMIT 16
#define DB_GLOBAL_LIMIT 2048
#define DB_LOCAL_LIMIT 512
#define DB_VAR_LIMIT DB_GLOBAL_LIMIT
#define DB_CALL_LIMIT 256
#define DB_PARAM_LIMIT 128
#define DB_MODULE_LIMIT 64
#define DB_DO_LIMIT 32
#ifdef REDE_DBASEW262
int db_break263(void);
#else
#define DB_STEP_LIMIT 500000u
#endif
#define DB_BASE_FORM (-2)
#define DB_BASE_OBJECT (-3)
#define DB_BASE_EXCEPTION (-4)
#define DB_DIV_ZERO (-5)
#define DB_OVERFLOW (-6)
#define DB_TYPE_ERROR (-7)
#define DB_CLASS_BIAS 10
#define DB_EXPR_LIMIT 24
#define DB_EVAL_LIMIT 2048
#ifdef REDE_DBASEW262
#define DB_OBJECT_LIMIT DB_GUI_OBJECTS293
#define DB_MEMBER_LIMIT DB_GUI_MEMBERS293
#else
#define DB_OBJECT_LIMIT DB_CLASS_LIMIT
#define DB_MEMBER_LIMIT 192
#endif
#ifdef REDE_DBASEW262
#define DB_METHOD_LIMIT DB_GUI_METHODS293
#else
#define DB_METHOD_LIMIT DB_TEXT_METHODS293
#endif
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
    int owner, x, y, w, h, handler, state275;
    unsigned printer_handle, printer_job;
#ifdef REDE_DBASEW262
    unsigned child_count293;
#endif
    char text[DB_TEXT_CAP];
} db_object;
typedef struct
{
    int owner, declaring, visibility, kind, number;
#ifdef REDE_GMP285
    struct db_big285 *big;
#endif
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
#ifdef REDE_GMP285
    struct db_big285 *big;
#endif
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
#ifdef REDE_GMP285
    struct db_big285 *big;
#endif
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
#ifdef REDE_GMP285
    struct db_big285 *big285;
#endif
    db_module248 modules[DB_MODULE_LIMIT];
    db_do_frame248 do_frames[DB_DO_LIMIT];
    unsigned module_count, do_depth;
    void *do_context;
    int (*do_loader)(struct db_program *, unsigned, const char *, unsigned, db_exception *);
    db_class classes[DB_CLASS_LIMIT];
    unsigned count, line, error_line;
    const char *error;
    unsigned code_count, pool_used, lex_count, last_local262, entry267;
#ifdef REDE_DBASEW262
    struct pp218 *stream262;
    db_instruction *instructions262[DB_CODE_LIMIT / 4096];
    char *strings262[DB_POOL_CAP / 65536];
    int *parents262[DB_SCOPE_LIMIT / 8192];
    unsigned blocks262, banks262, scopes262;
#else
    db_instruction code[DB_CODE_LIMIT];
    int lex_parent[DB_SCOPE_LIMIT];
    char pool[DB_POOL_CAP];
#endif
#ifdef REDE_DBASEW262
    db_object *objects;
    unsigned object_capacity293;
#else
    db_object objects[DB_OBJECT_LIMIT];
#endif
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
#ifdef REDE_DBASEW262
    db_member *members;
    unsigned member_capacity293;
#else
    db_member members[DB_MEMBER_LIMIT];
#endif
    unsigned member_count;
#ifdef REDE_DBASEW262
    db_method *methods293[DB_METHOD_LIMIT / 128];
    unsigned method_banks293;
#else
    db_method methods[DB_METHOD_LIMIT];
#endif
    unsigned method_count;
} db_program;
/* References in the VM remain stable while DO compiles a nested module. */
#ifdef REDE_DBASEW262
void db_dispose262(db_program *);
static inline db_method *db_method_at293(const db_program *p,unsigned i)
{ return p->methods293[i / 128] + i % 128; }
#define DB_METHOD293(p,i) (*db_method_at293(p,i))
static inline db_instruction *db_at262(const db_program *p, unsigned at)
{
    return &p->instructions262[at >> 12][at & 4095u];
}
static inline char *db_string262(const db_program *p, unsigned at)
{
    return p->strings262[at >> 16] + (at & 65535u);
}
#define DB_INS262(p,i) (*db_at262(p,i))
#define DB_STR262(p,i) db_string262(p,i)
#define DB_PARENT262(p,i) ((p)->parents262[(i) >> 13][(i) & 8191u])
#else
#define DB_METHOD293(p,i) ((p)->methods[i])
#define DB_INS262(p,i) ((p)->code[i])
#define DB_STR262(p,i) ((p)->pool + (i))
#define DB_PARENT262(p,i) ((p)->lex_parent[i])
#endif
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
