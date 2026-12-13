/* DX - pictures: DOSDev Paint, BMP, PCX, GIF and PNG.
 *
 * Each starts with a mark (BM, the byte 0A, GIF, or 89 P N G) and a
 * header of numbers at fixed places. BMP, PCX and GIF keep their numbers
 * little end first, as the PC does; PNG keeps them big end first, as
 * networks do, so it reads them with dx_u32be. */
#include <stdio.h>
#include "DX.H"
#include "FORMAT.H"

/* DOSDev Paint v1. A row is also a readable picture: a dot leaves
 * the background alone, 1 to F are the fifteen visible inks. */
static int sprite_match(void)
{
    return dx_is(0, "DPSP") && dx_has(0, 5);
}

static void sprite_fields(DX_Fields *fs)
{
    unsigned a = 0, b = 0;
    int i, row, invalid = 0;
    dx_add(fs, 0, 4, "Signature", "DPSP");
    dx_add(fs, 4, 1, "Version", "%d", dx_byte(4));
    if (dx_byte(4) != 1) {
        snprintf(fs->note, sizeof fs->note, "DX knows sprite version 1 only.");
        return;
    }
    dx_add(fs, 5, 1, "Width", "%d", dx_byte(5));
    dx_add(fs, 6, 1, "Height", "%d", dx_byte(6));
    dx_add(fs, 7, 1, "Transparent", "%d", dx_byte(7));
    if (dx_size() != 266 || dx_byte(5) != 16 || dx_byte(6) != 16 || dx_byte(7) != 0) {
        snprintf(fs->note, sizeof fs->note, "Version 1 needs 266 bytes, 16 by 16 pixels and transparent ink 0.");
        return;
    }
    for (row = 0; row < 16; row++) {
        char label[16], pixels[17];
        long offset = 8 + row * 16;
        for (i = 0; i < 16; i++) {
            int ink = dx_byte(offset + i);
            if (ink < 0 || ink > 15) {
                pixels[i] = '?';
                invalid = 1;
            } else
                pixels[i] = ".123456789ABCDEF"[ink];
        }
        pixels[16] = 0;
        snprintf(label, sizeof label, "Row %02d", row);
        dx_add(fs, offset, 16, label, "%s", pixels);
    }
    for (i = 0; i < 264; i++) {
        a = (a + dx_byte(i)) % 255;
        b = (b + a) % 255;
    }
    dx_add(fs, 264, 2, "Checksum", "%04X (%s)", (unsigned)dx_u16(264),
           dx_u16(264) == a + 256 * b ? "matches" : "mismatch");
    snprintf(fs->note, sizeof fs->note, "%s", invalid ? "A ? marks an invalid ink." :
             "Each row is 16 pixels. A dot is transparent. Inks 10 to 15 are A to F.");
}

const DX_Format dx_fmt_sprite = {
    "Paint sprite", "DPSP marks a DOSDev Paint sprite.", sprite_match, sprite_fields
};

/* ---- BMP ------------------------------------------------------------------------------ */

/* The sizes of info header BMP files have used: 12 (OS/2), 40 (Windows
 * 3), and the longer ones of later Windows. */
static int bmp_header_size(unsigned long n)
{
    return n == 12 || n == 40 || n == 52 || n == 56 || n == 64 || n == 108 || n == 124;
}

/* BM, and a header size BMP files have: "BMW is a car." is text. */
static int bmp_match(void)
{
    return dx_is(0, "BM") && dx_has(0, 18) && bmp_header_size(dx_u32(14));
}

static const char *bmp_compression(unsigned long c)
{
    static const char *const names[] = { "none", "RLE8", "RLE4", "bit fields", "JPEG", "PNG" };
    return c < 6 ? names[c] : "not one DX knows";
}

/* The 12-byte header of OS/2 pictures: 16-bit width and height. */
static void bmp_core(DX_Fields *fs)
{
    dx_add(fs, 18, 2, "Width", "%u", dx_u16(18));
    dx_add(fs, 20, 2, "Height", "%u", dx_u16(20));
    dx_add(fs, 22, 2, "Planes", "%u", dx_u16(22));
    dx_add(fs, 24, 2, "Bits a pixel", "%u", dx_u16(24));
}

/* The 40-byte header (and the start of the longer ones). Width and
 * height are signed: a negative height means the top row comes first. */
