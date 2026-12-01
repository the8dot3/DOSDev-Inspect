/* DX - pictures: which kind, and DX's fixed palette.
 *
 * A picture on a 256-colour screen is one byte a pixel: a colour number,
 * and a palette that says, for each number, how much red, green and blue
 * it is. BMP and PCX files of 8 bits or fewer a pixel come with such a
 * palette. Files of 24 or 32 bits give each pixel's red, green and blue
 * itself, and a screen of 256 colours can't show them all: DX gives each
 * pixel the nearest of a fixed palette instead.
 *
 * The fixed palette is a cube: 6 steps of red, 6 of green and 6 of blue
 * (0, 51, 102, 153, 204, 255), 216 colours, numbered red x 36 + green x 6
 * + blue. The other 40 numbers are greys, as greys are where a cube of 6
 * steps looks worst. There is no dithering: each pixel is the nearest
 * colour, alone, so smooth shading shows bands. */
#include <string.h>
#include "DX.H"
#include "FORMAT.H"                    /* dx_is, and the kinds' match functions */
#include "PICTURE.H"

/* The kind is the one FORMAT.C's table finds, through the same match
 * functions: a file that only starts with 0Ah (a text that starts with an
 * empty line) is no PCX. */
int dx_pic_info(DX_PicInfo *p)
{
    memset(p, 0, sizeof *p);
    if (dx_fmt_bmp.match())
        return dx_bmp_info(p);
    if (dx_fmt_pcx.match())
        return dx_pcx_info(p);
    strcpy(p->why, dx_is(0, "GIF8") ? "GIF pictures are not shown in DX 0.2."
                                    : "DX shows BMP and PCX pictures, and this is neither.");
    strcpy(p->brief, dx_is(0, "GIF8") ? "GIF is not shown" : "");
    return -1;
}

/* Each kind reads its palette, makes the picture blank with
 * dx_pic_blank, then fills in the pixels the file holds: what a file cut
 * short does not hold stays blank. */
int dx_pic_decode(const DX_PicInfo *p, unsigned char *pix, unsigned char pal[768])
{
    memset(pal, 0, 768);
    if (p->kind == DX_PIC_BMP)
        return dx_bmp_decode(p, pix, pal);
    return dx_pcx_decode(p, pix, pal);
}

/* Blank is the palette's darkest colour, so a part that is missing looks
 * like the background around the picture, not like colour 0, which may
 * be anything (red, in a picture that starts with red). */
void dx_pic_blank(const DX_PicInfo *p, unsigned char *pix, const unsigned char pal[768])
{
    memset(pix, dx_pic_dark(pal), (size_t)(p->w * p->h));
}

void dx_pic_cube(unsigned char pal[768])
{
    int i;
    for (i = 0; i < 216; i++) {
        pal[3 * i] = (unsigned char)(i / 36 * 51);
        pal[3 * i + 1] = (unsigned char)(i / 6 % 6 * 51);
        pal[3 * i + 2] = (unsigned char)(i % 6 * 51);
    }
    for (i = 0; i < 40; i++)           /* greys from 0 to 255 in 39 steps */
        memset(pal + 3 * (216 + i), i * 255 / 39, 3);
}

/* A colour whose red, green and blue are near each other is a grey: the
 * nearest of the 40. Any other is the cube's nearest: (v + 25) / 51
 * rounds 0..255 to the nearest of 6 steps. */
int dx_pic_nearest(int r, int g, int b)
{
    int hi = r > g ? (r > b ? r : b) : (g > b ? g : b);
    int lo = r < g ? (r < b ? r : b) : (g < b ? g : b);
    if (hi - lo < 24)
        return 216 + ((r + g + b) / 3 * 39 + 127) / 255;
    return (r + 25) / 51 * 36 + (g + 25) / 51 * 6 + (b + 25) / 51;
}

/* The step of the cube nearest each value, 0 to 255: (v + 25) / 51,
 * worked out once, when DX was written, so a pixel needs no division. */
