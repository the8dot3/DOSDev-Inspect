/* Tests of FORMAT.C and the formats: each kind on the smallest valid file
 * made here, on every shorter piece of it (a file cut short), and on
 * headers that lie. A short or wrong file must never give a field outside
 * the file, or a value that is not plain text. */
#include <stdio.h>
#include <string.h>
#include "TESTS.H"
#include "FORMAT.H"

static unsigned char f[1100];          /* the file being made */
static long n;                         /* its size so far */

static void start(void) { memset(f, 0, sizeof f); n = 0; }
static void u8(int v) { f[n++] = (unsigned char)v; }
static void le16(unsigned v) { u8(v & 0xFF); u8(v >> 8 & 0xFF); }
static void le32(unsigned long v) { le16((unsigned)(v & 0xFFFF)); le16((unsigned)(v >> 16 & 0xFFFF)); }
static void be32(unsigned long v) { u8((int)(v >> 24 & 0xFF)); u8((int)(v >> 16 & 0xFF)); u8((int)(v >> 8 & 0xFF)); u8((int)(v & 0xFF)); }
static void str(const char *s) { while (*s) u8(*s++); }
static void put(long at, const char *s) { memcpy(f + at, s, strlen(s)); }

/* Opens the first len bytes of f as a file, and finds its kind. */
static void load(const char *name, long len)
{
    dx_open(t_make(name, f, len));
    dx_format_load();
}

/* The value of the field called name, or "" if there is none. */
static const char *value(const char *name)
{
    const DX_Fields *fs = dx_fields();
    int i;
    for (i = 0; i < fs->n; i++)
        if (!strcmp(fs->f[i].name, name))
            return fs->f[i].value;
    return "";
}

/* 1 if every field in fs is inside the file, after the one before it,
 * has a name of at most 12 characters (the panel's column), and a value
 * that is plain printable text, not empty. */
static int sane_of(const DX_Fields *fs)
{
    int i;
    const char *s;
    if (fs->n < 0 || fs->n > DX_FIELDS)
        return 0;
    for (i = 0; i < fs->n; i++) {
        const DX_Field *x = &fs->f[i];
        if (x->off < 0 || x->len < 1 || x->len > dx_size() - x->off || !x->name[0] || !x->value[0])
            return 0;
        if (strlen(x->name) > 12)
            return 0;
        if (i > 0 && x->off - fs->f[i - 1].off < fs->f[i - 1].len)
            return 0;                  /* in the order of their offsets, none over another */
        for (s = x->value; *s; s++)
            if (*s < 32 || *s > 126)
                return 0;
    }
    for (s = fs->note; *s; s++)
        if (*s < 32 || *s > 126)
            return 0;
    return 1;
}

static int sane(void)
{
    return sane_of(dx_fields());
}

/* Every piece of f shorter than n, from 0 bytes up, opened in turn: the
 * fields of each are sane. Returns how many were not. */
static int every_cut(const char *name)
{
    long full = n, len;
    int bad = 0;
    for (len = 0; len < full; len++) {
        load(name, len);
        if (!sane()) {
            printf("    %s cut to %ld bytes: a field is not sane\n", name, len);
            bad++;
        }
    }
    n = full;
    return bad;
}

static const char *kind(void)
{
    return dx_format() ? dx_format()->name : "none";
}

