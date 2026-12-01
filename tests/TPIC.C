/* Tests of the pictures: PICTURE.C, PICBMP.C and PICPCX.C on tiny
 * pictures made here (every kind DX shows, every piece of each cut
 * short, headers that lie, and random ones), PICVIEW.C's choices and
 * keys, and F9 through tests/PICHOST.C, the stand-in for the screen. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "TESTS.H"
#include "PICTURE.H"

static unsigned char f[20000];         /* the file being made */
static long n;

static void start(void) { memset(f, 0, sizeof f); n = 0; }
static void u8(int v) { f[n++] = (unsigned char)v; }
static void le16(unsigned v) { u8(v & 0xFF); u8(v >> 8 & 0xFF); }
static void le32(unsigned long v) { le16((unsigned)(v & 0xFFFF)); le16((unsigned)(v >> 16 & 0xFFFF)); }

/* The picture of the first len bytes of f: its info (0 or -1, as
 * dx_pic_info), and when it can be shown, its pixels and palette in
 * pix (malloc'd exactly w x h, so the sanitizer sees a byte too far) and
 * pal. */
static unsigned char *pix, pal[768];
static DX_PicInfo info;
static int picture(const char *name, long len)
{
    int r;
    free(pix);
    pix = NULL;
    dx_open(t_make(name, f, len));
    r = dx_pic_info(&info);
    if (r == 0) {
        pix = malloc((size_t)(info.w * info.h));
        memset(pix, 0xEE, (size_t)(info.w * info.h));
        if (dx_pic_decode(&info, pix, pal) != 0)
            r = -2;
    }
    return r;
}

/* A BMP's two headers (Windows' 40-byte one): w x h (h < 0: top row
 * first), bits a pixel, compression, colours in the palette. */
static void bmp_head(long w, long h, int bits, int comp, int colours)
{
    start();
    u8('B'); u8('M'); le32(0); le32(0); le32(54 + 4L * colours);
    le32(40); le32((unsigned long)w); le32((unsigned long)h); le16(1); le16((unsigned)bits); le32((unsigned long)comp);
    le32(0); le32(2835); le32(2835); le32((unsigned long)colours); le32(0);
}

/* Palette colour i of a test: easy to check. */
static void bmp_pal(int colours)
{
    int i;
    for (i = 0; i < colours; i++) {
        u8(i * 30); u8(i * 20); u8(i * 10); u8(0);    /* blue, green, red, 0 */
    }
}

static void bmp_8bit(void)
{
    long x, y;
    int ok = 1;
    bmp_head(3, 2, 8, 0, 4);
    bmp_pal(4);
    for (y = 0; y < 2; y++) {          /* stored bottom row first */
        for (x = 0; x < 3; x++)
            u8((int)((x + (1 - y)) % 4));
        u8(0);                         /* each row padded to 4 bytes */
    }
    CHECK(picture("P8.BMP", n) == 0 && info.w == 3 && info.h == 2 && info.bits == 8 && info.line == 4,
          "BMP, 8 bits: 3 x 2, rows of 4 bytes (padded)");
    for (y = 0; y < 2; y++)
        for (x = 0; x < 3; x++)
            if (pix[y * 3 + x] != (x + y) % 4)
                ok = 0;
    CHECK(ok, "...the pixels, top row first, though it is stored last");
    CHECK(pal[0] == 0 && pal[3 * 2] == 20 && pal[3 * 2 + 1] == 40 && pal[3 * 2 + 2] == 60 && pal[3 * 255] == 0,
          "...the palette: red, green, blue (stored blue first); colours it lacks are black");

    bmp_head(3, -2, 8, 0, 4);
    bmp_pal(4);
    for (y = 0; y < 2; y++) {
        for (x = 0; x < 3; x++)
            u8((int)((x + y) % 4));
        u8(0);
    }
    ok = picture("TOPDOWN.BMP", n) == 0 && info.top_down && info.h == 2;
    for (y = 0; y < 2; y++)
        for (x = 0; x < 3; x++)
            if (pix[y * 3 + x] != (x + y) % 4)
                ok = 0;
    CHECK(ok, "...a height below 0: stored top row first");
}

