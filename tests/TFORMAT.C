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

/* 1 if every field is inside the file, after the one before it, has a
 * name, and its value is plain printable text. */
static int sane(void)
{
    const DX_Fields *fs = dx_fields();
    int i;
    const char *s;
    if (fs->n < 0 || fs->n > DX_FIELDS)
        return 0;
    for (i = 0; i < fs->n; i++) {
        const DX_Field *x = &fs->f[i];
        if (x->off < 0 || x->len < 1 || x->off + x->len > dx_size() || !x->name[0] || !x->value[0])
            return 0;
        if (i > 0 && x->off < fs->f[i - 1].off + fs->f[i - 1].len)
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
    CHECK(!strcmp(value("Pages"), "1 of 512 bytes") && !strcmp(value("Last page"), "64 bytes")
          && !strcmp(value("Header size"), "2 paragraphs (32 bytes)") && !strcmp(value("CS:IP"), "0000:0010")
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
    CHECK(!strcmp(value("Version"), "5 (3.0)") && !strcmp(value("Window"), "0,0 to 319,199 (320 x 200)")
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
          && !strcmp(value("Colour table"), "2 colours, 6 bytes"), "...version, size, the colour table");
    CHECK(every_cut("PIC.GIF") == 0, "...every piece cut short: sane");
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

void test_formats(void)
{
    puts("FORMAT.C and the formats");
    helpers();
    mz();
    bmp();
    pcx();
    gif();
    png();
    wav();
    zip();
    gzip();
    tar();
    others();
    dx_close();
}
