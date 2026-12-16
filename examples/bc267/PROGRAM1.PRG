#include "env.inc"
FUNCTION Twice(v)
   RETURN v * 2
PROCEDURE Unused()
   ? "Never called"
   RETURN
CLASS Demo OF TObject
   PUBLIC amount = 7
ENDCLASS
? PLATFORM
DO foo WITH Twice(21), "Bytecode", VALUE
