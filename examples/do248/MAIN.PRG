// DO with evaluated arguments
DO foo.prg WITH FUNC(42), FUNC("Test"), 2 + 3 * 4
** Passing a variable and a reference
name = "Hallo"
o = NEW Box()
DO change WITH o, name, ready() .AND. (3 > 2)
? o.value   && changed by CHANGE.PRG
/* Back in the calling program.
   These functions run only when called. */
FUNCTION FUNC(x)
   RETURN x
FUNCTION ready()
   RETURN .T.
CLASS Box OF TObject
   PUBLIC value = "alt"
ENDCLASS
