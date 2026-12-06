# Stage 167 - dialog decoration and button capture

Base: Stage 166 source archive. The reported `HELLO FROM USER3` text matches
`wm_body` (`HELLO FROM USER32!`) in the legacy compositor. `comp_decor`
previously skipped only handle 3, not application handles 4..12. The alias
confirmation painter did not clear the client. This is a confirmed unwanted
paint path; it is not evidence that virtual addresses or application data
were overwritten. Stage 167 keeps the old demo label on slots 1/2 and skips
it on every handle >=3. The file-dialog alias clears the complete client
before painting its contents (including when confirming overwrite).

The shared normal graphical push-button painter `ed_button158` uses the
physical window handle and local rectangle to select raised/sunken edges.
The caption is centered and moves one pixel down/right in the pressed state.
The application owner (which can differ from a file-dialog window handle),
action, mode, rectangle and capture state are stored in the idle-context WM.
`btn_arm167` does not invoke an application operation. `btn_event167` runs
before normal mouse dispatch and consumes the entire gesture, validates the
live visible window, focus, topmost hit, viewport and rectangle, and runs an
operation once on a valid release. Leaving the rectangle permanently cancels
that gesture; re-entry while held does not rearm it. Focus transitions,
window destruction and keyboard down events also cancel pending operations.
The latter prevents a keyboard-induced dialog/mode change from invoking an
obsolete action. Dirty painting invalidates the affected window surface;
focus changes force a full recomposition. No new allocations are used.

Normal GUI coverage: modeless Open/Save (Prev/Next/Open/Save/Cancel),
overwrite and Save-changes confirmations including in-parent fallback,
network settings OK/Cancel/Help, help Previous/Next. WINDOW 2's original OK
button and the incompatible-app MessageBox retain their own capture and now
match cancellation/pressed-state behavior. Caption, taskbar, Start,
scrollbar and switcher navigation are separate specialized controls, not
these client push-buttons. Legacy recovery UI and text-mode dBASE UI are
not converted to the new shared capture implementation.

Selected ComboBox field and selected popup row now use RGB565 0x0010 (navy)
background and 0xffff (white) text for WINDOW 2 and the Open/Save drive
selector. Other rows remain black on white; no fake network drives added.

Tests: `python -m unittest -v test_desktop167` executes real selected x86
instructions through the host bridge (mocked PE callbacks). Covers the
legacy label branch and confirmation clear, actual dialog hit routing,
press/leave/re-entry/release, focus cancellation, exact callback counts,
settings buttons, save/confirmation routing and selected ComboBox pixels.
Full NASM / ISO / QEMU boot is not tested here.