static void mz(void)
{
    start();
    str("MZ"); le16(64); le16(1); le16(0); le16(2); le16(0); le16(0xFFFF); le16(0); le16(0xB8);
    le16(0); le16(0x10); le16(0); le16(0x1C); le16(0);
    n = 64;
    le16(0x014C); le16(3); le32(86400); le32(0); le32(0); le16(28); le16(0x010F);
    load("PROG.EXE", n);
    CHECK(!strcmp(kind(), "DOS program (MZ)") && sane(), "MZ: found, its fields sane");
    CHECK(!strcmp(value("Pages"), "1 x 512 bytes") && !strcmp(value("Last page"), "64 bytes")
          && !strcmp(value("Header size"), "2 x 16 bytes") && !strcmp(value("CS:IP"), "0000:0010")
          && !strcmp(value("SS:SP"), "0000:00B8"), "...pages, header size, CS:IP and SS:SP");
    CHECK(!strcmp(value("COFF magic"), "014C (i386)") && !strcmp(value("Sections"), "3")
          && !strcmp(value("COFF time"), "1970-01-02 00:00:00") && strstr(dx_fields()->note, "DJGPP"),
          "...a COFF header after the DOS part: a DJGPP program");
    CHECK(every_cut("PROG.EXE") == 0, "...every piece of it cut short: sane");
    load("PROG.EXE", 28);
    CHECK(!strcmp(kind(), "DOS program (MZ)") && !value("COFF magic")[0] && strstr(dx_fields()->note, "no COFF"),
          "...the 28-byte header alone: no COFF, and the note says so");
    f[4] = 0xFF;
    f[5] = 0xFF;
    load("PROG.EXE", n);
    CHECK(sane() && strstr(value("Pages"), "65535") && !value("COFF magic")[0], "...65535 pages in an 84-byte file: sane");
    f[4] = 0;
    f[5] = 0;
    load("PROG.EXE", n);
    CHECK(sane() && !value("COFF magic")[0], "...0 pages: no DOS part, so no COFF either");
    start();
    str("MZ"); le16(10); le16(1);
    f[10] = 0x4C;
    f[11] = 0x01;
    n = 64;
    load("SHORT.EXE", n);
    CHECK(sane() && !value("COFF magic")[0] && strstr(dx_fields()->note, "no COFF"),
          "...a DOS part of 10 bytes, inside the header: no COFF, nothing over the header");
    start();
    str("MZ"); le16(64); le16(1);
    n = 64;
    le16(0x014C); le16(1); le32(0);
    n = 84;
    load("ZERO.EXE", n);
    CHECK(!strcmp(value("COFF time"), "0 (not given)"), "...a COFF time of 0: not given, as DJGPP leaves it");
}

static void sprite(void)
{
    int i;
    unsigned a = 0, b = 0;
    start();
    str("DPSP"); u8(1); u8(16); u8(16); u8(0);
    for (i = 0; i < 256; i++) u8(i % 16);
    for (i = 0; i < 264; i++) { a = (a + f[i]) % 255; b = (b + a) % 255; }
    u8(a); u8(b);
    load("ART.BIN", n);
    CHECK(!strcmp(kind(), "Paint sprite") && sane() && strstr(value("Checksum"), "matches"),
          "Paint: signature, layout and checksum independent of extension");
    CHECK(!strcmp(value("Row 15"), ".123456789ABCDEF") && dx_field_at(263) == dx_field_at(248),
          "Paint: transparent and coloured pixels in the final row");
    CHECK(!every_cut("ART.SPR"), "Paint: every shorter file stays in bounds");
    f[8] = 255;
    load("ART.SPR", n);
    CHECK(value("Row 00")[0] == '?' && strstr(value("Checksum"), "matches"), "Paint: 0 and 255 have the same Fletcher sum, still flag the bad ink");
    f[8] = 16;
    load("ART.SPR", n);
    CHECK(value("Row 00")[0] == '?' && strstr(value("Checksum"), "mismatch"), "Paint: damaged ink and checksum");
    f[4] = 2;
    load("ART.SPR", n);
    CHECK(!value("Row 00")[0] && sane(), "Paint: never decode later versions as v1");
}

