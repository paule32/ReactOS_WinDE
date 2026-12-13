# Stage 200 - dBASE control flow, routines and keyboard release recovery

Base: complete Stage 199 source archive. Build stage remains `--stage 30`.

## Language

- `IF a == 2 ... ELSE ... ENDIF`; the previous `=` comparison remains valid in
  expressions. Assignment uses `=` in statement position.
- `WHILE condition ... ENDWHILE` is a pre-test loop. `FOR i = first TO last ...
  ENDFOR` is inclusive, ascending by one, and evaluates the upper bound once
  per loop entry. Its internal bound is scoped and inaccessible by name.
- `i++`, `i--`, `i += expression`, `i -= expression` use the existing checked
  arithmetic; they are statements, not postfix expression values. The same
  operations can address properties (`THIS.Count++`). Integer overflow still
  raises OverflowException. There is no STEP clause or automatic descending FOR.
- `PROCEDURE foo ... RETURN`, `PROCEDURE foo(p1,p2) ... RETURN`,
  `FUNCTION foo ... RETURN expression`, and parentheses on declarations with
  zero arguments are supported. Call routines with parentheses, e.g. `foo()` or
  `foo(1,2)`; return values can be used in expressions, e.g. `x=foo(1,2)`.
- Up to eight arguments by value, including object references. Parameters and
  LOCAL declarations belong to the invocation and lexical scope, not the global
  variable table. Names declared LOCAL in an unrelated routine do not block
  global names. The same routine still rejects implicit creation of an expired
  block-local name. Existing global variables and class member visibility remain.
- Standalone routines and class methods share the call engine. Unqualified
  calls inside methods resolve against THIS first, then global routines;
  qualified calls resolve against the specified object with inherited methods.
- Functions have a terminal RETURN expression; early RETURN inside blocks is
  supported. Procedure RETURN has no value. FINALLY blocks execute on normal
  RETURN, including nested FINALLY/CATCH inside a pending return. Exceptions
  during FINALLY may override a pending return. THROW NEW Exception("Error")
  was already implemented and is retained and regression-tested.
- Same-name overloads are not added; routines in one declaring class or global
  scope must have unique names. ReadModal inside a routine retains its old
  restriction. Event handlers accept zero or one parameter (Sender).
- Bounds remain: 12 nested calls, 64 active locals, 64 globals, 512 bytecode
  instructions, 24 expression stack entries, 128 log lines. Expression stacks
  are now stored per invocation in the static runtime, not on the 64 KiB guest
  stack. An execution budget of 100,000 statement instructions per run/event
  aborts runaway loops (hard safety stop, not a catchable script exception;
  FINALLY is not guaranteed after this hard stop).

Example:

```dbase
LOCAL i
i = 2
WHILE i = 2
    ? "test"
    i++
ENDWHILE
FOR i = 1 TO 10
    ? i
ENDFOR
? Sum(3, 4)
FUNCTION Sum(a, b)
    RETURN a + b
```

## Keyboard

The relevant event is KeyUp (keyboard break), not MouseUp. The common queue
already coalesced repeats and pruned pending repeats on break in Stage 194.
Stage 200 adds:

- 8042 IRQ handler drains up to 32 bytes and routes each by AUX status.
  The idle path polls the ready controller with interrupts excluded before
  dispatching another queued event. This addresses pending data while the
  serialized SHELL32 call masks interrupts. The text UI refreshes USB reports
  between dispatches as well.
- PS/2 tracks the make timestamp separately for normal and E0 scancodes. After
  five seconds of continuous hardware repeat, suppress further repeats and
  remove pending repeats for that key until its break arrives. A genuine PS/2
  hold longer than five seconds will also stop repeating; release/repress starts
  a fresh repeat. Other keys and mouse events are retained.
- USB keyboards request 500 ms idle reports (SET_IDLE); repeated reports renew
  a five-second liveness lease. If the controller stops delivering reports,
  emit one synthetic break for the repeating key, cancel its repeats, and
  require actual release/repress. A real long hold can continue while fresh
  reports arrive. Devices that do not send periodic reports stop after five
  seconds as a fail-safe. Physical breaks still cancel repeats immediately.
- No change to MouseUp dispatch or text selection semantics. The changes
  operate in the common keyboard drivers; polling of extra USB reports is
  specifically enabled for the dBASE text target.

## Verification

- Full PE32 application build, including DBASEC.EXE, successful.
- Native i386 module build successful; code 122060/196608 bytes, BSS
  241084/262144 bytes. Existing linker RWX segment warning remains.
- 29 interpreter scenarios in `src/tests/dbasec200_host.c`, including recursion,
  nested control flow, function results, inherited methods, checked arithmetic,
  wrong argument counts, lexical lifetime, exceptions, and execution budget.
- Actual editor/SHELL32/DBASEC F2 protocol with new syntax and log scrolling in
  `src/tests/dbasec200_editor_host.c`.
- `test_stage200.py`, `test_input194.py`, targeted USB tests including stale
  report and UHCI register/DMA model (all four boot targets), PS/2 German
  scancodes, Stage 198/199 and Stage 148/149/150/151 regressions, release stamp.
- PS/2 controller I/O and USB hardware were simulated in host tests. NASM,
  full boot/ISO build, and QEMU guest verification were not available. The
  actual reported QEMU symptom is therefore not yet confirmed fixed.
