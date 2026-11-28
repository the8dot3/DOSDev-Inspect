# DX 0.1: the builder's report

## What was built

DX 0.1 on TK. `DX NAME` opens a file and `DX` alone shows the picker,
hidden files included. Files are opened "rb" and closed on every way out.
FILE.C keeps one 4096-byte piece, aligned to multiples of 4096, and turns
C's own buffer off so a file cut short while open shows ?? instead of old
bytes. The rest: the bytes view, the status row, the text view (F4), Go
to (F5), Find (F7 and Shift+F7, Esc checked every 64 KB), a table of ten
formats as structs with function pointers, the fields panel (F2) with two
colours by turns, About the file, the manual (DX.TXT, inside DX on F1),
README, CHANGES, SHARED, LICENSE, TESTING, TOUR (one lesson per file,
with exercises), DX.LSM and project.ini. `make package` builds
dx-0.1.ddev the way DS's Makefile does, and dist/ holds it with
SHA256SUMS and ABOUT.md. BUILD.BAT passes @FILES.RSP; its longest line is
53 characters. tk/ was copied from TK at a467003, then refreshed from
7ff40a9.

## Tests

- 289 host checks: files that are empty, 1 byte, exactly one buffer,
  across the buffer edge, read backwards, and shrinking while open; go-to
  overflow; long lines; search across the buffer edge and stopping it;
  each format on its smallest valid file, on every shorter piece of it,
  and on lying headers (absurd BMP sizes, a ZIP name length longer than
  the file, a tar size with junk and one of 8 GB, a 4 GB WAV chunk, a GIF
  table past the end, an unterminated gzip name, a backwards PCX window);
  DX itself on scripted keys at 80x25 and 80x50, with and without the
  panel, checking every frame is whole.
- 207 file checks with TK= given (197 without) and 83 package checks.

## Different from the design

- The file size is in the window title, because the status row is full.
- The field under the cursor is named in the bytes window's bottom edge
  and lit in the panel. The field colours show only while the panel is
  shown.
- The panel is 34 columns wide, so the bytes beside it show 8 to a row.
- View > 50 lines was added.
- The Go to and Find dialogs live in GOTO.C and FIND.C, and About the
  file in PANEL.C. MAIN.C is 334 lines, over the aim of 300.
- Lines over 4096 bytes show as several lines in the text view.
- Two facts in DESIGN.md were corrected: adding a format also needs a
  line in FORMAT.H, and tar stores numbers as octal text.

## Left out

Editing, comparing, listing the files inside archives, printing, starting
DX from DS, a FreeDOS ZIP, line numbers in the text view (they would mean
reading the whole file), and tar's base-256 numbers (shown as "not a
number").

## What TK made hard

Fixed in TK at 7ff40a9:

- The picker could not show hidden files.
- tk_message's limits were not written in TK.H.
- There was no atexit, so exit() without tk_done left the screen changed.

Still there, for TK 0.2:

- No way to look at a key without taking it, so keys pressed during a
  search are lost.
- The status row has only a left and a right part; DX drops whole parts
  itself when they do not fit.
- A window has a title only in its top edge; DX writes over the bottom
  frame.
- The program's key function sees keys before the menu items' keys, so a
  part that answers 1 for every key turns off F2 and Alt+X.
- List labels come back as one string, so DX formats each row into a
  static buffer.
- There are no colour roles for marking data, so DX borrows the syntax
  roles for numbers and strings.
- The test stand-in's t_reset does not put t_rows back to 25.

## Needs a real DOS run

The steps are in TESTING.md: colours in each theme, 50 lines and the
screen given back afterwards, the key codes for Ctrl+Home, Ctrl+End and
Shift+F7, the mouse wheel, BUILD.BAT with long file names on, the
stripped DX.EXE with CWSDPMI, and speed on a real disk.
