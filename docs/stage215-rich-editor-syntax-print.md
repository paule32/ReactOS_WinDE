# Stage 215 - Graphical rich text and dBASE source printing

Base: Stage 214. Existing unified registry and native text modes are unchanged.

## ReactOS DE GUI (GEDIT.EXE, ISO /WIN32/APPS/EDIT.EXE)

The graphical editor stores character-format attributes separately from the text.
Select text using the mouse or Shift+cursor keys, then use the Format and Color
menus. Without a selection, formatting changes the attributes of subsequently
inserted text. Supported attributes are bold, italic, underline, strikethrough,
subscript, superscript, clear formatting, and eight colors (black, red, green,
blue, dark gray, purple, orange, teal). Subscript and superscript are exclusive.
Ctrl+B, Ctrl+I, Ctrl+U and Ctrl+P are keyboard alternatives. Word Wrap remains
in the Format menu. Undo/Redo restores both text and its attributes.

Use Save As with the `.RPT` extension to persist formatting. A styled document
cannot be silently saved as plain text; clear its formatting first or choose
`.RPT`. Opening a generated RPT reconstructs the styled text. The GUI importer
supports the small generated RPT dialect (nested b/i/u/s/sub/sup, palette RGB
colors, br/page and escaped XML text). It is not a general XML/RTF/HTML editor.
Clipboard interoperability remains plain text. The GUI is fixed-cell Consolas;
formatting preview is approximate rather than an exact printer-page layout.
When the Consolas atlas is missing, the existing bitmap fallback may not show
italic/subscript/superscript accurately. Current GUI navigation is byte-based;
formatting expands selection endpoints to UTF-8 character boundaries, but full
Unicode on-screen rendering/editing is not implemented.

File -> Print / Ctrl+P stages a snapshot (including unsaved edits) as a RICH
spool job via WINSPOOL.DRV. The supervisor starts a Ring-3 SPOOLSV.EXE using the
registry connection settings; it advances the transfer cooperatively in the
GUI idle loop. The status line reports host acceptance or a retained job after
failure. No token prompt is issued. One active transfer per editor is supported;
additional jobs are retained locally and may be submitted using SPOOLSV AUTO
C:\\SPOOL\\Pnnnnnnn.RPT. Closing an editor can stop its active transfer; its local
spool file is retained. Host acceptance is not physical print completion.

## dBASE text environment

The editor itself remains unchanged visually. File -> Print / Ctrl+P lexes the
current snapshot, without modifying its content, document path, or clipboard.
Case-insensitive complete language keywords (CLASS, OF, ENDCLASS, FUNCTION,
PROCEDURE, LOCAL, IF/ELSE/ENDIF, FOR/TO/ENDFOR, TRY/CATCH/FINALLY/ENDTRY,
NEW, WITH, PROPERTY, etc.) print in bold black. Line comments //, &&, **,
leading *, NOTE and block comments /* ... */ print dark gray (#404040).
Quoted strings, including doubled quotes, and ordinary identifiers print
in normal black. XML special characters are escaped. A document without any
syntax styling uses the original TEXT path. Explicit .RPT source still uses
RICH verbatim. This is a lexical print highlighter, not a compiler pass;
normal source data is not modified and does not have to parse successfully.

## Host

Stage 214's ctypes print server understands the same RICH data format; no
server protocol or registry migration is required. Start as before:

```powershell
py tools\printserver214.py --queue "office=Microsoft Print to PDF" --archive "./tmp/svr"
```

The existing token must be configured on both sides. Jobs are limited to 1 MiB
of serialized data and 4,000 style transitions/groups (bounded XML complexity).
The 8-color palette is the GUI's current limit; direct RPT host input still
supports arbitrary RGB colors. No physical Windows print or QEMU GUI test was
possible in the build environment. The NASM raster code requires guest testing.

## Tests

`python -m unittest test_stage215 test_stage207.Stage207.test_editor_print`
exercises the graphical document model, formatting undo/redo, RPT roundtrip,
spool API and real dBASE menu/Ctrl+P path with a simulated FAT filesystem.
The host RPT parser and GDI mock tests from Stage 214 are retained.
