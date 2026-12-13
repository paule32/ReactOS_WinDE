# Stage 199 - inherited dBASE components

Stage 198 is the source baseline. `DBASEC.EXE` retains the two-pass parser,
lexical LOCAL scopes and bounded execution. `NEW` now handles both builtin and
user-defined classes with optional owner object paths. A button or any subclass
of PUSHBUTTON/TBUTTON must have a FORM-derived owner. An optional second string
argument sets the initial button label, before class initializers execute.
Other owned objects accept an owner only. No constructor-method dispatch or
multiple inheritance is introduced.

```dbase
f = NEW Form2()
f.ReadModal()
f.Free()

CLASS MyButton OF PUSHBUTTON
    THIS.Text = "OK"
ENDCLASS

CLASS Form1 OF FORM
    THIS.PushButton1 = NEW MyButton(THIS)
    WITH (THIS.PushButton1)
        Top = 4
        Left = 4
        Width = 10
        Height = 3
    ENDWITH
ENDCLASS

CLASS Form2 OF Form1
    WITH (THIS)
        WITH (PushButton1)
            Text = "Inherited"
        ENDWITH
    ENDWITH
ENDCLASS
```

Base initializers run before derived initializers. Member references, methods,
visibility, inherited button events, read-only Owner and recursive owner cleanup
use the existing object table. A nested WITH accepts an unqualified relative
member name; explicitly qualified paths retain their existing interpretation.
The parser still rewrites WITH references into member paths (not a captured
runtime object). NEW is supported in assignments, not arbitrary expressions.

Height accepts 1 through 80; display clips to the form and screen. The old
single-row TButtonEx appearance remains unchanged. Taller buttons draw a
multi-row face with centered text, shadow and pressed state; hit testing uses
the entire visible face. Coordinates are owner-relative text cells.

Limits unchanged: 64 classes/objects, 192 members, 12 active call frames,
8 nested WITH levels. Recursive construction stops at the call limit and
releases the partially created owned object tree. Inheritance cycles fail
at parse time. A button must be directly owned by a FORM; generic nested owned
TObject subclasses are supported, but no new visual container widgets are added.

Verification: test_stage199.Stage199.test_components,
test_stage198.Stage198.test_scopes_and_editor and
 test_stage144.Stage144.test_oop151 passed. Full PE32 application build passed.
Additional Stage 144 editor, exception, log and modal regression cases passed;
full regression run interrupted by time limit. No NASM/QEMU boot verification.