static void bmp_info(DX_Fields *fs)
{
    long height = dx_s32(22);
    dx_add(fs, 18, 4, "Width", "%ld", dx_s32(18));
    dx_add(fs, 22, 4, "Height", "%ld%s", height, height < 0 ? " (top row first)" : "");
    dx_add(fs, 26, 2, "Planes", "%u", dx_u16(26));
    dx_add(fs, 28, 2, "Bits a pixel", "%u", dx_u16(28));
    dx_add(fs, 30, 4, "Compression", "%lu (%s)", dx_u32(30), bmp_compression(dx_u32(30)));
    dx_add(fs, 34, 4, "Image size", "%lu", dx_u32(34));
    dx_add(fs, 38, 4, "X per metre", "%ld", dx_s32(38));
    dx_add(fs, 42, 4, "Y per metre", "%ld", dx_s32(42));
    dx_add(fs, 46, 4, "Colours", "%lu%s", dx_u32(46), dx_u32(46) == 0 ? " (all)" : "");
    dx_add(fs, 50, 4, "Important", "%lu", dx_u32(50));
}

/* A size or an offset from the header that does not agree with the file
 * is shown as it is, with what the file really has: the header may lie,
 * and the user should see that it does. */
static void bmp_fields(DX_Fields *fs)
{
    unsigned long size = dx_u32(2), at = dx_u32(10);
    char extra[48] = "";
    if (size != (unsigned long)dx_size())
        snprintf(extra, sizeof extra, " (the file has %ld)", dx_size());
    dx_add(fs, 0, 2, "Signature", "BM");
    dx_add(fs, 2, 4, "File size", "%lu%s", size, extra);
    dx_add(fs, 6, 4, "Reserved", "%lu", dx_u32(6));
    dx_add(fs, 10, 4, "Pixels at", "%lu%s", at, at >= (unsigned long)dx_size() ? " (past the end)" : "");
    dx_add(fs, 14, 4, "Header size", "%lu bytes", dx_u32(14));
    if (dx_u32(14) == 12)
        bmp_core(fs);
    else
        bmp_info(fs);
}

const DX_Format dx_fmt_bmp = {
    "BMP picture", "It starts with BM, and the next header has a size BMP files use.", bmp_match, bmp_fields
};

/* ---- PCX ------------------------------------------------------------------------------ */

/* The byte 0A, then a version, an encoding and bits a pixel that PCX
 * files have: one byte alone is too weak a sign. */
static int pcx_match(void)
{
    int v = dx_byte(1), e = dx_byte(2), b = dx_byte(3);
    return dx_byte(0) == 0x0A && (v == 0 || v == 2 || v == 3 || v == 4 || v == 5) && (e == 0 || e == 1)
           && (b == 1 || b == 2 || b == 4 || b == 8);
}

static const char *pcx_version(int v)
{
    switch (v) {
    case 0: return "2.5";
    case 2: return "2.8, palette";
    case 3: return "2.8";
    case 4: return "for Windows";
    default: return "3.0";
    }
}

/* The window: the corners of the picture, both included, so its width is
 * xmax - xmin + 1: "320x200 at 0,0". A header with xmax below xmin has
 * no width at all, and says so with its corners. */
static void pcx_window(DX_Fields *fs)
{
    unsigned x0 = dx_u16(4), y0 = dx_u16(6), x1 = dx_u16(8), y1 = dx_u16(10);
    if (x1 >= x0 && y1 >= y0)
        dx_add(fs, 4, 8, "Window", "%ux%u at %u,%u", x1 - x0 + 1, y1 - y0 + 1, x0, y0);
    else
        dx_add(fs, 4, 8, "Window", "no size: %u,%u to %u,%u", x0, y0, x1, y1);
}

static void pcx_fields(DX_Fields *fs)
{
    dx_add(fs, 0, 1, "Maker", "0A (ZSoft)");
    dx_add(fs, 1, 1, "Version", "%d (%s)", dx_byte(1), pcx_version(dx_byte(1)));
    dx_add(fs, 2, 1, "Encoding", "%d (%s)", dx_byte(2), dx_byte(2) == 1 ? "RLE" : "none");
    dx_add(fs, 3, 1, "Bits a pixel", "%d", dx_byte(3));
    pcx_window(fs);
    dx_add(fs, 12, 2, "Dots an inch", "%u", dx_u16(12));
    dx_add(fs, 14, 2, "Dots down", "%u", dx_u16(14));
    dx_add(fs, 16, 48, "Palette", "16 x 3 bytes");
    dx_add(fs, 64, 1, "Reserved", "%d", dx_byte(64));
    dx_add(fs, 65, 1, "Planes", "%d", dx_byte(65));
    dx_add(fs, 66, 2, "Bytes a line", "%u", dx_u16(66));
    dx_add(fs, 68, 2, "Palette kind", "%u (%s)", dx_u16(68), dx_u16(68) == 2 ? "grey" : "colour");
}

