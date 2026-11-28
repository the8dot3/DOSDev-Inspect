/* DX - the bytes view: laying out rows of bytes, and going from a cursor
 * to a cell on the screen and back.
 *
 * A row shows per_row bytes (16, or 8 in a narrow area), laid out from
 * the left edge of the area, column c:
 *
 *   c+1     the row's offset, 8 hex digits
 *   c+11    byte 0's two hex digits; each byte takes 3 columns ("4D "),
 *           and with 16 a row there is one more space after byte 7
 *   after   one space, then the same bytes as characters, one column each
 *
 * Everything here is arithmetic on that layout. The byte at offset off is
 * on row (off - top) / per_row of the area, in place off % per_row of its
 * row: division gives the row, the remainder the place. dx_hex_at goes the
 * other way, from a cell to an offset. */
#include <stdio.h>
#include <string.h>
#include "TK.H"
#include "DX.H"

#define HEX_LEFT 11                    /* where the first hex digits are, from c */

/* The extra space between the two groups of 8: 1 after byte 7 of a row
 * of 16, else 0. */
static int gap(const DX_Hex *v, int place)
{
    return v->per_row == 16 && place >= 8 ? 1 : 0;
}

/* The columns, from c, of the hex digits and of the character of the
 * byte in place p of a row. */
static int hex_col(const DX_Hex *v, int p) { return HEX_LEFT + 3 * p + gap(v, p); }
static int char_col(const DX_Hex *v, int p) { return HEX_LEFT + 3 * v->per_row + gap(v, v->per_row) + 1 + p; }

/* The offset of the row that holds off: off with its place taken away. */
static long row_start(const DX_Hex *v, long off)
{
    return off - off % v->per_row;
}

/* The highest top there is: the one that puts the file's last row at the
 * bottom of the area (or 0, for a file that fits). */
static long max_top(const DX_Hex *v)
{
    long last = dx_size() > 0 ? row_start(v, dx_size() - 1) : 0;
    long top = last - (long)(v->h - 1) * v->per_row;
    return top > 0 ? top : 0;
}

/* Keeps the cursor inside the file and the top a row start, in range,
 * with the cursor on one of the area's rows. */
static void fit(DX_Hex *v)
{
    long rows = v->h > 0 ? v->h : 1;
    if (v->cursor > dx_size() - 1)
        v->cursor = dx_size() - 1;
    if (v->cursor < 0)
        v->cursor = 0;
    v->top = row_start(v, v->top);
    if (v->cursor < v->top)
        v->top = row_start(v, v->cursor);
    if (v->cursor - v->top >= rows * v->per_row)   /* not cursor >= top + ...: that sum could overflow */
        v->top = row_start(v, v->cursor) - (rows - 1) * v->per_row;
    if (v->top > max_top(v))
        v->top = max_top(v);
    if (v->top < 0)
        v->top = 0;
}

void dx_hex_place(DX_Hex *v, int r, int c, int h, int w)
{
    v->r = r;
    v->c = c;
    v->h = h;
    v->w = w;
    v->per_row = w >= DX_HEX_WIDE ? 16 : 8;
    fit(v);
}

int dx_hex_cell(const DX_Hex *v, long off, int *row, int *hex_c, int *char_c)
{
    long line;
    int p;
    if (off < v->top)
        return -1;
    line = (off - v->top) / v->per_row;
    if (line >= v->h)
        return -1;
    p = (int)(off % v->per_row);
    *row = v->r + (int)line;
    *hex_c = v->c + hex_col(v, p);
    *char_c = v->c + char_col(v, p);
    return 0;
}

/* Each place of the row is tried in turn: is col on its two hex digits,
 * or on its character? Sixteen tries at most, and easy to follow. */
long dx_hex_at(const DX_Hex *v, int row, int col)
{
    int p;
    long first;
    if (row < v->r || row >= v->r + v->h)
        return -1;
    first = v->top + (long)(row - v->r) * v->per_row;
    for (p = 0; p < v->per_row; p++) {
        int hc = v->c + hex_col(v, p), cc = v->c + char_col(v, p);
        if ((col == hc || col == hc + 1 || col == cc) && p < dx_size() - first)
            return first + p;
    }
    return -1;
}

void dx_hex_go(DX_Hex *v, long off)
{
    v->cursor = off;
    fit(v);
}

/* x + n, but no lower than lo and no higher than hi. n is compared with
 * the distance left (hi - x), so x + n is only worked out when it is in
 * range: near 2 GB, x + n could be more than a long holds. */
static long add_within(long x, long n, long lo, long hi)
{
    if (n > 0 && n > hi - x)
        return hi;
    if (n < 0 && n < lo - x)
        return lo;
    return x + n;
}

/* Moves the cursor by n bytes, and the top by t (PgUp and PgDn move both,
 * so the cursor stays on the same row of the screen), then fits. A move
 * that would leave the file stops at its first or last byte. */
static void move(DX_Hex *v, long n, long t)
{
    v->cursor = add_within(v->cursor, n, 0, dx_size() > 0 ? dx_size() - 1 : 0);
    v->top = add_within(v->top, t, 0, max_top(v));
    fit(v);
}

/* The mouse: the wheel scrolls 3 rows, keeping the cursor in sight; a
 * press on a byte puts the cursor there. */
