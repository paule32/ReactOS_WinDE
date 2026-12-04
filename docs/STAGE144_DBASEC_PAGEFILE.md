# Stage 144: DBASEC, F2, menu alignment, private heap paging

Base: complete Stage 143 source archive. Build stage remains 30.

## DBASEC.EXE

GUI ABI 6 introduces GUI_SOURCE, GUI_SOURCE_APPEND, GUI_RUN and GUI_DBASEC.
The shell selects the last focused EDIT process, requests a snapshot in 8192-byte
chunks, starts an independent Ring-3 DBASEC process, and sends the source. It
never uses or overwrites the clipboard and does not require saving the document.
F2 and Run -> Run start this action. Ctrl+N or File -> New -> Program still opens
an editor. Menus compute their shortcut columns from the longest caption + two
cells, and their submenu positions follow the calculated widths.

First supported declaration grammar (case insensitive):

    CLASS form1 OF FORM ENDCLASS
    CLASS form2 OF form1 ENDCLASS
    CLASS object1 OF TObject ENDCLASS

FORM and TWindow resolve to the TVISION window base. Previously declared classes
can be inherited. FORM descendants are instantiated automatically after a successful
parse; TObject descendants are nonvisual. Identifiers are ASCII (63 bytes max),
64 classes per run. Comments //, &&, ** and nonnested /* ... */ are recognized;
line numbers support CRLF, LF and CR. Syntax errors identify the source line.
No class members, methods, constructors, arbitrary instructions, event handlers,
property expressions or forward base declarations are implemented yet. This is a
first declaration interpreter, not a complete dBASE language implementation.

TWindowInit/Move/Draw/Contains/Put/ChildBounds are exported from TVISION.DLL.
Client bounds are checked and painting clipped. Existing button/checkbox/scrollbar
primitives remain. Parser-level component declaration and complete list/combo/edit
control classes are not implemented. Each DBASEC instance owns its form surfaces
and green movable six-row log; windows are composed in the same GUI process.
F2 adjusts editor geometry if necessary to leave room for the log immediately below.

## Experimental paging

BACK UP dbase-dos.img before experimenting. Paging is opt-in in each boot:

    MEM /SWAP     enable (create or recognize C:\PAGEFILE.SYS)
    MEM /S        capacity, occupied slots, page-in/out and I/O-error counters
    MEM /SWAPOFF  disable only when no pages remain swapped out

4096 data slots of 4096 bytes = 16 MiB, plus a 4096-byte identification header.
Creation requires an additional 4 MiB free on C:. The file is hidden/system/read-only;
ordinary userland root-file read/write/rename/delete/attribute modifications are
blocked, as is formatting while active. Preexisting unrecognized files are not
replaced. The cluster chain is validated and cached for direct sector I/O; no FAT
allocation takes place during a page fault. Header and chain hash are identification,
not security authentication. The slot bitmap is volatile; no restoration across boots.
The reserved file remains after disable/reboot. Old data is not securely erased or
encrypted; host/offline disk access can expose it. Do not mount/edit the guest disk
simultaneously from the host.

Only writable private heap PTEs in UL_VM_LOW..UL_VM_HIGH are evicted. Ownership and
allocation-boundary bits survive eviction, and disk slots are reclaimed on free/exit.
One slot is reserved for page-in exchange. An allocation can evict on low memory
or raw allocation failure. Disk writes complete before mappings are invalidated.
User-copy paths page in one page at a time; the new ring-3 not-present fault handler
switches to the kernel page directory, invokes a supervisor callback, and retries the
faulted instruction only on success. Other faults keep existing abort behavior.
Code, shared DLLs, page tables, stacks and kernel memory are not swappable. No
preemptive paging worker, configurable swap size, full Windows VM semantics, or
pagefile encryption. Synchronous I/O can pause the cooperative UI. Paging remains
experimental until full boot and actual CPU page-fault tests are performed.

## Validation

- test_stage144: real C parser, TVISION, shell and EDIT entry with mock GUI transport;
  valid and invalid >20 KB unsaved source, clipboard unchanged, inheritance, FORM
  windows, syntax line, modeless focus; real FAT driver and simulated physical pages
  test creation/reopen, unknown-file preservation, two independent address spaces,
  page-out/page-in, read/write failures, allocation rollback and freeing all slots.
- test_editor143 (3), test_memory142, test_search140, test_desktop141 passed; legacy
  search test now uses Ctrl+N and dynamic submenu coordinate instead of old F2/width.
- normal PE32 build, native Clang/LLD (72912 bytes, BSS 120336), ring-3 supervisor
  Clang/LLD (89803 bytes at 0x111300) succeeded. Individual pack() calls for DBASEC,
  TVISION and MEM succeeded. Full packed build did not complete in available time.
- NASM, QEMU, xorriso unavailable; no assembled/booted ISO, no real hardware page fault
  or visual guest test. Host tests do not establish guest runtime correctness.