static void bmp(void)
{
    start();
    str("BM"); le32(58); le32(0); le32(54);
    le32(40); le32(1); le32(1); le16(1); le16(24); le32(0); le32(4); le32(2835); le32(2835); le32(0); le32(0);
    u8(0); u8(0); u8(255); u8(0);
    load("PIC.BMP", n);
    CHECK(!strcmp(kind(), "BMP picture") && sane(), "BMP: found, sane");
    CHECK(!strcmp(value("Width"), "1") && !strcmp(value("Height"), "1") && !strcmp(value("Bits a pixel"), "24")
          && !strcmp(value("Compression"), "0 (none)") && !strcmp(value("File size"), "58"),
          "...width, height, bits, compression, the size");
    CHECK(every_cut("PIC.BMP") == 0, "...every piece cut short: sane");
    load("PIC.BMP", 20);
    CHECK(!strcmp(kind(), "BMP picture") && strstr(value("Width"), "file ends") && strstr(value("File size"), "the file has 20"),
          "...cut at 20: the width is cut, the size disagrees, and both say so");
    start();
    str("BM"); le32(0xFFFFFFFFUL); le32(0); le32(0xFFFFFFF0UL);
    le32(40); le32(0x7FFFFFFFUL); le32(0x80000000UL); le16(1); le16(32); le32(99); le32(0xFFFFFFFFUL);
    n = 58;
    load("LIES.BMP", n);
    CHECK(sane() && !strcmp(value("Width"), "2147483647") && strstr(value("Height"), "-2147483648")
          && strstr(value("File size"), "4294967295 (the file has 58)") && strstr(value("Pixels at"), "past the end")
          && strstr(value("Compression"), "99"), "a BMP that claims absurd sizes: the numbers, and what is wrong");
    start();
    str("BM"); le32(26); le32(0); le32(26); le32(12); le16(2); le16(3); le16(1); le16(8);
    load("CORE.BMP", n);
    CHECK(!strcmp(kind(), "BMP picture") && !strcmp(value("Width"), "2") && !strcmp(value("Height"), "3")
          && !strcmp(value("Bits a pixel"), "8"), "an old BMP, with the 12-byte header: 16-bit width and height");
}

static void pcx(void)
{
    start();
    u8(10); u8(5); u8(1); u8(8); le16(0); le16(0); le16(319); le16(199); le16(72); le16(72);
    n = 65;
    u8(1); le16(320); le16(1);
    n = 128;
    load("PIC.PCX", n);
    CHECK(!strcmp(kind(), "PCX picture") && sane(), "PCX: found, sane");
    CHECK(!strcmp(value("Version"), "5 (3.0)") && !strcmp(value("Window"), "320x200 at 0,0")
          && !strcmp(value("Planes"), "1") && !strcmp(value("Bytes a line"), "320") && !strcmp(value("Encoding"), "1 (RLE)"),
          "...version, window, planes, bytes a line");
    CHECK(every_cut("PIC.PCX") == 0, "...every piece cut short: sane");
    f[8] = 0;
    f[9] = 0;
    f[4] = 10;
    load("PIC.PCX", n);
    CHECK(sane() && strstr(value("Window"), "no size"), "a window that ends before it starts: no size, and it says so");
}

static void gif(void)
{
    start();
    str("GIF89a"); le16(1); le16(1); u8(0x80); u8(0); u8(0);
    u8(0); u8(0); u8(0); u8(255); u8(255); u8(255); u8(';');
    load("PIC.GIF", n);
    CHECK(!strcmp(kind(), "GIF picture") && sane(), "GIF: found, sane");
    CHECK(!strcmp(value("Version"), "89a") && !strcmp(value("Width"), "1") && strstr(value("Flags"), "2 colours")
          && !strcmp(value("Colour table"), "2 x 3 bytes"), "...version, size, the colour table");
    CHECK(every_cut("PIC.GIF") == 0, "...every piece cut short: sane");
    f[4] = 1;
    load("PIC.GIF", n);
    CHECK(sane() && !strcmp(value("Version"), "8.a"), "a version byte that is not a letter: a dot");
    f[4] = '9';
    f[10] = 0x87;
    load("PIC.GIF", n);
    CHECK(sane() && strstr(value("Flags"), "256 colours") && strstr(value("Colour table"), "file ends"),
          "a table of 256 colours in a 20-byte file: cut, and it says so");
}

static void png(void)
{
    start();
    u8(0x89); str("PNG\r\n"); u8(0x1A); u8('\n');
    be32(13); str("IHDR"); be32(640); be32(480); u8(8); u8(6); u8(0); u8(0); u8(0); be32(0x12345678UL);
    load("PIC.PNG", n);
    CHECK(!strcmp(kind(), "PNG picture") && sane(), "PNG: found, sane");
    CHECK(!strcmp(value("Width"), "640") && !strcmp(value("Height"), "480") && !strcmp(value("Bit depth"), "8")
          && !strcmp(value("Colour type"), "6 (RGB and alpha)") && !strcmp(value("Chunk type"), "IHDR"),
          "...width and height big end first, depth, colour type");
    CHECK(every_cut("PIC.PNG") == 0, "...every piece cut short: sane");
    f[12] = f[13] = f[14] = f[15] = 0;
    load("PIC.PNG", n);
    CHECK(sane() && !strcmp(value("Chunk type"), "(empty)"), "a chunk type of 0 bytes: (empty)");
    put(12, "IHDR");
    f[8] = f[9] = f[10] = f[11] = 0xFF;
    load("PIC.PNG", n);
    CHECK(sane() && strstr(value("Chunk length"), "more than the file holds"), "a chunk length of 4294967295: it says so");
}

