# Stage 198: dBASE editor and LOCAL scopes

Base: complete Stage 197 source distribution. No changes to the FAT32 mount,
FORMAT.EXE, or Win32 Open/Save dialogs in this release.

## Editor (dBASE text environment)

- Shift+Left/Right/Up/Down extends or contracts selection from its anchor.
- Shift+Home/End/Page Up/Page Down is supported as well. Left/Right without
  Shift collapse an existing selection to its corresponding endpoint.
- Ctrl+Insert copies selected UTF-8 bytes to the existing text clipboard.
- Shift+Insert inserts without overwriting existing bytes; an active selection
  is replaced atomically by the existing gap-buffer edit operation, with undo.
- Ctrl+C/Ctrl+V/Ctrl+X and mouse selection are retained. Empty clipboard paste
  does nothing. Ctrl takes precedence if both Ctrl and Shift are held on Insert.
- Input flags: Shift=0x08, Ctrl=0x20, extended=0x02; bit 0 is release, bit 4
  remains private typematic bookkeeping. GUI_KEY.field carries flags without
  modifying GUI_ABI or its layout. PS/2 and HID set modifier bits at make time;
  repeat uses current modifiers. The shared input queue's release pruning is
  unchanged.

## Interpreter

`LOCAL` declares one or more case-insensitive names, initially uninitialized.
A local shadows a member/global or an outer local of the same name after its
own declaration executes. Duplicate declarations in one lexical scope are
syntax errors; reading an uninitialized local is a runtime error. Existing
implicit globals remain available for names not reserved by LOCAL; a name
used for a LOCAL/parameter anywhere in the program is not silently created as
an implicit global when no visible local or existing global is found. Use an
explicit outer LOCAL to intentionally share a variable with nested blocks.

```dbase
TRY
    TRY
        LOCAL b
        b = 32
    ENDTRY
    b = 21  // Runtime error, b has left its scope
ENDTRY
```

TRY scope includes its body and encloses CATCH and FINALLY subscopes, so a
local object constructed in TRY can be explicitly freed in FINALLY. Locals in
a CATCH/FINALLY clause are confined to that clause. WITH and IF/ELSE have
nested scopes. Bare TRY/ENDTRY is accepted; exceptions propagate outward if
there is no matching handler. Exiting a scope removes its variable binding,
not the object it referenced: object lifetime remains explicit via Free().
Locals survive a suspended ReadModal; on exception unwind, return or normal
block exit, inaccessible bindings are removed. A caller's local variables are
not dynamically visible to a callee.

```dbase
Walk(3)
PROCEDURE Walk(n)
    LOCAL a, b, c
    a = n
    b = n + 1
    c = a + b
    IF n > 0
        Walk(n - 1)
    ENDIF
    ? a
RETURN
```

Output: 0, 1, 2, 3 on successive lines. Procedure/method calls can have zero
or one argument (integer, string, or object). The new IF condition uses an
integer (zero=false), with =, <>, <, <=, >, >= comparisons. The interpreter
still has no general FUNCTION return-value syntax or multi-parameter calls.
Recursion is limited to 12 nested procedure/method/initializer calls, 64 live
local slots across active frames (separate from 64 implicit global slots),
128 lexical scopes per program and 16 active TRY frames. Limits raise checked
errors rather than permitting unbounded recursion. All local storage belongs
to the DBASEC program state, not the C stack. The existing GUI event Sender
parameter is bound as a local object reference.

## Checks

`python -m unittest test_stage198.Stage198 test_input194 test_stage144 test_editor143`
exercises the actual EDIT GUI RPC, parser, interpreter, PS/2 ring, modal and
existing OOP/exception tests. The HID suite contains the new
`test_hid_editor_modifiers198` for both Shift and Ctrl keys, make, repeat,
release and subsequent unmodified keys. Host execution does not constitute a
QEMU boot test. Rebuild all stage-30 binaries/ISO before testing because both
SHELL32 and EDIT/DBASEC must be updated together.
