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

/* The header: the old 12-byte one (16-bit sizes, 3-byte colours) or
 * Windows' 40 bytes and longer. */
int dx_bmp_info(DX_PicInfo *p)
{
    unsigned long hs = dx_u32(14), comp = 0, colours = 0;
    p->kind = DX_PIC_BMP;
    p->planes = 1;
    if (!dx_has(0, 26) || (hs != 12 && hs < 40))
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

/* Pixel x of a stored row, whose first have bytes are in buf: its colour
 * number, or -1 if the file does not hold all of it. */
static int pixel(const DX_PicInfo *p, const unsigned char *buf, long have, long x)
{
    long at;
    if (p->bits == 8)
        return x < have ? buf[x] : -1;
    if (p->bits == 4)
        return x / 2 >= have ? -1 : x % 2 ? buf[x / 2] & 15 : buf[x / 2] >> 4;
    if (p->bits == 1)
        return x / 8 >= have ? -1 : (buf[x / 8] >> (7 - x % 8)) & 1;
    at = x * (p->bits / 8);            /* 24 or 32 bits: blue, green, red */
    if (at + 3 > have)
        return -1;
    return dx_pic_quick(buf[at + 2], buf[at + 1], buf[at]);
}

/* Row by row, each read whole with dx_read into buf. The stored row of
 * picture row y is y counted from the bottom, unless the picture is
 * top-down. A row past the file's end is left blank; it is compared as a
 * distance (y x line against what is left after data), so a lying offset
 * can't make it overflow. */
static int rows(const DX_PicInfo *p, unsigned char *pix)
{
    long y, x;
    unsigned char *buf;
    if (p->data >= dx_size())
        return 0;
    buf = malloc((size_t)p->line);
    if (!buf)
        return -1;
    for (y = 0; y < p->h; y++) {
        long stored = p->top_down ? y : p->h - 1 - y, have;
        if (stored * p->line >= dx_size() - p->data)
            continue;
        have = dx_read(p->data + stored * p->line, buf, p->line);
        if (p->bits == 8) {            /* a byte a pixel: the row as it is */
            memcpy(pix + y * p->w, buf, (size_t)(have < p->w ? have : p->w));
            continue;
        }
        for (x = 0; x < p->w; x++) {
            int c = pixel(p, buf, have, x);
            if (c >= 0)
                pix[y * p->w + x] = (unsigned char)c;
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