static void wav(void)
{
    start();
    str("RIFF"); le32(36); str("WAVE");
    str("fmt "); le32(16); le16(1); le16(1); le32(8000); le32(8000); le16(1); le16(8);
    str("data"); le32(0);
    load("SOUND.WAV", n);
    CHECK(!strcmp(kind(), "WAV sound") && sane(), "WAV: found, sane");
    CHECK(!strcmp(value("Format"), "1 (PCM)") && !strcmp(value("Channels"), "1") && !strcmp(value("Rate"), "8000 a second")
          && !strcmp(value("Bits"), "8") && !strcmp(value("RIFF size"), "36"), "...format, channels, rate, bits");
    CHECK(every_cut("SOUND.WAV") == 0, "...every piece cut short: sane");
    f[16] = f[17] = f[18] = f[19] = 0xFF;
    load("SOUND.WAV", n);
    CHECK(sane() && strstr(dx_fields()->note, "more than the file holds") && !value("Format")[0],
          "a chunk that claims 4 GB: no further, and the note says so");
    f[16] = 1;                         /* "fmt " is 0xFFFFFF01 bytes: still too many */
    f[4] = f[5] = f[6] = f[7] = 0xFF;
    load("SOUND.WAV", n);
    CHECK(sane() && strstr(value("RIFF size"), "the file has 36 after it"), "...a RIFF size that disagrees says so");
}

static void zip(void)
{
    start();
    str("PK"); u8(3); u8(4); le16(20); le16(0); le16(0); le16(0x8C20); le16(0x5B7C); le32(0x8CDC1683UL);
    le32(1); le32(1); le16(5); le16(0); str("A.TXT"); str("x");
    load("ARC.ZIP", n);
    CHECK(!strcmp(kind(), "ZIP archive") && sane(), "ZIP: found, sane");
    CHECK(!strcmp(value("Name"), "A.TXT") && !strcmp(value("Method"), "0 (stored)") && !strcmp(value("Size"), "1")
          && !strcmp(value("Date"), "2025-11-28") && !strcmp(value("Time"), "17:33:00") && !strcmp(value("Needs"), "version 2.0"),
          "...the first file's name, method, size, date and time");
    CHECK(every_cut("ARC.ZIP") == 0, "...every piece cut short: sane");
    f[30] = 0;
    load("ARC.ZIP", n);
    CHECK(sane() && !strcmp(value("Name"), "(empty)"), "a name that starts with a 0 byte: (empty)");
    f[30] = 'A';
    f[26] = f[27] = 0xFF;
    load("ARC.ZIP", n);
    CHECK(sane() && strstr(value("Name length"), "more than the file holds") && strstr(value("Name"), "cut short"),
          "a name length longer than the file: the name is cut at the end, and says so");
}

static void gzip(void)
{
    start();
    u8(0x1F); u8(0x8B); u8(8); u8(8); le32(86400UL * 365); u8(2); u8(3); str("a.tar"); u8(0);
    u8(3); u8(0); le32(0); le32(0);
    load("PKG.GZ", n);
    CHECK(!strcmp(kind(), "gzip file") && sane(), "gzip: found, sane");
    CHECK(!strcmp(value("Method"), "8 (deflate)") && !strcmp(value("Kept name"), "a.tar") && strstr(value("Flags"), "name")
          && !strcmp(value("Time"), "1971-01-01 00:00:00") && !strcmp(value("System"), "3 (Unix)"),
          "...method, flags, time, the kept name");
    CHECK(every_cut("PKG.GZ") == 0, "...every piece cut short: sane");
    f[10] = 0;
    load("PKG.GZ", n);
    CHECK(sane() && !strcmp(value("Kept name"), "(empty)"), "a kept name of no letters: (empty)");
    f[10] = 'a';
    load("PKG.GZ", 13);
    CHECK(sane() && strstr(value("Kept name"), "no end"), "...cut inside the name: it says the name has no end");
}

