/* DX - reading a large file through a small window.
 *
 * A file can be far bigger than the memory DX wants to use, so DX never
 * loads it whole. It keeps one piece of DX_BUF (4096) bytes in memory,
 * and remembers where in the file that piece starts. dx_byte(off) answers
 * from the piece when off is inside it; otherwise it reads the piece that
 * holds off, and answers from that.
 *
 * Pieces always start at a multiple of DX_BUF: 0, 4096, 8192 ... So the
 * piece that holds off starts at off - off % DX_BUF, wherever DX came
 * from, and reading backwards costs one read for each piece, as reading
 * forwards does.
 *
 * The file is opened "rb": for reading only, and as bytes ("b"), so that
 * the C library on DOS never turns CR LF into LF or stops at Ctrl+Z. */
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "TK.H"
#include "DX.H"

static FILE *file;                     /* the open file, or NULL */
static char name[TK_PATH];             /* its whole path, "D:\PROJ\MAIN.EXE" */
static long size;                      /* its size when it was opened */
static unsigned char buf[DX_BUF];      /* one piece of it */
static long buf_start = -1;            /* where that piece starts in the file; -1: none read yet */
static long buf_len;                   /* how many bytes of buf hold the file (the last piece is short) */
static int failed;                     /* a read failed since the file was opened */
static long reads;                     /* pieces read, ever */

/* The size of an open file: go to its end, and ask where that is. ftell
 * answers -1 when it can't say (a file over 2 GB on DOS, for one). The
 * file is left at its start. */
static long size_of(FILE *f)
{
    long n;
    if (fseek(f, 0L, SEEK_END) != 0)
        return -1;
    n = ftell(f);
    if (fseek(f, 0L, SEEK_SET) != 0)
        return -1;
    return n;
}

/* A path made whole, as DOS writes it, with no . or .. left in it:
 *   MAIN.EXE, .\MAIN.EXE   in the folder DOS is in: D:\PROJ\MAIN.EXE
 *   ..\MAIN.EXE            the folder above it
 *   A:PIC.BMP, A:..\X      on drive A, from that drive's own folder
 *   \X\Y                   on the drive DOS is on
 *   X:\..., X:/...         as it is
 * / is taken as \, and a .. at a drive's top stays there, as DOS does.
 * So the title says where the file is, and File > Open starts in its
 * folder however DX was started (DX MAIN.EXE, from DS, from DOSDev). */
static void whole_path(const char *path, char *out)
{
    char joined[2 * TK_PATH], here[TK_PATH], *part, *rest;
    size_t n;
    int i;
    if (isalpha((unsigned char)path[0]) && path[1] == ':' && (path[2] == '\\' || path[2] == '/'))
        snprintf(joined, sizeof joined, "%s", path);
    else if (isalpha((unsigned char)path[0]) && path[1] == ':') {
        tk_drive_dir(path[0], here);   /* A:PIC.BMP: drive A's own folder */
        snprintf(joined, sizeof joined, "%s\\%s", here, path + 2);
    } else {
        tk_cwd(here);                  /* "D:\PROJ" */
        if (path[0] == '\\' || path[0] == '/')
            snprintf(joined, sizeof joined, "%c:%s", here[0], path);
        else
            snprintf(joined, sizeof joined, "%s\\%s", here, path);
    }
    for (i = 0; joined[i]; i++)
        if (joined[i] == '/')
            joined[i] = '\\';
    /* "X:" then each part: . and empty parts go, .. takes the last off */
    snprintf(out, TK_PATH, "%c:", toupper((unsigned char)joined[0]));
    n = 2;
    for (part = joined + 2; part; part = rest) {
        rest = strchr(part, '\\');
        if (rest)
            *rest++ = 0;
        if (!part[0] || !strcmp(part, "."))
            continue;
        if (!strcmp(part, "..")) {
            while (n > 2 && out[n - 1] != '\\')
                n--;
            if (n > 2)
                n--;
            out[n] = 0;
            continue;
        }
        if (n + 1 + strlen(part) >= TK_PATH) {   /* too long: as typed, and opening it will say */
            snprintf(out, TK_PATH, "%s", path);
            return;
        }
        out[n++] = '\\';
        strcpy(out + n, part);
        n += strlen(part);
    }
    if (n == 2) {                      /* the drive's top: X:\ */
        out[2] = '\\';
        out[3] = 0;
    }
    if (path[0] && (path[strlen(path) - 1] == '\\' || path[strlen(path) - 1] == '/') && n > 2 && n + 1 < TK_PATH) {
        out[n++] = '\\';             /* NAME\ is a folder's name, never a file's: kept, so it can't open */
        out[n] = 0;
    }
}

