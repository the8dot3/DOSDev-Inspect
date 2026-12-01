/* DX - the DOSDev file inspector: the types and calls DX's files share.
 * Each .C file is one part of DX, and one lesson of TOUR.md. */
#ifndef DX_H
#define DX_H

#define DX_VERSION "0.3.3"

/* ==== the file (FILE.C) =========================================================== */
/* DX keeps one file open, for reading only, and one piece of it in
 * memory: DX_BUF bytes. Everything else asks for bytes by offset (their
 * place in the file, from 0), and FILE.C reads the piece that holds
 * them. Offsets and sizes are long: 32 bits in DJGPP, so files up to
 * 2 GB less one byte. */
#define DX_BUF 4096

int  dx_open(const char *path);        /* 0, or -1 (the file open before stays open) */
void dx_close(void);                   /* safe when nothing is open */
int  dx_is_open(void);
long dx_size(void);                    /* the size when it was opened; 0 when none is */
const char *dx_name(void);             /* its path, as given; "" when none is open */
/* The byte at off (0 to 255), or -1 if off is outside the file or the
 * byte can't be read (the file shrank, or the disk failed). */
int  dx_byte(long off);
int  dx_failed(void);                  /* 1 if a read failed since the file was opened */
/* Up to n bytes from off into out, through the same piece as dx_byte:
 * for many bytes at once (a picture's rows). Returns how many it copied:
 * it stops at the file's end, or at a byte that can't be read. */
long dx_read(long off, unsigned char *out, long n);
#ifdef DX_TEST
void dx_pretend(long size);            /* tests: no file, but dx_size() is size and every byte -1 */
long dx_calls(void);                   /* tests: calls of dx_byte and dx_read, ever */
#endif
long dx_reads(void);                   /* how many times a piece was read, ever: for the tests */

/* ==== numbers from bytes (BYTES.C) ================================================= */
/* A byte outside the file counts as 0 in these; dx_has says whether all
 * the bytes are there. "le": little end first, as on the PC; "be": big
 * end first, as in PNG files. */
int dx_has(long off, long n);          /* 1 if the n bytes from off are all inside the file */
unsigned int  dx_u16(long off);
unsigned long dx_u32(long off);
unsigned int  dx_u16be(long off);
unsigned long dx_u32be(long off);
long dx_s32(long off);                 /* dx_u32, read as a signed number */

/* ==== the bytes view (HEXVIEW.C) ===================================================== */
/* Rows of bytes: each row is its offset, the bytes in hex, and the same
 * bytes as characters. A row holds as many bytes as fit, in groups of 8:
 * 8 bytes need 44 columns, 16 need DX_HEX_WIDE, 24 need 110, 32 need
 * 143. One byte has the cursor. */
#define DX_HEX_WIDE 77                 /* the columns 16 bytes a row take */
typedef struct {
    long cursor;                       /* the offset of the byte with the cursor */
    long top;                          /* the offset of the top row: a multiple of per_row */
    int per_row;                       /* 8, 16, 24 ...: what fits the area's width */
    int r, c, h, w;                    /* the area: rows r to r + h - 1, columns c to c + w - 1 */
} DX_Hex;

/* Gives the view its area, picks 16 or 8 bytes a row to fit it, and
 * moves top so the cursor is in sight. */
void dx_hex_place(DX_Hex *v, int r, int c, int h, int w);
/* Where the byte at off is on the screen: its row, and the columns of
 * its hex digits and of its character. 0, or -1 if it is not in sight. */
int  dx_hex_cell(const DX_Hex *v, long off, int *row, int *hex_col, int *char_col);
/* The offset of the byte drawn at a screen cell, or -1 if none is. */
long dx_hex_at(const DX_Hex *v, int row, int col);
/* Moves the cursor for a key: arrows, PgUp, PgDn, Home and End (of the
 * row), Ctrl+Home and Ctrl+End (of the file), the wheel and a press of
 * the mouse. Returns 1 if the key was one of those. */
int  dx_hex_key(DX_Hex *v, int k);
/* Puts the cursor on off (kept inside the file) and in sight. */
void dx_hex_go(DX_Hex *v, long off);
/* Draws the rows into the area; the cursor is lit when focus is set.
 * colour, when not NULL, gives the colour of the byte at an offset, or
 * -1 for the usual one: PANEL.C's dx_panel_colour colours the fields. */
void dx_hex_draw(const DX_Hex *v, int focus, int (*colour)(long off));
/* The status row's parts for the byte at off: its offset, the byte, and
 * the 16-bit and 32-bit numbers that start there, most important first,
 * for tk_status_parts. Returns how many (at most DX_STATUS_PARTS). */
#define DX_STATUS_PARTS 4
int  dx_hex_status(long off, char parts[][64]);

/* ==== the text view (TEXTVIEW.C) ===================================================== */
/* The file as lines of text. A line starts at the file's start, after a
 * line feed (LF, byte 10), and at each offset that is a multiple of
 * DX_LINE_MAX with no LF in the DX_LINE_MAX bytes before it: a line far
 * too long is shown as several. */
#define DX_LINE_MAX 4096
#define DX_TAB 8                       /* a tab moves to the next column that is a multiple of 8 */
typedef struct {
    long top;                          /* the offset where the top line starts */
    long left;                         /* the first column shown (0: from the line's start) */
    int r, c, h, w;                    /* the area, as in DX_Hex */
    long end_top;                      /* the top that shows the last line at the bottom... */
    int end_h;                         /* ...for an area this high (0: not worked out yet) */
} DX_Text;

