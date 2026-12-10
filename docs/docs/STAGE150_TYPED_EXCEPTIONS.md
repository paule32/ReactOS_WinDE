# Stage 150 - Typed dBASE exceptions

Stage 149 is the authoritative source baseline. DBASEC remains a two-pass
interpreter. The first pass resolves forward references, including CATCH types
and THROW NEW exception classes; the second pass evaluates expressions and
executes the first matching handler in source order. The existing GUI ABI and
FORM.ReadModal continuation mechanism are unchanged.

```dbase
TRY
    divisor = 0
    result = 10 / divisor
CATCH (DivideByZeroException E)
    ? E.ClassName + ": " + E.Message
CATCH (Exception E)
    ? E.Message
FINALLY
    ? "Cleanup"
ENDTRY

TRY
    THROW NEW MyError("Error 123")
CATCH (Exception E)
    ? E.ClassName + ": " + E.Message
ENDTRY

CLASS MyError OF Exception
ENDCLASS
```

Built-in exception hierarchy: TObject -> Exception -> DivideByZeroException,
OverflowException, TypeException. A user-defined class may derive from any
exception type. The most specific handler should be listed before a general
Exception handler. If no CATCH matches, FINALLY runs before propagation to the
outer TRY. Exceptions thrown in a handler do not invoke its sibling handlers.
A new exception in FINALLY replaces the pending exception. The caught value has
Message and ClassName properties. It is scoped to its handler, not a separately
allocated FORM or user-managed object. THROW/RAISE with a string remain supported.
THROW NEW with no argument uses the type name as its message. Arbitrary
constructors, exception object assignment and rethrow syntax are not implemented.

Scalar expressions support signed 32-bit integers, string literals, scalar
variables, parentheses, unary +/- and binary + - * /. Division truncates toward
zero; floating point and decimal literals are not implemented. String + string
concatenates; other incompatible operand types raise TypeException. Checked
integer overflow raises OverflowException. Division by zero is detected before
machine division. Positive numeric literals must fit INT_MAX; INT_MIN can be
computed as -2147483647-1. The expression stack and nesting are bounded.

A caught error leaves the log green. An uncaught error produces a red log with
source line, message and exception type. F2 resets the previous run. Pending
exception type and message persist across modal GUI events. Syntax errors are
not catchable runtime exceptions.

Build: `python build.py --stage 30 --native && python build_iso.py --stage 30`.
Host tests: `python -m unittest -v test_stage144`.