static int mouse(DX_Hex *v)
{
    long off;
    if (tk_mouse.row < v->r || tk_mouse.row >= v->r + v->h || tk_mouse.col < v->c || tk_mouse.col >= v->c + v->w)
        return 0;
    if (tk_mouse.event == TK_WHEEL) {
        long place = v->cursor % v->per_row;
        v->top = add_within(v->top, 3L * tk_mouse.wheel * v->per_row, 0, max_top(v));
        if (v->cursor < v->top)
            v->cursor = v->top + place;
        if (v->cursor - v->top >= (long)v->h * v->per_row)
            v->cursor = v->top + (long)(v->h - 1) * v->per_row + place;
        fit(v);
    } else if (tk_mouse.event == TK_PRESS || tk_mouse.event == TK_DOUBLE) {
        off = dx_hex_at(v, tk_mouse.row, tk_mouse.col);
        if (off >= 0)
            dx_hex_go(v, off);
    }
    return 1;
}

int dx_hex_key(DX_Hex *v, int k)
{
    long page = (long)(v->h > 1 ? v->h : 1) * v->per_row;
    switch (k) {
    case TK_LEFT: move(v, -1, 0); break;
    case TK_RIGHT: move(v, 1, 0); break;
    case TK_UP: if (v->cursor >= v->per_row) move(v, -v->per_row, 0); break;
    case TK_DOWN: if (v->per_row < dx_size() - v->cursor) move(v, v->per_row, 0); break;
    case TK_PGUP: move(v, -page, -page); break;
    case TK_PGDN: move(v, page, page); break;
    case TK_HOME: move(v, -(v->cursor % v->per_row), 0); break;
    case TK_END: move(v, v->per_row - 1 - v->cursor % v->per_row, 0); break;
    case TK_CTRL | TK_HOME: dx_hex_go(v, 0); break;
    case TK_CTRL | TK_END: dx_hex_go(v, dx_size() - 1); break;
    case TK_MOUSE: return mouse(v);
    default: return 0;
    }
    return 1;
}

/* A byte as a character for the right half: itself if it is a printable
 * ASCII character (32 to 126), '?' if it can't be read, else '.'. */
static int shown_char(int b)
{
    if (b < 0)
        return '?';
    return b >= 32 && b <= 126 ? b : '.';
}

/* One row: its offset, then each byte that is inside the file, in hex
 * and as a character, in the colour colour gives it (a pointer to a
 * function, called like any other), the cursor's byte lit. */
static void draw_row(const DX_Hex *v, int row, long first, int focus, int (*colour)(long off))
{
    char text[16];
    int p, a = tk_attr[TK_A_TEXT];
    int lit = tk_attr[focus ? TK_A_LISTSEL : TK_A_SELECT];
    snprintf(text, sizeof text, "%08lX", (unsigned long)first);
    tk_text(row, v->c + 1, text, a, 8);
    for (p = 0; p < v->per_row && p < dx_size() - first; p++) {
        long off = first + p;
        int b = dx_byte(off), at = colour && colour(off) >= 0 ? colour(off) : a;
        if (off == v->cursor)
            at = lit;
        if (b < 0)
            snprintf(text, sizeof text, "??");
        else
            snprintf(text, sizeof text, "%02X", b);
        tk_text(row, v->c + hex_col(v, p), text, at, 2);
        tk_put(row, v->c + char_col(v, p), shown_char(b), at);
    }
}

/* Every row of the area that has bytes. The area's other cells are left
 * as they are: the window under it is drawn blank first. */
void dx_hex_draw(const DX_Hex *v, int focus, int (*colour)(long off))
{
    int i;
    for (i = 0; i < v->h; i++) {
        long step = (long)i * v->per_row;
        if (step >= dx_size() - v->top)
            break;                     /* the row would start at or past the end */
        draw_row(v, v->r + i, v->top + step, focus, colour);
    }
}

/* Adds part to out, after two spaces, if it fits in width; returns 0
 * when it did not fit, so the parts after it are left out too. */
static int add_part(char *out, const char *part, int width)
{
    size_t n = strlen(out), sep = n ? 2 : 0;
    if (n + sep + strlen(part) > (size_t)width)
        return 0;
    if (sep)
        strcat(out, "  ");
    strcat(out, part);
    return 1;
}

void dx_hex_status(long off, char *out, int width)
{
    char part[64];
    int b = dx_byte(off);
    out[0] = 0;
    if (dx_failed()) {
        snprintf(part, sizeof part, "Part of the file could not be read: it may have changed.");
        add_part(out, part, width);
        return;
    }
    snprintf(part, sizeof part, "Offset %lX (%ld)", (unsigned long)off, off);
    if (!add_part(out, part, width))
        return;
    if (b < 0)
        snprintf(part, sizeof part, "Byte ??");
    else if (b >= 32 && b <= 126)
        snprintf(part, sizeof part, "Byte %02X (%d) '%c'", b, b, b);
    else
        snprintf(part, sizeof part, "Byte %02X (%d)", b, b);
    if (!add_part(out, part, width))
        return;
    /* dx_has first: dx_u32 adds 3 to off, which must still be in the file. */
    if (!dx_has(off, 2))
        return;
    snprintf(part, sizeof part, "16-bit %u", dx_u16(off));
    if (!add_part(out, part, width) || !dx_has(off, 4))
        return;
    snprintf(part, sizeof part, "32-bit %lu", dx_u32(off));
    add_part(out, part, width);
}