const unsigned char dx_pic_step[256] = {
      0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
      0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   1,   1,   1,   1,   1,   1,
      1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,
      1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,
      1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   2,   2,   2,
      2,   2,   2,   2,   2,   2,   2,   2,   2,   2,   2,   2,   2,   2,   2,   2,
      2,   2,   2,   2,   2,   2,   2,   2,   2,   2,   2,   2,   2,   2,   2,   2,
      2,   2,   2,   2,   2,   2,   2,   2,   2,   2,   2,   2,   2,   2,   2,   2,
      3,   3,   3,   3,   3,   3,   3,   3,   3,   3,   3,   3,   3,   3,   3,   3,
      3,   3,   3,   3,   3,   3,   3,   3,   3,   3,   3,   3,   3,   3,   3,   3,
      3,   3,   3,   3,   3,   3,   3,   3,   3,   3,   3,   3,   3,   3,   3,   3,
      3,   3,   3,   4,   4,   4,   4,   4,   4,   4,   4,   4,   4,   4,   4,   4,
      4,   4,   4,   4,   4,   4,   4,   4,   4,   4,   4,   4,   4,   4,   4,   4,
      4,   4,   4,   4,   4,   4,   4,   4,   4,   4,   4,   4,   4,   4,   4,   4,
      4,   4,   4,   4,   4,   4,   5,   5,   5,   5,   5,   5,   5,   5,   5,   5,
      5,   5,   5,   5,   5,   5,   5,   5,   5,   5,   5,   5,   5,   5,   5,   5
};

/* The grey nearest each value: 216 + (v x 39 + 127) / 255, for v the
 * mean of red, green and blue. */
const unsigned char dx_pic_grey[256] = {
    216, 216, 216, 216, 217, 217, 217, 217, 217, 217, 218, 218, 218, 218, 218, 218,
    218, 219, 219, 219, 219, 219, 219, 220, 220, 220, 220, 220, 220, 220, 221, 221,
    221, 221, 221, 221, 222, 222, 222, 222, 222, 222, 222, 223, 223, 223, 223, 223,
    223, 223, 224, 224, 224, 224, 224, 224, 225, 225, 225, 225, 225, 225, 225, 226,
    226, 226, 226, 226, 226, 227, 227, 227, 227, 227, 227, 227, 228, 228, 228, 228,
    228, 228, 229, 229, 229, 229, 229, 229, 229, 230, 230, 230, 230, 230, 230, 231,
    231, 231, 231, 231, 231, 231, 232, 232, 232, 232, 232, 232, 233, 233, 233, 233,
    233, 233, 233, 234, 234, 234, 234, 234, 234, 235, 235, 235, 235, 235, 235, 235,
    236, 236, 236, 236, 236, 236, 236, 237, 237, 237, 237, 237, 237, 238, 238, 238,
    238, 238, 238, 238, 239, 239, 239, 239, 239, 239, 240, 240, 240, 240, 240, 240,
    240, 241, 241, 241, 241, 241, 241, 242, 242, 242, 242, 242, 242, 242, 243, 243,
    243, 243, 243, 243, 244, 244, 244, 244, 244, 244, 244, 245, 245, 245, 245, 245,
    245, 246, 246, 246, 246, 246, 246, 246, 247, 247, 247, 247, 247, 247, 248, 248,
    248, 248, 248, 248, 248, 249, 249, 249, 249, 249, 249, 249, 250, 250, 250, 250,
    250, 250, 251, 251, 251, 251, 251, 251, 251, 252, 252, 252, 252, 252, 252, 253,
    253, 253, 253, 253, 253, 253, 254, 254, 254, 254, 254, 254, 255, 255, 255, 255
};

/* The darkest colour: the smallest red + green + blue. */
int dx_pic_light(const unsigned char pal[768])
{
    int i, best = 0, high = -1;
    for (i = 0; i < 256; i++) {
        int sum = pal[3 * i] + pal[3 * i + 1] + pal[3 * i + 2];
        if (sum > high) {
            high = sum;
            best = i;
        }
    }
    return best;
}

int dx_pic_dark(const unsigned char pal[768])
{
    int i, best = 0, low = 3 * 255 + 1;
    for (i = 0; i < 256; i++) {
        int sum = pal[3 * i] + pal[3 * i + 1] + pal[3 * i + 2];
        if (sum < low) {
            low = sum;
            best = i;
        }
    }
    return best;
}
