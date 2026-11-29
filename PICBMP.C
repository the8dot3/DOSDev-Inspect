/* DX - pixels from a BMP file: palettes, rows stored bottom-up, and
 * rows padded to 4 bytes.
 *
 * After its two headers (FMTPIC.C shows their fields), a BMP has a palette
 * (for 8 bits a pixel or fewer), then its rows of pixels. Three things to
 * know about the rows:
 *   - The bottom row comes first, unless the height is below 0.
 *   - Each row takes a whole number of 4-byte words: a row of 3 pixels of
 *     8 bits is 4 bytes, the last one not used.
 *   - A pixel of 1 or 4 bits shares its byte with others, the leftmost in
 *     the top bits; a pixel of 24 or 32 bits is blue, green, red (and a
 *     byte not used).
 * RLE8 pictures are coded in pairs of bytes instead: a count and a colour,
 * or 0 and a code (the end of a row, the end, a jump, or bytes as they
 * are). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "DX.H"
#include "PICTURE.H"

/* Says why the picture is not shown: a sentence and a few words. */
static int refuse(DX_PicInfo *p, const char *why, const char *brief)
{
    snprintf(p->why, sizeof p->why, "%s", why);
    snprintf(p->brief, sizeof p->brief, "%s", brief);
    return -1;
}

/* The size, checked before anything is worked out from it: 1 to
 * DX_PIC_SIDE a side, DX_PIC_PIXELS in all. */
static int size_ok(DX_PicInfo *p)
{
    if (p->w < 1 || p->h < 1)
        return refuse(p, "The picture has no size.", "no size");
    if (p->w > DX_PIC_SIDE || p->h > DX_PIC_SIDE || p->w * p->h > DX_PIC_PIXELS) {
        snprintf(p->why, sizeof p->why, "The picture is too large: %ld x %ld. DX shows up to 4096 a side, "
                 "4,194,304 pixels.", p->w, p->h);
        snprintf(p->brief, sizeof p->brief, "too large");
        return -1;
    }
    return 0;
}

/* Compression type 3, "bit fields", gives three masks at 54: which bits
 * of a pixel are red, green and blue. With 00FF0000, 0000FF00 and
 * 000000FF, a 32-bit pixel is blue, green, red and a byte more, as with
 * no compression: most programs write their 32-bit BMPs so. */
static int standard_masks(void)
{
    return dx_u32(54) == 0x00FF0000UL && dx_u32(58) == 0x0000FF00UL && dx_u32(62) == 0x000000FFUL;
}

/* The header: the old 12-byte one (16-bit sizes, 3-byte colours) or
 * Windows' 40 bytes and longer. */
int dx_bmp_info(DX_PicInfo *p)
{
    unsigned long hs = dx_u32(14), comp = 0, colours = 0;
    p->kind = DX_PIC_BMP;
    p->planes = 1;
    if (!dx_has(0, 26) || (hs != 12 && hs < 40) || hs > 124)   /* 124: the longest, Windows' fifth */
        return refuse(p, "The BMP header is cut short, or of a size DX does not know.", "header not known");
    if (hs == 12) {
        p->w = dx_u16(18);
        p->h = dx_u16(20);
        p->bits = (int)dx_u16(24);
        p->pal_step = 3;
    } else {
        long h = dx_s32(22);
        if (h < -DX_PIC_SIDE)          /* checked before -h: -(-2147483648) is too large for a long */
            return refuse(p, "The picture is too large.", "too large");
        p->w = dx_s32(18);
        p->top_down = h < 0;
        p->h = h < 0 ? -h : h;
        p->bits = (int)dx_u16(28);
        comp = dx_u32(30);
        colours = dx_u32(46);
        p->pal_step = 4;
    }
    if (size_ok(p))
        return -1;
    if (p->bits != 1 && p->bits != 4 && p->bits != 8 && p->bits != 24 && p->bits != 32) {
        snprintf(p->why, sizeof p->why, "A BMP of %d bits a pixel is not shown: DX shows 1, 4, 8, 24 and 32.", p->bits);
        snprintf(p->brief, sizeof p->brief, "%d bits is not shown", p->bits);
        return -1;
    }
    if (comp == 2)
        return refuse(p, "A BMP compressed with RLE4 is not shown.", "RLE4 is not shown");
    if (comp == 3 && p->bits == 32 && standard_masks())
        comp = 0;                      /* bit fields that say what no compression says: the same pixels */
    if (comp == 1 && p->top_down)
        return refuse(p, "An RLE8 BMP stored with its top row first is not shown: RLE8 is bottom-up.", "RLE8 top-down");
    if (comp > 1 || (comp == 1 && p->bits != 8)) {
        snprintf(p->why, sizeof p->why, "A compressed BMP of type %lu is not shown.", comp);
        snprintf(p->brief, sizeof p->brief, "type %lu is not shown", comp);
        return -1;
    }
    p->rle = comp == 1;
    p->data = (long)dx_u32(10) & DX_MAX_OFF;
    p->line = (p->w * p->bits + 31) / 32 * 4;   /* bits, rounded up to whole 32-bit words, in bytes */
    p->cube = p->bits > 8;
    if (!p->cube) {
        p->pal = 14 + (long)hs;
        p->pal_n = colours && colours < 256 ? (int)colours : 256;
        if (colours == 0 && p->bits < 8)
            p->pal_n = 1 << p->bits;
        /* The palette ends where the pixels start, whatever it says. */
        if (p->data > p->pal && (p->data - p->pal) / p->pal_step < p->pal_n)
            p->pal_n = (int)((p->data - p->pal) / p->pal_step);
    }
    return 0;
}

