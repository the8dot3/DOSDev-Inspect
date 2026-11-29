/* DX - pixels from a PCX file: run-length decoding.
 *
 * A PCX picture is a 128-byte header (FMTPIC.C shows its fields), then
 * its rows, each as one or more planes of "bytes a line" bytes: one plane
 * for 8 bits a pixel, three (red, green, blue) for 24, four for the old
 * 16 colours, one bit a pixel in each.
 *
 * The bytes are run-length coded: a byte of C0h or more holds a count in
 * its low 6 bits (b & 3Fh), and the byte after it is repeated that many
 * times; any other byte stands for itself. So 05 05 05 05 is C4 05, and a
 * byte that is itself C0h or more is written as a run of 1: C1 F0.
 *
 * 256-colour pictures keep their palette in the last 769 bytes: the byte
 * 0Ch, then 256 colours of red, green and blue. The others keep 16 colours
 * in the header. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "DX.H"
#include "PICTURE.H"

static int refuse(DX_PicInfo *p, const char *why, const char *brief)
{
    snprintf(p->why, sizeof p->why, "%s", why);
    snprintf(p->brief, sizeof p->brief, "%s", brief);
    return -1;
}

/* The kinds DX shows: bits a pixel and planes. */
static int known(int bits, int planes)
{
    return (bits == 8 && (planes == 1 || planes == 3)) || (bits == 1 && (planes == 1 || planes == 4))
           || (bits == 4 && planes == 1);
}

int dx_pcx_info(DX_PicInfo *p)
{
    unsigned x0 = dx_u16(4), y0 = dx_u16(6), x1 = dx_u16(8), y1 = dx_u16(10);
    long need;
    p->kind = DX_PIC_PCX;
    if (!dx_has(0, 128))
        return refuse(p, "The PCX header is cut short.", "header cut short");
    if (x1 < x0 || y1 < y0)
        return refuse(p, "The PCX window ends before it starts: the picture has no size.", "no size");
    p->w = (long)x1 - x0 + 1;
    p->h = (long)y1 - y0 + 1;
    p->bits = dx_byte(3);
    p->planes = dx_byte(65);
    p->line = (long)dx_u16(66) * p->planes;
    p->rle = dx_byte(2) == 1;
    p->data = 128;
    if (p->w > DX_PIC_SIDE || p->h > DX_PIC_SIDE || p->w * p->h > DX_PIC_PIXELS) {
        snprintf(p->why, sizeof p->why, "The picture is too large: %ld x %ld. DX shows up to 4096 a side, "
                 "4,194,304 pixels.", p->w, p->h);
        snprintf(p->brief, sizeof p->brief, "too large");
        return -1;
    }
    if (!known(p->bits, p->planes)) {
        snprintf(p->why, sizeof p->why, "A PCX of %d bits in %d planes is not shown: DX shows 8 bits in 1 or 3, "
                 "1 bit in 1 or 4, and 4 bits in 1.", p->bits, p->planes);
        snprintf(p->brief, sizeof p->brief, "this kind is not shown");
        return -1;
    }
    need = (p->w * p->bits + 7) / 8;   /* bytes a plane's row must have */
    if ((long)dx_u16(66) < need)
        return refuse(p, "The PCX's bytes a line are fewer than its width needs.", "bytes a line too few");
    p->cube = p->bits == 8 && p->planes == 3;
    p->pal = -1;
    if (p->bits == 8 && p->planes == 1 && dx_size() >= 128 + 769 && dx_byte(dx_size() - 769) == 0x0C) {
        p->pal = dx_size() - 768;
        p->pal_n = 256;
    } else if (!p->cube && p->bits * p->planes == 4) {
        p->pal = 16;
        p->pal_n = 16;
    }
    p->pal_step = 3;
    return 0;
}

/* Where the decoder is in the file: the next byte, a run not used up,
 * and the next bytes of the file, read 512 at a time with dx_read. */
typedef struct {
    long at;
    int left, value;                   /* left more bytes of value to come */
    int rle;
    unsigned char chunk[512];
    long chunk_at, chunk_n;            /* chunk holds chunk_n bytes from chunk_at */
} Runs;

/* The byte at r->at, then on to the next; -1 at the file's end. */
static int take(Runs *r)
{
    if (r->at < r->chunk_at || r->at - r->chunk_at >= r->chunk_n) {
        r->chunk_at = r->at;
        r->chunk_n = dx_read(r->at, r->chunk, (long)sizeof r->chunk);
        if (r->chunk_n == 0)
            return -1;
    }
    return r->chunk[r->at++ - r->chunk_at];
}

