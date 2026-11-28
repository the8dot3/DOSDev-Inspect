# DX 0.1: design and plan

Written 2026-11-28 by Claude for Ardenne, who gave free rein on the
details. Every choice here is Claude's call and is listed at the end for
review.

## What it is, and why

DX is a file inspector for DOS. You give it any file and it shows the
bytes: as hexadecimal beside their characters, or as text. For the kinds
of file it knows, it also says what the bytes mean: it lists the fields of
the file's header, colours them in the bytes, and names the field the
cursor is on.

It exists for three reasons:

1. To be useful in DOSDev: "what is in this file?" comes up all the time
   when you write programs that read and write files.
2. To teach what the other programs do not: how files are laid out (a
   header of fields at fixed places), little-endian numbers, reading a
   large file a piece at a time, searching bytes, and a table of structs
   with function pointers as a way to add a format without touching the
   rest.
3. To be the first program written on TK, the DOSDev Toolkit, from the
   start. What is awkward to write here is what TK 0.2 should fix; the
   report says what that was.

## Goals

- Opens a file of any size without loading it whole.
- Never changes a file: it opens files for reading only.
- Each source file is one lesson and stays short (aim: under 300 lines).
- Everything but the screen is plain C, tested on Linux.
- `TOUR.md` walks through the code as a course for someone learning C.

## Not in 0.1

Changing bytes, comparing two files, looking inside archives (a ZIP's or a
package's files are listed by header only as far as the format table
goes), printing, DS starting DX (a later DS can).

## What you see and do

`DX` alone asks for a file with TK's file picker. `DX NAME` opens it.

- **Bytes view (the start):** each row is an offset, 16 bytes in hex in
  two groups of 8, and the same 16 as characters. A cursor sits on one
  byte and is shown in both halves. Arrows, PgUp, PgDn, Home, End (of the
  row), Ctrl+Home and Ctrl+End (of the file) move it; the mouse wheel
  scrolls and a press puts the cursor on a byte.
- **Text view (F4 switches):** the file as lines of text, long lines cut
  at the window's edge, Left and Right moving sideways. Bytes that are not
  text show as dots. The top of each view follows the other's place.
- **Fields (F2 shows and hides):** a panel at the right listing the fields
  of the format DX found: name and value. In the bytes view each field's
  bytes take one of two alternating colours, and the status row names the
  field under the cursor and its value. Enter on a field in the panel puts
  the cursor on its first byte. Tab moves between the bytes and the panel.
- **Status row:** the cursor's offset in hex and decimal, the byte there
  in hex, decimal and as a character, the 16-bit and 32-bit little-endian
  numbers that start there, and the file's size.
- **Go to (F5):** an offset, hex by default (`1A0`), decimal with a
  leading `#` (`#416`), or `+N` and `-N` from the cursor.
- **Find (F7), again (Shift+F7):** text as typed (capitals ignored), or
  bytes written as hex when the entry starts with `$` (`$4D 5A`). The
  search runs forward from the cursor, wraps once, and can be stopped
  with Esc on a large file.
- **File menu:** Open (F3), About the file (what kind DX takes it for and
  why), Exit (Alt+X). **Help:** the manual (F1), About.

### Formats known in 0.1

Each is found from the bytes, not the name.

| Kind | What the fields show |
| --- | --- |
| DOS program (MZ) | The 28-byte header: pages, relocations, header size, memory, SS:SP, CS:IP; and whether a DJGPP stub and COFF header follow, with the COFF header's fields if so |
| BMP picture | File header and info header: size, width, height, bits a pixel, compression, colours |
| PCX picture | Version, encoding, bits, window, planes, bytes a line |
| GIF picture | Version, width, height, colour table flags |
| PNG picture | The signature and the first chunk: width, height, depth, colour type |
| WAV sound | RIFF sizes, format, channels, rate, bits |
| ZIP archive | The first file's header: method, sizes, name |
| gzip (a `.ddev` package is one) | Method, flags, time, and the kept name if there is one |
| tar | The first file's header: name, size, mode, check |
| Text | No fields: lines, the longest line, and whether lines end CR LF or LF, in About the file |

A file of no known kind has no fields; everything else works.

## How it is built

- C99 for DJGPP (`-Wall -O2`), `.C` names compiled with `-x c`, built from
  Linux with the cross compiler and by `BUILD.BAT` in DOS.
- TK's files are copied into `tk/` unchanged, from one named commit of
  DOSDev-Toolkit; `SHARED.md` says which, and a test checks they are
  byte-identical to a list of checksums kept beside them.