static void bmp_small_bits(void)
{
    bmp_head(5, 1, 4, 0, 16);
    bmp_pal(16);
    u8(0x12); u8(0x34); u8(0x5F); u8(0);
    CHECK(picture("P4.BMP", n) == 0 && pix[0] == 1 && pix[1] == 2 && pix[2] == 3 && pix[3] == 4 && pix[4] == 5,
          "BMP, 4 bits: two pixels a byte, the high half first");
    bmp_head(10, 1, 1, 0, 2);
    bmp_pal(2);
    u8(0xA5); u8(0x80); u8(0); u8(0);
    CHECK(picture("P1.BMP", n) == 0 && pix[0] == 1 && pix[1] == 0 && pix[2] == 1 && pix[5] == 1 && pix[7] == 1
          && pix[8] == 1 && pix[9] == 0, "BMP, 1 bit: eight pixels a byte, the top bit first");
}

static void bmp_true_colour(void)
{
    bmp_head(2, 1, 24, 0, 0);
    u8(0); u8(0); u8(255);             /* red, as blue, green, red */
    u8(128); u8(128); u8(128);         /* grey */
    u8(0); u8(0);                      /* 6 bytes, padded to 8 */
    CHECK(picture("P24.BMP", n) == 0 && info.cube && pix[0] == 5 * 36 && pix[1] == 216 + 20,
          "BMP, 24 bits: red is the cube's red, grey one of its greys");
    CHECK(pal[3 * 180] == 255 && pal[3 * 180 + 1] == 0 && pal[3 * 236] == pal[3 * 236 + 2],
          "...with DX's fixed palette");
    bmp_head(1, 1, 32, 0, 0);
    u8(255); u8(0); u8(0); u8(0);      /* blue */
    CHECK(picture("P32.BMP", n) == 0 && pix[0] == 5, "BMP, 32 bits: blue");
}

static void bmp_rle8(void)
{
    bmp_head(5, 2, 8, 1, 16);
    bmp_pal(16);
    u8(2); u8(7); u8(0); u8(3); u8(3); u8(4); u8(5); u8(0);   /* bottom row: 7 7, then 3 4 5 as they are (and a pad byte) */
    u8(0); u8(0);                                             /* the end of the row */
    u8(5); u8(9); u8(0); u8(1);                               /* top row: five 9s; the end */
    CHECK(picture("RLE.BMP", n) == 0 && info.rle, "BMP, RLE8: found");
    CHECK(pix[0] == 9 && pix[4] == 9 && pix[5] == 7 && pix[6] == 7 && pix[7] == 3 && pix[8] == 4 && pix[9] == 5,
          "...runs, bytes as they are, the end of a row and of the picture");
    bmp_head(4, 2, 8, 1, 16);
    bmp_pal(16);
    u8(255); u8(6); u8(0); u8(2); u8(200); u8(200); u8(255); u8(1);
    CHECK(picture("RLEWILD.BMP", n) == 0 && pix[0] == dx_pic_dark(pal) && pix[4] == 6 && pix[7] == 6,
          "...a run longer than the row, and a jump past the picture: cut, nothing written outside");
}

/* How much work a picture is, counted so it can't grow unseen: pieces
 * of the file read, and calls of dx_byte and dx_read. */
static void work(void)
{
    long x, reads, calls;
    bmp_head(64, 64, 24, 0, 0);
    for (x = 0; x < 64L * 64 * 3; x++)
        u8((int)(x * 7 & 0xFF));
    dx_open(t_make("WORK.BMP", f, n));
    dx_pic_info(&info);
    free(pix);
    pix = malloc(64 * 64);
    reads = dx_reads();
    calls = dx_calls();
    dx_pic_decode(&info, pix, pal);
    CHECK(dx_reads() - reads <= (n + DX_BUF - 1) / DX_BUF, "a 24-bit BMP, stored bottom-up: each piece of the file read once");
    CHECK(dx_calls() - calls <= 3 * 64, "...with a few calls a row, not one a byte");
}

/* The fast nearest colour (tables, inline in PICTURE.H) is the same as
 * the plain one for every colour there is. */
static void nearest_everywhere(void)
{
    int r, g, b, bad = 0;
    for (r = 0; r < 256; r++)
        for (g = 0; g < 256; g++)
            for (b = 0; b < 256; b++)
                if (dx_pic_near(r, g, b) != dx_pic_nearest(r, g, b))
                    bad++;
    CHECK(bad == 0, "dx_pic_near (tables) gives dx_pic_nearest's colour for all 16,777,216 colours");
    {
        unsigned char cube[768];
        dx_pic_cube(cube);
        CHECK(cube[0] == 0 && cube[1] == 0 && cube[2] == 0 && dx_pic_dark(cube) == 0,
              "...and colour 0 of the fixed palette is black, so a 24-bit picture's border is black");
    }
}