/* The next byte of the rows, or -1 when the file ends. A count of 0
 * (the byte C0h) is no byte at all: the loop goes on to the next. */
static int next(Runs *r)
{
    while (r->left == 0) {
        int b = take(r);
        if (b < 0)
            return -1;
        if (!r->rle || b < 0xC0)
            return b;
        r->left = b & 0x3F;
        r->value = take(r);
        if (r->value < 0)
            return -1;
    }
    r->left--;
    return r->value;
}

/* The colours: 256 from the end, 16 from the header, black and white for
 * 2, greys when the palette is missing, or DX's cube for 24 bits. */
/* 1 if the n bytes are all 0. */
static int all_zero(const unsigned char *b, int n)
{
    int i;
    for (i = 0; i < n; i++)
        if (b[i])
            return 0;
    return 1;
}

/* The EGA's 16 colours, which a 16-colour PCX of version 3 means when
 * its header's palette is empty: 0 or 170 for dark colours (0 to 7), 85
 * or 255 for bright ones (8 to 15), and brown (6) with less green. Bit
 * 0 of the number is blue, bit 1 green, bit 2 red, bit 3 bright. */
static void ega(unsigned char pal[768])
{
    int i;
    for (i = 0; i < 16; i++) {
        int lo = i & 8 ? 85 : 0, hi = i & 8 ? 255 : 170;
        pal[3 * i] = (unsigned char)(i & 4 ? hi : lo);
        pal[3 * i + 1] = (unsigned char)(i & 2 ? hi : lo);
        pal[3 * i + 2] = (unsigned char)(i & 1 ? hi : lo);
    }
    pal[3 * 6 + 1] = 85;               /* brown, not dark yellow */
}

static void palette(const DX_PicInfo *p, unsigned char pal[768])
{
    int i;
    if (p->cube) {
        dx_pic_cube(pal);
        return;
    }
    if (p->bits * p->planes == 1) {
        memset(pal + 3, 255, 3);
        return;
    }
    if (p->pal < 0) {
        for (i = 0; i < 256; i++)
            memset(pal + 3 * i, i, 3);
        return;
    }
    for (i = 0; i < 3 * p->pal_n; i++)
        pal[i] = (unsigned char)(dx_byte(p->pal + i) < 0 ? 0 : dx_byte(p->pal + i));
    if (p->pal_n == 16 && all_zero(pal, 48))
        ega(pal);
}

/* Pixel x of a row whose planes are in buf (each bpl bytes). */
static int pixel(const DX_PicInfo *p, const unsigned char *buf, long bpl, long x)
{
    int c = 0, k;
    if (p->bits == 8 && p->planes == 1)
        return buf[x];
    if (p->bits == 8)                  /* 3 planes: red, green, blue */
        return dx_pic_near(buf[x], buf[bpl + x], buf[2 * bpl + x]);
    if (p->bits == 4)
        return x % 2 ? buf[x / 2] & 15 : buf[x / 2] >> 4;
    for (k = 0; k < p->planes; k++)    /* 1 bit in each plane: plane k gives bit k */
        c |= ((buf[k * bpl + x / 8] >> (7 - x % 8)) & 1) << k;
    return c;
}

/* Row by row: the row's bytes, all its planes, into buf; then its pixels.
 * A row the file does not hold whole is left blank, and so are the rows
 * after it. Runs may go on from one row into the next, as some programs
 * write them. */
int dx_pcx_decode(const DX_PicInfo *p, unsigned char *pix, unsigned char pal[768])
{
    Runs r;
    long y, x, i, bpl = p->line / p->planes;
    unsigned char *buf = malloc((size_t)p->line);
    if (!buf)
        return -1;
    palette(p, pal);
    dx_pic_blank(p, pix, pal);
    memset(&r, 0, sizeof r);
    r.at = p->data;
    r.rle = p->rle;
    for (y = 0; y < p->h; y++) {
        for (i = 0; i < p->line; i++) {
            int b = next(&r);
            if (b < 0) {
                free(buf);
                return 0;
            }
            buf[i] = (unsigned char)b;
        }
        for (x = 0; x < p->w; x++)
            pix[y * p->w + x] = (unsigned char)pixel(p, buf, bpl, x);
    }
    free(buf);
    return 0;
}