- **The file:** `FILE.C` keeps one buffer of 4096 bytes and the offset it
  was read from. `dx_byte(off)` answers from the buffer or reads the piece
  that holds `off`. Views and searches ask for bytes by offset and never
  see the buffer. Sizes and offsets are `long` (to 2 GB less one byte).
- **Formats:** one struct per format: a name, `match` (looks at the
  first bytes, answers yes or no) and `fields` (fills a list of
  `{ offset, length, name, value as text }`). A table lists the formats;
  detection tries each in turn. Adding a format is one file, its name in
  `FORMAT.H` and one line in the table.
- **Numbers from bytes:** `dx_u16`, `dx_u32` (little-endian) and their
  big-endian pair (PNG needs them; tar writes its numbers as octal text),
  built from `dx_byte`, so the
  tour can show endianness with real files.
- **Search:** a plain scan with the pattern compared at each place, text
  compared without capitals. It checks for Esc every 64 KB.
- **Screen:** the program's `draw` paints the window, rows and panel with
  TK's calls; `key` moves the cursor; commands come from TK's menus.

### Files

| File | Lesson |
| --- | --- |
| `tk/` | The toolkit (from DOSDev-Toolkit, unchanged) |
| `DX.H` | The program's shared types and calls |
| `MAIN.C` | A TK program: menus, commands, the key row, the command line |
| `FILE.C` | Reading a large file through a small window |
| `BYTES.C` | Numbers from bytes: little and big end first |
| `HEXVIEW.C` | Laying out rows of bytes; from a cursor to a cell and back |
| `TEXTVIEW.C` | Finding lines in bytes; scrolling both ways |
| `FIND.C` | Searching bytes; parsing what was typed |
| `GOTO.C` | Parsing an offset: hex, decimal, relative |
| `FORMAT.C`, `FORMAT.H` | A table of formats: structs with function pointers |
| `FMTEXE.C`, `FMTPIC.C`, `FMTARC.C`, `FMTMISC.C` | The formats, by family |
| `PANEL.C` | The fields panel, and colouring fields in the bytes |
| `tests/` | Host tests: every rule above on made-up files, and the screens through TK's stand-in |
| `DX.TXT` | The manual |
| `TOUR.md` | The course |

### Package

`make package` makes `dx-0.1.ddev`: a module `dx` that puts `DX.EXE` on
E: so `DX NAME` works in the Workbench, with its manual and source in
Docs, built the way DS's package is (same layout, same checks).

## Plan

Built test-first by one agent, in this order, then reviewed by another.

1. Layout, `tk/` copied in with its checksum test, `Makefile` (DOS build,
   `make test`, `make package`; works with GNU Make 4.2.1 and 4.3),
   `FILE.C` and `BYTES.C` with tests on made-up files (empty, 1 byte,
   exactly one buffer, across a buffer edge, read backwards).
2. `HEXVIEW.C`, `GOTO.C`, the status row and `MAIN.C`: open, move, go to.
   Screen tests through TK's host stand-in.
3. `TEXTVIEW.C` and `FIND.C`.
4. `FORMAT.C`, the format files and `PANEL.C`. Each format is tested on a
   smallest valid file made in the test, and on a cut-short one: a short
   or wrong file must never read outside the file or show a wild value.
5. `DX.TXT`, `README.md`, `CHANGES.md`, `SHARED.md`, `LICENSE` (GPL 2 or
   later), `TESTING.md` for Ardenne, `TOUR.md`, the package, and a report
   that lists what TK made hard.

Then: a run in real DOS at 25 and 50 lines, a review, one fix wave, and
the package added to a real DOSDev.

## Constraints

- GPL version 2 or later. No network, nothing beyond TK and the C
  library. 8.3 names for files DOS sees; CR LF in `.BAT` and `.TXT`.
- The file is opened read-only and closed on every way out.
- A file that shrinks, vanishes or cannot be read while open gives a
  message, not a crash; unreadable bytes show as `??`.
- Wording in the program, the manual and the tour: plain, short
  sentences, no marketing words, every claim true of the code.

## Claude's calls, for Ardenne to review

1. The program: a hex and text viewer that explains headers.
2. The name DX (DOSDev eXamine), `DX.EXE`.
3. Read-only in 0.1: no editing of bytes.
4. The ten formats above, found from the bytes.
5. TK copied into `tk/`, not fetched at build time.
6. The keys: F2 fields, F3 open, F4 text, F5 go to, F7 find.
7. A package you add, not something built into DOSDev.
