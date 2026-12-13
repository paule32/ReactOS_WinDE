# Stage 201 - dBASE properties, overloads, super and STRING

Base: ReactOS_DE_Stage200.zip. Changes are source-only. The build remains
`python build.py --stage 30 --native && python build_iso.py --stage 30`.

## Limits and memory

| Resource | Limit |
| --- | ---: |
| Parameters per routine | 128 |
| Nested routine/initializer calls | 256 |
| Simultaneously active locals (including parameters and hidden FOR bounds) | 512 |
| Global variables | 2048 |
| Lexical scopes (including root) | 4096 |
| Executed statement steps per run/event | 500000 |
| Bytecode instructions | 16384 |
| Identifier/literal pool | 262144 bytes |
| Shared postfix evaluation arena | 2048 values |

Limits are independent; a program may reach the local-variable or evaluation
arena limit before reaching 256 calls. Existing 16 nested TRY/control-block
levels, 24 expression syntax nesting levels, 64 classes/objects, 96 routines,
192 members, 128 output rows and 255-byte text limit remain. The step limit
is a hard watchdog; FINALLY is not guaranteed on watchdog termination.
DBASEC uses a dedicated 2 MiB Ring-3 stack at 0x7fc00000..0x7fdfffff;
the normal GUI wire buffer and DLL stack/call gate remain at their previous
addresses. The automatic PE loader reserves this additional virtual range.
Other GUI applications retain their normal stack. Allocation failure closes
only the failed interpreter process. The interpreter's fixed program structure
is about 2.17 MB (host measured 2168920 bytes); its evaluation arena preserves
only currently live caller values rather than allocating 128 values per frame.

## Examples

```dbase
FUNCTION foo(a)
RETURN (a + 2)
b = foo(42)
? b
```

Overloads dispatch by case-insensitive name and exact argument count, including
inherited overloads. Same class/global scope + same name + same argument count
is a duplicate signature, even across PROCEDURE/FUNCTION. There are no typed
parameters or type-based overloads. A function may be called as a statement;
a procedure cannot be used as an expression.

```dbase
CLASS Base OF TObject
    PRIVATE n = 0
    PUBLIC PROPERTY Value READ n WRITE n
    PROTECTED FUNCTION Add(a)
    RETURN a + THIS.Value
ENDCLASS
CLASS Derived OF Base
    PUBLIC PROPERTY Stored = 10
    PUBLIC FUNCTION Add(a)
    RETURN super().Add(a)
    PUBLIC FUNCTION Add(a,b)
    RETURN a + b
ENDCLASS
LOCAL o
o = NEW Derived()
o.Value = 41
?? 'Value=' ?? o.Add(1)
? o.Add(3,4)
o.Free()
```

PUBLIC is accessible externally; PRIVATE only within its declaring class;
PROTECTED within its declaring class and descendants. This applies to fields,
properties, procedures and functions. `super().Member` or `super().Method(...)`
starts lookup at the superclass of the lexically executing class, using the
same object; it does not bypass visibility. A property can be stored
(`PROPERTY Name [= expression]`) or declare `READ`/`WRITE` accessors, each a
field name, zero-argument FUNCTION reader, or one-argument PROCEDURE writer.
Omission of READ or WRITE makes that direction unavailable. Accessors run with
class visibility. Field accessors refer to the declaring class's field, even
when a descendant shadows its name. Property accessor chains in intermediate
object paths are not evaluated; use a local reference for such a path.

`?` creates a new log row; `??` appends to the most recent row (or creates the
first row). `BREAK` exits only the innermost FOR or WHILE. If leaving TRY,
intervening FINALLY blocks execute. An out-of-loop BREAK is a syntax error.

```dbase
s = NEW STRING('Hello')
s.Append(' World')
? s.Value
? s.Length
? s.Length()
? s.Upper()
? s.Lower()
? s.SubString(7,5)
s.Clear()
s.Free()
```

STRING derives from TObject, supports an empty or one-string constructor,
including derived STRING classes. `Text`/`Value` are writable aliases, `Length`
is read-only; `ToString()`, `Length()`, `Upper()`, `Lower()`, `SubString(start,
count)`, `Append(text)` and `Clear()` are available. SubString is 1-based;
length and indexing are byte-oriented and case conversion is ASCII only.
Upper/Lower/SubString return scalar strings without mutating the instance.
Append/Clear mutate it. The current native string capacity is 255 bytes,
not a dynamic/unlimited Unicode string. String objects are freed explicitly.

## Verification

- `python -m unittest test_stage201 -v`: boundary, language, and real editor
  protocol host tests.
- Same interpreter harness passed with a 2 MiB host stack and under ASan/UBSan.
- Previous Stage 198/199/200, OOP and exception tests were exercised; assertions
  specifically tied to the old 12-call limit now check the new boundary, and
  recursive object creation reaches the separate 64-object limit first.
- PE32 application build and i386 supervisor link passed; the linker emitted its
  existing RWX LOAD-segment warning. The 32-bit test ELF was compiled and
  linked but the execution environment does not support launching it. NASM and
  QEMU were unavailable, so the complete bootable ISO and guest runtime are
  not verified here.