/* A tar header: the checksum is the sum of its 512 bytes, with the
 * checksum's own 8 counted as spaces, in octal. */
static void tar_sum(void)
{
    unsigned long sum = 0;
    int i;
    memset(f + 148, ' ', 8);
    for (i = 0; i < 512; i++)
        sum += f[i];
    snprintf((char *)f + 148, 8, "%06lo", sum);
    f[155] = ' ';
}

static void tar(void)
{
    start();
    put(0, "A.TXT");
    put(100, "0000644");
    put(108, "0001750");
    put(116, "0001750");
    put(124, "00000000001");
    put(136, "14772173470");
    f[156] = '0';
    put(257, "ustar");
    put(263, "00");
    put(265, "ardenne");
    tar_sum();
    n = 512;
    f[n++] = 'x';
    n = 1024;
    load("FILES.TAR", n);
    CHECK(!strcmp(kind(), "tar archive") && sane(), "tar: found, sane");
    CHECK(!strcmp(value("Name"), "A.TXT") && !strcmp(value("Size"), "1") && !strcmp(value("Mode"), "0644")
          && strstr(value("Check"), "right") && !strcmp(value("Type"), "'0' (a file)")
          && !strcmp(value("Owner name"), "ardenne"), "...name, size, mode, the check");
    CHECK(every_cut("FILES.TAR") == 0, "...every piece cut short: sane");
    load("FILES.TAR", 300);
    CHECK(!strcmp(kind(), "tar archive") && strstr(value("Check"), "cut short"), "...cut at 300: its check can't be made, and it says so");
    put(124, "000012x4500");
    tar_sum();
    load("FILES.TAR", n);
    CHECK(sane() && strstr(value("Size"), "not a number"), "a size with junk in it: not a number");
    put(124, "77777777777");
    tar_sum();
    load("FILES.TAR", n);
    CHECK(sane() && strstr(value("Size"), "too large"), "a size of 8 GB: too large for DX");
    f[0] = 'B';
    load("FILES.TAR", n);
    CHECK(sane() && strstr(value("Check"), "wrong"), "a header whose check does not add up: wrong");
}

static void others(void)
{
    start();
    str("Hello\r\nWorld\r\n");
    load("HELLO.TXT", n);
    CHECK(!strcmp(kind(), "Text") && dx_fields()->n == 0, "text: found, no fields");
    {
        DX_TextFacts t;
        dx_text_facts(&t);
        CHECK(t.lines == 2 && t.longest == 5 && t.crlf == 2 && t.lf == 0, "...2 lines, the longest 5, CR LF ends");
    }
    start();
    str("one\ntwo three\nfour");
    load("UNIX.TXT", n);
    {
        DX_TextFacts t;
        dx_text_facts(&t);
        CHECK(t.lines == 3 && t.longest == 9 && t.crlf == 0 && t.lf == 2, "...LF ends, the last line without one");
    }
    start();
    n = 100;
    load("ZEROS.BIN", n);
    CHECK(!dx_format() && dx_fields()->n == 0 && dx_field_at(0) == -1, "100 zero bytes: no kind, no fields");
    load("EMPTY.BIN", 0);
    CHECK(!dx_format(), "an empty file: no kind");
    start();
    str("BMW is a car.\n");
    load("CAR.TXT", n);
    CHECK(!strcmp(kind(), "Text"), "a text that starts with BM is text, not a BMP");
}

