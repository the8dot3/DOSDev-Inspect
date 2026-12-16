# DX, the DOSDev file inspector

This is DX 0.5.1. DX is a file inspector for DOS. It shows the bytes of
any file: in hex beside their characters, or as lines of text. For eleven
kinds of file it also lists the fields of the file's header, colours
them in the bytes, and names the field the cursor is on. It shows BMP
and PCX pictures in a graphics mode. It opens files for reading only,
and never changes them.

DX is the first program written on TK, the DOSDev Toolkit, from the
start. It is also a course in C: `TOUR.md` takes its files one at a
time, in the order that makes each one easy to read.

## What it does

- Opens a file of any size up to 2 GB less one byte, reading 4096 bytes
  at a time. `DX NAME` opens NAME; `DX` alone shows TK's file picker.
- The bytes view: rows of an offset, the bytes in hex and the same bytes
  as characters: as many a row as fit, in 8s (16 at 80 columns, 24 at
  132). The status row says the byte at the cursor in hex and
  decimal, and the 16-bit and 32-bit numbers that start there.
- The text view (F4): the file as lines, scrolled up, down and sideways.
- The fields panel (F2): the header's fields, for DOS programs (with a
  DJGPP program's COFF header), Paint sprites, BMP, PCX, GIF and PNG pictures, WAV
  sounds, ZIP, gzip and tar archives. Text has no fields; About the file
  counts its lines.
- Go to (F5) an offset in hex, in decimal, or a step from the cursor.
- Find (F7) text, with capitals ignored, or bytes in hex.
- The picture view (F9): BMP and PCX pictures, in VGA mode 13h or the
  VESA modes of 640 x 480 and 800 x 600, made smaller by whole numbers
  when they don't fit, with scrolling and zoom.
- View > Screen size: any text size TK can set, up to 132 x 60, kept in
  `DX.CFG` beside `DX.EXE`.

`DX.TXT` is the manual. It is also inside DX: press F1.

## The files

| File | What it holds, and the lesson in `TOUR.md` |
| --- | --- |
| `DX.H` | The types and calls DX's files share |
| `FILE.C` | Reading a large file through a small window |
| `BYTES.C` | Numbers from bytes: little end and big end first |
| `HEXVIEW.C` | Laying out rows of bytes; from a cursor to a cell and back |
| `GOTO.C` | Parsing an offset: hex, decimal, relative |
| `TEXTVIEW.C` | Finding lines in bytes; scrolling both ways |
| `FIND.C` | Searching bytes; parsing what was typed |
| `FORMAT.H`, `FORMAT.C` | A table of formats: structs with function pointers |
| `FMTEXE.C`, `FMTPIC.C`, `FMTARC.C`, `FMTMISC.C` | The formats, by family |
| `PANEL.C` | The fields panel, colouring fields in the bytes, About the file |
| `OPTIONS.C` | Options in a file: `DX.CFG` |
| `PICTURE.H`, `PICTURE.C` | Pictures: which kind, DX's fixed palette |
| `PICBMP.C` | Pixels from a file: palettes, rows stored bottom-up, padding to 4 bytes |
| `PICPCX.C` | PCX run-length decoding |
| `PICVIEW.C`, `PICDOS.C` | From text mode to graphics and back |
| `MAIN.C` | A TK program: menus, commands, the key row, the command line |
| `MANUAL.H` | `DX.TXT` as C strings, made by `make` |
| `tk/` | TK's files, copied in unchanged (`SHARED.md`) |
| `dl/` | DL, the DOSDev Learner: the Learner (Alt+L). Copied in unchanged (`SHARED.md`) |
| `tests/` | The host tests, and the checks of the files and the package |
| `FILES.RSP` | The list of source files, for GCC in `BUILD.BAT` and for the Makefile |

## Building and testing

On Linux, with DJGPP's cross compiler (`i586-pc-msdosdjgpp-gcc`) on the
`PATH`:

```
make              # build/DX.EXE
make test         # the host tests, and the checks of the files
make package      # build/dx-0.5.1.ddev, the package for DOSDev
make dist         # the package into dist/, with SHA256SUMS and ABOUT.md
make dos-test     # DX.EXE in real DOS, in DOSBox-X: menus, sizes, a
                  # dialog, both exits (tests/dos/dostest.sh; it needs
                  # DOSBOX_X and CWSDPMI set, its first lines say what
                  # else; without them it says nothing was tested)
make release      # the version checked, the tests, dist/, and the git
                  # commands to commit and tag it (tools/release.sh)
make clean        # removes build/
```

The Makefile works with GNU Make 4.2.1 and 4.3. `make test` needs `gcc`:
it builds DX's files and TK's with TK's stand-in screen
(`tk/host/TKHOST.C`) and the address and undefined-behaviour sanitizers,
then runs them on scripted keys. `PICDOS.C`, the only file of DX's that
knows the PC's video, is left out there: `tests/PICHOST.C` stands in for
it. `TESTING.md` lists what to check by
hand in DOS.

`make test` also checks `tk/` against its checksum file, `tk/TK.SHA`
(`tests/files.sh`). That finds a file in `tk/` changed by mistake; it
can't find one changed together with its line in `TK.SHA`, since both
are in this repository, and it says so. `make test
TK=/path/to/dosdev-toolkit` compares each file in `tk/` with TK's own at
the commit `SHARED.md` names, and fails when that commit is not there:
only this proves `tk/` is TK's.

In DOS, with DJGPP (in the DOSDev Workbench), from this folder:

```
BUILD
```

`BUILD.BAT` makes `BUILD\DX.EXE` with the same options as the Makefile.
It gives GCC the file names in `FILES.RSP` (`@FILES.RSP`), because a DOS
command line holds at most 126 characters. The names are written out,
not as `*.C`, so the build works when long file names are on.

## The package

`make package` makes `build/dx-0.5.1.ddev`, laid out as DS's package is: a
module `dx` that puts `DX.EXE` in `E:\BIN`, the manual and licence in
Docs, and the source in Docs > sources. `tests/package.sh` checks it.
`dist/` holds a built copy; in DOSDev, add it with Modules > Add a
package, then type `DX NAME` in the Workbench.

## Licence

DX is free software under the GNU General Public License, version 2 or
(at your option) any later version. See `LICENSE`. TK, in `tk/`, is
under the same licence.
