# A tour of DX: the course

DX is small enough to read in a few evenings, and it was written to be
read. This tour takes its files one at a time, in an order where each
one needs only what came before. Each lesson says what problem the file
solves, how, and why that way; shows the code that does it; and ends
with exercises that change DX.

It is written for someone who is learning C. Section 0 lists the parts
of C that DX uses, and says in which lesson each is first met. Read it
first, or come back to it when a line puzzles you.

Functions are named, not given by line number: open the file beside the
tour and search for the name. The code shown here is
copied from the files; `make test` checks that every line of it is still
in them (`tests/files.sh`).

Contents

0. [The C you will meet](#0-the-c-you-will-meet)
1. [DX.H: what the files share](#1-dxh-what-the-files-share)
2. [FILE.C: a large file through a small window](#2-filec-a-large-file-through-a-small-window)
3. [BYTES.C: numbers from bytes](#3-bytesc-numbers-from-bytes)
4. [HEXVIEW.C: rows of bytes, and a cursor](#4-hexviewc-rows-of-bytes-and-a-cursor)
5. [GOTO.C: from text to a number](#5-gotoc-from-text-to-a-number)
6. [TEXTVIEW.C: finding lines in bytes](#6-textviewc-finding-lines-in-bytes)
7. [FIND.C: searching](#7-findc-searching)
8. [FORMAT.H and FORMAT.C: a table of formats](#8-formath-and-formatc-a-table-of-formats)
9. [FMTEXE.C: a DOS program](#9-fmtexec-a-dos-program)
10. [FMTPIC.C: pictures](#10-fmtpicc-pictures)
11. [FMTARC.C: archives, and headers that lie](#11-fmtarcc-archives-and-headers-that-lie)
12. [FMTMISC.C: chunks, and text](#12-fmtmiscc-chunks-and-text)
13. [PANEL.C: the fields panel](#13-panelc-the-fields-panel)
14. [MAIN.C: a TK program](#14-mainc-a-tk-program)
15. [OPTIONS.C: options in a file](#15-optionsc-options-in-a-file)
16. [PICBMP.C: pixels from a file](#16-picbmpc-pixels-from-a-file)
17. [PICPCX.C: run-length decoding](#17-picpcxc-run-length-decoding)
18. [PICVIEW.C and PICDOS.C: from text mode to graphics and back](#18-picviewc-and-picdosc-from-text-mode-to-graphics-and-back)
19. [The tests, and how to add one](#19-the-tests-and-how-to-add-one)

How the files fit together: `MAIN.C` gives TK its menus and its three
functions, draw, command and key. Draw asks `HEXVIEW.C` or `TEXTVIEW.C`
to draw the file, and `PANEL.C` to draw the fields. Those ask `FILE.C`
for bytes, by offset, and `BYTES.C` for numbers made of bytes. When a
file is opened, `FORMAT.C` tries each kind in its table (the `FMT*.C`
files) to find its fields. Nothing but `FILE.C` touches the file.


## 0. The C you will meet

Each piece of C below appears in DX, and the lesson named is where it is
first met.

| C | What it is | First met |
| --- | --- | --- |
| `#include`, `#ifndef` guards | paste a header in; read it only once | 1, `DX.H` |
| `#define` | a name for a number, put in before compiling | 1, `DX_BUF` |
| prototypes | a function's name and types, so other files can call it | 1 |
| `typedef struct` | several values as one, with a name | 1, `DX_Hex` |
| `static` at the top of a file | a variable or function only that file can see | 2, `FILE.C` |
| `static` inside a function | a variable made once, and kept between calls | 5, `dx_goto_ask` |
| `FILE *`, `tk_fopen` (C's `fopen`, through TK), `fseek`, `ftell`, `fread`, `fclose` | C's files | 2 |
| `long` and `int` | how big each is on DOS, and why offsets are `long` | 2 |
| `%` and `/` on integers | remainder, and division that cuts | 2, 4 |
| `unsigned`, `<<`, `>>`, `|`, `&` | bits: shifting and joining them | 3 |
| two's complement | how a negative number is kept | 3, `dx_s32` |
| pointers, `->` | where a variable is; a struct's field through a pointer | 4, `DX_Hex *v` |
| `switch` | pick a branch by a value | 4, `dx_hex_key` |
| a pointer to a pointer | a function that moves its caller's pointer | 5, `number` |
| a function pointer as a parameter | pass a function to be called later | 4, `colour`; 7, `stop` |
| a table of structs with function pointers | a list of kinds, each with its own code | 8 |
| `...` and `va_list` | a function that takes any number of values | 8, `dx_add` |
| `extern` | "this is defined in another file" | 8, `FORMAT.H` |
| `argc`, `argv` | the command line | 14 |
| `sscanf` | read numbers out of a text | 15 |
| `memcpy` | copy bytes from one place in memory to another | 2, `dx_read` |
| `malloc`, `free` | memory of a size known only when the program runs | 16 |
| a nested `?:` | a choice of three | 16, `pixel` |
| a struct that holds a buffer | state kept between calls of a reader | 17, `Runs` |
| `do ... while` | a loop that runs at least once | 18, `dx_picture` |
| a `union` (`__dpmi_regs`) | one place in memory, seen as words or as bytes | 18 |
| `outportb` | a byte to one of the PC's ports | 18 |

Six more are everywhere, so here is each with a line of DX's code:

- **`?:`** chooses one of two values: `return v < 0 ? 0UL : (unsigned long)v;`
  (`BYTES.C`, `b`) gives 0 when v is below 0, else v.
- **`sizeof`** is the size in bytes of a variable or type, worked out by
  the compiler: `snprintf(name, sizeof name, "%s", path);` (`FILE.C`)
  passes the size of the array `name`, so the copy can't run past it.
- **`snprintf`** writes as `printf` does, but into an array, and never
  more than the size it is given; DX uses it for every text it makes.
- **`enum`** gives names to numbers: `enum { CMD_OPEN = 1, CMD_ABOUT_FILE,
  CMD_EXIT, ...` (`MAIN.C`) makes CMD_OPEN 1, CMD_ABOUT_FILE 2, and so
  on.
- **A C string** is characters ending with a 0 byte. `for (; *s; s++, off++)`
  (`FORMAT.C`, `dx_is`) goes on while the character at `s` is not that 0.
- **`const char *`** points at characters that may be read but not
  changed: `const char *dx_name(void);` (`DX.H`) lets other files read
  the file's name, not change it.

Some of these deserve a word before you start.

**`long` and `int` on DOS.** C promises only that an `int` has at least
16 bits and a `long` at least 32. In DJGPP, the compiler DX is built
with, both have 32 bits. In a 16-bit DOS compiler such as Turbo C, an
`int` has 16 bits and holds no more than 32767. On Linux, where the
tests run, a `long` has 64 bits. DX keeps every offset and size in a
`long`, so they hold up to 2147483647 (2 GB less one byte) everywhere,
and `GOTO.C` refuses anything above `DX_MAX_OFF`, 7FFFFFFF in hex, so
DOS and Linux give the same answers.

**Unsigned numbers.** An `unsigned long` has no sign: its 32 bits count
from 0 to 4294967295. Bytes from a file are best turned into unsigned
numbers before they are shifted, as lesson 3 shows.

**What C does not allow.** A signed number that grows past its largest
(overflow), a shift into the sign bit, reading outside an array: C does
not say what happens then, and a program that does one may work today
and fail tomorrow. DX checks before each of these, and the tests are
built with GCC's sanitizers, which stop the test at the first one.


## 1. DX.H: what the files share

**The problem.** Each `.C` file is compiled on its own. When `MAIN.C`
calls `dx_open`, which is in `FILE.C`, the compiler must know what
`dx_open` takes and gives back.

**The answer.** A header. `DX.H` holds, for each file, the types it
shares and a prototype for each function others may call:

```c
int  dx_open(const char *path);        /* 0, or -1 (the file open before stays open) */
```

The comment beside each one says what it does and how it fails: it is
the file's promise. Every file that uses `FILE.C` includes `DX.H`, and
so does `FILE.C` itself, so the compiler checks the promise against the
code.

The header is wrapped in a guard, so including it twice does no harm:

```c
#ifndef DX_H
#define DX_H
```

`#define DX_BUF 4096` gives the buffer's size a name. The compiler puts
4096 wherever `DX_BUF` is written, before it compiles anything; a name
says what the number is for, and changing it is one line.

**A struct.** The bytes view keeps four numbers about itself, and the
place on the screen it was given:

```c
typedef struct {
    long cursor;                       /* the offset of the byte with the cursor */
    long top;                          /* the offset of the top row: a multiple of per_row */
    int per_row;                       /* 8, 16, 24 ...: what fits the area's width */
    int r, c, h, w;                    /* the area: rows r to r + h - 1, columns c to c + w - 1 */
} DX_Hex;
```

`DX_Hex hex;` in `MAIN.C` makes one; `hex.cursor` is one of its fields.

**Exercises.**

1. Find every function in `DX.H` that can fail. How does each one say
   so: -1, NULL, or something else?
2. `DX.H` does not include `TK.H`, and none of its prototypes needs a
   type of TK's: `dx_hex_key` takes a key as a plain `int`. Every file
   that includes `DX.H` includes `TK.H` before it. Which of DX's files
   could include `DX.H` alone, and why?


## 2. FILE.C: a large file through a small window

**The problem.** A file can be far bigger than the memory DX wants to
use. DX must show any byte of it, quickly, without loading it all.

**The idea.** Keep one piece of 4096 bytes in memory, and remember
where in the file it starts. Asked for a byte, answer from the piece if
the byte is in it; otherwise read the piece that holds it first.

**Static variables.** The state is kept in variables at the top of the
file, marked `static`:

```c
static FILE *file;                     /* the open file, or NULL */
static long buf_start = -1;            /* where that piece starts in the file; -1: none read yet */
```

At the top of a file, `static` means only this file can see them. No
other file can change `buf_start` behind `FILE.C`'s back; they all go
through `dx_byte`. That is why the rest of DX "never sees the buffer".

**Opening.** `dx_open` opens the new file before it closes the old one,
so a name typed wrong leaves you the file you had. The mode is `"rb"`:
`r` to read only, `b` for bytes, so that DOS's C library does not turn
CR LF into LF, nor stop at a Ctrl+Z. The file is opened with
`tk_fopen(path, "rb")`, TK's way to call C's `fopen`. On DOS it is
`fopen` itself. In the Linux tests, TK's stand-in (`tk/host/TKHOST.C`)
turns a DOS path such as `D:\PROG.EXE` into a path in the tests' own
folder first, so the same `FILE.C` opens the files the tests made.
`tests/files.sh` checks that every `fopen` in DX's files (`tk_fopen`
too) says `"rb"`. Every way out of `dx_open` closes
what it opened:

```c
    n = size_of(f);
    if (n < 0) {
        fclose(f);                     /* every way out closes what it opened */
        return -1;
    }
```

`size_of` finds the size the way C allows: go to the end with
`fseek(f, 0L, SEEK_END)`, ask where that is with `ftell`, and go back
to the start. `ftell` answers -1 when it can't say.

`setvbuf(f, NULL, _IONBF, 0)` turns off C's own buffer for the file.
C's library keeps one of its own for every `FILE`, and DX has one
already; with two, a file that changes on the disk would show old bytes
from C's buffer. The tests found this: see lesson 15.

**The piece.** Here is the whole of `dx_byte`:

```c
int dx_byte(long off)
{
    if (!file || off < 0 || off >= size)
        return -1;
    if (buf_start < 0 || off < buf_start || off - buf_start >= DX_BUF)
        read_piece(off - off % DX_BUF);
    if (off - buf_start >= buf_len) {
        failed = 1;                    /* the file said it was bigger */
        return -1;
    }
    return buf[off - buf_start];
}
```

`off % DX_BUF` is the remainder of off divided by 4096, so
`off - off % DX_BUF` is off rounded down to a multiple of 4096. Byte
5000 is in the piece that starts at 4096: 5000 % 4096 is 904, and
5000 - 904 is 4096. Because pieces always start at a multiple of 4096,
reading backwards costs one read for each piece, just as reading
forwards does; a test checks it (`buffer_edges` in `tests/TFILE.C`).

The second `if` asks `off - buf_start >= DX_BUF`, not
`off >= buf_start + DX_BUF`: near 2 GB, `buf_start + DX_BUF` could be
more than a `long` holds, and the subtraction can't be.

For many bytes at once (a picture's rows), `dx_read` asks `dx_byte` for
the first byte of each piece, which reads that piece, then copies as
much of it as is wanted with `memcpy(out + done, buf + at, ...)`: a copy
of many bytes in one call, instead of a call a byte.

The third `if` is the one that keeps DX safe. `fread` may give fewer
bytes than asked: at the end of the file, or when the file has shrunk
since it was opened. `buf_len` says how many came, and a byte past them
is -1, never a byte left over from before. The screen shows it as `??`.

**Exercises.**

1. Change `DX_BUF` to 16 and run `make test`. Which tests fail, and
   why? (Look at what they count.) Put it back.
2. `dx_reads` counts the pieces read. Work out by hand how many pieces
   are read to show byte 9999 of a file of 10000 bytes, then byte 0,
   then byte 9998. Write a test in `buffer_edges` (`tests/TFILE.C`) that
   checks your answer.


## 3. BYTES.C: numbers from bytes

**The problem.** A byte holds 0 to 255. A bigger number takes several
bytes, and a file format must say in which order. The PC keeps the
little end first: 0x1234 is kept as the two bytes 34 12. PNG keeps the
big end first: 12 34.

**Shifts.** To build a number from bytes, each byte is moved to its
place and the places are joined. `x << 8` moves x's bits 8 places to
the left, which is x times 256; `|` joins two numbers bit by bit (1
where either has a 1). So

```c
unsigned long dx_u32(long off)
{
    return b(off) | b(off + 1) << 8 | b(off + 2) << 16 | b(off + 3) << 24;
}
```

With the bytes 78 56 34 12: 0x78 stays, 0x56 becomes 0x5600, 0x34
becomes 0x340000, 0x12 becomes 0x12000000, and together they make
0x12345678. `dx_u32be` is the same with the shifts the other way round.

**Why `b` returns `unsigned long`.** A byte from `dx_byte` is an `int`.
Shifted 24 places, a byte of 0x80 or more would reach an `int`'s sign
bit, which C does not allow. So `b` makes each byte an `unsigned long`
first:

```c
static unsigned long b(long off)
{
    int v = dx_byte(off);
    return v < 0 ? 0UL : (unsigned long)v;
}
```

A byte outside the file (-1) counts as 0. A format that needs to know
whether all four bytes are there asks `dx_has` first.

**Two's complement.** Some numbers in a header are signed: a BMP's
height is negative when the picture's top row comes first. In 32 bits,
the top bit counts -2147483648 instead of +2147483648. `dx_s32` works
it out by hand, because converting a too-large unsigned number into a
`long` is not done the same way by every compiler: 0xFFFFFFFF is
-(0xFFFFFFFF - 0xFFFFFFFF) - 1, which is -1.

**Checking without overflowing.** `dx_has(off, n)` says whether n bytes
from off are in the file. It is written `off <= dx_size() - n`, not
`off + n <= dx_size()`: when n comes from a header that lies, `off + n`
could be more than a `long` holds.

**Exercises.**

1. Work out by hand what `dx_u16` and `dx_u16be` give for the bytes
   4D 5A. Check your answer with DX's status row on an .EXE.
2. Write `dx_u24be`, three bytes big end first, and a test for it in
   `numbers` (`tests/TFILE.C`).


## 4. HEXVIEW.C: rows of bytes, and a cursor

**The problem.** Show the file as rows, keep a cursor on one byte, move
it with keys, and turn a press of the mouse on a cell back into a byte.

**Division gives the row, the remainder the place.** The byte at
offset off is in row `(off - top) / per_row` of the window, and in
place `off % per_row` of its row. Integer division cuts: 37 / 16 is 2,
and 37 % 16 is 5, so byte 37 is in row 2 at place 5, both counted from
0: the third row, and the sixth byte of it. The columns are arithmetic on the layout:

```c
static int hex_col(int p) { return HEX_LEFT + 3 * p + p / 8; }
static int char_col(const DX_Hex *v, int p) { return HEX_LEFT + 3 * v->per_row + v->per_row / 8 + p; }
```

Each byte takes 3 columns ("4D "), and `p / 8` adds a space after each
group of 8 that comes before place p. How many bytes a row has comes
from the width: `dx_hex_place` adds 8 at a time while `width_for` (11
columns for the offset, 4 for each byte, and the spaces between groups)
still fits: 16 at 80 columns, 24 at 132.

**Pointers to a struct.** The view's functions take `DX_Hex *v`, a pointer:
the place in memory where `MAIN.C`'s `hex` is. `v->cursor` is that
struct's cursor (it means `(*v).cursor`). Through the pointer, a
function changes the caller's struct, not a copy of it. A function that
only looks takes `const DX_Hex *v`, and the compiler stops it from
changing anything.

**Back from a cell.** `dx_hex_at` tries each place of the row in turn:
is the column on its two hex digits, or on its character? Sixteen tries
at most; a formula would be faster, and harder to check.

**`switch`.** `dx_hex_key` picks what to do by the key's value:
`case TK_LEFT: move(v, -1, 0); break;`. `break` leaves the `switch`;
without it, the next case would run too.

**Sums that can't overflow.** A `long` on DOS holds up to 2147483647,
and a file can be nearly that big. `cursor + page` could then be more
than a `long` holds, which C does not allow. So the view adds only
after comparing with the distance that is left:

```c
static long add_within(long x, long n, long lo, long hi)
{
    if (n > 0 && n > hi - x)
        return hi;
    if (n < 0 && n < lo - x)
        return lo;
    return x + n;
}
```

`hi - x` can't overflow, as both are inside the file. The tests run the
view on a pretend file of the largest size a `long` holds
(`dx_pretend`, `huge` in `tests/THEX.C`), where any overflow stops them.

**Keeping the cursor in sight.** After every move, `fit` keeps the
cursor inside the file and moves `top` so the cursor's row is on the
screen. PgDn moves both the cursor and the top by a page, so the cursor
stays on the same row of the screen.

**A function as a parameter.** `dx_hex_draw` takes
`int (*colour)(long off)`: a pointer to a function that takes a `long`
and gives an `int`. It calls it like any other function,
`colour(off)`, to learn each byte's colour. `MAIN.C` passes
`dx_panel_colour` (lesson 13) when the fields panel is shown, and NULL
when it is not. `HEXVIEW.C` never needs to know about fields.

**Exercises.**

1. With 16 a row, what is `char_col` for place 0? Count it on the
   screen: `HEX_LEFT` is 11. Why do 32 bytes a row not fit on a screen of
   132 columns?
2. Make the wheel scroll 5 rows instead of 3. Which test fails? Change
   the test too.
3. Add Ctrl+Left and Ctrl+Right to move 4 bytes at a time, with a test
   in `moving` (`tests/THEX.C`).


## 5. GOTO.C: from text to a number

**The problem.** What is typed is characters: '1', 'A', '0'. Go to must
turn "1A0" into 416, "#416" into 416, "+10" into the cursor plus 16,
and say clearly what is wrong with anything else.

**A digit at a time.** Start at 0; for each digit, multiply by the base
and add the digit: "1A0" is ((0 x 16 + 1) x 16 + 10) x 16 + 0 = 416.

```c
static int number(const char **s, int base, long *n)
{
    int d, any = 0;
    *n = 0;
    while ((d = digit((unsigned char)**s, base)) >= 0) {
        if (*n > (DX_MAX_OFF - d) / base)
            return 2;                  /* *n x base + d would be over the largest */
        *n = *n * base + d;
        (*s)++;
        any = 1;
    }
    return any ? 0 : 1;
}
```

**A pointer to a pointer.** `s` is `const char **`: the place of the
caller's pointer into the text. `**s` is the character it points at;
`(*s)++` moves the caller's pointer on, so after `number` returns, the
caller's pointer is just past the digits, and can check what follows.

**Checking before the multiply.** `*n * base + d` could be more than a
`long` holds. Asking `*n > (DX_MAX_OFF - d) / base` gives the same
answer without doing the multiply, so twenty Fs say "too large" instead
of overflowing.

**A sentence, not a code.** On failure, `dx_goto_parse` points `*why`
at a sentence in a `static char text[96]`. A static variable inside a
function is kept after it returns, so the caller can read it. The next
call writes over it, which is fine: the sentence is shown at once.

**Exercises.**

1. Allow a trailing `h` for hex ("1A0h"), with a test in `go_to`
   (`tests/THEX.C`).
2. Why is `(unsigned char)**s` cast before `digit` is called? (Hint: a
   `char` may be signed, and bytes from 128 up would then be negative.)


## 6. TEXTVIEW.C: finding lines in bytes

**The problem.** A file does not know where its lines are: a line is
the bytes up to a line feed (LF, byte 10). To show the text view, DX
must find lines around any place, going down and going up, without
counting lines from the start of a file of a megabyte.

**The idea.** Keep only the offset where the top line starts, and
find the neighbours of a line from one rule, in one function: where
does a line start?

```c
static int is_start(long off)
{
    if (off <= 0)
        return 1;
    if (dx_byte(off - 1) == LF)
        return 1;
    return off % DX_LINE_MAX == 0 && off >= DX_LINE_MAX && no_lf(off - DX_LINE_MAX, off);
}
```

A line starts at the file's start, after a LF, and, for a line far too
long, at a multiple of 4096 when the 4096 bytes before it have no LF.
`dx_line_next` goes forward until `is_start` says yes; `dx_line_start`
goes back:

```c
long dx_line_start(long off)
{
    while (off > 0 && !is_start(off))
        off--;
    return off < 0 ? 0 : off;
}
```

and the line before the top is the line that holds the byte just before
it: `dx_line_prev(start)` is `dx_line_start(start - 1)`. Both directions
ask the same question, so going down and coming back up meets the same
lines; a test checks it (`finding_lines` in `tests/TTEXT.C`).

**Why the multiples of 4096.** Without them, finding the start of a
line in a file with no LF at all scans back to the file's start: on a
file of 16 MB, that was more than 180,000 reads for each screen drawn, as the
review found. With them, a start is never more than 2 x 4096 bytes back,
so each step reads a piece or two (`bounded` in `tests/TTEXT.C` counts
the reads). `last_top`, the top that shows the last line at the bottom,
takes a step for each row, so it is kept in the struct and worked out
again only when the window's height changes.

**Drawing.** `draw_line` turns bytes into cells: a tab moves to the
next multiple of 8, the CR of a CR LF is not shown, other bytes that
are not 32 to 126 are dots. It keeps a column count, `col`, apart from
the byte offset, because a tab is one byte and up to 8 columns.

**Exercises.**

1. Make the tab width 4. Which test fails?
2. `scroll` stops when the last line is on the bottom row. Change it to
   stop when the last line is at the top, and decide which you like.


## 7. FIND.C: searching

**The problem.** Find text (with capitals ignored) or bytes, from the
cursor on, round to the start once, and let the user stop a long
search.

**The plainest search.** At each place, compare the pattern's bytes one
by one, and stop at the first that differs (`found_at`). Most places
fail at the first byte, so this is quick enough on DOS.

**Going round once.** The loop counts places, `i` from 0 to `last`, and
asks `dx_find_place` where each one is:

```c
long dx_find_place(long from, long i, long last)
{
    if (i <= last - from)
        return from + i;
    return i - (last - from) - 1;
}
```

From `from` to `last`, then from 0 on: each place is tried once. It
asks `i <= last - from`, not `from + i <= last`, because `from + i`
could be more than a `long` holds when both are near 2 GB. A test calls
it with the largest offsets there are.

**A function to ask "stop?".** `stop` is a function pointer again:

```c
        if ((i + 1) % DX_FIND_STEP == 0 && stop && stop())
            return -2;
```

The tests pass one that counts how often it is asked; `FIND.C`'s dialog
passes `esc_pressed`, which asks TK with `tk_peek` which key is waiting,
and takes it only if it is Esc: any other key waits, and does what it
does when the search ends. Every 65536
places is often enough to feel at once, and rare enough to cost
nothing. `&&` stops at the first part that is false, so `stop()` is
called only after a multiple of 65536 places, and only when it is not
NULL.

**Keeping what was asked.** Find again uses the pattern Find took last.
`ask_pattern` parses what was typed into a pattern of its own, `p`, and
only when that worked copies it over the kept one (`pattern = p;`: `=`
copies a whole struct). A wrong entry, an empty one, or Esc leaves the
kept pattern as it was. In 0.1 as first written, a wrong entry spoiled
it; the review found it, and `TMAIN.C` now tests all three.

**Parsing.** `dx_find_parse` reads "$4D 5A" two hex digits at a time,
and says what is wrong in a sentence, as `GOTO.C` does.

**Exercises.**

1. Add a whole-word option for text: a match must not have a letter just
   before or after it.
2. Make the search go backwards from the cursor (Search > Find back),
   with tests. Where does `count` go?


## 8. FORMAT.H and FORMAT.C: a table of formats

**The problem.** DX knows eleven kinds of file, and each needs its own code
to recognise it and to list its fields. The rest of DX should not care
which kinds there are.

**A struct with function pointers.** Each kind is one `DX_Format`:

```c
typedef struct {
    const char *name;                  /* "BMP picture" */
    const char *why;                   /* "It starts with BM, and ..." */
    int  (*match)(void);               /* 1 if the open file looks like one */
    void (*fields)(DX_Fields *out);    /* adds its fields to out */
} DX_Format;
```

`match` and `fields` are pointers to functions. Each kind's file fills
one in with its own functions, for example in `FMTPIC.C`:

```c
const DX_Format dx_fmt_gif = { "GIF picture", "It starts with GIF8.", gif_match, gif_fields };
```

`gif_match` is `static`: no other file can call it by name. They reach
it through the struct.

**The table.** `FORMAT.C` lists the kinds, ending with NULL:

```c
static const DX_Format *const table[] = {
    &dx_fmt_mz, &dx_fmt_sprite, &dx_fmt_bmp, &dx_fmt_pcx,
    &dx_fmt_gif, &dx_fmt_png, &dx_fmt_wav,
    &dx_fmt_zip, &dx_fmt_gzip, &dx_fmt_tar, &dx_fmt_text, NULL
};
```

and tries each in turn:

```c
    for (i = 0; table[i]; i++)
        if (table[i]->match()) {
            found = table[i];
            found->fields(&fields);
            return;
        }
```

`table[i]->match()` calls whatever function that kind put there. To add
a kind: write its two functions and its `DX_Format`, name it with
`extern` in `FORMAT.H` (`extern` says "this is defined in another
file"), and add it to the table. Nothing else changes.

**Order matters.** Text is last, because many files of other kinds
start with a few letters too. A tar archive's name is text, but its
header has 0 bytes in it, so it is not taken for text.

**`dx_add`, the guard.** Every field goes through `dx_add`, which
leaves out a field that starts outside the file, or before the last
field added ends (so no two fields lie over each other), and cuts one
that runs past the file's end, saying "(the file ends here)" instead of
a number made of missing bytes. `dx_add_text` adds a field of text, and
says "(empty)" when there is none, so no value is ever blank. It takes a printf format and any number of values: the
`...` in its prototype. `va_start`, `vsnprintf` and `va_end`, from
`<stdarg.h>`, hand the values on to printf's way of writing.

**Dates.** `dx_unix_date` counts days off year by year from 1970, then
month by month. A formula would be faster; this can be checked by hand.
The test checks 2000-02-29, a leap day, and the largest 32-bit time.

**Exercises.**

1. Move `&dx_fmt_text` to the front of the table and run `make test`.
   Which tests fail, and why?
2. Add a kind of your own: an `.ICO` icon starts with the bytes
   00 00 01 00, then the number of pictures (16 bits). Write
   `FMTICO.C`, add it to `FILES.RSP`, and write tests as in
   `tests/TFORMAT.C`.


## 9. FMTEXE.C: a DOS program

**The problem.** Show the 28-byte header of an .EXE, and tell a DJGPP
program (a DOS stub with a 386 program after it) from a plain one.

**The DOS part's length** is given in pages of 512 bytes, and the bytes
used in the last page (0 meaning all 512):

```c
static unsigned long dos_part(void)
{
    unsigned long pages = dx_u16(4), last = dx_u16(2);
    if (pages == 0)
        return 0;
    return (pages - 1) * 512 + (last ? last : 512);
}
```

DX's own `DX.EXE` has 4 pages and 0 in the last: 2048 bytes. At 2048 is
the number 014C, the start of a COFF header for the i386: DX shows its
fields. `end` is compared with the file's size before it is used as an
offset.

**Exercise.** CS:IP is shown as `0000:0054`, segment then offset. Add a
field after it, "Entry", that gives the entry point's offset in the
file: the header size in bytes, plus CS x 16, plus IP.


## 10. FMTPIC.C: pictures

**BMP.** "BM" alone is not enough: the text "BMW is a car." starts with
it too. `bmp_match` also wants a header size that BMP files use (12,
40, ...). Width and height are signed (`dx_s32`); a negative height
means the top row comes first. A size in the header that disagrees with
the file is shown as it is, with what the file really has: the header
may lie, and you should see that it does.

**GIF's flags** are four numbers in one byte:

```c
    int table = (b >> 7) & 1, colours = 2 << (b & 7);
```

`b >> 7` moves bit 7 down to bit 0, and `& 1` keeps only it: 1 if a
colour table follows. `b & 7` keeps the three lowest bits (7 is binary
111), n; the table has `2 << n` colours, 2 to 256.

**PNG** keeps numbers big end first, so it uses `dx_u32be`. Its chunk
length is compared with what is left of the file.

**Exercise.** BMP's "Colours" is 0 when the picture uses all the
colours its bits allow. Show "(all 256)" for 8 bits a pixel, and so on.


## 11. FMTARC.C: archives, and headers that lie

**DOS dates in 16 bits.** A ZIP keeps a date as the day in bits 0-4,
the month in 5-8, and the year after 1980 in 9-15:

```c
    dx_add(fs, 12, 2, "Date", "%04u-%02u-%02u", (d >> 9) + 1980, (d >> 5) & 15, d & 31);
```

`d >> 5` brings the month down to bit 0, and `& 15` (binary 1111)
keeps its 4 bits. Work one through: 0x5B7C is 2025-11-28.

**Names that are too long.** A ZIP header says how long the name is,
and a damaged one can say 65535 in a file of 40 bytes. `zip_name`
compares the length with what is left of the file, shows the part that
is there, and says "(cut short)".

**Octal, with a shift.** tar writes numbers as octal text: digits 0 to
7. Each digit multiplies by 8, which is a shift of 3 bits:

```c
        if (*v > DX_MAX_OFF >> 3)
            return -2;
        *v = *v << 3 | (b - '0');
```

The check before it is the same idea as in `GOTO.C`: is there room for
3 more bits? Eleven octal digits can hold 8 GB, more than DX's `long`;
"77777777777" says "(too large for DX)". A letter among the digits says
"(not a number)".

**The check.** A tar header's check is the sum of its 512 bytes, with
its own 8 counted as spaces. `tar_check` says whether it adds up.

**Exercise.** Show ZIP's "Extra length" as "(more than the file holds)"
when it is, as "Name length" does.


## 12. FMTMISC.C: chunks, and text

**Walking chunks.** A WAV file is a list of chunks, each 4 letters, a
32-bit size, and its bytes. The walk compares each size with what is
left before it moves on:

```c
        if (size > left) {
            snprintf(fs->note, sizeof fs->note, "The chunk '%s' at %ld claims more than the file holds.", id, at);
            return;
        }
```

Without it, a size of 4 GB would carry `at` past what a `long` holds.
The loop also stops after 8 chunks, so a file of many tiny chunks can't
fill the panel.

**Text.** A file is text if its first 4096 bytes have no control byte
but tab, line feed, form feed, carriage return and Ctrl+Z. Bytes from
128 up count as text: they are letters and lines in DOS's code page
437. `dx_text_facts` reads the whole file once to count its lines.

**Exercise.** Count the lines longer than 80 bytes too, and show the
count in About the file.


## 13. PANEL.C: the fields panel

**A TK_List.** The panel is TK's list in a window. TK asks for each
row's label by calling `label(i, ctx)`, another function pointer. The
label is made in a `static char s[96]`: TK draws it before asking for
the next, so one buffer does for all.

**Two colours by turns.**

```c
int dx_panel_colour(long off)
{
    int i = dx_field_at(off);
    if (i < 0)
        return -1;
    return tk_attr[i % 2 ? TK_A_MARK2 : TK_A_MARK1];
}
```

`i % 2` is 0 for even fields and 1 for odd ones, so two fields side by
side never look like one. This works because the kinds add their fields
in the order of their offsets; a test checks that they do (`sane` in
`tests/TFORMAT.C`).

**Why 34 columns.** A row of 16 bytes needs 77 columns, and a row of 8
needs 44, plus 2 for the window's frame. On an 80-column screen, 80 -
46 leaves 34 for the panel: enough for a name of 12 and most values.
`dx_hex_place` picks 8 a row when the area is narrower than 77.

**Exercise.** Draw the value in the panel in a third colour, apart from
the name.


## 14. MAIN.C: a TK program

**What TK asks of a program** (see TK's README): its menus as tables,
its key row as a table, and three functions: `draw`, `command` and
`key`. `main` gives them to TK in a `TK_App` and runs TK's loop:

```c
    static const TK_App app = { menus, key_row, draw, command, key };
```

**The tables are data.** A menu item is a label, the key shown beside
it, that key, its command, and for View's items a function that says
whether to draw a tick:

```c
    { "~F~ields", "F2", TK_F2, CMD_FIELDS, ticked },
```

TK draws the menus from these tables; pressing F2 does what View >
Fields does, because the item says its key is `TK_F2`. The key row's
F4 has two items, each with a `shown` function (`in_bytes`, `in_text`),
so it says "F4 Text" or "F4 Bytes".

**The order of keys.** TK gives a key to the menus first, then to a
menu item whose key is an F key or has Ctrl or Alt, then to the
program's `key`, then to the other items' keys. So F2 and Alt+X work
whatever `key` does. (In TK 0.1, `key` came before every item's key;
DX's `panel_key` once returned 1 for every key, and Alt+X stopped
working in the panel. A test found it, and TK 0.2 changed its order.)
`key` still returns 0 for a key it does not use.

**The command line.** `main(int argc, char **argv)`: `argc` counts the
words typed, the program's name first; `argv[1]` is the file's name. A
file named on the command line that can't be opened ends DX before TK
takes the screen, so the message stays at the DOS prompt.

**Every way out closes the file.** `main` calls `dx_close` after
`tk_done`, and after a failed `tk_init`. If DX ends any other way (TK
ends it when memory runs out), C's `exit` closes every open file.

**Exercise.** Add Help > Keys, a message that lists the keys of the
bytes view.


## 15. OPTIONS.C: options in a file

**The problem.** The screen size chosen in View > Screen size should
still be there the next time DX starts.

**The answer.** A small settings file, `DX.CFG`, beside `DX.EXE`, in the
`.ini` form TK reads and writes: a `[screen]` section with a line
`size = 132x43`. DOS gives a program its own path in `argv[0]`, so
`find_cfg` takes that path up to its last `\`, `/` or `:` and adds
`DX.CFG`.

Reading the size back is `sscanf`, `scanf` on a text:

```c
        own = v && sscanf(v, "%dx%d", &cols, &rows) == 2;
```

`%d` reads a number, the `x` must be there, and `sscanf` answers how
many numbers it read: 2 means the line was right. `&cols` is where
`cols` is, so `sscanf` can put the number there.

**Which size.** Every DOSDev program chooses its size the same way:
its own saved size, if the screen can show it; else DOSDev's default,
which DOSDev puts in the DOS variable `DOSDEV_SCREEN` and TK reads with
`tk_size_default`; else DOS's own:

```c
    if ((!own || tk_set_size(cols, rows) != 0) && tk_size_default(&cols, &rows) == 0)
```

`||` stops at the first part that is true: with no size of its own, DX
does not try to set one. View > Screen size's first entry, DOSDev's
setting, writes an empty `size =` line, which is no size.

**Best effort.** Saving can fail: DX may run from a CD, or a folder it
may not write to. Then the size is not kept, and DX says nothing: the
file you are looking at is fine, and nothing you asked for has gone
wrong. A test runs DX from a folder that does not exist.

**Exercise.** Keep whether the fields panel is shown in `DX.CFG` too.


## 16. PICBMP.C: pixels from a file

**The problem.** A BMP's header (lesson 10) says how big the picture is
and how its pixels are kept. To show it, every pixel must become a
colour number, 0 to 255, for a screen of 256 colours.

**The palette.** A picture of 8 bits or fewer a pixel keeps a palette
after its headers: for each colour number, 4 bytes, blue, green, red
and one not used. A pixel is only its number. `palette` reads them into
DX's own order, red, green, blue:

```c
        pal[3 * i] = (unsigned char)dx_byte(at + 2);
        pal[3 * i + 2] = (unsigned char)dx_byte(at);
```

**Rows padded to 4 bytes.** Each stored row takes a whole number of
4-byte words. A row of 3 pixels of 8 bits is 24 bits, which is one
word: 4 bytes, the last not used. In C:

```c
    p->line = (p->w * p->bits + 31) / 32 * 4;   /* bits, rounded up to whole 32-bit words, in bytes */
```

Adding 31 before dividing by 32 rounds up: 24 bits give 55 / 32 = 1
word, 32 bits give 63 / 32 = 1, 33 bits give 64 / 32 = 2.

**Rows stored bottom-up.** The first row in the file is the picture's
bottom row, unless the height is below 0. DX reads the rows in the
order the file holds them, so FILE.C's window moves forward and reads
each piece once, and works out which picture row (0 at the top) each
stored row is:

```c
        long y = p->top_down ? stored : p->h - 1 - stored;
```

Reading them in the picture's order, top row first, read the file
backwards, and read most pieces three times: the review counted 676
reads for a picture of 640 x 480; now 226 (a test counts them).

**Pixels that share a byte.** At 4 bits a pixel, a byte holds two: the
left one in the top 4 bits. `buf[x / 2] >> 4` brings those down;
`& 15` (binary 1111) keeps the bottom 4:

```c
        return x / 2 >= have ? -1 : x % 2 ? buf[x / 2] & 15 : buf[x / 2] >> 4;
```

That is two `?:` in one: if the byte is not there, -1; else, for an odd
x, the bottom half, and for an even x, the top half.

**Memory for a row.** A row of a picture 4096 pixels wide at 32 bits is
16 KB. DX does not know the size when it is compiled, so `rows` asks for
it when it runs: `malloc(p->line)` gives that many bytes (or NULL if
there are none), and `free(buf)` gives them back, on every way out.
`dx_read` (FILE.C) fills the row in one call, through FILE.C's piece,
instead of one call to `dx_byte` a byte.

**More colours than 256.** A pixel of 24 bits is its own blue, green
and red. DX shows it in the nearest colour of a fixed palette
(PICTURE.C): 6 steps of each, 216 colours, and 40 greys. A picture of
640 x 480 is 307,200 pixels, so the work for each one counts on a 386.
`dx_pic_near` (PICTURE.H) does it with two tables of 256 written into
PICTURE.C, the step nearest each value and the grey nearest each mean,
in place of divisions:

```c
    return dx_pic_step[r] * 36 + dx_pic_step[g] * 6 + dx_pic_step[b];
```

It is `static inline`: the compiler puts its body in the loop that
uses it, so there is no call for each pixel. A test compares it with
the plain `dx_pic_nearest` for all 16,777,216 colours. The loop itself
(`true_colour`) walks a pointer over the row read from the file, three
or four bytes a pixel, with no test of the bits a pixel inside it.

**Exercises.**

1. Work out `line` for a picture 5 pixels wide at 1, 4, 8 and 24 bits.
   Check one with a test in `tests/TPIC.C`.
2. Add 16-bit BMPs: 5 bits each of red, green, blue, the top bit not
   used. `dx_pic_near` takes 8-bit values, so shift each up by 3.


## 17. PICPCX.C: run-length decoding

**The problem.** A PCX's rows are coded so that a run of the same byte
takes two bytes: a count, and the byte. A byte of C0h or more is a
count (its low 6 bits, `b & 0x3F`); the next byte is repeated that many
times. Any other byte stands for itself. 05 05 05 05 is `C4 05`, and a
byte that is C0h or more itself must be written as a run of one:
`C1 F0`.

**A reader that remembers.** The decoder asks for one byte at a time,
and a run may give it many. So the reader keeps, between calls, how
many bytes of the run are left: a struct, `Runs`, passed by pointer,
and a function that answers the next byte:

```c
static int next(Runs *r)
{
    while (r->left == 0) {
        int b = take(r);
        if (b < 0)
            return -1;
        if (!r->rle || b < 0xC0)
            return b;
        r->left = b & 0x3F;
        r->value = take(r);
        if (r->value < 0)
            return -1;
    }
    r->left--;
    return r->value;
}
```

The `while` handles a count of 0 (the byte C0h): no byte at all, so it
reads on. Each turn reads at least one byte of the file, so the loop
ends. `take` reads the file 512 bytes at a time into the struct's own
buffer, with `dx_read`.

**Planes.** A row of a 16-colour PCX is four rows of bits, one for each
bit of the colour number. Pixel x is bit 7 - x % 8 of byte x / 8 in
each plane, and plane k gives bit k of the number:

```c
        c |= ((buf[k * bpl + x / 8] >> (7 - x % 8)) & 1) << k;
```

So DX reads a whole row, all its planes, before it makes any pixel. A
row the file does not hold whole is left blank.

**Exercise.** Write a PCX encoder in a test: from a row of bytes to its
runs. Check that `dx_pcx_decode` gives the row back.


## 18. PICVIEW.C and PICDOS.C: from text mode to graphics and back

**The problem.** DX runs in text mode, with TK drawing its cells. To
show a picture, the screen must change to a graphics mode, show the
picture's pixels, and then go back to text, exactly as it was: the
size, the colours of the theme, the mouse, every cell.

**Which mode.** `dx_pic_choose` takes the smallest mode that holds the
picture. If none does, it takes the largest and the smallest whole
step s that makes the picture fit:

```c
    while ((w + s - 1) / s > modes[i].w || (h + s - 1) / s > modes[i].h)
```

(`(w + s - 1) / s` is w / s rounded up: the screen pixels it takes.)
Showing every s-th pixel is "nearest pixel": quick, and no smoothing.

**The loop.** Draw, read a key, act on it, until a key says stop:

```c
        do {                           /* drawn first, then again only when the view changes */
```

`do { ... } while (...)` is a loop whose test comes after its body, so
the picture is drawn once before the first key is read. `dx_pic_key`
answers 0 to stop, 1 if the view changed, and 2 if it did not (a key
that does nothing, or Right at the right edge), so a picture is drawn
again only when there is something new to show.

**Giving TK's screen up.** TK owns the screen while DX runs. TK 0.2 has
two calls for this: `tk_screen_give` puts the screen back as DOS had it
(as before running another program), and `tk_screen_take` takes it
again, from whatever mode the program left, and draws everything. In
between, TK still reads the keys, and if DX crashed, TK would put text
mode back. `dx_gfx_enter` begins:

```c
    tk_screen_give();
```

**The video BIOS.** DJGPP's programs run in protected mode; the BIOS
runs in real mode. `__dpmi_int` calls a BIOS interrupt from protected
mode, with the processor's registers in a `__dpmi_regs`. That is a
`union`: one place in memory that can be seen as words (`r.x.ax`) or
as bytes (`r.h.ah`, `r.h.al`), as the processor's registers can.
Setting mode 13h is AH = 00h, AL = 13h, interrupt 10h:

```c
        r.x.ax = 0x0013;               /* AH=00h: set mode AL */
        __dpmi_int(0x10, &r);
```

**The palette** is set at the VGA's ports: the first colour's number to
port 3C8h, then red, green and blue to 3C9h, 6 bits each, so each value
is divided by 4 (`>> 2`):

```c
        outportb(0x3C9, pal[i] >> 2);  /* the VGA's colours have 6 bits */
```

**The screen's memory.** In mode 13h the screen is 64,000 bytes at
A0000h, a byte a pixel: `dosmemput` copies the frame there. The VESA
modes have more pixels than 64 KB, and show them through a window of
64 KB at A0000h: the program says which part of the screen's memory
the window shows (AX=4F05h, a "bank"), then writes that part. A row that
crosses the window's end goes in two pieces.

**Exercises.**

1. With only mode 13h, which step does a picture of 1000 x 300 get?
   Work it out, then check it with a test in `choosing`.
2. Add a key that shows the picture at the next larger step without the
   limit of `fit`, and see what `clamp` does.


## 19. The tests, and how to add one

`make test` runs `tests/run.sh`. It compiles DX's files (as plain C99,
with every warning), TK's files, and TK's stand-in for the screen,
keys and files (`tk/host/TKHOST.C`), with the address and
undefined-behaviour sanitizers, and runs `tests/DXTEST.C`, which runs
each group: `TFILE.C`, `THEX.C`, `TTEXT.C`, `TFORMAT.C`, `TPIC.C`,
`TMAIN.C`. `PICDOS.C` is left out: `tests/PICHOST.C` stands in for the
graphics screen, keeping the mode, the palette and the last frame drawn,
so a test can look at the pixels F9 drew.

Each test makes the files it needs (`t_make`), so nothing depends on
files lying about. A check is `CHECK(condition, "what it shows")`: a
failure prints the sentence and the line.

`TMAIN.C` runs DX itself, on keys from a script: `run(p, "<F5>1A0\n")`
starts DX on the file p, presses F5, types 1A0 and Enter, then Alt+X.
Then the test reads the last screen: `t_has(row, text)`,
`t_attr(row, col)` for a cell's colour, `t_char` for its character.

Two things the tests found while DX was written:

- C's own file buffer kept old bytes after a file was cut short, so DX
  showed bytes that were no longer there. `FILE.C` now turns it off.
- The panel took every key, so Alt+X did nothing while it had the keys.

And what the review found, each now with a test: a wrong Find entry
spoiled Find again; the text view read a file with no LF from its start
for every screen; an .EXE whose DOS part ended inside its header gave
fields over other fields; sums near 2 GB that could overflow; "+ 10"
in Go to; values made of raw bytes, or empty. The review also ran
random headers through every kind: `fuzz` in `tests/TFORMAT.C` now
does that with 2000 files, made from a fixed seed so every run makes
the same ones.

`tests/files.sh` checks the repository: TK's files unchanged, the line
ends of `.BAT` and `.TXT` files, 8.3 names, `"rb"` everywhere, and that
the code in this tour is still in the files.

**To add a test:** find the group for the file you changed, write a
function of checks, and call it from the group's `test_...` function.
Make the test fail first, then change the code until it passes.
