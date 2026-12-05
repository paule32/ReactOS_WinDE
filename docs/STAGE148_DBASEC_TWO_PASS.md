# Stage 148 - two-pass DBASEC interpreter

Base: complete Stage 147 source archive, without file removals. The compiler and
interpreter remain inside Ring-3 DBASEC.EXE. No kernel or TVISION ABI change.

## Grammar and execution

```
TRY
    oref = NEW Form1()
    oref.Open()
CATCH (Exception E)
    ? "Ein Fehler ist aufgetreten: " + E.Message
FINALLY
    oref.Free()
ENDTRY
CLASS Form1 OF FORM
ENDCLASS
```

Pass 1 (`db_parse`) tokenizes and validates every statement and branch, builds a
bounded instruction stream and a class symbol table, then resolves all parents
and NEW references. Forward inheritance and forward NEW work; duplicate classes,
missing classes and inheritance cycles are rejected. No program executes if any
syntax or class resolution error exists. Keywords and identifiers are case insensitive.
The exception block terminator is ENDTRY; END is rejected. TRY requires at least
one CATCH or FINALLY, in that order. CATCH (Exception name) has lexical scope in
its handler; nested handlers can shadow the exception name and restore the outer
binding. FINALLY runs even when the handler throws, and a failure in FINALLY
supersedes a pending failure. Exceptions are interpreter errors, not CPU faults.

Pass 2 (`db_execute`) executes the compiled instruction stream. NEW constructs
an instance and assigns the named variable; Open() marks a FORM instance open;
Free() closes and releases it, and is a safe no-op for an unassigned reference.
Separate NEW calls can create independent instances of one class. The ? statement
prints strings and caught Exception.Message with + concatenation. THROW and RAISE
accept the same string expression to explicitly signal an interpreter exception.
The log shows user output, retains the scrollbars, and uses red/white for syntax
and uncaught runtime errors. Handled errors do not turn the log red. Class-only
PRGs keep the Stage 144 automatic FORM preview for backwards compatibility;
PRGs with executable statements never auto-open class definitions.

Open is nonblocking; DBASEC publishes its composed GUI surface when the run
returns. Open immediately followed by Free in FINALLY leaves no visible form.
To keep a form open, omit Free until a later lifecycle/event mechanism exists.
Still open instances remain visible and retain Stage 146/147 maximize and Alt+Tab.

## Scope and limits

Only empty class bodies, no-argument NEW and Open/Free, object variables, string
expressions, exception.Message, TRY/CATCH/FINALLY/ENDTRY, and THROW/RAISE are
implemented. No arbitrary class members, user-defined methods, parameterized
constructors, general expressions, event loop inside PRGs or typed custom catches.
Unknown classes are compile-time errors, not catchable runtime exceptions.
The bounded implementation supports 64 classes, 64 live objects, 64 variables,
512 instructions (including expression terms), a 16 KiB string pool, 16 nested
TRY levels, 255-byte strings and 128 output lines. Limit violations are diagnosed.

## Build and verification

```
python build.py --stage 30 --native
python build_iso.py --stage 30
python -m unittest -v test_stage144
```

All six host cases and the full PE32 shell application build succeeded. Full
BIOS/kernel/ISO/QEMU boot not tested (NASM, xorriso and QEMU unavailable).