/* Opens path for reading. The new file is opened first, and only when
 * that worked is the old one closed: a name typed wrong leaves the file
 * the user had. */
int dx_open(const char *path)
{
    char whole[TK_PATH];
    TK_Entry e;
    FILE *f;
    long n;
    whole_path(path, whole);
    if (!tk_stat(whole, &e) && (e.attr & TK_FA_DIR))
        return -1;                     /* a folder, never a file (DX "", DX ..\\) */
    f = tk_fopen(whole, "rb");
    if (!f)
        return -1;
    /* C's library keeps a buffer of its own for each file. DX has one
     * already (buf), so C's is turned off: every read then reads the
     * file as it is now, and the bytes are not kept twice. */
    setvbuf(f, NULL, _IONBF, 0);
    n = size_of(f);
    if (n < 0) {
        fclose(f);                     /* every way out closes what it opened */
        return -1;
    }
    dx_close();
    file = f;
    size = n;
    snprintf(name, sizeof name, "%s", whole);
    return 0;
}

/* Closes the file, and forgets everything about it: its piece, its
 * size, and any failure. */
void dx_close(void)
{
    if (file)
        fclose(file);
    file = NULL;
    name[0] = 0;
    size = 0;
    buf_start = -1;
    buf_len = 0;
    failed = 0;
}

/* The tests count the calls of dx_byte and dx_read, so a change that
 * makes a picture cost a call a byte again shows. In DX itself the
 * count is nothing at all: count_call is empty. */
#ifdef DX_TEST
static long calls;
static void count_call(void) { calls++; }
long dx_calls(void) { return calls; }
#else
static void count_call(void) { }
#endif

#ifdef DX_TEST
/* For the tests only (tests/run.sh defines DX_TEST): a file of any size,
 * even LONG_MAX, without one on the disk. Every byte is -1, as if it
 * could not be read, so the sanitizers can watch the arithmetic of the
 * views and searches at the largest offsets. */
void dx_pretend(long n)
{
    dx_close();
    size = n;
}
#endif

int dx_is_open(void) { return file != NULL; }
long dx_size(void) { return size; }
const char *dx_name(void) { return name; }
int dx_failed(void) { return failed; }
long dx_reads(void) { return reads; }

/* Reads the piece that starts at start into buf. fread may give fewer
 * bytes than asked: at the end of the file, or when the file has shrunk
 * since it was opened. buf_len says how many came. */
static void read_piece(long start)
{
    reads++;
    buf_start = start;
    buf_len = 0;
    clearerr(file);                    /* forget an earlier failure, and try again */
    if (fseek(file, start, SEEK_SET) == 0)
        buf_len = (long)fread(buf, 1, DX_BUF, file);
}

/* dx_byte loads the piece that holds each byte; memcpy then copies as
 * much of that piece as is wanted at once, instead of a call a byte. */
long dx_read(long off, unsigned char *out, long n)
{
    long done = 0;
    count_call();
    while (done < n && dx_byte(off + done) >= 0) {
        long at = off + done - buf_start, chunk = buf_len - at;
        if (chunk > n - done)
            chunk = n - done;
        memcpy(out + done, buf + at, (size_t)chunk);
        done += chunk;
    }
    return done;
}

/* The byte at off: from the piece in memory, or from the piece that
 * holds it, read now. Never from outside the file: off is checked
 * against the size first, and against what the read really gave. */
int dx_byte(long off)
{
    count_call();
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
