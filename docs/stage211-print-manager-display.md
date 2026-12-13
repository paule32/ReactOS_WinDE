# Stage 211 - dBASE Print Manager and VGA text display

The Print Manager moved from the main `=` menu to `= -> Network`, directly
below FTP Settings. The settings window can be dragged by its caption; its
left edge is clamped at column 78 so that two columns always remain visible
when dragged to the right. Save commits the existing printing registry hive
and keeps the dialog open; Cancel discards unsaved edits and closes it.
Jobs shows completed local spool files (TXT/PRN, not temporary files), ordered
by descending numeric filename ID, with paging and Refresh. Back returns to
settings without discarding changes. This is the local retained spool list,
not the Windows host's live queue; IDs can be reused. Up to 4096 jobs are
listed from a scan of up to 8192 entries. Help opens the cyan dBASE help
viewer. Tab/Enter, F10 Save, Escape Cancel, F2 Jobs and F1 Help are supported.
The host bridge and registry file format are unchanged.

`= -> Display Settings` (above DOS-Prompt) selects 80 x 25 or 80 x 50.
80 x 50 is a normal VGA 400-scanline text geometry with 8-scanline glyphs;
120 x 50 is not a standard VGA BIOS text mode. The protected-mode VGA
implementation derives the shorter glyphs by OR-ing pairs of scanlines from
the existing 16-line font and saves/restores the original font banks and CRTC
registers. Unsupported geometry is rejected. No BIOS interrupt is needed.
The default at boot is still 80 x 25; display selection is session-only.
The shell compositor, editor, DOS Prompt and Print Manager use 50 rows in
high mode; other legacy child windows continue using the 25-row internal
surface. Existing editor content is retained across mode changes. The GUI
wire ABI has changed to version 7: rebuild the complete kernel and PE suite,
not just individual applications.

Host tests: `python -m unittest test_stage211 test_desktop141 test_search140
 test_stage209.Stage209.test_both_managers test_stage207.Stage207.test_editor_print`
(on one command line). The VGA mock covers 64 font-bank combinations, readback
failure and restoration. Real VGA/QEMU and complete ISO boot have not been
verified in this environment. No Windows host printer changes are required.