static void bmp_core(void)
{
    start();
    u8('B'); u8('M'); le32(0); le32(0); le32(26 + 6);
    le32(12); le16(2); le16(1); le16(1); le16(8);
    u8(10); u8(20); u8(30); u8(1); u8(2); u8(3);              /* 2 colours, 3 bytes each */
    u8(1); u8(0); u8(0); u8(0);
    CHECK(picture("CORE.BMP", n) == 0 && pix[0] == 1 && pix[1] == 0 && pal[0] == 30 && pal[3] == 3,
          "an old BMP, with the 12-byte header and 3-byte colours");
}

static void bmp_refused(void)
{
    bmp_head(4, 4, 16, 0, 0);
    CHECK(picture("P16.BMP", 54) == -1 && strstr(info.why, "16"), "BMP, 16 bits: not shown, and why");
    bmp_head(4, 4, 32, 3, 0);
    le32(0xFF000000UL); le32(0x00FF0000UL); le32(0x0000FF00UL);
    CHECK(picture("BF.BMP", n) == -1 && strstr(info.why, "type 3"), "bit fields with masks DX does not know: not shown");
    bmp_head(1, 1, 32, 3, 0);
    le32(0x00FF0000UL); le32(0x0000FF00UL); le32(0x000000FFUL);
    f[10] = 66;
    u8(255); u8(0); u8(0); u8(0);      /* blue */
    CHECK(picture("BF32.BMP", n) == 0 && pix[0] == 5, "32-bit bit fields with the usual masks (00FF0000 ...): blue");
    bmp_head(4, 4, 8, 0, 0);
    f[14] = 200;
    CHECK(picture("HS200.BMP", 54) == -1, "a header of 200 bytes: not one DX knows");
    f[14] = f[15] = f[16] = f[17] = 0xFF;
    CHECK(picture("HSMAX.BMP", 54) == -1, "...nor of 4294967295, and no overflow");
    bmp_head(4, -4, 8, 1, 0);
    CHECK(picture("RLETD.BMP", 54) == -1 && strstr(info.why, "top"), "RLE8 stored top row first: not shown, and why");
    bmp_head(4, 4, 4, 2, 16);
    CHECK(picture("RLE4.BMP", 54) == -1 && strstr(info.brief, "RLE4"), "RLE4: not shown");
    bmp_head(0, 4, 8, 0, 0);
    CHECK(picture("NOW.BMP", 54) == -1 && info.why[0], "no width: not shown");
    bmp_head(5000, 1, 8, 0, 0);
    CHECK(picture("WIDE.BMP", 54) == -1 && strstr(info.why, "large"), "5000 wide: too large, a message, no mode change");
    bmp_head(3000, 3000, 8, 0, 0);
    CHECK(picture("BIG.BMP", 54) == -1 && strstr(info.why, "large"), "3000 x 3000: too many pixels");
    bmp_head(4, (long)0x80000000UL, 8, 0, 0);
    CHECK(picture("HMIN.BMP", 54) == -1, "a height of -2147483648: not shown, and no overflow");
    start();
    u8('B'); u8('M');
    CHECK(picture("BM.BMP", n) == -1, "\"BM\" alone: not shown");
}

static void bmp_lies(void)
{
    long x;
    bmp_head(8, 8, 8, 0, 1000);
    f[10] = f[11] = f[12] = 0xFF;      /* the pixels at 0x00FFFFFF: far past the end */
    for (x = 0; x < 300; x++)
        u8(7);
    CHECK(picture("LIES.BMP", n) == 0 && pix[0] == dx_pic_dark(pal) && pix[63] == pix[0],
          "pixels said to be past the end: a blank picture, in its darkest colour");
    CHECK(info.pal_n == 256, "...1000 colours said: 256 read");
}

/* ---- PCX ------------------------------------------------------------------------------ */

/* A PCX header: w x h, bits, planes, bytes a line. */
static void pcx_head(int w, int h, int bits, int planes, int bpl)
{
    int i;
    start();
    u8(10); u8(5); u8(1); u8(bits); le16(0); le16(0); le16((unsigned)(w - 1)); le16((unsigned)(h - 1));
    le16(72); le16(72);
    for (i = 0; i < 16; i++) {         /* the header's 16 colours */
        u8(i * 16); u8(i * 8); u8(i * 4);
    }
    u8(0); u8(planes); le16((unsigned)bpl); le16(1);
    n = 128;
}

