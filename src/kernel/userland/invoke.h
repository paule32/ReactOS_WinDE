#ifndef REDE_INVOKE50_H
#define REDE_INVOKE50_H
#include "service.h"
/* Calls a trusted PE entry with up to 8 32-bit arguments, using a user-side
 * return trampoline. DLL attach/detach uses its own reserved stack.
 * The enter callback may be the real i386 context46r2 bridge or a test stub.
 * All CPU contexts use the loaded TSS's ESP0 pointer. */
typedef struct
{
    ul_service49 service;
    ul_enter46 enter;
    ul32 *esp0;
} ul_invoker50;
int ul_call_entry50(ul_invoker50 *, ul32, ul32, const ul32 *, ul32, int, ul32 *);
int ul_call_slice_amiga(ul_invoker50 *, ul32, ul32, ul32, ul_slice46 *, ul32 *);
int ul_dll_invoke50(void *, ul32, ul32, ul32, ul32, ul32 *);
int ul_exec50(ul_invoker50 *, ul32, ul32 *);
#endif