static void helpers(void)
{
    char s[64];
    DX_Fields fs;
    dx_unix_date(0, s, sizeof s);
    CHECK(!strcmp(s, "1970-01-01 00:00:00"), "dx_unix_date: 0 is 1970-01-01");
    dx_unix_date(951782400UL, s, sizeof s);
    CHECK(!strcmp(s, "2000-02-29 00:00:00"), "...a leap day");
    dx_unix_date(4294967295UL, s, sizeof s);
    CHECK(!strcmp(s, "2106-02-07 06:28:15"), "...the largest 32-bit time");
    start();
    str("abcdefgh");
    load("ABC.BIN", n);
    memset(&fs, 0, sizeof fs);
    dx_add(&fs, 2, 3, "Mid", "%d", 7);
    dx_add(&fs, 6, 5, "End", "%d", 8);
    dx_add(&fs, 8, 1, "Past", "%d", 9);
    dx_add(&fs, -1, 1, "Before", "%d", 9);
    CHECK(fs.n == 2 && fs.f[0].len == 3 && !strcmp(fs.f[0].value, "7"), "dx_add: a field inside the file");
    CHECK(fs.f[1].len == 2 && strstr(fs.f[1].value, "file ends"), "...one that runs past the end is cut, and says so");
    dx_bytes_text(0, 8, s, 5);
    CHECK(!strcmp(s, "a..."), "dx_bytes_text: cut at max, with ...");
    dx_bytes_text(6, 8, s, 20);
    CHECK(!strcmp(s, "gh"), "...stops at the file's end");
    dx_close();
}

/* A small random number generator of our own, so every run, on every
 * computer, makes the same files: the next number from the last, as
 * C's own rand often does, but always this one. */
static unsigned long seed;
static int rnd(int n)
{
    seed = (seed * 1103515245UL + 12345UL) & 0xFFFFFFFFUL;
    return (int)((seed >> 16) % (unsigned long)n);
}

static const DX_Format *const kinds[] = {
    &dx_fmt_mz, &dx_fmt_bmp, &dx_fmt_pcx, &dx_fmt_gif, &dx_fmt_png, &dx_fmt_wav,
    &dx_fmt_zip, &dx_fmt_gzip, &dx_fmt_tar, &dx_fmt_sprite, &dx_fmt_text
};

/* A file that starts as kind k would, with random bytes after its mark:
 * mostly small numbers and zeros, as headers hold, some anything. */
static void random_file(int k)
{
    long i;
    start();
    n = rnd(700);
    for (i = 0; i < (long)sizeof f; i++)
        f[i] = (unsigned char)(rnd(4) == 0 ? rnd(256) : rnd(3) == 0 ? 0 : rnd(16));
    switch (k) {
    case 0: put(0, "MZ"); break;
    case 1: put(0, "BM"); f[14] = (unsigned char)(rnd(2) ? 40 : 12); f[15] = f[16] = f[17] = 0; break;
    case 2: f[0] = 10; f[1] = 5; f[2] = 1; f[3] = 8; break;
    case 3: put(0, "GIF8"); break;
    case 4: f[0] = 0x89; put(1, "PNG\r\n"); f[6] = 0x1A; f[7] = 10; if (rnd(2)) put(12, "IHDR"); break;
    case 5: put(0, "RIFF"); put(8, "WAVE"); if (rnd(2)) put(12, "fmt "); break;
    case 6: put(0, "PK\003\004"); break;
    case 7: f[0] = 0x1F; f[1] = 0x8B; break;
    case 9: put(0, "DPSP"); f[4] = 1; break;
    case 8: put(257, "ustar"); break;
    default: for (i = 0; i < (long)sizeof f; i++) f[i] = (unsigned char)(32 + rnd(95)); break;
    }
}

/* 2200 random files, 200 of each kind. Each is found as whatever kind it
 * looks like, and every kind's fields function is also run on it, kind
 * or not: none may give a field that is not sane. */
static void fuzz(void)
{
    int iter, k, bad_found = 0, bad_any = 0;
    seed = 12345;
    for (iter = 0; iter < 2200; iter++) {
        random_file(iter % 11);
        load("FUZZ.BIN", n);
        if (!sane())
            bad_found++;
        for (k = 0; k < 11; k++) {
            static DX_Fields fs;
            memset(&fs, 0, sizeof fs);
            kinds[k]->fields(&fs);
            if (!sane_of(&fs)) {
                if (!bad_any)
                    printf("    the first: %s on random file %d\n", kinds[k]->name, iter);
                bad_any++;
            }
        }
    }
    CHECK(bad_found == 0, "2200 random headers of every kind: all sane");
    CHECK(bad_any == 0, "...and every kind's fields on every one of them, kind or not: all sane");
}

void test_formats(void)
{
    puts("FORMAT.C and the formats");
    helpers();
    mz();
    sprite();
    bmp();
    pcx();
    gif();
    png();
    wav();
    zip();
    gzip();
    tar();
    others();
    fuzz();
    dx_close();
}