static void pcx_256(void)
{
    int i;
    pcx_head(4, 2, 8, 1, 4);
    u8(0xC4); u8(5);                   /* a run of four 5s */
    u8(1); u8(2); u8(0xC2); u8(3);     /* 1, 2, then two 3s */
    u8(0x0C);
    for (i = 0; i < 256; i++) {
        u8(i); u8(i * 2); u8(i * 3);
    }
    CHECK(picture("P8.PCX", n) == 0 && info.w == 4 && info.h == 2 && info.pal == n - 768,
          "PCX, 8 bits: 4 x 2, its palette in the last 768 bytes");
    CHECK(pix[0] == 5 && pix[3] == 5 && pix[4] == 1 && pix[5] == 2 && pix[6] == 3 && pix[7] == 3,
          "...runs (C0h and up: a count) and bytes as they are");
    CHECK(pal[3 * 7] == 7 && pal[3 * 7 + 1] == 14 && pal[3 * 7 + 2] == 21, "...and its colours");
    pcx_head(4, 2, 8, 1, 4);
    u8(0xC8); u8(6);                   /* a run of 8 across the two rows */
    CHECK(picture("NOPAL.PCX", n) == 0 && pix[0] == 6 && pix[7] == 6 && pal[3 * 6] == 6 && pal[3 * 6 + 1] == 6,
          "...a run across rows; no palette at the end: greys");
    pcx_head(4, 1, 8, 1, 4);
    u8(0xC0); u8(9); u8(1); u8(2); u8(3); u8(4);
    CHECK(picture("ZERO.PCX", n) == 0 && pix[0] == 1 && pix[3] == 4, "...a run of 0 is no pixel");
}

static void pcx_others(void)
{
    pcx_head(2, 1, 8, 3, 2);
    u8(0xC1); u8(255); u8(0);          /* red: 255 is C0h or more, so it goes as a run of 1 */
    u8(0); u8(0);                      /* green */
    u8(0); u8(0xC1); u8(255);          /* blue */
    CHECK(picture("P24.PCX", n) == 0 && info.cube && pix[0] == 5 * 36 && pix[1] == 5, "PCX, 24 bits in 3 planes: red, blue");
    pcx_head(8, 1, 1, 4, 1);
    u8(0xC1); u8(0xF0); u8(0x0F); u8(0x00); u8(0xC1); u8(0xFF);
    CHECK(picture("P16.PCX", n) == 0 && pix[0] == 9 && pix[3] == 9 && pix[4] == 10 && pix[7] == 10
          && pal[3 * 9] == 144 && pal[3 * 9 + 1] == 72, "PCX, 16 colours in 4 planes of 1 bit, the header's colours");
    pcx_head(8, 1, 1, 4, 1);
    memset(f + 16, 0, 48);             /* no colours in the header, as version 3 files have */
    f[1] = 3;
    u8(0); u8(0); u8(0); u8(0xC1); u8(0xFF);
    CHECK(picture("EGA.PCX", n) == 0 && pix[0] == 8 && pal[3 * 9] == 85 && pal[3 * 9 + 2] == 255 && pal[3 * 14] == 255,
          "a 16-colour PCX with no palette in its header: the standard EGA colours");
    pcx_head(8, 1, 1, 1, 2);
    u8(0xA5); u8(0);
    CHECK(picture("P2.PCX", n) == 0 && pix[0] == 1 && pix[1] == 0 && pix[7] == 1 && pal[3] == 255 && pal[0] == 0,
          "PCX, 2 colours: black and white");
    pcx_head(4, 1, 4, 1, 2);
    u8(0x12); u8(0x3F);
    CHECK(picture("P4.PCX", n) == 0 && pix[0] == 1 && pix[3] == 15, "PCX, 16 colours of 4 bits in 1 plane");
    pcx_head(4, 1, 2, 1, 1);
    CHECK(picture("CGA.PCX", n) == -1 && info.why[0], "PCX of 2 bits (CGA): not shown, and why");
    pcx_head(4, 1, 8, 1, 0);
    CHECK(picture("BPL0.PCX", n) == -1, "...0 bytes a line: not shown");
    pcx_head(4, 1, 8, 1, 2);
    CHECK(picture("BPL2.PCX", n) == -1 && strstr(info.why, "bytes a line"), "...fewer bytes a line than its width needs");
    pcx_head(4, 1, 8, 1, 4);
    f[8] = 0; f[9] = 0; f[4] = 9;
    CHECK(picture("BACK.PCX", n) == -1, "...a window that ends before it starts");
}

/* ---- every piece cut short, and random headers ------------------------------------------ */

