/* DX - parsing an offset: hex, decimal, or a step from the cursor.
 *
 * What the user types in Go to is text, and text is only characters: '1',
 * 'A', '0'. Turning "1A0" into the number 416 is done a digit at a time:
 * start at 0, and for each digit multiply what you have by the base (16
 * for hex, 10 for decimal) and add the digit. "1A0" is
 * ((0 x 16 + 1) x 16 + 10) x 16 + 0 = 416.
 *
 * Before each multiply, the number is checked against the largest DX
 * takes, so typing twenty Fs says "too large" instead of overflowing a
 * long, which C does not allow.
 *
 * dx_goto_parse is plain C, tested on its own; dx_goto_ask, at the end,
 * is the dialog that uses it. */
#include <ctype.h>
#include <stdio.h>
#include "TK.H"
#include "DX.H"

/* The value of one digit in the base (16 or 10), or -1 if c is not one. */
static int digit(int c, int base)
{
    int v = -1;
    if (c >= '0' && c <= '9')
        v = c - '0';
    else if (c >= 'a' && c <= 'f')
        v = c - 'a' + 10;
    else if (c >= 'A' && c <= 'F')
        v = c - 'A' + 10;
    return v < base ? v : -1;
}

/* Reads the digits at *s in the base into *n, moving *s past them.
 * Returns 0, 1 if there was no digit, or 2 if the number is larger than
 * DX_MAX_OFF. */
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

/* Spaces are skipped before and after; the rest must be the number. */
int dx_goto_parse(const char *s, long cursor, long size, long *out, const char **why)
{
    static char text[96];
    int sign = 0, base = 16, err;
    long n, off;
    *why = text;
    if (size <= 0) {
        snprintf(text, sizeof text, "The file is empty: there is no place to go to.");
        return -1;
    }
    while (*s == ' ')
        s++;
    if (*s == '+' || *s == '-')
        sign = *s++ == '+' ? 1 : -1;
    while (*s == ' ')                  /* "+ 10" as well as "+10" */
        s++;
    if (*s == '#') {
        base = 10;
        s++;
    }
    while (*s == ' ')                  /* "# 416" as well as "#416" */
        s++;
    err = number(&s, base, &n);
    while (*s == ' ')
        s++;
    if (err == 2) {
        snprintf(text, sizeof text, "That number is too large: DX goes up to 7FFFFFFF.");
        return -1;
    }
    if (err == 1 || *s) {
        if (*s)
            snprintf(text, sizeof text, "'%c' is not a %s digit. Type hex (1A0), or # and decimal (#416).",
                     isprint((unsigned char)*s) ? *s : '?', base == 16 ? "hex" : "decimal");
        else
            snprintf(text, sizeof text, "Type an offset: hex (1A0), or # and decimal (#416).");
        return -1;
    }
    /* Both n and cursor are at most DX_MAX_OFF, so cursor + n fits in a
     * long only if it is checked first: n > size - 1 - cursor says the
     * same as cursor + n > size - 1, without the addition. */
    if (sign > 0 && n > size - 1 - cursor) {
        snprintf(text, sizeof text, "That is past the end: the last byte is at %lX.", (unsigned long)(size - 1));
        return -1;
    }
    off = sign == 0 ? n : sign > 0 ? cursor + n : cursor - n;
    if (off < 0) {
        snprintf(text, sizeof text, "That is before the start of the file.");
        return -1;
    }
    if (off > size - 1) {
        snprintf(text, sizeof text, "That is past the end: the last byte is at %lX.", (unsigned long)(size - 1));
        return -1;
    }
    *out = off;
    return 0;
}

/* Search > Go to, on the screen: asks for an offset (offering what was
 * typed last time), and returns 0 with it in *out, or -1 when Esc was
 * pressed or what was typed is wrong (a message has said what). */
int dx_goto_ask(long cursor, long *out)
{
    static char typed[40];
    const char *why;
    if (!dx_is_open()) {
        tk_message("Go to", "No file is open.");
        return -1;
    }
    if (tk_input("Go to", "Offset: hex (1A0), decimal (#416), or +N, -N from here", typed, sizeof typed))
        return -1;
    if (dx_goto_parse(typed, cursor, dx_size(), out, &why) == 0)
        return 0;
    tk_message("Go to", why);
    return -1;
}