/* Stored blue, green, red: kept red, green, blue. A colour cut short
 * stays black. */
static void palette(const DX_PicInfo *p, unsigned char pal[768])
{
    int i;
    for (i = 0; i < p->pal_n; i++) {
        long at = p->pal + (long)i * p->pal_step;
        if (!dx_has(at, 3))
            break;
        pal[3 * i] = (unsigned char)dx_byte(at + 2);
        pal[3 * i + 1] = (unsigned char)dx_byte(at + 1);
        pal[3 * i + 2] = (unsigned char)dx_byte(at);
    }
}

/* Pixel x of a stored row of 1, 4 or 8 bits, whose first have bytes are
 * in buf: its colour number, or -1 if the file does not hold it. */
static int pixel(const DX_PicInfo *p, const unsigned char *buf, long have, long x)
{
    if (p->bits == 8)
        return x < have ? buf[x] : -1;
    if (p->bits == 4)
        return x / 2 >= have ? -1 : x % 2 ? buf[x / 2] & 15 : buf[x / 2] >> 4;
    return x / 8 >= have ? -1 : (buf[x / 8] >> (7 - x % 8)) & 1;
}

/* One row of 24 or 32 bits: a pointer walks the row's bytes, blue,
 * green, red (and one more for 32 bits), and each pixel is the nearest
 * colour of DX's fixed palette. No call and no test of the bits a pixel
 * inside the loop: this is where a large picture spends its time. */
static void true_colour(unsigned char *out, const unsigned char *in, long have, long w, int step)
{
    long x, n = have < 3 ? 0 : (have - 3) / step + 1;   /* the pixels whose 3 bytes are all there */
    if (n > w)
        n = w;
    for (x = 0; x < n; x++, in += step)
        out[x] = (unsigned char)dx_pic_near(in[2], in[1], in[0]);
}

/* The stored rows in the order the file holds them, each read whole
 * with dx_read into buf: reading the file forwards uses each piece of
 * FILE.C's window once. Stored row s is picture row h - 1 - s (bottom
 * row first), or s for a top-down picture. Rows past the file's end stay
 * blank; the test is a distance (s x line against what is left after
 * data), so a lying offset can't make it overflow. */
static int rows(const DX_PicInfo *p, unsigned char *pix)
{
    long stored, x;
    unsigned char *buf;
    if (p->data >= dx_size())
        return 0;
    buf = malloc((size_t)p->line);
    if (!buf)
        return -1;
    for (stored = 0; stored < p->h && stored * p->line < dx_size() - p->data; stored++) {
        long y = p->top_down ? stored : p->h - 1 - stored;
        long have = dx_read(p->data + stored * p->line, buf, p->line);
        unsigned char *out = pix + y * p->w;
        if (p->bits == 8)              /* a byte a pixel: the row as it is */
            memcpy(out, buf, (size_t)(have < p->w ? have : p->w));
        else if (p->bits >= 24)
            true_colour(out, buf, have, p->w, p->bits / 8);
        else
            for (x = 0; x < p->w; x++) {
                int c = pixel(p, buf, have, x);
                if (c >= 0)
                    out[x] = (unsigned char)c;
            }
    }
    free(buf);
    return 0;
}

/* One pixel of an RLE8 picture, if it is inside it; x and y count from
 * the bottom left, as the file does. */
static void put(const DX_PicInfo *p, unsigned char *pix, long x, long y, int c)
{
    if (x >= 0 && x < p->w && y >= 0 && y < p->h)
        pix[(p->h - 1 - y) * p->w + x] = (unsigned char)c;
}

/* The pairs, until the end code or the file's end. Each turn reads two
 * bytes or more, so the loop ends. x and y are kept at most a step past
 * the picture, so a file of many runs can't make them overflow. */
static void rle8(const DX_PicInfo *p, unsigned char *pix)
{
    long at = p->data, x = 0, y = 0;
    while (dx_has(at, 2) && y < p->h) {
        int a = dx_byte(at), b = dx_byte(at + 1), i;
        at += 2;
        if (a > 0) {                   /* a pixels of colour b */
            for (i = 0; i < a && x < p->w; i++)
                put(p, pix, x++, y, b);
        } else if (b == 0) {           /* the end of a row */
            x = 0;
            y++;
        } else if (b == 1) {           /* the end of the picture */
            return;
        } else if (b == 2) {           /* a jump: right, then up */
            x += dx_byte(at) < 0 ? 0 : dx_byte(at);
            y += dx_byte(at + 1) < 0 ? 0 : dx_byte(at + 1);
            if (x > p->w)
                x = p->w;
            at += 2;
        } else {                       /* b bytes as they are, then one more if b is odd */
            for (i = 0; i < b && dx_has(at, 1); i++, at++)
                if (x < p->w)
                    put(p, pix, x++, y, dx_byte(at));
            at += b & 1;
        }
    }
}

int dx_bmp_decode(const DX_PicInfo *p, unsigned char *pix, unsigned char pal[768])
{
    if (p->cube)
        dx_pic_cube(pal);
    else
        palette(p, pal);
    dx_pic_blank(p, pix, pal);
    if (p->rle) {
        rle8(p, pix);
        return 0;
    }
    return rows(p, pix);
}