/* Every piece of f shorter than full, from 0 bytes: dx_pic_info and
 * dx_pic_decode never fail the sanitizer, and every pixel is the full
 * picture's own or the darkest colour (blank). Returns how many pieces broke that. */
static int every_cut(const char *name, long full)
{
    unsigned char *whole;
    long len, i, w, h;
    int bad = 0;
    if (picture(name, full) != 0)
        return 1;
    w = info.w;
    h = info.h;
    whole = malloc((size_t)(w * h));
    memcpy(whole, pix, (size_t)(w * h));
    for (len = 0; len < full; len++)
        if (picture(name, len) == 0 && info.w == w && info.h == h)
            for (i = 0; i < w * h; i++)
                if (pix[i] != whole[i] && pix[i] != dx_pic_dark(pal)) {
                    bad++;
                    break;
                }
    free(whole);
    n = full;
    return bad;
}

static void cuts(void)
{
    long x;
    bmp_head(7, 3, 8, 0, 8);
    bmp_pal(8);
    for (x = 0; x < 24; x++)
        u8((int)(x % 7 + 1));
    CHECK(every_cut("CUT8.BMP", n) == 0, "a BMP cut short at every byte: what there is, the rest blank");
    bmp_head(5, 2, 8, 1, 16);
    bmp_pal(16);
    u8(2); u8(7); u8(0); u8(3); u8(3); u8(4); u8(5); u8(0); u8(0); u8(0); u8(5); u8(9); u8(0); u8(1);
    CHECK(every_cut("CUTRLE.BMP", n) == 0, "an RLE8 BMP cut at every byte");
    bmp_head(3, 2, 24, 0, 0);
    for (x = 0; x < 24; x++)
        u8((int)(x * 10));
    CHECK(every_cut("CUT24.BMP", n) == 0, "a 24-bit BMP cut at every byte");
    pcx_head(4, 2, 8, 1, 4);
    u8(0xC4); u8(5); u8(1); u8(2); u8(0xC2); u8(3);
    CHECK(every_cut("CUT.PCX", n) == 0, "a PCX cut at every byte");
    pcx_head(8, 2, 1, 4, 1);
    for (x = 0; x < 8; x++)
        u8((int)(0x11 * x));
    CHECK(every_cut("CUT16.PCX", n) == 0, "a 16-colour PCX cut at every byte");
}

static unsigned long seed;
static int rnd(int k)
{
    seed = (seed * 1103515245UL + 12345UL) & 0xFFFFFFFFUL;
    return (int)((seed >> 16) % (unsigned long)k);
}

/* 1000 random headers, BMP and PCX by turns, with small sizes most of
 * the time so they are decoded: under the sanitizers, a byte read or
 * written outside a buffer stops the test. */
static void fuzz(void)
{
    int i, shown = 0, j;
    seed = 777;
    for (i = 0; i < 1000; i++) {
        static const int bmp_bits[] = { 1, 4, 8, 16, 24, 32 };
        if (i % 2) {
            bmp_head(rnd(3) ? rnd(40) : rnd(70000) - 1000, rnd(3) ? rnd(40) - 10 : rnd(70000), bmp_bits[rnd(6)], rnd(4),
                     rnd(300));
            if (rnd(4) == 0)
                f[14] = 12;
        } else
            pcx_head(rnd(40) + (rnd(5) ? 1 : 30000), rnd(40) + 1, rnd(2) ? 8 : 1 << rnd(4), rnd(5), rnd(60));
        for (j = (int)n; j < (int)sizeof f; j++)
            f[j] = (unsigned char)(rnd(3) ? rnd(256) : 0xC0 + rnd(64));
        n = 54 + rnd(1500);
        if (picture("FUZZ.PIC", n) == 0)
            shown++;
    }
    CHECK(shown > 50, "1000 random BMP and PCX headers: none reads or writes outside a buffer (and many are shown)");
}

/* ---- PICVIEW.C ----------------------------------------------------------------------- */

