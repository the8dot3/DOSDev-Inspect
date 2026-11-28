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
- Where 4096 bytes go by with no line feed, the text view breaks a line
  at the next multiple of 4096 (after the review: see below).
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

## Review and fixes

DX.EXE was run in real DOS: the bytes view, the panel on an EXE, a BMP
and a .ddev, the text view, Find, Go to, the picker, the menus and a
clean exit all worked. The review's probes reproduced every finding
below before it was fixed. Each fix has a test that failed first.

| Finding | What was wrong | Fixed by |
| --- | --- | --- |
| 1.1 | A wrong or empty Find entry spoiled the pattern Find again uses | `ask_pattern` parses into a pattern of its own, copied only when right; the message names the kept text. Tests: after a wrong entry, an empty one, and Esc |
| 1.2 | The text view scanned back to the start of a line for each screen: 183,331 reads a frame on 16 MB with no LF | A line also starts at a multiple of 4096 with no LF in the 4096 bytes before (`is_start`), so no step looks more than 12 KB back; the last top is kept per height. Test: 8 MB of zeros, reads counted |
| 1.3 | An .EXE whose DOS part ends inside the header gave COFF fields over the header's | COFF only when the DOS part ends at 28 or more; `dx_add` also leaves out a field that starts before the last one ends, so the comment in `FORMAT.C` is true |
| 1.4 | Sums that could overflow a 32-bit `long` near 2 GB | Each written as a comparison with a subtraction: `dx_find_place`, `off - buf_start`, `add_within` and the draw loop in `HEXVIEW.C`, the WAV pad byte, and the status row asks `dx_has` before `dx_u32`. Tests on a pretend file of LONG_MAX bytes (`dx_pretend`, test build only), under the sanitizers |
| 1.5 | "+ 10" in Go to was refused | Spaces are skipped after the sign and after # |
| 1.6 | Raw or empty bytes as values (GIF version, PNG chunk type, ZIP and gzip names, MZ signature) | `dx_add_text`, which shows dots for raw bytes and "(empty)" |
| 1.7 | Long values cut in the panel | While the panel has the keys, the status row shows the lit field's name, whole value and place. Shorter wordings ("2 x 16 bytes", "320x200 at 0,0", "16 x 3 bytes", "0 (all)"); a COFF time of 0 is "0 (not given)"; every field name is at most 12 characters (tested) |
| 1.8 | Is the package's DX.EXE the stripped one? | It is: `package.sh` now checks its COFF header counts 0 symbols and it is smaller than the build's. DS's ABOUT.md gives no size, so DX's gives none |

Also from the review:

- `tests/TFORMAT.C` has a fuzz loop: 2000 random headers from a fixed
  seed, 200 of each kind, each found as whatever kind it looks like, and
  every kind's fields run on every one; all must be sane (inside the
  file, in order, no overlaps, names of 12 or fewer, values printable
  and not empty). The review's own fuzz, 20000 files, finds nothing now.
- A real test of Find's wrap arithmetic, at the largest offsets; the
  wheel test in `TTEXT.C` checks one value.
- `DX.TXT` and the text kind's reason name form feed. `TOUR.md`
  explains `tk_fopen`, words byte 37's row and place plainly, has a new
  exercise in lesson 1, and section 0 adds `?:`, `sizeof`, `snprintf`,
  `enum`, C strings and `const char *`, each with a line of DX's code.
  Lessons 2, 4, 6 and 7 show the new code.
- Readability: the text check has its own `TEXT_CHECK`; the wheel over
  the panel no longer passes `&hex.cursor` as a throwaway; `dx_find`
  has no `count` (it was always `i + 1`); `HEXVIEW.C`'s local `h` is
  `hc`.

Tests now: 322 host checks, 211 file checks (221 with TK= given), 85
package checks. `MAIN.C` is 337 lines, still over the aim of 300.
