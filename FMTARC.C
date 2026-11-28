/* DX - archives: ZIP, gzip and tar. DX shows the header of the first
 * file in each, not the files inside (that is not in 0.1).
 *
 * Archives hold names and sizes, written by the archive's maker, and a
 * header can say a name is longer than the whole file. Every length here
 * is compared with what is left of the file before it is used. */
#include <stdio.h>
#include <string.h>
#include "DX.H"
#include "FORMAT.H"

/* ---- ZIP ------------------------------------------------------------------------------ */

static int zip_match(void)
{
    return dx_is(0, "PK\003\004");
}

/* DOS keeps a date in 16 bits: the day in bits 0-4, the month in bits
 * 5-8, and the year after 1980 in bits 9-15. d >> 5 moves the month down
 * to bit 0; & 15 (binary 1111) keeps its 4 bits. The time is the same:
 * seconds / 2 in bits 0-4, minutes in 5-10, hours in 11-15. */
static void zip_date(DX_Fields *fs)
{
    unsigned t = dx_u16(10), d = dx_u16(12);
    dx_add(fs, 10, 2, "Time", "%02u:%02u:%02u", t >> 11, (t >> 5) & 63, (t & 31) * 2);
    dx_add(fs, 12, 2, "Date", "%04u-%02u-%02u", (d >> 9) + 1980, (d >> 5) & 15, d & 31);
}

/* The name's length at 26, the extra bytes' length at 28, then the name
 * at 30, name length bytes long; the file may end first. The fields are
 * added in the order of their offsets, so the colours take turns. */
static void zip_name(DX_Fields *fs, unsigned len)
{
    char name[48];
    long left = dx_size() - 30;
    int too_long = left < 0 || len > (unsigned long)left;
    dx_add(fs, 26, 2, "Name length", "%u%s", len, too_long ? " (more than the file holds)" : "");
    dx_add(fs, 28, 2, "Extra length", "%u", dx_u16(28));
    if (left <= 0 || len == 0)
        return;
    dx_bytes_text(30, len, name, sizeof name);
    if (!name[0])
        snprintf(name, sizeof name, "(empty)");
    if (len > (unsigned long)left)
        dx_add(fs, 30, left, "Name", "%.32s (cut short)", name);
    else
        dx_add(fs, 30, len, "Name", "%s", name);
}

static void zip_fields(DX_Fields *fs)
{
    unsigned flags = dx_u16(6), method = dx_u16(8);
    dx_add(fs, 0, 4, "Signature", "PK 03 04");
    dx_add(fs, 4, 2, "Needs", "version %u.%u", dx_u16(4) / 10, dx_u16(4) % 10);
    dx_add(fs, 6, 2, "Flags", "%04X%s%s", flags, flags & 1 ? " (locked)" : "",
           flags & 8 ? " (sizes later)" : "");
    dx_add(fs, 8, 2, "Method", "%u (%s)", method, method == 0 ? "stored" : method == 8 ? "deflate" : "other");
    zip_date(fs);
    dx_add(fs, 14, 4, "CRC-32", "%08lX", dx_u32(14));
    dx_add(fs, 18, 4, "Packed size", "%lu", dx_u32(18));
    dx_add(fs, 22, 4, "Size", "%lu", dx_u32(22));
    zip_name(fs, dx_u16(26));
}

const DX_Format dx_fmt_zip = {
    "ZIP archive", "It starts with PK 03 04, the header of a file in a ZIP.", zip_match, zip_fields
};

/* ---- gzip ----------------------------------------------------------------------------- */

static int gzip_match(void)
{
    return dx_byte(0) == 0x1F && dx_byte(1) == 0x8B;
}

/* The flags' names, for the bits that are set: 1 text, 2 a header check,
 * 4 extra bytes, 8 a name, 16 a comment. */
static void gzip_flags(int f, char *out, size_t n)
{
    static const char *const names[5] = { "text", "check", "extra", "name", "comment" };
    int i;
    snprintf(out, n, "%02X", f);
    for (i = 0; i < 5; i++)
        if (f & (1 << i))
            snprintf(out + strlen(out), n - strlen(out), " %s", names[i]);
}

static const char *gzip_system(int os)
{
    switch (os) {
    case 0: return "FAT (DOS)";
    case 3: return "Unix";
    case 11: return "NTFS";
    case 255: return "not said";
    default: return "another";
    }
}

/* The name the file had, kept after the header when flag 8 is set. It
 * ends with a 0 byte; DX looks for it no further than 255 bytes on. */
static void gzip_name(DX_Fields *fs, long at)
{
    char name[48];
    long len = 0;
    while (len < 255 && dx_byte(at + len) > 0)
        len++;
    dx_bytes_text(at, len, name, sizeof name);
    if (!name[0])
        snprintf(name, sizeof name, "(empty)");
    if (dx_byte(at + len) == 0)
        dx_add(fs, at, len + 1, "Kept name", "%s", name);
    else if (len > 0 && at + len >= dx_size())
        dx_add(fs, at, len, "Kept name", "%.32s (no end: the file is cut short)", name);
    else if (len > 0)
        dx_add(fs, at, len, "Kept name", "%.32s (no end in 255 bytes)", name);
}