static void choosing(void)
{
    static const DX_Mode m[3] = { { 0x13, 320, 200 }, { 0x101, 640, 480 }, { 0x103, 800, 600 } };
    int s;
    CHECK(dx_pic_choose(m, 3, 320, 200, &s) == 0 && s == 1, "320 x 200: mode 13h, a pixel each");
    CHECK(dx_pic_choose(m, 3, 321, 10, &s) == 1 && s == 1, "321 wide: 640 x 480");
    CHECK(dx_pic_choose(m, 3, 800, 600, &s) == 2 && s == 1, "800 x 600: 800 x 600");
    CHECK(dx_pic_choose(m, 3, 1000, 700, &s) == 2 && s == 2, "1000 x 700: 800 x 600, every second pixel");
    CHECK(dx_pic_choose(m, 1, 4000, 100, &s) == 0 && s == 13 && (4000 + s - 1) / s <= 320, "4000 wide in 13h alone: 1 in 13");
    {
        static const DX_Mode z[2] = { { 0x13, 320, 200 }, { 0x101, 0, 0 } };
        CHECK(dx_pic_choose(z, 2, 4000, 3000, &s) == -1 && dx_pic_choose(z, 0, 10, 10, &s) == -1,
              "a mode of no size, or none: -1, and no loop that never ends");
    }
}

static void framing(void)
{
    static const unsigned char p4[16] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16 };
    unsigned char fr[36];
    DX_View v;
    memset(&v, 0, sizeof v);
    v.w = 2;
    v.h = 2;
    v.fw = 6;
    v.fh = 6;
    v.scale = v.fit = 1;
    dx_pic_frame(&v, p4, 99, fr);
    CHECK(fr[0] == 99 && fr[2 * 6 + 2] == 1 && fr[2 * 6 + 3] == 2 && fr[3 * 6 + 2] == 3 && fr[3 * 6 + 4] == 99,
          "a picture smaller than the screen: in the middle, the background around");
    v.w = 4;
    v.h = 4;
    v.fw = 2;
    v.fh = 2;
    v.scale = v.fit = 2;
    dx_pic_frame(&v, p4, 99, fr);
    CHECK(fr[0] == 1 && fr[1] == 3 && fr[2] == 9 && fr[3] == 11, "scaled by 2: every second pixel, nearest");
    v.scale = 1;
    v.ox = 2;
    v.oy = 2;
    dx_pic_frame(&v, p4, 99, fr);
    CHECK(fr[0] == 11 && fr[3] == 16, "at 1, moved: the part at ox, oy");
}

static void keys(void)
{
    DX_View v;
    memset(&v, 0, sizeof v);
    v.w = 1000;
    v.h = 700;
    v.fw = 320;
    v.fh = 200;
    v.scale = v.fit = 4;
    CHECK(dx_pic_key(&v, '+') == 1 && v.scale == 3, "+ zooms in a step: the view changed (1)");
    dx_pic_key(&v, '+');
    dx_pic_key(&v, '+');
    dx_pic_key(&v, '+');
    CHECK(v.scale == 1, "...down to a pixel each, no further");
    dx_pic_key(&v, TK_HOME);
    dx_pic_key(&v, TK_RIGHT);
    CHECK(v.ox == 40, "Home, Right: an eighth of the screen on");
    dx_pic_key(&v, TK_END);
    dx_pic_key(&v, TK_PGDN);
    dx_pic_key(&v, TK_PGDN);
    dx_pic_key(&v, TK_PGDN);
    dx_pic_key(&v, TK_PGDN);
    CHECK(v.ox == 1000 - 320 && v.oy == 700 - 200, "End, PgDn: the right edge and the bottom, no further");
    CHECK(dx_pic_key(&v, TK_PGDN) == 2 && dx_pic_key(&v, TK_RIGHT) == 2, "...where nothing moves: unchanged (2), no redraw");
    dx_pic_key(&v, TK_HOME);
    CHECK(v.ox == 0 && v.oy == 0, "Home: the top left");
    dx_pic_key(&v, '-');
    dx_pic_key(&v, '-');
    dx_pic_key(&v, '-');
    dx_pic_key(&v, '-');
    CHECK(v.scale == 4, "- zooms out, to the whole picture and no further");
    CHECK(!dx_pic_key(&v, TK_ESC) && !dx_pic_key(&v, TK_ENTER) && !dx_pic_key(&v, TK_CTRL | 'C') && dx_pic_key(&v, 'x') == 2,
          "Esc, Enter and Ctrl+C end it (0); another key changes nothing (2)");
}

/* ---- F9 on the screen ------------------------------------------------------------------ */

