#ifndef DB_PREPROC218_H
#define DB_PREPROC218_H
#define PP218_CAP 262144u
#define PP218_LINES 16384u
#define PP218_FILES 128u
#define PP218_MACROS 256u
#define PP218_LINE 32768u
#define PP218_DEPTH 32u
#define PP218_MESSAGES 128u
typedef struct { unsigned file,line; } pp218_pos;
typedef struct { char name[64], value[1024]; } pp218_macro;
typedef struct { pp218_pos pos; unsigned level; char text[256]; } pp218_message;
typedef struct {int parent,active,seen_else;} pp218_cond;
typedef struct {
    const unsigned char *src;
    unsigned file,size,at,physical,level;
    int active,owned,block;
    pp218_cond cond[PP218_DEPTH];
} pp218_frame;
typedef struct {
    char out[PP218_CAP]; unsigned used,lines,files,macros,messages,breaks,skip_breaks;
    pp218_pos map[PP218_LINES], where;
    char names[PP218_FILES][256]; pp218_macro macro[PP218_MACROS];
    pp218_message message[PP218_MESSAGES];
    char date[16],time[16],error[256];
    unsigned depth,steps; pp218_frame frame[PP218_DEPTH];
    void *ctx;
    /* Resolve relative names against parent; read data into allocated buffer. */
    int (*read)(void *,const char *,const char *,char [256],unsigned char **,unsigned *);
    void (*release)(void *,unsigned char *);
} pp218;
enum { PP218_ERROR=0, PP218_OK=1, PP218_PAUSED=2 };
int pp218_run(pp218 *,const char *,const unsigned char *,unsigned,unsigned);
int pp218_resume(pp218 *);
void pp218_abort(pp218 *);
pp218_pos pp218_location(const pp218 *,unsigned);
#endif
