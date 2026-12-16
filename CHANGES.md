# What changed in DX

## 0.5.1

2026-12-16. On DL 0.3.1. The Learner reads better.

- A long line of code in a lesson is carried on after a space, four
  columns further in, and no longer cut in the middle of a name.
- A lesson's opening step ends with a list of its steps, each with its
  kind (Idea, Build, Check, Try).
- A name in a sentence is shown in the page's own colours instead of
  as a block, and words in *italics* stand out.

## 0.5.0

2026-12-16. On TK 0.4.3 and DL 0.3.0. The Learner comes to DX.

- Alt+L (Help > The Learner) opens the Learner over DX: the lesson of
  the project DX was started in, a step at a time, or its list, with
  the folder's README and notes and, in DOSDev, every tutorial, guide
  and manual. The same keys as in DE and DS, and the same places.
- DL, the DOSDev Learner, is in `dl/` (DL.C, DLTK.C and their headers),
  unchanged from its own repository, as TK is in `tk/`.

## 0.4.0

2026-12-13. On TK 0.4.3.

- DX knows DOSDev Paint's sprite file (.SPR): its fields are the rows of
  the picture and the palette numbers in them, and its check sum, which
  DX works out again and compares.

## 0.3.3

2026-12-01. On TK 0.4.3.

- Scrolling with the wheel is smooth, in the text view above all: a
  quick turn of several steps draws the screen once, not once a step
  (TK's fix). It was sluggish, most of all from DS's F3 on a text file.

## 0.3.2

2026-12-01. On TK 0.4.2. Fixes from a second round of walk-throughs.

- `DX /SHOW NAME` (DS on a picture): Esc or Enter on the picture ends
  DX, back to DS; Tab goes on to the bytes. The picture's last line says
  so ("Esc Back    Tab The bytes", in the BIOS's 8 x 8 characters),
  below the picture, or over its last rows when it fills the screen's
  height: then any other key hides the words and the next shows them. F9
  in DX is as before: no words, Esc back to the bytes.
- `DX /TEXT NAME` opens the file in the text view; DS's F3 starts DX so
  on a text file.

## 0.3.1

2026-11-30. On TK 0.4.1. Fixes from two walk-throughs of DOSDev 0.21.0.

- `DX /SHOW NAME` shows a picture first (Esc: its bytes). DS starts DX
  so on a `.BMP` or `.PCX`. `DX NAME` typed by hand is as before. DX.CFG
  is read and written beside DX.EXE then too.
- After Exit to DOS (started by DOSDev's menu), the prompt says "This is
  a DOS prompt: type EXIT to go back to DOSDev." (TK 0.4.1).
- DX.TXT says plainly when File has the one Exit: started from DS or
  typed at a prompt.

## 0.3

2026-11-30.

- On TK 0.4 (the commit is in SHARED.md).
- Two ways out: started from DOSDev's menu, File has Exit to DOSDev
  (Alt+X; exit code 100, and DOSDev closes the DOS session, so its menu
  is back) and Exit to DOS (code 0). Started any other way, the one Exit
  (Alt+X), as before.
- File > Open starts in the folder of the file that is open, however DX
  was started (`DX NAME` with a name alone, a path with `/`, from DS):
  DX keeps the file's whole path. With no file open, it starts in the
  folder of the file picked last, else in the folder DOS is in, not at
  the list of drives.
- `DX NAME` takes any name DOS takes, and keeps it whole, with no `.` or
  `..` in it: `A:PIC.BMP` (drive A's own folder), `..\MAIN.EXE`,
  `A:..\X`, `\X\Y`. `DX ""` and a name that ends in `\` are folders:
  DX says it can't open them.
- Started from DS, DX shows the one Exit (TK's `tk_exec` empties
  `DOSDEV_BACK` for the programs it runs).
- In a question, Home and End light the first and the last button; in
  a short list, PgUp and PgDn move a page and the wheel scrolls (TK 0.4).
- `make dos-test` runs DX in real DOS (DOSBox-X) and checks both exits;
  `make release` checks the version and makes `dist/`.

## 0.2.1

2026-11-29.

- On TK 0.3 (abd22ad).
- The screen size at the start: DX's own (in DX.CFG), if the screen can
  show it; else DOSDev's default (DOSDEV_SCREEN); else DOS's own. View >
  Screen size's first entry, DOSDev's setting, forgets DX's own size.
- `DX /CHECK FILE` writes "DX 0.2.1 ok" in FILE, for DOSDev's build.
- A key typed during a long search that finds nothing no longer closes
  the "not in the file" message before it is read.


## 0.2

2026-11-29.

- The picture view (F9): BMP (1, 4, 8, 24, 32 bits, RLE8, bottom-up and
  top-down, the old header) and PCX (8 bits, 24 bits in 3 planes, 16
  colours, 2 colours) in VGA mode 13h, or VESA 640 x 480 and 800 x 600
  through the 64 KB window. The smallest mode that holds the picture,
  else every second (third ...) pixel; arrows to move, + and - to zoom.
  24 and 32 bits through a fixed palette of a 6x6x6 cube and 40 greys.
  The fields panel and About the file say whether F9 shows a picture, or
  why not. GIF is not shown.
- View > Screen size (any size TK can set, up to 132 x 60) in place of
  View > 50 lines, kept in `DX.CFG` beside `DX.EXE`.
- The bytes view has as many bytes a row as fit, in 8s: 24 at 132
  columns, 16 beside the fields panel there.
- On TK 0.2: a long search leaves the keys typed meanwhile waiting; the
  status row and the window's foot are TK's; the fields' colours are
  TK's colours for marking data; TK draws the mouse pointer in every
  size.
- `dx_read`: many bytes at once through FILE.C's one piece.
- After review: F9 on a 640 x 480 24-bit picture takes half the work
  (rows read in the file's order, each piece once; a pointer loop; the
  nearest colour from two small exact tables, inline). 32-bit BMPs with
  the usual bit fields are shown. A text that starts with an empty line
  is no PCX. A 16-colour PCX without colours in its header gets the
  EGA's. A picture is drawn again only when the view changes. Header
  sizes, VESA answers and mode sizes that make no sense are refused.


## 0.1

2026-11-28. The first version, with one round of fixes after review.

- The bytes view: rows of 16 bytes (8 beside the fields panel), a
  cursor, and a status row with the byte and the 16-bit and 32-bit
  numbers at the cursor. Safe up to the largest file a `long` holds.
- The text view (F4). A line ends at a line feed; where 4096 bytes go by
  with none, a line breaks at the next multiple of 4096, so the view is
  as quick on a file with no line feeds as on text.
- Go to (F5): hex, # and decimal, +N and -N, with spaces allowed after
  the sign. Find and Find again (F7, Shift+F7): a wrong or empty entry
  leaves the last pattern for Find again. View > 50 lines.
- The fields panel (F2) and About the file, for ten kinds of file: DOS
  programs (and DJGPP's COFF header), BMP, PCX, GIF, PNG, WAV, ZIP,
  gzip, tar and text. No two fields lie over each other, and no value is
  empty. While the panel has the keys, the status row shows the lit
  field's whole value.
- The manual (F1, `DX.TXT`), the course (`TOUR.md`), the package
  (`dx-0.1.ddev`, with DX.EXE stripped).
- Built on TK, the DOSDev Toolkit, at commit 7ff40a9 (`SHARED.md`).