static void showing(void)
{
    char *argv[3];
    const char *p;
    long x;
    bmp_head(4, 2, 8, 0, 4);
    bmp_pal(4);
    for (x = 0; x < 8; x++)
        u8((int)(x % 4));
    p = t_make("SHOW.BMP", f, n);
    argv[0] = "DX";
    argv[1] = (char *)p;
    argv[2] = NULL;
    t_reset();
    t_gfx_reset();
    t_keys("<F9><Right>x<Esc><Alt-X>");
    dx_main(2, argv);
    CHECK(t_gfx_enters == 1 && t_gfx_leaves == 1 && t_gfx_mode.mode == 0x13 && t_gfx_shows == 1,
          "F9 on a BMP: mode 13h, drawn once (Right and x move nothing), Esc: the text screen back");
    CHECK(t_gfx_frame && t_gfx_frame[99 * 320 + 160] == 2 && t_gfx_frame[0] == dx_pic_dark(t_gfx_pal),
          "...the picture in the middle of the screen, the background around");
    CHECK(t_has(TK_ROW_STATUS, "Offset 0 (0)") && t_has(1, "SHOW.BMP") && !t_given, "...and DX's screen as it was, TK's again");

    /* DX /SHOW NAME: the picture first (DS starts DX so on a picture) */
    {
        char *show[4];
        show[0] = "DX";
        show[1] = "/SHOW";
        show[2] = (char *)p;
        show[3] = NULL;
        t_reset();
        t_gfx_reset();
        int r, light = -1, lit = 0, i;
        t_keys("<Esc>");
        CHECK(dx_main(3, show) == 0 && t_gfx_enters == 1 && t_gfx_leaves == 1 && t_gfx_frame && t_gfx_frame[99 * 320 + 160] == 2,
              "DX /SHOW SHOW.BMP: the picture at once; Esc leaves DX, back to the one who started it (DS) (DX 0.3.2)");
        for (i = 0, r = 0; i < 256; i++)       /* the brightest colour of the palette */
            if (t_gfx_pal[3 * i] + t_gfx_pal[3 * i + 1] + t_gfx_pal[3 * i + 2] > r) {
                r = t_gfx_pal[3 * i] + t_gfx_pal[3 * i + 1] + t_gfx_pal[3 * i + 2];
                light = i;
            }
        for (r = 190; r < 200; r++)
            for (i = 0; i < 320; i++)
                lit += t_gfx_frame[r * 320 + i] == light;
        CHECK(lit > 20, "...the picture's last rows say what the keys do (Esc Back, Tab The bytes)");
        t_reset();
        t_gfx_reset();
        t_keys("\n");
        CHECK(dx_main(3, show) == 0 && t_gfx_enters == 1, "...Enter leaves DX too");
        t_reset();
        t_gfx_reset();
        t_keys("<Tab><Alt-X>");
        CHECK(dx_main(3, show) == 0 && t_gfx_leaves == 1 && t_has(TK_ROW_STATUS, "Offset 0 (0)") && t_has(1, "SHOW.BMP"),
              "...Tab goes on to its bytes, in DX");
        show[1] = "/show";
        t_reset();
        t_gfx_reset();
        t_keys("<Esc>");
        CHECK(dx_main(3, show) == 0 && t_gfx_enters == 1, ".../show in small letters too");
        t_reset();
        t_gfx_reset();
        t_keys("<F9><Esc><Alt-X>");
        dx_main(2, argv);
        for (r = 190, lit = 0; r < 200; r++)
            for (i = 0; i < 320; i++)
                lit += t_gfx_frame && t_gfx_frame[r * 320 + i] == light;
        CHECK(lit == 0 && t_has(TK_ROW_STATUS, "Offset 0 (0)"), "F9 in DX: no words on the picture, and Esc back to the bytes, as before");

        /* a picture as tall as the screen (8 x 200 in 320 x 200): no rows free
         * below it, so the words are over it; any other key hides them */
        {
            char *tall[4];
            long y;
            int light2 = 3;                    /* bmp_pal(4): colour 3 is the brightest */
            bmp_head(8, 200, 8, 0, 4);
            bmp_pal(4);
            for (y = 0; y < 200 * 8; y++)
                u8(2);
            tall[0] = "DX";
            tall[1] = "/SHOW";
            tall[2] = (char *)t_make("TALL.BMP", f, n);
            tall[3] = NULL;
            t_reset();
            t_gfx_reset();
            t_keys("<Esc>");
            dx_main(3, tall);
            for (r = 190, lit = 0; r < 200; r++)
                for (i = 0; i < 320; i++)
                    lit += t_gfx_frame && t_gfx_frame[r * 320 + i] == light2;
            CHECK(t_gfx_mode.h == 200 && lit > 20, "a picture as tall as the screen: the words are shown at first, over its last rows");
            t_reset();
            t_gfx_reset();
            t_keys("x<Esc>");
            dx_main(3, tall);
            for (r = 190, lit = 0; r < 200; r++)
                for (i = 0; i < 320; i++)
                    lit += t_gfx_frame && t_gfx_frame[r * 320 + i] == light2;
            CHECK(lit == 0 && t_gfx_frame && t_gfx_frame[195 * 320 + 160] == 2,
                  "...any other key hides them: the picture's own last rows (DX 0.3.2 review)");
            t_reset();
            t_gfx_reset();
            t_keys("xx<Esc>");
            dx_main(3, tall);
            for (r = 190, lit = 0; r < 200; r++)
                for (i = 0; i < 320; i++)
                    lit += t_gfx_frame && t_gfx_frame[r * 320 + i] == light2;
            CHECK(lit > 20, "...and the next such key shows them again");
        }
        t_reset();
        t_gfx_reset();
        t_keys("<Alt-X>");
        CHECK(dx_main(2, argv) == 0 && t_gfx_enters == 0, "DX SHOW.BMP, as typed by hand: its bytes, as before");
        show[1] = "/SHOW";
        show[2] = (char *)t_make("NOPIC.TXT", "some text", 9);
        t_reset();
        t_gfx_reset();
        t_keys("<Snap><Alt-X>");
        CHECK(dx_main(3, show) == 0 && t_gfx_enters == 0 && !t_snap_has("BMP and PCX") && t_has(1, "NOPIC.TXT"),
              "DX /SHOW on a file that is no picture DX can show: its bytes, no message");
        show[1] = "/TEXT";
        t_reset();
        t_gfx_reset();
        t_keys("<Alt-X>");
        CHECK(dx_main(3, show) == 0 && t_gfx_enters == 0 && t_has(24, "F4 Bytes") && t_find("some text") > 0,
              "DX /TEXT NOPIC.TXT: its text view at once (DS's F3 on a text file) (DX 0.3.2)");
        show[1] = "-text";
        t_reset();
        t_keys("<Alt-X>");
        CHECK(dx_main(3, show) == 0 && t_has(24, "F4 Bytes"), "...-text, in small letters, too");
    }

    t_reset();
    t_gfx_reset();
    t_gfx_fail = 1;
    t_keys("<F9><Snap>\n<Alt-X>");
    dx_main(2, argv);
    CHECK(t_snap_has("could not") && t_gfx_leaves == 0 && !t_given && t_has(1, "SHOW.BMP"),
          "a mode the display won't set: TK's screen given and taken back, a message, and DX goes on");

    t_reset();
    t_gfx_reset();
    t_keys("<F9><Snap>\n<Alt-X>");
    argv[1] = (char *)t_make("TEXT.TXT", "some text", 9);
    dx_main(2, argv);
    CHECK(t_snap_has("BMP and PCX") && t_gfx_enters == 0, "F9 on a text: a message says what can be shown");
    t_reset();
    t_gfx_reset();
    t_keys("<F9><Snap>\n<F2><Alt-X>");
    argv[1] = (char *)t_make("BLANK.TXT", "\n\x05\x01 a text after a blank line", 30);
    dx_main(2, argv);
    CHECK(t_snap_has("and this is neither") && !t_snap_has("PCX window") && t_find("PCX") < 0,
          "...one that starts with a line feed (0Ah) is no PCX: the plain message, nothing in the panel");

    t_reset();
    t_gfx_reset();
    argv[1] = (char *)p;
    t_keys("<Alt-F>a<Snap>\n<F2><Alt-X>");
    dx_main(2, argv);
    CHECK(t_snap_has("F9 shows"), "About the file says F9 shows the picture");
    CHECK(t_find("F9 shows") > 0, "...and so does the panel's foot");
    bmp_head(4, 4, 16, 0, 0);
    argv[1] = (char *)t_make("NO16.BMP", f, n);
    t_reset();
    t_gfx_reset();
    t_keys("<F2><Alt-X>");
    dx_main(2, argv);
    CHECK(t_find("16 bits") > 0, "...or why it can't");
}

void test_pictures(void)
{
    puts("PICTURE.C, PICBMP.C, PICPCX.C and PICVIEW.C");
    bmp_8bit();
    bmp_small_bits();
    bmp_true_colour();
    bmp_rle8();
    work();
    nearest_everywhere();
    bmp_core();
    bmp_refused();
    bmp_lies();
    pcx_256();
    pcx_others();
    cuts();
    fuzz();
    choosing();
    framing();
    keys();
    showing();
    free(pix);
    pix = NULL;
    dx_close();
}
