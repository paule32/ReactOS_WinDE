#ifndef REDE_DBASE_PARSER_H
#define REDE_DBASE_PARSER_H
/* Stage 144: first executable declaration grammar. No arbitrary native code. */
#define DB_CLASS_LIMIT 64
#define DB_NAME_CAP 64
typedef struct { char name[DB_NAME_CAP]; int parent,form; unsigned line; } db_class;
typedef struct { db_class classes[DB_CLASS_LIMIT]; unsigned count,line,error_line; const char *error; } db_program;
int db_parse(db_program*,const unsigned char*,unsigned);
#endif