const DX_Format dx_fmt_pcx = {
    "PCX picture", "It starts with the byte 0A, then a version, encoding and bits a pixel PCX files use.",
    pcx_match, pcx_fields
};

/* ---- GIF ------------------------------------------------------------------------------ */

static int gif_match(void)
{
    return dx_is(0, "GIF8");
}

/* The flags byte holds four things, in its bits (7 is the top one):
 *   bit 7       1 if a colour table follows
 *   bits 6-4    the bits of each colour, less 1
 *   bit 3       1 if the table is sorted
 *   bits 2-0    the table has 2 << n colours (n from 0 to 7)
 * (b >> 7) & 1 moves bit 7 down to bit 0 and keeps it alone; b & 7 keeps
 * the three lowest bits. */
static void gif_fields(DX_Fields *fs)
{
    int b = dx_byte(10) < 0 ? 0 : dx_byte(10);  /* a byte outside the file counts as 0, as in BYTES.C */
    int table = (b >> 7) & 1, colours = 2 << (b & 7);
    dx_add(fs, 0, 3, "Signature", "GIF");
    dx_add_text(fs, 3, 3, "Version");
    dx_add(fs, 6, 2, "Width", "%u", dx_u16(6));
    dx_add(fs, 8, 2, "Height", "%u", dx_u16(8));
    if (table)
        dx_add(fs, 10, 1, "Flags", "%02X: %d colours", b, colours);
    else
        dx_add(fs, 10, 1, "Flags", "%02X: no table", b);
    dx_add(fs, 11, 1, "Background", "%d", dx_byte(11));
    dx_add(fs, 12, 1, "Aspect", "%d", dx_byte(12));
    if (table)
        dx_add(fs, 13, 3L * colours, "Colour table", "%d x 3 bytes", colours);
}

const DX_Format dx_fmt_gif = { "GIF picture", "It starts with GIF8.", gif_match, gif_fields };

/* ---- PNG ------------------------------------------------------------------------------ */

/* The 8-byte mark: 89, P N G, CR LF, 1A, LF. A file cut inside it is
 * still taken for a PNG if its first 4 bytes are there. */
static int png_match(void)
{
    static const unsigned char mark[8] = { 0x89, 'P', 'N', 'G', 13, 10, 0x1A, 10 };
    long i;
    if (!dx_has(0, 4))
        return 0;
    for (i = 0; i < 8 && i < dx_size(); i++)
        if (dx_byte(i) != mark[i])
            return 0;
    return 1;
}

static const char *png_colour(int t)
{
    switch (t) {
    case 0: return "grey";
    case 2: return "RGB";
    case 3: return "palette";
    case 4: return "grey and alpha";
    case 6: return "RGB and alpha";
    default: return "not one DX knows";
    }
}

/* The first chunk: its length and type, and when it is IHDR (as it must
 * be), the picture's size and kind. Its length is compared with what is
 * left of the file after the chunk's 12 bytes of length, type and check. */
static void png_fields(DX_Fields *fs)
{
    unsigned long len = dx_u32be(8);
    long left = dx_size() - 20;
    int too_long = left < 0 || len > (unsigned long)left;
    dx_add(fs, 0, 8, "Signature", "the PNG mark");
    dx_add(fs, 8, 4, "Chunk length", "%lu%s", len, too_long ? " (more than the file holds)" : "");
    dx_add_text(fs, 12, 4, "Chunk type");
    if (!dx_is(12, "IHDR")) {
        snprintf(fs->note, sizeof fs->note, "The first chunk is not IHDR, as a PNG's must be.");
        return;
    }
    dx_add(fs, 16, 4, "Width", "%lu", dx_u32be(16));
    dx_add(fs, 20, 4, "Height", "%lu", dx_u32be(20));
    dx_add(fs, 24, 1, "Bit depth", "%d", dx_byte(24));
    dx_add(fs, 25, 1, "Colour type", "%d (%s)", dx_byte(25), png_colour(dx_byte(25)));
    dx_add(fs, 26, 1, "Compression", "%d", dx_byte(26));
    dx_add(fs, 27, 1, "Filter", "%d", dx_byte(27));
    dx_add(fs, 28, 1, "Interlace", "%d (%s)", dx_byte(28), dx_byte(28) == 1 ? "Adam7" : "none");
    dx_add(fs, 29, 4, "Chunk check", "%08lX", dx_u32be(29));
}

const DX_Format dx_fmt_png = {
    "PNG picture", "It starts with the 8 bytes every PNG starts with: 89, PNG, CR LF, 1A, LF.", png_match, png_fields
};
