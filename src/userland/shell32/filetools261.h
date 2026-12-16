#ifndef FILETOOLS261_H
#define FILETOOLS261_H
/* Same order in CMD and the supervisor. Each executable has an independent
   entry point in WIN32/APPS and a build-bound hash. */
#define COMMANDS261(X) \
    X("MD", "MD      EXE") X("MKDIR", "MKDIR   EXE") \
    X("COPY", "COPY    EXE") X("MOVE", "MOVE    EXE") \
    X("DEL", "DEL     EXE") X("DELETE", "DELETE  EXE") X("RM", "RM      EXE")
#define SHORT261(s,p) s,
#define LONG261(s,p) s ".EXE",
#define PACKED261(s,p) p,
#define ISO261(s,p) "WIN32      /APPS       /" p,
enum { FIRST_FILE261 = 20, LAST_FILE261 = 26 };
#endif
