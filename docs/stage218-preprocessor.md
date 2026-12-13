# Stage 218: dBASE preprocessing and script exits

## Interpreter

The log window uses the same clipped desktop surface as FORM windows; two
columns and the title row remain recoverable. ExitProcess(code) terminates the
script immediately, including nested calls, without executing FINALLY. The
editor and log remain alive. GetLastError()/SetLastError(code) access the
current guest process error state. KERNEL32 exports these APIs and ExitProcess
with the stdcall convention, plus decorated import aliases. The guest error
state is per process, not per thread; older APIs do not all set it.

RunScript("CHILD.PRG") synchronously runs another script with its own interpreter
and preprocessor state and returns its exit code. GetExitCode() returns the
last child script's status. RunScript returns -1 for launch/preprocessing errors
and sets last error. Nested script launching is limited to four levels; child
modal forms and interactive preprocessing breaks are not supported. This is not
CreateProcess/GetExitCodeProcess for arbitrary native PE32 executables.

## Preprocessor

Object-like macros are case-insensitive. Empty definitions are supported for
existence tests. Replacement text may contain arithmetic or quoted strings.
Backslash at the end of a physical line continues the definition. `##` joins
simple tokens or two quoted strings; a single `#` is not token concatenation.
Function-like macros and general C stringification are not implemented.

```
#define WIN32
#ifdef WIN32
#define VALUE (2 + 3) * 4
? VALUE
#endif
#define JOIN 1 ## 2
? JOIN
#define WORD "1" ## "2"
? WORD
#undef WIN32
```

Conditional directives: #if, #ifdef, #ifndef, #else, #endif; #if supports
numeric/string comparisons, arithmetic, defined(), && and || with short
circuiting. Undefined identifiers in #if evaluate to zero. #include "file.inc"
resolves relative to the containing file; normal FAT 8.3 constraints apply.
Include guards work across files; unguarded recursion fails at the depth limit.
Source line numbers are physical per-file numbers, mapped to interpreter
instructions for diagnostics. __LINE__ expands to an integer, __DATE__ and
__TIME__ to strings in YYYY-MM-DD and HH:MM:SS format, captured at preprocessing
start (guest clock). #warn and #info add colored diagnostics; #error aborts
before any script execution. #break pauses preprocessing without replaying the
already processed input; Next resumes, Cancel aborts, Help opens the cyan help.

Limits: 256 KiB expanded source, 16384 output lines, 128 source files, 256
macros, 1023 bytes replacement text, 32767 bytes logical line, 32 nesting
levels, 128 diagnostic records, 500000 preprocessing steps. Existing interpreter
limits remain. Test with `python -m unittest -v test_stage218 test_stage217`.