static void gzip_fields(DX_Fields *fs)
{
    int flags = dx_byte(3) < 0 ? 0 : dx_byte(3);
    char text[64];
    long at = 10;
    gzip_flags(flags, text, sizeof text);
    dx_add(fs, 0, 2, "Signature", "1F 8B");
    dx_add(fs, 2, 1, "Method", "%d (%s)", dx_byte(2), dx_byte(2) == 8 ? "deflate" : "not one DX knows");
    dx_add(fs, 3, 1, "Flags", "%s", text);
    if (dx_u32(4) == 0)
        snprintf(text, sizeof text, "0 (not given)");
    else
        dx_unix_date(dx_u32(4), text, sizeof text);
    dx_add(fs, 4, 4, "Time", "%s", text);
    dx_add(fs, 8, 1, "Extra flags", "%d", dx_byte(8));
    dx_add(fs, 9, 1, "System", "%d (%s)", dx_byte(9), gzip_system(dx_byte(9)));
    if (flags & 4) {
        dx_add(fs, 10, 2, "Extra length", "%u", dx_u16(10));
        at = 12 + (long)dx_u16(10);
    }
    if (flags & 8)
        gzip_name(fs, at);
    snprintf(fs->note, sizeof fs->note, "A .ddev package is a gzip file, with a tar file inside.");
}

const DX_Format dx_fmt_gzip = {
    "gzip file", "It starts with 1F 8B, the mark of gzip.", gzip_match, gzip_fields
};

/* ---- tar ------------------------------------------------------------------------------ */

/* A number in octal (base 8), as tar writes them: digits 0 to 7, maybe
 * spaces before, ending with a space, a 0 byte or the field's end.
 * Returns 0 with the number in *v, -1 if anything else is there, -2 if
 * it is larger than DX_MAX_OFF. Each digit multiplies by 8: a shift of 3
 * bits (v << 3 is v x 8). */
static int octal(long off, int n, long *v)
{
    int i = 0, any = 0;
    *v = 0;
    while (i < n && dx_byte(off + i) == ' ')
        i++;
    for (; i < n; i++) {
        int b = dx_byte(off + i);
        if (b == 0 || b == ' ')
            break;
        if (b < '0' || b > '7')
            return -1;
        if (*v > DX_MAX_OFF >> 3)
            return -2;
        *v = *v << 3 | (b - '0');
        any = 1;
    }
    return any ? 0 : -1;
}

/* An octal field, as a field: its number (in decimal, or in octal as
 * tar wrote it when in_octal is 1), or what is wrong with it. */
static void octal_field(DX_Fields *fs, long off, int n, const char *name, int in_octal)
{
    long v;
    int r = octal(off, n, &v);
    if (r == 0 && in_octal)
        dx_add(fs, off, n, name, "%04lo", (unsigned long)v);
    else if (r == 0)
        dx_add(fs, off, n, name, "%ld", v);
    else
        dx_add(fs, off, n, name, r == -2 ? "(too large for DX)" : "(not a number)");
}

/* The check: the sum of the header's 512 bytes, with its own 8 bytes
 * counted as spaces. -1 if the header is cut short. */
static long tar_sum(void)
{
    long sum = 0, i;
    if (!dx_has(0, 512))
        return -1;
    for (i = 0; i < 512; i++)
        sum += i >= 148 && i < 156 ? ' ' : dx_byte(i);
    return sum;
}

/* "ustar" at 257 (tar since 1988); or, for older tars, a check that adds up. */
static int tar_match(void)
{
    long check;
    if (dx_is(257, "ustar"))
        return 1;
    return tar_sum() > 0 && octal(148, 8, &check) == 0 && check == tar_sum();
}

static void tar_check(DX_Fields *fs)
{
    long want, sum = tar_sum();
    if (octal(148, 8, &want) != 0)
        dx_add(fs, 148, 8, "Check", "(not a number)");
    else if (sum < 0)
        dx_add(fs, 148, 8, "Check", "%ld (the header is cut short)", want);
    else if (sum == want)
        dx_add(fs, 148, 8, "Check", "%ld (right)", want);
    else
        dx_add(fs, 148, 8, "Check", "%ld (wrong: the header adds up to %ld)", want, sum);
}

static const char *tar_type(int t)
{
    switch (t) {
    case 0: case '0': return "a file";
    case '1': return "hard link";
    case '2': return "link";
    case '5': return "a folder";
    default: return "another kind";
    }
}

static void tar_text(DX_Fields *fs, long off, int n, const char *name)
{
    char s[48];
    dx_bytes_text(off, n, s, sizeof s);
    if (s[0])
        dx_add(fs, off, n, name, "%s", s);
}

static void tar_fields(DX_Fields *fs)
{
    long t;
    char date[24];
    int type = dx_byte(156);
    tar_text(fs, 0, 100, "Name");
    octal_field(fs, 100, 8, "Mode", 1);
    octal_field(fs, 108, 8, "Owner", 0);
    octal_field(fs, 116, 8, "Group", 0);
    octal_field(fs, 124, 12, "Size", 0);
    if (octal(136, 12, &t) == 0) {
        dx_unix_date((unsigned long)t, date, sizeof date);
        dx_add(fs, 136, 12, "Time", "%s", date);
    } else
        octal_field(fs, 136, 12, "Time", 0);
    tar_check(fs);
    dx_add(fs, 156, 1, "Type", "'%c' (%s)", type >= 32 && type <= 126 ? type : '.', tar_type(type));
    tar_text(fs, 157, 100, "Link to");
    tar_text(fs, 257, 6, "Magic");
    tar_text(fs, 263, 2, "Version");
    tar_text(fs, 265, 32, "Owner name");
    tar_text(fs, 297, 32, "Group name");
}

const DX_Format dx_fmt_tar = {
    "tar archive", "It has ustar at 257, or the check of its first 512 bytes adds up.", tar_match, tar_fields
};
