/* DX - a table of formats: structs with function pointers.
 *
 * Each kind of file DX knows is one DX_Format (FORMAT.H): a name, and two
 * functions. The table below lists them, and dx_format_load tries each
 * one's match in turn; the first that says yes is the file's kind, and
 * its fields function lists the header's fields.
 *
 * The rest of DX never names a kind: it calls through the pointers in
 * the table. So a new kind needs no change anywhere else.
 *
 * This file also holds what the kinds share: dx_add, which keeps every
 * field inside the file, and small helpers for text and dates. */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "DX.H"
#include "FORMAT.H"

/* The table, in the order the kinds are tried. Text is last: many
 * files of other kinds start with a few letters too. */
static const DX_Format *const table[] = {
    &dx_fmt_mz, &dx_fmt_sprite, &dx_fmt_bmp, &dx_fmt_pcx,
    &dx_fmt_gif, &dx_fmt_png, &dx_fmt_wav,
    &dx_fmt_zip, &dx_fmt_gzip, &dx_fmt_tar, &dx_fmt_text, NULL
};

static const DX_Format *found;         /* the open file's kind, or NULL */
static DX_Fields fields;               /* its fields */

void dx_format_load(void)
{
    int i;
    memset(&fields, 0, sizeof fields);
    found = NULL;
    for (i = 0; table[i]; i++)
        if (table[i]->match()) {
            found = table[i];
            found->fields(&fields);
            return;
        }
}

const DX_Format *dx_format(void) { return found; }
const DX_Fields *dx_fields(void) { return &fields; }

/* The first field that holds off. dx_add takes fields only in the order
 * of their offsets, none over another, so the first is the only one. */
int dx_field_at(long off)
{
    int i;
    for (i = 0; i < fields.n; i++)
        if (off >= fields.f[i].off && off - fields.f[i].off < fields.f[i].len)
            return i;
    return -1;
}

/* The "..." after fmt is any number of values, as for printf. va_list
 * and vsnprintf (stdarg.h) hand them on to printf's way of writing. */
void dx_add(DX_Fields *fs, long off, long len, const char *name, const char *fmt, ...)
{
    DX_Field *x;
    va_list ap;
    if (fs->n == DX_FIELDS || off < 0 || off >= dx_size() || len < 1)
        return;
    if (fs->n > 0 && off - fs->f[fs->n - 1].off < fs->f[fs->n - 1].len)
        return;                        /* it would start before the last field ends: left out */
    x = &fs->f[fs->n++];
    x->off = off;
    x->len = len;
    snprintf(x->name, sizeof x->name, "%s", name);
    if (len > dx_size() - off) {       /* not off + len > size: off + len could overflow */
        x->len = dx_size() - off;
        snprintf(x->value, sizeof x->value, "(the file ends here)");
        return;
    }
    va_start(ap, fmt);
    vsnprintf(x->value, sizeof x->value, fmt, ap);
    va_end(ap);
}

void dx_add_text(DX_Fields *fs, long off, long len, const char *name)
{
    char s[48];
    dx_bytes_text(off, len, s, sizeof s);
    dx_add(fs, off, len, name, "%s", s[0] ? s : "(empty)");
}

int dx_is(long off, const char *s)
{
    for (; *s; s++, off++)
        if (dx_byte(off) != (unsigned char)*s)
            return 0;
    return 1;
}

void dx_bytes_text(long off, long n, char *out, int max)
{
    int i = 0;
    long k;
    for (k = 0; k < n && dx_byte(off + k) > 0; k++) {
        int b = dx_byte(off + k);
        if (i == max - 1) {            /* no room left: end with ... */
            i = max - 4 > 0 ? max - 4 : 0;
            strcpy(out + i, "...");
            return;
        }
        out[i++] = (char)(b >= 32 && b <= 126 ? b : '.');
    }
    out[i] = 0;
}

/* 1 if year is a leap year: every fourth, but not every hundredth, but
 * every four hundredth. */
static int leap(unsigned long year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

/* The days are counted off year by year from 1970, then month by month;
 * what is left is the day of the month. Slow next to a formula, but each
 * step can be checked by hand. */
void dx_unix_date(unsigned long t, char *out, int max)
{
    static const int month_days[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    unsigned long days = t / 86400, secs = t % 86400, year = 1970;
    int month = 0;
    while (days >= (leap(year) ? 366UL : 365UL)) {
        days -= leap(year) ? 366 : 365;
        year++;
    }
    while (days >= (unsigned long)(month_days[month] + (month == 1 && leap(year)))) {
        days -= (unsigned long)(month_days[month] + (month == 1 && leap(year)));
        month++;
    }
    snprintf(out, (size_t)max, "%04lu-%02d-%02lu %02lu:%02lu:%02lu", year, month + 1, days + 1, secs / 3600,
             secs / 60 % 60, secs % 60);
}