long dx_line_start(long off);          /* where the line that holds off starts */
/* Where the line after the one starting at start starts: dx_size() if
 * there is none. */
long dx_line_next(long start);
long dx_line_prev(long start);         /* where the line before starts; 0 at the first */
void dx_text_place(DX_Text *v, int r, int c, int h, int w);
/* Up, Down, PgUp, PgDn, Ctrl+Home, Ctrl+End move by lines; Left and
 * Right by a column, Home back to the first; the wheel 3 lines. Returns
 * 1 if the key was one of those. */
int  dx_text_key(DX_Text *v, int k);
void dx_text_go(DX_Text *v, long off); /* the line holding off at the top */
/* 1 if the byte at off is on one of the lines in sight. */
int  dx_text_shows(const DX_Text *v, long off);
/* Draws the lines; the byte at mark (if it is in sight) is lit. */
void dx_text_draw(const DX_Text *v, long mark);
void dx_text_status(const DX_Text *v, char *out, int width);

/* ==== find (FIND.C) ================================================================== */
/* What to look for: bytes, and whether capitals are ignored (for text). */
#define DX_FIND_MAX 64
typedef struct {
    unsigned char b[DX_FIND_MAX];
    int n;                             /* how many bytes, 1 to DX_FIND_MAX */
    int nocase;                        /* 1: 'a' finds 'A' too */
} DX_Pattern;
/* What Find was given: text as typed (capitals ignored), or, after a $,
 * bytes in hex ("$4D 5A", or "$4D5A"). Returns 0, or -1 with a sentence
 * saying what is wrong in *why. */
int  dx_find_parse(const char *s, DX_Pattern *p, const char **why);
/* The first place at or after from where the pattern is, going on from
 * the file's start after its end (once). Every DX_FIND_STEP places it
 * calls stop (if not NULL), and gives up if stop returns 1. Returns the
 * offset, -1 if the pattern is nowhere, or -2 if it was stopped. */
#define DX_FIND_STEP 65536L
long dx_find(const DX_Pattern *p, long from, int (*stop)(void));
/* The i-th place dx_find tries, from `from` to last, then from 0: from + i
 * while that is not past last, else i - (last - from) - 1. */
long dx_find_place(long from, long i, long last);
/* Search > Find on the screen. again 0 (F7): asks what to find, and
 * looks from cursor on. again 1 (Shift+F7): the same again, from the
 * byte after cursor (it asks if nothing was found before). Esc stops a
 * long search. Returns the offset found, or -1 (a message has said why). */
long dx_find_ask(int again, long cursor);
void dx_find_forget(void);             /* forgets what was looked for, as at the start */

/* ==== the fields panel (PANEL.C) ===================================================== */
/* A window at the right, DX_PANEL_W columns wide, listing the fields of
 * the file's kind (FORMAT.H). With it shown, the bytes window has
 * tk_cols - DX_PANEL_W columns: 46 on an 80-column screen, which holds
 * rows of 8 bytes. */
#define DX_PANEL_W 34
void dx_panel_reset(void);             /* after dx_format_load: the list of the new fields */
int  dx_panel_colour(long off);        /* the colour of a field's byte, or -1 if off is in none */
/* The window at r, c, h rows by w columns; the field holding cursor is
 * lit when the keys are not in the panel (focus 0). */
void dx_panel_draw(int r, int c, int h, int w, int focus, long cursor);
/* Up, Down, PgUp, PgDn, Home, End, the mouse: TK_List's keys. Returns
 * TK_List's answer; for TK_CHOSEN (Enter), *go is the field's offset. */
int  dx_panel_key(int k, long *go);
/* The status row while the panel has the keys: "Name: value  (at 2, 4
 * bytes)" for the field lit, or "" when there are none (n bytes at most). */
void dx_panel_status(char *out, int n);
/* 1 if the open file is a picture F9 can show (PICTURE.C, read when the
 * file is opened). */
int  dx_panel_picture(void);
/* "Name: value" of the field that holds off, or "" (n bytes at most). */
void dx_field_line(long off, char *out, int n);
/* File > About the file: a message with its kind, why, and its fields. */
void dx_about_file(void);

/* ==== options (OPTIONS.C) =========================================================== */
/* DX.CFG, beside DX.EXE: the screen size chosen with View > Screen size,
 * as "size = 132x43" in its [screen] section. */
/* Finds DX.CFG from argv[0], and sets the size: DX's own, else DOSDev's
 * (DOSDEV_SCREEN), else DOS's. */
void dx_options_load(const char *argv0);
/* Keeps the size now as DX's own, or (forget 1) none, so DOSDev's or
 * DOS's is used. A file that can't be written is no error. */
void dx_options_save(int forget);

/* ==== go to (GOTO.C) ================================================================ */
/* What was typed in Go to: an offset in hex ("1A0"), in decimal with a
 * # in front ("#416"), or +N and -N from the cursor ("+10", "-#16").
 * Returns 0 with the offset in *out, or -1 with a sentence saying what
 * is wrong in *why. The offset must be inside the file. */
#define DX_MAX_OFF 0x7FFFFFFFL         /* the largest offset DX takes: a 32-bit long's largest */
int dx_goto_parse(const char *s, long cursor, long size, long *out, const char **why);
/* Search > Go to on the screen: asks, and returns 0 with the offset in
 * *out, or -1 (Esc, or a message has said what is wrong). */
int dx_goto_ask(long cursor, long *out);

#endif
