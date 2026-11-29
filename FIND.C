/* DX - searching bytes, and parsing what was typed.
 *
 * The search is the plainest there is: at each place in the file, compare
 * the pattern's bytes with the file's, one by one, and stop at the first
 * that differs. Most places fail at the first byte, so this is quick
 * enough; cleverer searches skip ahead, but are harder to read.
 *
 * The bytes come from dx_byte, through DX's one buffer, so a match that
 * crosses the buffer's edge is found like any other.
 *
 * dx_find_parse and dx_find are plain C, tested on their own; the end
 * of the file is the dialog that uses them. */
#include <stdio.h>
#include <string.h>
#include "TK.H"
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

/* The test is written i <= last - from, not from + i <= last: from + i
 * could be more than a long holds, when from and i are both near 2 GB.
 * last - from cannot, as from is never above last. */
long dx_find_place(long from, long i, long last)
{
    if (i <= last - from)
        return from + i;
    return i - (last - from) - 1;
}

/* Every place from `from` to the last one the pattern fits in, then from
 * 0 to just before `from`: each place once. After every DX_FIND_STEP
 * places (when i + 1 is a multiple of it), stop is asked. */
long dx_find(const DX_Pattern *p, long from, int (*stop)(void))
{
    long last = dx_size() - p->n, i;
    if (p->n < 1 || last < 0)
        return -1;
    if (from < 0 || from > last)
        from = 0;
    for (i = 0; i <= last; i++) {
        long off = dx_find_place(from, i, last);
        if ((i + 1) % DX_FIND_STEP == 0 && stop && stop())
            return -2;
        if (found_at(p, off))
            return off;
    }
    return -1;
}

/* ---- Find, on the screen -------------------------------------------------------------- */

static char typed[200];                /* what was typed in Find last, offered again */
static char looked_for[200];           /* the text of the pattern Find took last */
static DX_Pattern pattern;             /* ...and what it means */
static int have_pattern;               /* 1 once Find has been given something it took */

void dx_find_forget(void)
{
    typed[0] = looked_for[0] = 0;
    have_pattern = 0;
}

/* While a search runs: 1 if Esc was pressed. tk_peek looks at the key
 * that is waiting and leaves it there; only Esc is taken. Any other key
 * waits for the search to end, and then does what it does. */
static int esc_pressed(void)
{
    if (tk_peek() != TK_ESC)
        return 0;
    tk_key();
    return 1;
}

/* Says, over the screen, that a long search is running. */
static void searching(void)
{
    int w = 40, r = tk_rows / 2 - 2, c = (tk_cols - w) / 2;
    tk_paint();
    tk_frame(r, c, 5, w, "Find");
    tk_text(r + 2, c + 3, "Searching. Esc stops it.", tk_attr[TK_A_DIALOG], w - 6);
    tk_show(0, 0, 0);
}

/* Asks what to find. What was typed is parsed into a pattern of its own
 * first; only when it is right does it take the place of the pattern
 * kept for Find again. A wrong or empty entry, or Esc, leaves that one
 * as it was. Returns 0 when pattern holds something new to find. */
static int ask_pattern(void)
{
    DX_Pattern p;
    const char *why;
    if (tk_input("Find", "Text (capitals ignored), or $ and bytes in hex ($4D 5A)", typed, sizeof typed))
        return -1;
    if (dx_find_parse(typed, &p, &why)) {
        tk_message("Find", why);
        return -1;
    }
    pattern = p;                       /* a struct is copied whole by = */
    snprintf(looked_for, sizeof looked_for, "%s", typed);
    have_pattern = 1;
    return 0;
}

long dx_find_ask(int again, long cursor)
{
    char msg[260];
    long at;
    if (!dx_is_open()) {
        tk_message("Find", "No file is open.");
        return -1;
    }
    if ((!again || !have_pattern) && ask_pattern())
        return -1;
    if (dx_size() > DX_FIND_STEP)
        searching();
    at = dx_find(&pattern, again ? cursor + 1 : cursor, esc_pressed);
    if (at >= 0)
        return at;
    if (at == -1) {
        tk_keys_drop();                /* a key typed during the search must not close the message unread */
        snprintf(msg, sizeof msg, "\"%s\" is not in the file.", looked_for);
    } else                             /* stopped with Esc: the keys after it were typed on purpose */
        snprintf(msg, sizeof msg, "The search was stopped. The cursor is where it was.");
    tk_message("Find", msg);
    return -1;
}
