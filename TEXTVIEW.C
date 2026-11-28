/* DX - the text view: finding lines in bytes, and scrolling both ways.
 *
 * A file does not know where its lines are: they are only bytes, with a
 * line feed (LF, byte 10) at the end of each line. To show line 500, a
 * program must find it. DX never counts lines from the start; it keeps
 * the offset where the top line starts, and finds its neighbours:
 *
 *   the next line starts after the next LF (dx_line_next);
 *   the line that holds a byte starts after the LF before it
 *   (dx_line_start), and the line before the top one is the line that
 *   holds the byte just before the top (dx_line_prev).
 *
 * A line longer than DX_LINE_MAX bytes is shown as pieces of DX_LINE_MAX
 * bytes, counted from the line's real start, so going down and coming
 * back up meets the same pieces. Finding a line's real start scans back
 * to the LF before it, which takes longer the longer the line is. */
#include <stdio.h>
#include <string.h>
#include "TK.H"
#include "DX.H"

#define LF 10
#define CR 13

/* Where the line holding off starts: after the LF before off (or at 0),
 * and then on in steps of DX_LINE_MAX, as long lines are cut. */
long dx_line_start(long off)
{
    long real = off;
    if (off <= 0)
        return 0;
    while (real > 0 && dx_byte(real - 1) != LF)
        real--;
    return real + (off - real) / DX_LINE_MAX * DX_LINE_MAX;
}

/* After the first LF from start, but no further than DX_LINE_MAX bytes
 * on, nor than the end. */
long dx_line_next(long start)
{
    long end = start + DX_LINE_MAX, off;
    if (end > dx_size())
        end = dx_size();
    for (off = start; off < end; off++)
        if (dx_byte(off) == LF)
            return off + 1;
    return end;
}

long dx_line_prev(long start)
{
    return start <= 0 ? 0 : dx_line_start(start - 1);
}

/* The top that puts the file's last line on the area's last row. */
static long last_top(const DX_Text *v)
{
    long top = dx_size() > 0 ? dx_line_start(dx_size() - 1) : 0;
    int i;
    for (i = 1; i < v->h && top > 0; i++)
        top = dx_line_prev(top);
    return top;
}

void dx_text_place(DX_Text *v, int r, int c, int h, int w)
{
    v->r = r;
    v->c = c;
    v->h = h;
    v->w = w;
    if (v->top > last_top(v))
        v->top = last_top(v);
}

void dx_text_go(DX_Text *v, long off)
{
    v->top = dx_line_start(off < dx_size() ? off : dx_size() - 1);
    if (v->top > last_top(v))
        v->top = last_top(v);
    if (v->top < 0)
        v->top = 0;
}

/* Moves the top n lines down (n > 0) or up (n < 0), stopping at the first
 * line, or where the last line is on the bottom row. */
static void scroll(DX_Text *v, int n)
{
    long stop = last_top(v);
    for (; n > 0 && v->top < stop; n--)
        v->top = dx_line_next(v->top);
    for (; n < 0 && v->top > 0; n++)
        v->top = dx_line_prev(v->top);
}

int dx_text_key(DX_Text *v, int k)
{
    int page = v->h > 1 ? v->h : 1;
    switch (k) {
    case TK_UP: scroll(v, -1); break;
    case TK_DOWN: scroll(v, 1); break;
    case TK_PGUP: scroll(v, -page); break;
    case TK_PGDN: scroll(v, page); break;
    case TK_CTRL | TK_HOME: v->top = 0; break;
    case TK_CTRL | TK_END: v->top = last_top(v); break;
    case TK_LEFT: if (v->left > 0) v->left--; break;
    case TK_RIGHT: if (v->left < DX_LINE_MAX * DX_TAB) v->left++; break;
    case TK_HOME: v->left = 0; break;
    case TK_MOUSE:
        if (tk_mouse.event != TK_WHEEL || tk_mouse.row < v->r || tk_mouse.row >= v->r + v->h)
            return 0;
        scroll(v, 3 * tk_mouse.wheel);
        break;
    default: return 0;
    }
    return 1;
}

int dx_text_shows(const DX_Text *v, long off)
{
    long start = v->top;
    int i;
    for (i = 0; i < v->h && start < dx_size(); i++) {
        long next = dx_line_next(start);
        if (off >= start && off < next)
            return 1;
        start = next;
    }
    return 0;
}

/* One line, from its start to its next: each byte becomes one cell, or
 * for a tab, spaces up to the next multiple of DX_TAB. The CR of a CR LF
 * and the LF are not shown; any other byte that is not printable ASCII
 * is a dot. Only the columns from v->left that fit are drawn. */
static void draw_line(const DX_Text *v, int row, long start, long next, long mark)
{
    long off, col = 0, last = v->left + v->w - 1;
    int a = tk_attr[TK_A_TEXT], lit = tk_attr[TK_A_LISTSEL];
    for (off = start; off < next && col < last; off++) {
        int b = dx_byte(off), n = 1, ch, i;
        if (b == LF || (b == CR && off + 1 < next && dx_byte(off + 1) == LF))
            continue;
        ch = b >= 32 && b <= 126 ? b : b < 0 ? '?' : '.';
        if (b == '\t') {
            ch = ' ';
            n = DX_TAB - (int)(col % DX_TAB);
        }
        for (i = 0; i < n; i++, col++)
            if (col >= v->left && col < last)
                tk_put(row, v->c + 1 + (int)(col - v->left), ch, off == mark ? lit : a);
    }
}

void dx_text_draw(const DX_Text *v, long mark)
{
    long start = v->top;
    int i;
    for (i = 0; i < v->h && start < dx_size(); i++) {
        long next = dx_line_next(start);
        draw_line(v, v->r + i, start, next, mark);
        start = next;
    }
}

void dx_text_status(const DX_Text *v, char *out, int width)
{
    char s[96];
    if (v->left > 0)
        snprintf(s, sizeof s, "Top line at offset %lX (%ld)  From column %ld", (unsigned long)v->top, v->top,
                 v->left + 1);
    else
        snprintf(s, sizeof s, "Top line at offset %lX (%ld)", (unsigned long)v->top, v->top);
    snprintf(out, (size_t)(width > 0 ? width + 1 : 1), "%s", s);
}
