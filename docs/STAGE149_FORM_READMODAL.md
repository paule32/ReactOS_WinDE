# Stage 149 - FORM.ReadModal()

Base: complete Stage 148 source archive. The existing two-pass parser, legacy
class-only preview, log, nonmodal Open(), and maximization remain supported.
The interpreter lives in DBASEC.EXE; GUI_ABI remains 6. The earlier GCC
misleading-indentation fix in platform.c is also retained in this archive.

## Example

```dbase
TRY
    oref = NEW Form1()
    oref.ReadModal()
CATCH (Exception E)
    ? "Ein Fehler ist aufgetreten: " + E.Message
FINALLY
    oref.Free()
ENDTRY
CLASS Form1 OF FORM
ENDCLASS
```

ReadModal is a case-insensitive, parameterless FORM method, including derived
classes. It opens the instance and suspends the program at the next instruction.
It does not destroy the instance. Click [x], press Escape or F4 to close the form
and resume the program; Free() in FINALLY then releases the instance. Multiple
consecutive modal calls are supported, including reopening the same object.
ReadModal on a non-FORM object or an unassigned reference raises a runtime error.

## Cooperative execution

Pass 1 is unchanged in its grammar and resolves classes before execution.
Pass 2 now stores the instruction pointer, variable table and bounded TRY frame
stack in db_program.exec. db_execute returns DB_DONE (1), DB_FAILED (0) or
DB_WAIT_MODAL (2). db_resume_modal accepts the current modal object index only.
Suspension works in TRY, CATCH and FINALLY, preserving pending exceptions and
lexically scoped Exception.Message. No C stack or blocking loop spans GUI calls.
On resume an exception propagates normally, and FINALLY runs once per block.

DBASEC returns its composed surface and GUI_EDIT_MODAL in the existing
editor_flags field. SHELL32 keeps the modal surface in front and routes keyboard
and mouse exclusively to it; F2, Alt+Tab and other desktop actions are blocked
until the form closes. Normal title dragging and double-click zoom remain
available. The kernel's existing event protocol and TVISION DLL ABI are unchanged.
The underlying forms retain their object state, but cannot be interacted with.
Normal Open() remains nonblocking. Forced process close (GUI_CLOSE) cancels
execution; it is not a language-level FINALLY unwind.

## Scope

One active modal form at a time; successive calls are allowed. No modal return
value, DialogResult, user-defined event handlers or constructor arguments yet.
The previous parser limits (64 classes/objects/variables, 512 instructions,
16 nested TRY levels) still apply. The source archive follows Stage 148's file
layout rather than the separately reorganized GitHub main branch.

## Build and tests

```
python build.py --stage 30 --native
python build_iso.py --stage 30
python -m unittest -v test_stage144
```
