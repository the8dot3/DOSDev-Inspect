/* DX - the DOSDev file inspector: the types and calls DX's files share.
 * Each .C file is one part of DX, and one lesson of TOUR.md. */
#ifndef DX_H
#define DX_H

#define DX_VERSION "0.1"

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
 * bytes as characters. A row holds 16 bytes when the area is at least
 * DX_HEX_WIDE columns wide, else 8. One byte has the cursor. */
#define DX_HEX_WIDE 77                 /* the columns 16 bytes a row take */
typedef struct {
    long cursor;                       /* the offset of the byte with the cursor */
    long top;                          /* the offset of the top row: a multiple of per_row */
    int per_row;                       /* 16 or 8 */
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
/* Draws the rows into the area; the cursor is lit when focus is set. */
void dx_hex_draw(const DX_Hex *v, int focus);
/* The status row's text for the byte at off: its offset, the byte, and
 * the 16-bit and 32-bit numbers that start there, as many of those as
 * fit in width characters. */
void dx_hex_status(long off, char *out, int width);

/* ==== go to (GOTO.C) ================================================================ */
/* What was typed in Go to: an offset in hex ("1A0"), in decimal with a
 * # in front ("#416"), or +N and -N from the cursor ("+10", "-#16").
 * Returns 0 with the offset in *out, or -1 with a sentence saying what
 * is wrong in *why. The offset must be inside the file. */
#define DX_MAX_OFF 0x7FFFFFFFL         /* the largest offset DX takes: a 32-bit long's largest */
int dx_goto_parse(const char *s, long cursor, long size, long *out, const char **why);

#endif
