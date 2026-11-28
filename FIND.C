/* DX - searching bytes, and parsing what was typed.
 *
 * The search is the plainest there is: at each place in the file, compare
 * the pattern's bytes with the file's, one by one, and stop at the first
 * that differs. Most places fail at the first byte, so this is quick
 * enough; cleverer searches skip ahead, but are harder to read.
 *
 * The bytes come from dx_byte, through DX's one buffer, so a match that
 * crosses the buffer's edge is found like any other. */
#include <stdio.h>
#include <string.h>
#include "DX.H"

/* A byte with capitals made small: 'A' to 'Z' only, as in ASCII. */
static int small(int b)
{
    return b >= 'A' && b <= 'Z' ? b - 'A' + 'a' : b;
}

/* The value of a hex digit, or -1. */
static int hex_digit(int c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

/* "$4D 5A": pairs of hex digits, with spaces between bytes or not. */
static int parse_hex(const char *s, DX_Pattern *p, const char **why)
{
    static char text[80];
    *why = text;
    while (*s) {
        int hi, lo;
        if (*s == ' ') {
            s++;
            continue;
        }
        hi = hex_digit((unsigned char)s[0]);
        lo = hi < 0 || !s[1] ? -1 : hex_digit((unsigned char)s[1]);
        if (hi < 0 || lo < 0) {
            const char *bad = hi < 0 ? s : s + 1;
            if (*bad && *bad != ' ')
                snprintf(text, sizeof text, "'%c' is not a hex digit. Bytes are two digits each: $4D 5A.", *bad);
            else
                snprintf(text, sizeof text, "Each byte is two hex digits: $4D 5A, not $4D 5.");
            return -1;
        }
        if (p->n == DX_FIND_MAX) {
            snprintf(text, sizeof text, "DX finds at most %d bytes at a time.", DX_FIND_MAX);
            return -1;
        }
        p->b[p->n++] = (unsigned char)(hi * 16 + lo);
        s += 2;
    }
    return 0;
}

int dx_find_parse(const char *s, DX_Pattern *p, const char **why)
{
    static char text[80];
    size_t n;
    memset(p, 0, sizeof *p);
    *why = text;
    if (s[0] == '$') {
        if (parse_hex(s + 1, p, why))
            return -1;
    } else {
        n = strlen(s);
        if (n > DX_FIND_MAX) {
            snprintf(text, sizeof text, "DX finds at most %d bytes at a time.", DX_FIND_MAX);
            return -1;
        }
        memcpy(p->b, s, n);
        p->n = (int)n;
        p->nocase = 1;
    }
    if (p->n == 0) {
        snprintf(text, sizeof text, "Type the text to find, or $ and bytes in hex ($4D 5A).");
        return -1;
    }
    return 0;
}

/* 1 if the pattern is at off. The caller has checked it fits in the file. */
static int found_at(const DX_Pattern *p, long off)
{
    int i;
    for (i = 0; i < p->n; i++) {
        int b = dx_byte(off + i), want = p->b[i];
        if (p->nocase) {
            b = small(b);
            want = small(want);
        }
        if (b != want)
            return 0;
    }
    return 1;
}

/* Every place from `from` to the last one the pattern fits in, then from
 * 0 to just before `from`: each place once. count goes up at each place,
 * and every DX_FIND_STEP places stop is asked. */
long dx_find(const DX_Pattern *p, long from, int (*stop)(void))
{
    long last = dx_size() - p->n, off, count = 0, i;
    if (p->n < 1 || last < 0)
        return -1;
    if (from < 0 || from > last)
        from = 0;
    for (i = 0; i <= last; i++) {
        off = from + i <= last ? from + i : from + i - (last + 1);
        if (++count % DX_FIND_STEP == 0 && stop && stop())
            return -2;
        if (found_at(p, off))
            return off;
    }
    return -1;
}
