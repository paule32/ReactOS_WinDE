TRY
  WHILE .T.
  ENDWHILE
CATCH(Exception E)
  ? "Unexpected catch"
FINALLY
  ? "Unexpected finally"
ENDTRY
