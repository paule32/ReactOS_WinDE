# Stage 151 - FORM OOP and editor zoom

Based on the complete Stage 150 source archive. GUI ABI 6 and TVISION.DLL
exports are unchanged. EDIT.EXE retains per-process normal geometry; a pair
of unmoved title clicks in the same cell within 50 PIT ticks and with
consecutive mouse press serials toggles zoom. Maximized bounds are 0,1,80,23.
F2 source transfer does not shrink a maximized editor.

## Example

```dbase
TRY
    oref = NEW Form1()
    oref.ReadModal()
CATCH (Exception E)
    ? E.Message
FINALLY
    oref.Free()
ENDTRY
CLASS Form1 OF FORM
    WITH(THIS); Left=10; Top=5; Width=32; Height=8; Text="A dBASE Form"; ENDWITH
    PUBLIC PushButton1
    THIS.PushButton1 = NEW PUSHBUTTON(THIS, "Help")
    WITH (THIS.PushButton1)
        Left=10; Top=2; Width=6; Height=1
        OnClick=class::PushButton1_OnClick
    ENDWITH
    PRIVATE PROCEDURE PushButton1_OnClick(Sender)
        ? "onclick button1"
        ? Sender.Text
    RETURN
ENDCLASS
```

THIS is the current object instance. Class and method bodies are compiled in
pass one and skipped at program level in pass two. NEW executes base-class
initializers before the derived-class initializer; declared fields are
registered before their declaring class's initializer executes. PUBLIC
(default for implicitly created fields and unqualified procedures) permits
outside access and inheritance; PROTECTED permits declaring/derived class
access; PRIVATE permits access from the declaring class only. A private
handler may be bound within its own class. Fields are per instance. Ordinary
parameterless procedures can be called using object.Method().

WITH expands bare member references relative to the specified object path;
explicit THIS paths remain explicit. Semicolons outside strings/comments are
statement separators. The receiver is resolved on each member access, not
captured as a fixed temporary reference. The second PUSHBUTTON constructor
argument is optional and defaults to Button. The parent owns the control and
Free() releases owned controls. Button coordinates are zero-based relative to
the form interior (after the frame); buttons are one row high. Rendering
uses TVISION's TButtonEx, clipped to the FORM interior. A button outside its
parent's visible interior cannot be clicked. Thus Width=8 with button
Left=10 is a valid declaration but the button is not visible; the example
uses Width=32 so both the title and button fit. Actual window bounds retain
TWindow's existing workspace clamping.

Mouse down captures the button, held movement updates its press effect, and
release inside the original control invokes the bound method. Sender refers
to the clicked button. Callbacks run in isolated synchronous instruction
ranges; modal interpreter state and outer exception frames are preserved.
An uncaught callback exception is delivered to the suspended ReadModal TRY
if one exists, otherwise logged as a runtime error. Existing numeric errors
and typed exception handling are unchanged. Event output is stored in the
interpreter log, which may be obscured by the modal form until it closes.

## Scope and limits

The implementation is bounded (64 total object slots including buttons,
192 fields, 96 methods, 512 instructions, 16 TRY frames, 8 nested WITH levels,
4 nested synchronous method calls). Class procedures support no explicit
arguments on ordinary calls, or one event argument (Sender) on callbacks.
General constructor parameters, FUNCTION return values, arbitrary member NEW
constructors, nested ReadModal inside a procedure, and keyboard button
navigation are not implemented. TButton is one-line only. No change to the
kernel, ISO build commands, or release workflow; this source archive retains
Stage 150's directory layout and does not update GitHub.
