# DX 0.2: the builder's report

Written 2026-11-29 by Claude, who built DX 0.2 from `docs/DESIGN-0.2.md`,
part by part, tests first. DX 0.2 is on branch
`claude/charming-turing-ul7ctz`, on TK 0.2 at 4617066.

## What was built

1. **On TK 0.2.** The status row is `tk_status_parts` (DX's own
   part-dropping is gone), the field's name in the bytes window's foot
   is `tk_window_foot`, a long search takes only Esc (`tk_peek`) and the
   other keys wait, and the fields' colours are `TK_A_MARK1` and `2`.
   With TK's new key order, F1, F2, F4, F5, F7 and Alt+X work while the
   panel has the keys (tested). DX never calls the mouse driver: its
   only interrupt calls are the video BIOS's, in `PICDOS.C`.
2. **Screen sizes.** View > Screen size (`tk_pick_size`) replaces View >
   50 lines. The size is kept in `DX.CFG` beside `DX.EXE` (`OPTIONS.C`,
   through TK's `.ini` calls) and set again at the start; a `DX.CFG`
   that can't be written is no error.
3. **Bytes a row from the width.** As many as fit, in groups of 8: 16 at
   80 columns, 24 at 132; beside the 34-column panel, 8 and 16. 32 bytes
   need 143 columns (11 for the offset, 4 a byte, 3 more spaces between
   groups), so 132 columns hold 24, not 32 as the brief guessed.
4. **The picture view (F9).** `PICTURE.C`, `PICBMP.C`, `PICPCX.C` decode
   into a caller's buffer, one byte a pixel, and a palette; `PICVIEW.C`
   chooses the mode and part shown and runs the loop; `PICDOS.C` sets
   the mode, palette and pixels, between `tk_screen_give` and
   `tk_screen_take`.
   - BMP: 1, 4, 8 bits with their palette; 24 and 32 bits through a
     fixed palette (a 6x6x6 cube and 40 greys, nearest colour, no
     dithering; a 32768-entry table makes it a look-up); RLE8;
     bottom-up and top-down; the old 12-byte header.
   - PCX: 8 bits with the palette at the end (greys without one); 24
     bits in 3 planes (the cube); 16 colours in 4 planes of 1 bit or in
     4 bits; 2 colours.
   - Modes: VGA 13h always; VESA 101h (640 x 480) and 103h (800 x 600)
     when the BIOS reports them with 256 colours and a writable window
     at A000h, drawn through that 64 KB window (banked). The smallest
     mode that holds the picture; else the largest and a whole-number
     step down, nearest pixel.
   - Keys: arrows, PgUp, PgDn, Home, End move; + (or =) and - zoom
     between the whole picture and a pixel each; Esc, Enter, Ctrl+C
     return.
   - Up to 4096 a side and 4,194,304 pixels; larger, or a kind not
     shown, gives a message and no mode change. A cut file shows what
     it holds, the rest in the palette's darkest colour.
   - The panel's foot and About the file say whether F9 shows it, or
     why not ("16 bits is not shown", "RLE4 is not shown", ...).
   - `dx_read` (FILE.C): many bytes at once through the same piece, so
     a picture's rows are not a call a byte.
5. **Documents.** DX.TXT (the picture view, sizes), README, CHANGES,
   TESTING (screen sizes, pictures), TOUR.md (four new lessons: options
   in a file; pixels from a file; PCX run lengths; from text mode to
   graphics and back; "The C you will meet" now lists `sscanf`,
   `memcpy`, `malloc`, nested `?:`, `do ... while`, a `union`,
   `outportb`).

## Left out, and why

- **GIF.** Its LZW decoder would be a lesson of its own, more than 150
  clear lines with its tests; DX says "GIF pictures are not shown in DX
  0.2".
- **A linear frame buffer.** Banked access through the window at A000h
  works on every VESA card and is a few lines; mapping the frame buffer
  (`__dpmi_physical_address_mapping`, a selector) is more to get right
  and to explain. Drawing a frame is not where the time goes.
- **Dithering.** Nearest colour only; smooth shading shows bands.
- **BMP 16 bits, RLE4, bit fields; PCX of 2 bits (CGA).** Messages say
  so.

## Files and lines

`MAIN.C` 350, `HEXVIEW.C` 262, `FMTARC.C` 268, `FMTPIC.C` 226,
`PICBMP.C` 218, `FIND.C` 214, `TEXTVIEW.C` 204, `PICPCX.C` 188,
`DX.H` 184, `PICVIEW.C` 172, `PICDOS.C` 163, `FMTMISC.C` 153,
`PANEL.C` 144, `FILE.C` 143, `FORMAT.C` 136, `GOTO.C` 125,
`PICTURE.C` 106, `PICTURE.H` 95, `FMTEXE.C` 76, `BYTES.C` 69,
`FORMAT.H` 69, `OPTIONS.C` 59; `MANUAL.H` (made) 296. The tests: 2289
lines in `tests/*.C`. `MAIN.C` is still over the aim of 300.

## Tests

`make test`: **415 host checks** (0.1 had 322), **272 file checks**
with `TK=` given (262 without), **93 package checks**. New: the four
sizes with and without the panel, every byte of a row from cell and
back at every width, presses on both halves at 132 x 43; `DX.CFG` kept,
read again, and not writable; keys typed during a search; every BMP and
PCX kind on tiny pictures made in the test, every piece of each cut
short, lying headers (absurd sizes, a height of -2147483648, pixels
past the end, 1000 colours, wild RLE runs and jumps), 1000 random
headers under the sanitizers; the mode choice, the frame and the keys;
F9 through `tests/PICHOST.C` (mode, palette, frame, the screen given
and taken back, a mode that fails). `make`, `make test`, `make package`,
`make dist` and `make clean` were run with GNU Make 4.3 and 4.2.1; the
cross build has no warnings; both makes give the same `dx-0.2.ddev`.

## Seen in DOS (DOSBox-X, S3, cycles auto)

Screenshots in the scratchpad, `dx02/final/`:

- 01: an 8-bit BMP, 320 x 200, in mode 13h. 03: an 8-bit PCX.
- 02: a 24-bit BMP, 640 x 480, in mode 101h (cube colours). 04: a
  24-bit PCX of 400 x 300 in the middle of 640 x 480.
- 05: a BMP of 1600 x 1200 in 800 x 600, every second pixel. 06: the
  same after = (a pixel each), Right and Down.
- 07: a BMP cut short: the rows it holds, the rest black.
- 08: back from a picture at 80 x 25, the panel and its foot ("F9 shows
  the picture") as they were. 10: the same in a DOSDEV_PALETTE theme
  (purple background): its colours back. 14: back at 132 x 50.
- 09 and 15: Alt+X (through F10), then `dir`: DOS's own screen, from
  80 x 25 and from 132 x 50.
- 11: F9 on a GIF: "GIF pictures are not shown in DX 0.2." 12: F9 on a
  text: "DX shows BMP and PCX pictures, and this is neither."
- 13: an RLE8 BMP's panel. 16, 17: the bytes view at 132 x 43, 24 bytes
  a row, and 16 beside the panel.

Speed in DOSBox-X at its default cycles: the 24-bit 640 x 480 picture
took between 16 and 30 seconds to appear, the 1600 x 1200 one up to 40,
most of it before the table of nearest colours and `dx_read` were in;
not timed again after them. With `cycles=max` under Xvfb, DOSBox-X ran
slower still. A real PC needs timing.

## Not verified

- A real VGA and a real VESA card (only DOSBox-X's S3): mode 103h's
  window step on other cards, 16-colour PCX and 1-bit BMP on screen.
- The time F9 takes on real hardware, and whether keys typed while a
  large picture is read are kept (DOSBox-X's AUTOTYPE seemed to lose
  them, and does not type +: = was used).
- A crash while a picture is shown (TK's give says DOS's text mode comes
  back); Ctrl+C in the picture view (tested on Linux only).
- The mouse pointer after a picture: TK draws it; the screenshots show
  the text screen back, but the pointer was not moved.

## What TK made hard, and what TK added

- **Giving the screen up for graphics.** TK 0.2 at 6d605cf had no call
  for it; DX had a stop-gap (set the text mode found, then
  `tk_set_size` to make TK take its screen again, and crash handlers of
  its own). TK at 4617066 added `tk_screen_give` and `tk_screen_take`;
  DX uses them and the stop-gap is gone. DX is the first to use them in
  DOS: they worked in every case above.
- Nothing else in 0.2 needed a change to TK.

## Pushes

Every push in this job went through, to
`claude/charming-turing-ul7ctz`.

## Review and fixes

No Critical findings; the reviewer's 800,000 fuzz cases were clean and
the decoders matched ImageMagick. Each finding was checked with the
reviewer's harnesses first (all reproduced), then fixed test first.

| Finding | Fixed by |
| --- | --- |
| 1. Any file starting with 0Ah taken for a PCX | `dx_pic_info` uses the same match functions as FORMAT.C. Test: a text starting with an empty line gives the plain "neither" message, nothing in the panel; seen in DOSBox-X |
| 2. F9 slow (21.6M instructions, 640 x 480 24-bit) | A pointer loop over each row read from the file (`true_colour`, no call or bit-depth test a pixel), memcpy a row in `dx_pic_frame` at scale 1. Reviewer's perf.c under callgrind: **21,641,545 -> 10,627,888 instructions** (2.04x). A test counts the reads and calls of dx_byte and dx_read for a picture |
| 3. The 32K table | Gone: `dx_pic_near` (inline, PICTURE.H) uses two exact tables of 256 written into PICTURE.C, no build. A test compares it with `dx_pic_nearest` for all 16,777,216 colours |
| 4. Rows reread | Stored rows read in file order: **676 -> 226 reads**; counted in a test |
| 5. Header size added unchecked | Sizes over 124 refused first |
| 6. VESA answers trusted | A mode is used only with 0 < step <= window <= 64 KB, a width, a height and bytes a row of at least the width; else 13h. `dx_pic_choose` returns -1 for no mode or one of no size (tested), and F9 says so |
| 7. The host's failure path | `PICHOST.C` gives, fails, takes, as PICDOS.C does; a test checks TK's screen is not left given |
| 8. Redraw after every key | `dx_pic_key` answers 0 (stop), 1 (changed), 2 (unchanged); drawn only on 1 (tested: Right at the edge and x draw nothing) |
| 9. 32-bit bit fields | Shown with masks 00FF0000, 0000FF00, 000000FF (what ImageMagick writes: a 124-byte header, compression 3); other masks keep the message. 16-bit: not, as no 16-bit BMP is shown yet |
| 10. Small things | FILE.C's comments in order; TESTING.md says "the darkest colour" (black for 24 and 32 bits: colour 0 of the fixed palette is black, tested); EGA colours for a 16-colour PCX with none in its header; RLE8 with a negative height refused with a message; the signed/unsigned compare in PICPCX.C |

Seen in DOSBox-X (default cycles) after the fixes: F9 on the 640 x 480
24-bit BMP shows it about 6 seconds after F9 (16 to 30 before); a text
starting with an empty line gives the plain message (screenshots in the
scratchpad, `dx02/fix/`).

Noted, not changed: for 1-bit PCX files, DX takes a set bit as colour 1
of the header (white in ImageMagick's files); ImageMagick reads its own
1-bit PCX files the other way round. DX follows the header.

Tests now: 426 host checks, 272 file checks (with `TK=`), 93 package
checks.
